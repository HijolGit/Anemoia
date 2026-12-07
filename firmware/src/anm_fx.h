/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia: the effects. Four global buses, fed by the tracks' sends (vp_send) and computed once whatever the number
 * of tracks: DIST (a soft clip, parallel), CHORUS (two modulated taps, left and right), REVERB (four combs and two
 * allpass chains, after Freeverb), DELAY (synced to the tempo, its repeats darkening). Their returns go into the output.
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
static struct { uint8_t drive, size, dtime, dfb; } fxp = {70, 80, 2, 54};   /* the effects' own: drive, the reverb's
                                                 * size, the delay's time (FX_DTIME), its feedback */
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

/* ---- the lines (in the pool) */
#define DLY_LEN 48000u                          /* > 1 s: a 1/2 note at 60 BPM */
static int16_t dly_line[DLY_LEN] __attribute__((section(".pool")));
static uint32_t dly_w;
static int32_t dly_lp;
#define CHO_LEN 2048u
static int16_t cho_line[CHO_LEN] __attribute__((section(".pool")));
static uint32_t cho_w, cho_ph;
/* the reverb runs at half the rate (22 kHz: its tail is dark anyway, and it costs half): Freeverb's lengths, halved,
 * and its spread of 23 (halved too) for the right */
static const uint16_t RV_COMB[4] = {558, 594, 638, 678}, RV_AP[4] = {278, 220, 290, 232};
static int16_t rv_c0[558] __attribute__((section(".pool"))), rv_c1[594] __attribute__((section(".pool")));
static int16_t rv_c2[638] __attribute__((section(".pool"))), rv_c3[678] __attribute__((section(".pool")));
static int16_t rv_a0[278] __attribute__((section(".pool"))), rv_a1[220] __attribute__((section(".pool")));
static int16_t rv_a2[290] __attribute__((section(".pool"))), rv_a3[232] __attribute__((section(".pool")));
static int32_t rv_acc, rv_l0, rv_r0, rv_l1, rv_r1;   /* the half rate: the input summed over two frames; the last two
                                                 * outputs (the frame between them: their mean) */
static uint32_t rv_odd;
static int16_t *const RV_C[4] = {rv_c0, rv_c1, rv_c2, rv_c3}, *const RV_A[4] = {rv_a0, rv_a1, rv_a2, rv_a3};
static uint16_t rv_ci[4], rv_ai[4];
static int32_t rv_f[4];                          /* the combs' damping filters */
static int32_t ds_lp;                            /* the distortion's tone */
static volatile uint32_t fx_dly_frames = 11025; /* the delay's time in frames (the main loop works it out from the tempo) */

static inline __attribute__((always_inline)) int32_t fx_allpass(uint32_t k, int32_t x)
{
    int16_t *b = RV_A[k];
    uint32_t i = rv_ai[k];
    int32_t y = b[i];
    b[i] = sat16(x + ((y + (y < 0)) >> 1));   /* (y / 2 towards zero: no DC creeps round and stays) */
    rv_ai[k] = (uint16_t)(i + 1u == RV_AP[k] ? 0u : i + 1u);
    return y - x;
}

static void fx_render(int32_t *out, uint32_t n)
{
    uint32_t i, k;
    int32_t gain = 1 + fxp.drive / 8;           /* DIST: 1x .. 16x into the clip */
    int32_t fb = 22938 + fxp.size * 8192 / 127; /* REVERB: the combs' feedback, 0.70 .. 0.95 (Q15; at half the rate a
                                                 * pass is twice as long: the same tails as Freeverb's 0.84 .. 0.97) */
    int32_t dfb = fxp.dfb * 110 / 127;          /* DELAY: the feedback, up to 0.86 (Q7) */
    uint32_t dlen = fx_dly_frames < DLY_LEN - 1u ? fx_dly_frames : DLY_LEN - 1u;
    uint32_t used = fx_used, run_ds, run_ch;
    int32_t cd[2], cstep[2];                    /* CHORUS: its two delays at the block's start, and their step a frame
                                                 * (the LFO is 0.6 Hz: once a block is plenty, the rest a straight line) */
    for (k = 0; k < 2u; k++) {
        int32_t d0 = (600 << 8) + ((vp_sine(cho_ph + k * 0x40000000u) * 200) >> 7);
        int32_t d1 = (600 << 8) + ((vp_sine(cho_ph + 58435u * n + k * 0x40000000u) * 200) >> 7);
        cd[k] = d0 << 8; cstep[k] = ((d1 - d0) << 8) / (int32_t)(n ? n : 1u);
    }
    cho_ph += 58435u * n;                       /* 0.6 Hz */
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
            int32_t in = rv_acc >> 3, sum = 0;  /* (the two frames' mean, then a quarter: four combs add up) */
            rv_acc = 0;
            for (k = 0; k < 4u; k++) {          /* four damped combs in parallel */
                int16_t *b = RV_C[k];
                uint32_t j = rv_ci[k];
                int32_t y = b[j];
                rv_f[k] = fx_toward(rv_f[k], y, 3, 2);   /* (damping: a quarter of the highs kept back) */
                b[j] = sat16(in + fx_mul15(rv_f[k], fb));
                rv_ci[k] = (uint16_t)(j + 1u == RV_COMB[k] ? 0u : j + 1u);
                sum += y;
            }
            rv_l0 = rv_l1; rv_r0 = rv_r1;       /* then two allpasses for each side */
            rv_l1 = fx_allpass(1, fx_allpass(0, sum)) >> 1;
            rv_r1 = fx_allpass(3, fx_allpass(2, sum)) >> 1;
            l += rv_l1; r += rv_r1;
        }
        /* DELAY: synced; the repeats through a low-pass, so each one darker */
        {
            int32_t in = used & 1u << FX_DELAY ? fx_bus[FX_DELAY][i] : 0;
            uint32_t rd = dly_w >= dlen ? dly_w - dlen : dly_w + DLY_LEN - dlen;
            int32_t y = dly_line[rd];
            dly_lp = fx_toward(dly_lp, y, 1, 1);
            dly_line[dly_w] = sat16(in + fx_mul15(dly_lp, dfb << 8));
            dly_w = dly_w + 1u == DLY_LEN ? 0u : dly_w + 1u;
            l += (y * 3) >> 2; r += (y * 3) >> 2;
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
