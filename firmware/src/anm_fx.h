/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia: the effects. Four global buses, fed by the tracks' sends (vp_send) and computed once whatever the number
 * of tracks: DIST (a soft clip, parallel), CHORUS (two modulated taps, left and right), REVERB (Dattorro's figure-8
 * plate tank: ROOM, HALL, PLATE, SPRING; DECAY, TONE, MOD), DELAY (synced to the tempo, its repeats darkening). Their returns go into the output.
 * Each is a fixed cost a sample, worked out in advance (no voice, no track adds to it). Integers only.
 *
 * Runs in the audio interrupt (vp_render calls fx_send per track, then fx_render). The main loop writes the sends
 * and fxp, a byte each. */
#pragma once
#include <stdint.h>

enum { FX_DIST, FX_CHORUS, FX_REVERB, FX_DELAY, FX_N };
static const char *const FX_NAME[FX_N] = {"DIST", "CHORUS", "REVERB", "DELAY"};
static uint8_t vp_send[ANM_TRACKS][FX_N] = {    /* each track's sends, 0..127 */
    {0, 0, 0, 0}, {0, 30, 40, 36}, {0, 0, 24, 0}, {0, 20, 50, 0}};
static struct { uint8_t drive, size, dtime, dfb, rtype, rtone, rmod, crate, dtone, dwide, tape, age, duck, dsrc, drel; } fxp =
    {70, 80, 2, 54, 1, 70, 50, 40, 56, 64, 36, 24, 0, 0, 50};   /* (DUCK, its SOURCE 0 beat 1 kick, RELEASE: FX 5/5) */
/* the effects' own: DIST's drive; the reverb's decay (size), the delay's time (FX_DTIME) and feedback; the reverb's
 * type (RV_ROOM ..), its tone (0 dark .. 127 bright), its modulation; the chorus's rate; the delay's TONE (its repeats
 * 0 dark .. 127 as bright as they come) and WIDE (0 in the middle .. the right side's repeats later than the left's);
 * on the whole mix, TAPE (a cassette's: its saturation, its wow and flutter, the delay's repeats wavering too) and AGE
 * (its wear: the highs dulled, a hiss) */
enum { RV_ROOM, RV_HALL, RV_PLATE, RV_SPRING, RV_NTYPE };
static const char *const RV_NAME[RV_NTYPE] = {"ROOM", "HALL", "PLATE", "SPRING"};
static const uint8_t FX_DT_16THS[] = {1, 2, 3, 4, 6, 8};   /* the delay's times in 16ths: 1/16 1/8 1/8D 1/4 1/4D 1/2 */
static const char *const FX_DT_NAME[] = {"1/16", "1/8", "1/8D", "1/4", "1/4D", "1/2"};
#define FX_NDT 6

static int32_t fx_bus[FX_N][256];
static uint32_t fx_used;                        /* bit f: something was sent to bus f in this block */
static uint32_t fx_idle[FX_N];                  /* frames since bus f last had something: DIST and CHORUS stop working
                                                 * once nothing of theirs can still sound (the others keep their tails) */

/* the sends, all tracks at once: a bus is the sum of the tracks that sound, each by its send (one pass a bus, the
 * tracks' samples read once each) */
static void fx_sends(int32_t tb[][256], uint32_t used, uint32_t n)
{
    uint32_t f, i;
    for (f = 0; f < FX_N; f++) {
        int32_t g0 = used & 1u ? vp_send[0][f] : 0, g1 = used & 2u ? vp_send[1][f] : 0;
        int32_t g2 = used & 4u ? vp_send[2][f] : 0, g3 = used & 8u ? vp_send[3][f] : 0;
        int32_t *b = fx_bus[f];
        if (!(g0 | g1 | g2 | g3)) continue;
        fx_used |= 1u << f;
        for (i = 0; i < n; i++)
            b[i] = (tb[0][i] * g0 + tb[1][i] * g1 + tb[2][i] * g2 + tb[3][i] * g3) >> 7;
    }
}

/* a one-pole step towards x by num / den, rounded away from zero: it always arrives (a plain shift, or a division,
 * leaves it stuck a few units short: a DC that never goes) */
static inline int32_t fx_toward(int32_t lp, int32_t x, int32_t num, int32_t sh)   /* lp + (x - lp) num / 2^sh */
{
    int32_t d = (x - lp) * num;
    return lp + ((d + (d > 0 ? (1 << sh) - 1 : 0)) >> sh);   /* (the shift floors a negative step: away from zero too) */
}
static inline int32_t fx_mul15(int32_t v, int32_t g)   /* v g / 2^15, towards zero (a feedback loop keeps no DC) */
{
    int32_t p = v * g;
    return (p + (p < 0 ? 32767 : 0)) >> 15;
}

static inline int16_t sat16(int32_t v) { return (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v); }

/* ---- TAPE and AGE, on the whole mix (after the PUNCH-IN, before the limiter): a cassette's colour. TAPE: a soft
 * saturation, and the whole read from a short line whose length wavers: the wow (0.6 Hz, slow and deep) and the flutter
 * (7 Hz, quick and slight). AGE: a low-pass dulling the highs, and a hiss under it all. Both at 0: nothing done */
#define TP_LEN 1024u
static int16_t tp_line[2][TP_LEN] __attribute__((section(".pool")));
static uint32_t tp_w, tp_wph, tp_fph, tp_rnd = 0x1234567u;
static int32_t tp_lp[2];
static void fx_tape(int32_t *out, uint32_t n)
{
    uint32_t i, c, tape = fxp.tape, age = fxp.age;
    int32_t d0, d1, dst, drv = 256 + (int32_t)tape * 3, lpn = 128 - (int32_t)age * 7 / 8, hiss = (int32_t)age * age / 40;
    if (!tape && !age) return;
    {                                           /* the line's length (Q8 frames): 300 frames, the wow and flutter round it */
        int32_t wa = (int32_t)tape * 3 * 256 / 32, fa = (int32_t)tape * 256 / 90;   /* (up to ~12 and ~1.4 frames) */
        d0 = (300 << 8) + ((vp_sine(tp_wph) * wa) >> 15) + ((vp_sine(tp_fph) * fa) >> 15);
        tp_wph += 58434u * n; tp_fph += 681730u * n;   /* (0.6 Hz, 7 Hz) */
        d1 = (300 << 8) + ((vp_sine(tp_wph) * wa) >> 15) + ((vp_sine(tp_fph) * fa) >> 15);
        dst = (d1 - d0) / (int32_t)(n ? n : 1u);
    }
    for (i = 0; i < n; i++) {
        int32_t d = d0 + dst * (int32_t)i;
        uint32_t bi = (uint32_t)d >> 8, fr = (uint32_t)d & 255u, r0 = (tp_w - bi) & (TP_LEN - 1u), r1 = (r0 - 1u) & (TP_LEN - 1u);
        for (c = 0; c < 2u; c++) {
            int32_t x = out[2u * i + c];
            if (tape) {                         /* the saturation: soft, a little more with TAPE */
                x = (x * drv) >> 9;             /* (half first: headroom) */
                x = x > 32767 ? 32767 : x < -32767 ? -32767 : x;
                x = x - (((x * x) >> 15) * x) / 131072;
                x <<= 1;
            }
            tp_line[c][tp_w] = sat16(x);
            if (tape) x = tp_line[c][r0] + (((tp_line[c][r1] - tp_line[c][r0]) * (int32_t)fr) >> 8);
            if (age) {                          /* the wear: dulled, and a hiss */
                tp_lp[c] = lpn >= 128 ? x : fx_toward(tp_lp[c], x, lpn, 7);
                tp_rnd = tp_rnd * 1664525u + 1013904223u;
                x = tp_lp[c] + (((int32_t)(tp_rnd >> 16) - 32768) * hiss >> 15);
            }
            out[2u * i + c] = x;
        }
        tp_w = (tp_w + 1u) & (TP_LEN - 1u);
    }
}

/* ---- the lines (in the pool) */
#define DLY_LEN 48000u                          /* > 1 s: a 1/2 note at 60 BPM */
static int16_t dly_line[DLY_LEN] __attribute__((section(".pool")));
static uint32_t dly_w, dly_wph;
static int32_t dly_lp;
#define CHO_LEN 2048u
static int16_t cho_line[CHO_LEN] __attribute__((section(".pool")));
static uint32_t cho_w, cho_ph;
/* ---- REVERB: Jon Dattorro's plate ("Effect Design, Part 1", 1997): a pre-delay, a bandwidth filter, four input
 * diffusers, then a figure-8 tank (on each side a modulated allpass, a delay, a damping low-pass, the decay, an
 * allpass, a delay, crossing to the other side); seven taps in the tank make each side. It runs at half the rate
 * (22 kHz: its tail is soft anyway, and it costs half). The four types are the same tank at another size and colour:
 * ROOM small and close, HALL large with a pre-delay and a slow swirl, PLATE dense and bright, SPRING a chirping chain of
 * small allpasses before a tight dark tank. One type plays at a time: they share one memory (the largest's) */
enum { RV_D1, RV_D2, RV_D3, RV_D4, RV_LAP, RV_LD1, RV_LAP2, RV_LD2, RV_RAP, RV_RD1, RV_RAP2, RV_RD2, RV_NLINE };
static const uint16_t RV_BASE[RV_NLINE] = {   /* Dattorro's lengths at 29761 Hz (the two modulated: + their swing) */
    142, 107, 379, 277, 672 + 24, 4453, 1800, 3720, 908 + 24, 4217, 2656, 3163};
static const uint16_t RV_SCALE[RV_NTYPE] = {   /* Q8, after taking 29761 Hz to 22050: x 0.741 */
    85, 284, 190, 72};                          /* ROOM 0.33, HALL 1.11, PLATE 0.74, SPRING 0.28 (of Dattorro's) */
#define RV_MAXSC 284u
#define RV_MEM_N 23200u                         /* the lines at HALL's size, and a margin */
#define RV_PRE_N 4400u                          /* the pre-delay: up to 200 ms at 22 kHz */
#define SP_N 8u                                 /* SPRING's chirp: eight small allpasses */
static int16_t rv_mem[RV_MEM_N] __attribute__((section(".pool")));
static int16_t rv_pre[RV_PRE_N] __attribute__((section(".pool")));
static int16_t sp_mem[160];
static uint16_t rv_len[RV_NLINE], rv_at[RV_NLINE], rv_w[RV_NLINE], rv_tap[14];
static uint16_t rv_prew, sp_w[SP_N];
static uint8_t rv_built = 0xFF;                 /* the type the lines are cut for */
static int32_t rv_bw, rv_dl, rv_dr, rv_fl, rv_fr; /* the bandwidth filter, the two dampers, the tank's two ends */
static int32_t rv_acc, rv_l0, rv_r0, rv_l1, rv_r1;   /* the half rate: the input over two frames; the last two outputs */
static uint32_t rv_odd, rv_ph;
static const uint8_t SP_LEN[SP_N] = {7, 11, 13, 17, 19, 23, 29, 31};
/* the tap offsets at Dattorro's size: left then right, as (line, offset); a minus in RV_TAPSIGN */
static const uint8_t RV_TAPLINE[14] = {RV_RD1, RV_RD1, RV_RAP2, RV_RD2, RV_LD1, RV_LAP2, RV_LD2,
                                       RV_LD1, RV_LD1, RV_LAP2, RV_LD2, RV_RD1, RV_RAP2, RV_RD2};
static const uint16_t RV_TAPBASE[14] = {266, 2974, 1913, 1996, 1990, 187, 1066, 353, 3627, 1228, 2673, 2111, 335, 121};
static const int8_t RV_TAPSIGN[14] = {1, 1, -1, 1, -1, -1, -1, 1, 1, -1, 1, -1, -1, -1};

static void rv_build(uint32_t type)             /* the lines cut for a type, all silent */
{
    uint32_t k, at = 0, sc = RV_SCALE[type % RV_NTYPE];
    for (k = 0; k < RV_MEM_N; k++) rv_mem[k] = 0;
    for (k = 0; k < RV_PRE_N; k++) rv_pre[k] = 0;
    for (k = 0; k < sizeof sp_mem / sizeof sp_mem[0]; k++) sp_mem[k] = 0;
    for (k = 0; k < RV_NLINE; k++) {
        uint32_t l = (RV_BASE[k] * sc + 128u) >> 8;
        rv_len[k] = (uint16_t)(l < 4u ? 4u : l); rv_at[k] = (uint16_t)at; rv_w[k] = 0; at += rv_len[k];
    }
    for (k = 0; k < 14u; k++) {
        uint32_t o = (RV_TAPBASE[k] * sc + 128u) >> 8, L = rv_len[RV_TAPLINE[k]];
        rv_tap[k] = (uint16_t)(o >= L ? L - 1u : o);
    }
    rv_bw = rv_dl = rv_dr = rv_fl = rv_fr = 0; rv_prew = 0;
    for (k = 0; k < SP_N; k++) sp_w[k] = 0;
    rv_built = (uint8_t)type;
}
static inline int32_t rv_read(uint32_t k, uint32_t back)   /* line k, back samples behind its newest */
{
    uint32_t L = rv_len[k], i = rv_w[k] + L - 1u - back;
    if (i >= L) i -= L;
    return rv_mem[rv_at[k] + i];
}
static inline void rv_write(uint32_t k, int32_t v)
{
    uint32_t w = rv_w[k] + 1u;
    if (w >= rv_len[k]) w = 0;
    rv_w[k] = (uint16_t)w;
    rv_mem[rv_at[k] + w] = sat16(v);
}
static inline int32_t rv_ap(uint32_t k, int32_t x, int32_t g)   /* an allpass on line k: g Q15 (the oldest sample out) */
{
    int32_t d = rv_read(k, rv_len[k] - 1u), w = x - fx_mul15(d, g);
    rv_write(k, w);
    return d + fx_mul15(w, g);
}
static inline int32_t rv_apmod(uint32_t k, int32_t x, int32_t g, int32_t swing8)   /* the same, its length swung (Q8) */
{
    int32_t back = (int32_t)(rv_len[k] - 1u) * 256 - swing8, d0, d1, fr, d, w;
    uint32_t b;
    if (back < 256) back = 256;
    b = (uint32_t)back >> 8; fr = back & 255;
    d0 = rv_read(k, b); d1 = rv_read(k, b - 1u);
    d = (d0 * fr + d1 * (256 - fr)) / 256;     /* (a division: towards zero, no DC from the rounding) */
    w = x - fx_mul15(d, g);
    rv_write(k, w);
    return d + fx_mul15(w, g);
}
/* the knobs worked out once a block: the decay (Q15) by type and DECAY, the damping by TONE, the swing by MOD, the
 * pre-delay (it grows with the space) */
static int32_t rvk_dec, rvk_damp, rvk_sw, rv_env;
#define RV_CEIL 9000                            /* the loudest the tank takes in */
static uint32_t rvk_pre, rvk_type, rvk_ph;
static void rv_knobs(void)
{
    static const uint16_t DEC_LO[RV_NTYPE] = {15000, 18000, 15000, 19000}, DEC_HI[RV_NTYPE] = {29500, 32350, 31950, 30800};
    static const uint16_t PRE_MS[RV_NTYPE] = {4, 38, 10, 0}, SWING[RV_NTYPE] = {6, 20, 10, 2};
    uint32_t type = fxp.rtype % RV_NTYPE;
    rvk_type = type;
    rvk_dec = DEC_LO[type] + (int32_t)(DEC_HI[type] - DEC_LO[type]) * fxp.size / 127;
    rvk_damp = 2 + (127 - fxp.rtone) * 26 / 127 + (type == RV_SPRING ? 6 : 0);   /* the dampers keep (32 - damp) / 32 */
    if (rvk_damp > 31) rvk_damp = 31;
    rvk_sw = (int32_t)SWING[type] * fxp.rmod * 2;
    rvk_pre = PRE_MS[type] * 22u * (64u + fxp.size) / 128u;
    if (rvk_pre >= RV_PRE_N) rvk_pre = RV_PRE_N - 1u;
    rvk_ph = (3u << 16) + (uint32_t)fxp.rmod * 3072u;   /* the swirl: ~0.5 Hz and up */
}
/* one reverb frame (22 kHz): in, then the two sides */
static void rv_frame(int32_t in, int32_t *ol, int32_t *or_)
{
    uint32_t type = rvk_type, k, rd;
    int32_t dec = rvk_dec, damp = rvk_damp, sw = rvk_sw, s0, s1, x, l, r, a, b;
    /* a loud input is turned down under the tank's ceiling (a limiter: its peak at once, letting go in ~0.2 s), so
     * nothing in the tank ever clips: a clipped tail crackles */
    {
        int32_t m = in < 0 ? -in : in;
        rv_env = m > rv_env ? m : rv_env - (rv_env >> 12);
        if (rv_env > RV_CEIL) {                 /* (32-bit: the gain in Q15, then the input in Q8 steps) */
            int32_t g = (int32_t)(((uint32_t)RV_CEIL << 15) / (uint32_t)rv_env);
            in = (in >> 4) * g >> 11;
        }
    }
    /* the pre-delay */
    rv_pre[rv_prew] = sat16(in);
    rd = rv_prew >= rvk_pre ? rv_prew - rvk_pre : rv_prew + RV_PRE_N - rvk_pre;
    x = rv_pre[rd];
    rv_prew = (uint16_t)(rv_prew + 1u == RV_PRE_N ? 0u : rv_prew + 1u);
    /* the bandwidth: a gentle low-pass (darker for the spring) */
    rv_bw = fx_toward(rv_bw, x, type == RV_SPRING ? 3 : 7, 3);
    x = rv_bw;
    if (type == RV_SPRING) {                    /* the spring's chirp: small allpasses, steep, one after another */
        uint32_t at = 0;
        for (k = 0; k < SP_N; k++) {
            int16_t *bf = sp_mem + at;
            uint32_t L = SP_LEN[k], w = sp_w[k];
            int32_t d = bf[w], v = x - fx_mul15(d, 21000);
            bf[w] = sat16(v);
            x = d + fx_mul15(v, 21000);
            sp_w[k] = (uint16_t)(w + 1u == L ? 0u : w + 1u);
            at += L;
        }
    }
    /* the input diffusers */
    x = rv_ap(RV_D1, x, 24576); x = rv_ap(RV_D2, x, 24576); x = rv_ap(RV_D3, x, 20480); x = rv_ap(RV_D4, x, 20480);
    /* the tank: each side from the input and the other side's end */
    rv_ph += rvk_ph;
    s0 = (vp_sine(rv_ph) * sw) >> 15; s1 = (vp_sine(rv_ph + 0x40000000u) * sw) >> 15;
    a = fx_mul15(rv_dr, dec); if (a > -2 && a < 2) a = 0;   /* (the last few units die: no tail humming forever) */
    a = rv_apmod(RV_LAP, x + a, -22938, s0 + sw);   /* (decay diffusion 1: 0.70, negative) */
    rv_write(RV_LD1, a);
    a = rv_read(RV_LD1, rv_len[RV_LD1] - 1u);
    rv_fl = fx_toward(rv_fl, a, 32 - damp, 5);
    a = rv_ap(RV_LAP2, fx_mul15(rv_fl, dec), 16384);   /* (decay diffusion 2: 0.50) */
    rv_write(RV_LD2, a);
    rv_dl = rv_read(RV_LD2, rv_len[RV_LD2] - 1u);
    b = fx_mul15(rv_dl, dec); if (b > -2 && b < 2) b = 0;
    b = rv_apmod(RV_RAP, x + b, -22938, s1 + sw);
    rv_write(RV_RD1, b);
    b = rv_read(RV_RD1, rv_len[RV_RD1] - 1u);
    rv_fr = fx_toward(rv_fr, b, 32 - damp, 5);
    b = rv_ap(RV_RAP2, fx_mul15(rv_fr, dec), 16384);
    rv_write(RV_RD2, b);
    rv_dr = rv_read(RV_RD2, rv_len[RV_RD2] - 1u);
    /* the taps: seven a side */
    l = r = 0;
    for (k = 0; k < 7u; k++) {
        int32_t v = rv_read(RV_TAPLINE[k], rv_tap[k]), w = rv_read(RV_TAPLINE[k + 7u], rv_tap[k + 7u]);
        l += RV_TAPSIGN[k] > 0 ? v : -v;
        r += RV_TAPSIGN[k + 7u] > 0 ? w : -w;
    }
    *ol = (l * 5) >> 3; *or_ = (r * 5) >> 3;
}
static int32_t ds_lp;                            /* the distortion's tone */
static volatile uint32_t fx_dly_frames = 11025; /* the delay's time in frames (the main loop works it out from the tempo) */
static volatile uint32_t fx_dly_off;            /* 1: the line is lent (PUNCH-IN's loops): no echoes meanwhile */

static void fx_render(int32_t *out, uint32_t n)
{
    uint32_t i, k;
    int32_t gain = 1 + fxp.drive / 8;           /* DIST: 1x .. 16x into the clip */
    int32_t dfb = fxp.dfb * 110 / 127;          /* DELAY: the feedback, up to 0.86 (Q7) */
    uint32_t dlen = fx_dly_frames < DLY_LEN - 1u ? fx_dly_frames : DLY_LEN - 1u;
    uint32_t used = fx_used, run_ds, run_ch;
    int32_t cd[2], cstep[2];                    /* CHORUS: its two delays at the block's start, and their step a frame
                                                 * (the LFO is 0.6 Hz: once a block is plenty, the rest a straight line) */
    uint32_t cinc = 9739u + (uint32_t)fxp.crate * 1534u;   /* CHORUS's rate: 0.1 .. 3 Hz a frame */
    int32_t dtn = 6 + fxp.dtone, dwob, dwob_st;  /* DELAY: its TONE (the low-pass's step, /128: 128 none) */
    uint32_t dwr = dlen * fxp.dwide / 254u;     /* WIDE: the right side this much further back (at most half the time) */
    {                                           /* TAPE: the delay's read wavering (Q8 frames), a straight line a block */
        int32_t amp = fxp.tape * 12;            /* (up to +- ~6 frames: a slow wow on the repeats) */
        dwob = (vp_sine(dly_wph) * amp) >> 15; dly_wph += 48700u * n;   /* (0.5 Hz) */
        dwob_st = (((vp_sine(dly_wph) * amp) >> 15) - dwob) / (int32_t)(n ? n : 1u);
        dwob += amp;                            /* (never ahead of the time itself) */
    }
    if (rv_built != fxp.rtype % RV_NTYPE) rv_build(fxp.rtype % RV_NTYPE);   /* (another type: its lines, silent) */
    rv_knobs();
    for (k = 0; k < 2u; k++) {
        int32_t d0 = (600 << 8) + ((vp_sine(cho_ph + k * 0x40000000u) * 200) >> 7);
        int32_t d1 = (600 << 8) + ((vp_sine(cho_ph + cinc * n + k * 0x40000000u) * 200) >> 7);
        cd[k] = d0 << 8; cstep[k] = ((d1 - d0) << 8) / (int32_t)(n ? n : 1u);
    }
    cho_ph += cinc * n;
    for (k = 0; k < FX_N; k++) fx_idle[k] = used >> k & 1u ? 0u : fx_idle[k] < 100000u ? fx_idle[k] + n : fx_idle[k];
    run_ds = fx_idle[FX_DIST] < 256u;           /* (its tone filter settles within a block) */
    run_ch = fx_idle[FX_CHORUS] < CHO_LEN + 256u;   /* (its line empties) */
    fx_used = 0;
    for (i = 0; i < n; i++) {
        int32_t l = 0, r = 0, x;
        /* DIST: drive into a soft clip (x - x^3/3), a tone to round it */
        if (run_ds) {
            x = used & 1u << FX_DIST ? fx_bus[FX_DIST][i] * gain : 0;
            x = x > 32767 ? 32767 : x < -32767 ? -32767 : x;
            x = x - (((x * x) >> 15) * x) / 98304;
            ds_lp = fx_toward(ds_lp, x, 1, 2);
            l += ds_lp; r += ds_lp;
        }
        /* CHORUS: a 13.6 ms line read 4.5 ms either way, left and right a quarter turn apart */
        if (run_ch) {
            int32_t in = used & 1u << FX_CHORUS ? fx_bus[FX_CHORUS][i] : 0, d, s0, s1;
            uint32_t w = cho_w, p, fr;
            cho_line[w] = sat16(in);
            for (k = 0; k < 2u; k++) {
                d = cd[k] >> 8;                 /* Q8 samples */
                cd[k] += cstep[k];
                p = (w - ((uint32_t)d >> 8)) & (CHO_LEN - 1u);
                fr = (uint32_t)d & 255u;
                s0 = cho_line[p]; s1 = cho_line[(p - 1u) & (CHO_LEN - 1u)];
                if (k) r += s0 + (((s1 - s0) * (int32_t)fr) >> 8); else l += s0 + (((s1 - s0) * (int32_t)fr) >> 8);
            }
            cho_w = (w + 1u) & (CHO_LEN - 1u);
        }
        /* REVERB, at half the rate: two frames of input in, one reverb frame out; between: the mean of two */
        rv_acc += used & 1u << FX_REVERB ? fx_bus[FX_REVERB][i] : 0;
        if (rv_odd ^= 1u) { l += (rv_l0 + rv_l1) >> 1; r += (rv_r0 + rv_r1) >> 1; }
        else {
            int32_t ol, orr;
            rv_frame(rv_acc >> 2, &ol, &orr);   /* (the two frames' mean, then a half) */
            rv_acc = 0;
            rv_l0 = rv_l1; rv_r0 = rv_r1; rv_l1 = ol; rv_r1 = orr;
            l += rv_l1; r += rv_r1;
        }
        /* DELAY: synced; the repeats through a low-pass (TONE), so each one darker; read wavering a little with TAPE;
         * the right side's later by WIDE (it reads the same line further back) */
        if (!fx_dly_off) {
            int32_t in = used & 1u << FX_DELAY ? fx_bus[FX_DELAY][i] : 0, y, yr;
            uint32_t back = (dlen << 8) + (uint32_t)dwob, bi = back >> 8, fr = back & 255u, rd, rd2;
            dwob += dwob_st;
            if (bi > DLY_LEN - 3u) bi = DLY_LEN - 3u;
            rd = dly_w >= bi ? dly_w - bi : dly_w + DLY_LEN - bi;
            rd2 = rd ? rd - 1u : DLY_LEN - 1u;
            y = dly_line[rd] + (((dly_line[rd2] - dly_line[rd]) * (int32_t)fr) >> 8);
            dly_lp = dtn >= 128 ? y : fx_toward(dly_lp, y, dtn, 7);
            dly_line[dly_w] = sat16(in + fx_mul15(dly_lp, dfb << 8));
            if (dwr) { uint32_t b2 = bi + dwr; if (b2 > DLY_LEN - 2u) b2 = DLY_LEN - 2u; rd = dly_w >= b2 ? dly_w - b2 : dly_w + DLY_LEN - b2; yr = dly_line[rd]; }
            else yr = y;
            dly_w = dly_w + 1u == DLY_LEN ? 0u : dly_w + 1u;
            l += (y * 3) >> 2; r += (yr * 3) >> 2;
        }
        out[2u * i] += l;
        out[2u * i + 1u] += r;
    }
}

static void fx_tempo(uint32_t frames_per_quarter)   /* main loop: the delay's time from the tempo */
{
    uint32_t t = fxp.dtime < FX_NDT ? fxp.dtime : 1u;
    fx_dly_frames = frames_per_quarter * FX_DT_16THS[t] / 4u;
}
