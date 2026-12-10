/* Anemoia: PUNCH-IN, on the whole mix while a key is held with FX (SLOOP's idea, a few of its effects):
 *   1 LOOP 1/4   2 LOOP 1/8   3 LOOP 1/16   4 LOOP 1/32   5 LOOP 1/8T
 *     the slice that follows the key is heard, then repeated until the key is let go
 *   6 STUTTER    an 1/8 repeated, halved each beat (1/16, 1/32, 1/64): the roll
 *   7 LP SWEEP   a low-pass closing over two beats (a little resonance)
 *   8 HP SWEEP   a high-pass opening over two beats
 * The loops borrow the DELAY's line (the echoes stop meanwhile, and start again empty): 24000 stereo frames (0.54 s).
 * A longer slice (a 1/4 under 110 BPM, a 1/8 under 55) is kept at a half, a third or a quarter of the rate (two to
 * four frames averaged into one, read back in between), so it keeps its length: every loop its own, at any tempo. In and out through a short fade, as are the loop's seams.
 * Locked to the beat: an effect begins on the next 16th of the clock (at once when it is stopped), so the loops are
 * taken from the grid and repeat in time; it ends as soon as the key is let go.
 * The main loop sets pk_want (an effect, or PK_OFF) and pk_fpq (frames a quarter); the interrupt sets pk_gate (the frame
 * of this block where a 16th falls, -1: none) and does the rest. */
#ifndef ANM_PUNCH_H
#define ANM_PUNCH_H

enum { PK_LOOP4, PK_LOOP8, PK_LOOP16, PK_LOOP32, PK_LOOP8T, PK_STUTTER, PK_LPSWEEP, PK_HPSWEEP, PK_N };
#define PK_OFF 0xFFu
static const char *const PK_NAME[PK_N] = {"LOOP 1/4", "LOOP 1/8", "LOOP 1/16", "LOOP 1/32", "LOOP 1/8T", "STUTTER",
                                           "LP SWEEP", "HP SWEEP"};
static volatile uint32_t pk_want = PK_OFF, pk_fpq = 22050;   /* (from the main loop) */
static int32_t pk_gate = -1;                    /* (this block: where an effect may begin, frames; -1 not here) */
static volatile uint32_t pk_cur = PK_OFF;       /* the effect heard (the screen reads it) */
static volatile uint32_t pk_prog;               /* how far it has gone, 0..255 (the screen) */
static uint32_t pk_dec = 1, pk_acc[2];          /* frames a kept one stands for (1, 2, 4); their sum, kept on */
static uint32_t pk_mix, pk_t, pk_len, pk_cap, pk_borrowed;   /* the wet's share (0..256), frames since it began, the
                                                 * slice's length, the frames captured */
static int32_t pk_lp[2], pk_bp[2];              /* the sweeps' filter (Chamberlin's), left and right */
#define PK_CAP (DLY_LEN / 2u)                   /* stereo frames the delay's line holds */
#define PK_SEAM 48u                             /* the seams' fade, frames */
/* the sweeps' frequency (Q15 of Chamberlin's 2 sin(pi f / fs)), a log curve from about 12 kHz down to 90 Hz */
static const uint16_t PK_F[17] = {29000, 22600, 17600, 13700, 10700, 8300, 6500, 5050, 3940, 3070, 2390, 1860, 1450,
                                  1130, 880, 690, 540};

static uint32_t pk_slice(uint32_t e)            /* a loop's slice, frames (halved till the line holds it) */
{
    uint32_t q = pk_fpq ? pk_fpq : 22050u, l;
    switch (e) {
    case PK_LOOP4: l = q; break;
    case PK_LOOP8: case PK_STUTTER: l = q / 2u; break;
    case PK_LOOP16: l = q / 4u; break;
    case PK_LOOP32: l = q / 8u; break;
    default: l = q / 3u; break;                 /* (an 8th triplet) */
    }
    pk_dec = (l + PK_CAP - 1u) / PK_CAP;        /* (too long: kept at a lower rate, the least that holds it) */
    if (pk_dec < 1u) pk_dec = 1u;
    if (pk_dec > 4u) pk_dec = 4u;
    while (l > PK_CAP * pk_dec) l /= 2u;        /* (and past that, at 40 BPM: halved) */
    return l < 64u ? 64u : l;
}
static void pk_start(uint32_t e)
{
    pk_t = 0; pk_cap = 0; pk_lp[0] = pk_lp[1] = pk_bp[0] = pk_bp[1] = 0; pk_acc[0] = pk_acc[1] = 0; pk_dec = 1;
    pk_len = e <= PK_STUTTER ? pk_slice(e) : 0u;
    if (e <= PK_STUTTER) { fx_dly_off = 1; pk_borrowed = 1; }
}
static void pk_end(void)
{
    if (pk_borrowed) {                          /* the line given back to the DELAY, empty */
        uint32_t i;
        for (i = 0; i < DLY_LEN; i++) dly_line[i] = 0;
        pk_borrowed = 0; fx_dly_off = 0;
    }
}
static int32_t pk_svf(uint32_t c, int32_t x, int32_t f, int32_t hp)   /* one side of the filter: the low or high pass */
{
    int32_t q = 22000, hi;                      /* (damping, Q15: a little resonance) */
    if (x > 400000) x = 400000;
    if (x < -400000) x = -400000;
    pk_lp[c] += (int32_t)(((int64_t)f * pk_bp[c]) >> 15);
    hi = x - pk_lp[c] - (int32_t)(((int64_t)q * pk_bp[c]) >> 15);
    pk_bp[c] += (int32_t)(((int64_t)f * hi) >> 15);
    return hp ? hi : pk_lp[c];
}
static void punch_block(int32_t *out, uint32_t n)
{
    uint32_t want = pk_want, i, cur = pk_cur, e;
    int32_t f = 0;
    if (cur == PK_OFF && want == PK_OFF) return;
    if (cur != want && pk_mix == 0u) {          /* (faded out: the one wanted begins, on the grid) */
        if (cur != PK_OFF) { pk_end(); cur = PK_OFF; pk_cur = PK_OFF; }
        if (want == PK_OFF || pk_gate < 0 || (uint32_t)pk_gate >= n) return;   /* (not on a 16th yet: the next block) */
        out += 2u * (uint32_t)pk_gate; n -= (uint32_t)pk_gate;
        cur = want; pk_cur = cur;
        pk_start(cur);
    }
    e = cur;
    if (e == PK_LPSWEEP || e == PK_HPSWEEP) {   /* the sweep's frequency for this block: two beats from end to end, along
                                                 * the curve (down for LP, up for HP) */
        uint32_t span = 2u * (pk_fpq ? pk_fpq : 22050u), p = pk_t >= span ? 256u : pk_t * 256u / span, x = p * 16u, j;
        if (x > 4096u) x = 4096u;
        if (e == PK_HPSWEEP) x = 4096u - x;
        j = x >> 8;
        f = j >= 16u ? PK_F[16] : PK_F[j] + (PK_F[j + 1u] - PK_F[j]) * (int32_t)(x & 255u) / 256;
        pk_prog = p > 255u ? 255u : p;
    }
    for (i = 0; i < n; i++) {
        int32_t l = out[2u * i], r = out[2u * i + 1u], wl = l, wr = r;
        uint32_t m;
        /* the share of the wet: up while it is wanted, down when it is not (64 frames each way) */
        if (want == cur) { if (pk_mix < 256u) pk_mix += 4u; }
        else if (pk_mix >= 4u) pk_mix -= 4u; else pk_mix = 0;
        if (e <= PK_STUTTER) {
            uint32_t len = pk_len, at;
            if (e == PK_STUTTER) {              /* (the roll: an 8th, then halved each beat, down to a 64th) */
                uint32_t beats = pk_t / (pk_fpq ? pk_fpq : 22050u);
                len = pk_len >> (beats > 3u ? 3u : beats);
                if (len < 64u) len = 64u;
            }
            if (pk_cap < pk_len) {              /* the slice being taken: heard as it is (pk_dec frames a kept one) */
                int32_t cl = l > 32767 ? 32767 : l < -32768 ? -32768 : l, cr = r > 32767 ? 32767 : r < -32768 ? -32768 : r;
                pk_acc[0] += (uint32_t)cl; pk_acc[1] += (uint32_t)cr;
                if (pk_cap % pk_dec == pk_dec - 1u) {
                    uint32_t k = pk_cap / pk_dec;
                    dly_line[2u * k] = (int16_t)((int32_t)pk_acc[0] / (int32_t)pk_dec);
                    dly_line[2u * k + 1u] = (int16_t)((int32_t)pk_acc[1] / (int32_t)pk_dec);
                    pk_acc[0] = pk_acc[1] = 0;
                }
                pk_cap++;
            }
            if (pk_t >= len && pk_cap >= len) { /* then the slice, again and again; its seams faded */
                uint32_t g = 256u, k, k2, fr, nk = len / pk_dec;
                at = pk_t % len;
                k = at / pk_dec; fr = (at % pk_dec) * 256u / pk_dec;   /* (between two kept frames, read across) */
                if (k >= nk) k = nk ? nk - 1u : 0u;
                k2 = k + 1u < nk ? k + 1u : 0u;
                wl = dly_line[2u * k] + (((dly_line[2u * k2] - dly_line[2u * k]) * (int32_t)fr) >> 8);
                wr = dly_line[2u * k + 1u] + (((dly_line[2u * k2 + 1u] - dly_line[2u * k + 1u]) * (int32_t)fr) >> 8);
                if (at < PK_SEAM) g = at * 256u / PK_SEAM;
                else if (at >= len - PK_SEAM) g = (len - at) * 256u / PK_SEAM;
                wl = wl * (int32_t)g >> 8; wr = wr * (int32_t)g >> 8;
            }
            pk_prog = (pk_t % len) * 255u / len;
        } else {
            wl = pk_svf(0, l, f, e == PK_HPSWEEP);
            wr = pk_svf(1, r, f, e == PK_HPSWEEP);
        }
        pk_t++;
        m = pk_mix;
        out[2u * i] = (l * (int32_t)(256u - m) + wl * (int32_t)m) >> 8;
        out[2u * i + 1u] = (r * (int32_t)(256u - m) + wr * (int32_t)m) >> 8;
    }
    if (want != cur && pk_mix == 0u) {          /* (faded out: over, or the next begins next block) */
        pk_end();
        pk_cur = PK_OFF;
    }
}

#endif
