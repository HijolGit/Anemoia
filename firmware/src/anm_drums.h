/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia: the DRUM engine. Its sounds and its way of making them are SLOOP's (isod89/sloop-fm1, firmware/src/
 * drum_synth.c, GPL-3.0-only; its kits from tools/sloop/gen_drumkits.py): five kits of 16 sounds, one per white key
 * from F3 to G5, as SLOOP lays them out (KICK, KICK 2, SNARE, CLAP, HAT, OPEN HAT, PEDAL, RIM, SNARE 2, LOW TOM,
 * HI TOM, CRASH, RIDE, SHAKER, CONGA, COWBELL; a black key plays the white key on its left).
 *   808, 909, LOFI, GAMEBOY   synthesised (SLOOP's 808, 909, LO-FI and CHIP): a sound is up to four layers into a
 *        filter: a tone (sine, triangle, square, FM, bell) with a pitch drop, a second partial, a click, a noise
 *        (white, the 808's six metal squares, cymbal, a 15-bit LFSR: the Game Boy's), a resonant SVF, drive, crush
 *   ACOUSTIC   sampled: VCSL's CC0 recordings (assets/drums-cc0), 22050 Hz mu-law, read with linear interpolation
 * Integers only. A voice: ~60 operations a sample (a sample voice: ~10), less than a SUB voice: the pool's worst case
 * stays SUB's. The envelopes run once per DS_CTL frames, ramped per frame; a block may end anywhere (the sequencer
 * splits them at its ticks): a voice keeps where it is in its control block. */
#pragma once
#include <stdint.h>

enum { DW_NONE, DW_SINE, DW_TRI, DW_SQUARE, DW_FM, DW_BELL };
enum { DN_NONE, DN_WHITE, DN_METAL, DN_CYM, DN_CHIP, DN_CLAP = 0x10 };
enum { DF_OFF, DF_LP, DF_BP, DF_HP, DF_ALL = 4 };   /* flt: mode | DF_ALL (the tone too) | res << 3 */
typedef struct {
    uint8_t wave, src;           /* DW_*, DN_* (| DN_CLAP) */
    uint8_t pitch, fine;         /* the tone: MIDI note + 1/16 semitones (METAL / CYM: their base) */
    uint8_t bend, btime;         /* pitch drop: semitones at the hit, DECAY_K index of its fall */
    uint8_t hold, decay, tlev;   /* tone: hold (2 ms units), DECAY_K index, level 0..127 */
    uint8_t t2, t2lev;           /* second partial: ratio x32 (0 = none), level 0..127 */
    uint8_t click;               /* attack burst level 0..127 */
    uint8_t nlev, nhold, ndec;   /* noise: level 0..127, hold (2 ms units), DECAY_K index */
    uint8_t flt, fcut;           /* filter: DF_* | res (0..31) << 3; CUTOFF_HZ index */
    int8_t fenv;                 /* cutoff offset at the hit (CUTOFF_HZ steps, follows the pitch drop) */
    uint8_t hpf;                 /* CUTOFF_HZ index of the noise high-pass, 0 = off */
    uint8_t chip;                /* CHIP noise: clock note */
    uint8_t drive, level;        /* drive 0..127; level: 128 + 4 x dB */
} dsnd_t;
#include "anm_drum_data.h"       /* tools/gen_drums.py: the tables, the kits, the samples */

#define DS_CTL 32u
#define DS_CTL_LOG2 5
#define DS_FS 44100u

static inline int32_t ds_mulq15(int32_t a, int32_t b) { return (a * b) >> 15; }
static inline int32_t ds_clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline int32_t ds_sine(uint32_t ph)
{
    uint32_t i = ph >> 22;
    int32_t a = DS_SINE[i], b = DS_SINE[i + 1u];
    return a + (((b - a) * (int32_t)((ph >> 7) & 0x7FFFu)) >> 15);
}
static inline int32_t ds_tri(uint32_t ph) { int32_t s = (int32_t)(ph >> 15); return s < 65536 ? s - 32768 : 98303 - s; }
static inline int32_t ds_softclip(int32_t x)
{
    int32_t a = x < 0 ? -x : x, i = a >> 8, y;
    if (i >= 256) y = DS_TANH[256];
    else y = DS_TANH[i] + (((DS_TANH[i + 1] - DS_TANH[i]) * (a & 255)) >> 8);
    return x < 0 ? -y : y;
}
static inline uint32_t ds_noise(int32_t *st)
{
    uint32_t s = (uint32_t)*st;
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    *st = (int32_t)s;
    return s;
}
static uint32_t ds_pitch_inc(uint32_t p)       /* 1/16 semitones -> phase step (the top octave, k octaves down) */
{
    uint32_t k;
    if (p > 2047u) p = 2047u;
    k = (2047u - p) / 192u;
    return DS_PITCH_OCT[p + 192u * k - (2048u - 192u)] >> k;
}

typedef struct {
    const dsnd_t *d;             /* the sound (0: a sample of ACOUSTIC) */
    uint32_t ph, inc, inc_to, ph2, ph3, mph[6], minc[6];
    int32_t pe, amp, amp_to, nz, nz_to, ck, ck_to;
    uint32_t kpe, ka, kn, t;
    uint16_t hold, nhold;
    int32_t base16, cut, f1, f2, fk, a1, a2, a3, hp1, hp2, ahp, rnd, cprev;
    uint32_t lfsr, cacc, cinc;
    int32_t gain, lg, held, holdn;
    uint8_t crush, bursts, fmode, bpos;  /* bpos: frames into this control block */
    int32_t ba0, bra, bz0, brn, bc0, brc, bdi;   /* this block's ramps */
    uint32_t pcm_at, pcm_len, pcm_pos, pcm_rate; /* ACOUSTIC: the sample, where (Q16), the step */
    uint8_t lane;
} dsv_t;

static uint32_t ds_k32(uint32_t idx)           /* per-sample DECAY_K -> per-block (32 samples): squared five times */
{
    uint32_t k = DS_DECAY_K[idx & 127u], i;
    for (i = 0; i < 5u; i++) k = (k * k) >> 16;
    return k;
}
static int32_t ds_onepole(uint32_t cut) { uint32_t g = DS_SVF_G[cut & 127u]; return (int32_t)((g << 15) / (4096u + g)); }
static uint32_t ds_inc(int32_t p16) { return ds_pitch_inc((uint32_t)ds_clamp(p16, 0, 127 * 16 + 15)); }
static uint16_t ds_blocks(uint32_t units2ms) { return (uint16_t)(units2ms * 2u * DS_FS / 1000u / DS_CTL); }

static void ds_filter(dsv_t *s)
{
    const dsnd_t *d = s->d;
    int32_t cut = s->cut + ((s->pe * (int32_t)d->fenv) >> 7), i, g, den;
    cut = ds_clamp(cut, 0, 127 << 8);
    i = cut >> 8;
    g = DS_SVF_G[i];
    if (i < 127) g += ((DS_SVF_G[i + 1] - g) * (cut & 255)) >> 8;
    den = 4096 + ((g * (g + s->fk)) >> 12);
    s->a1 = (int32_t)((4096u << 13) / (uint32_t)den);
    s->a2 = (s->a1 * g) >> 12;
    s->a3 = (s->a2 * g) >> 12;
}
static const int16_t DS_METAL[6] = {0, 109, 163, 259, 268, 377};   /* the 808 cymbal's six squares, 1/16 semitones */

static void ds_block(dsv_t *s)                  /* a control block begins: its ramps */
{
    s->ba0 = s->amp; s->bra = s->amp_to - s->amp;
    s->bz0 = s->nz; s->brn = s->nz_to - s->nz;
    s->bc0 = s->ck; s->brc = s->ck_to - s->ck;
    s->bdi = (int32_t)(s->inc_to - s->inc) >> DS_CTL_LOG2;
    s->bpos = 0;
}

/* a hit: lane 0..15 of kit k at velocity vel (1..127) */
static void ds_on(dsv_t *s, uint32_t k, uint32_t lane, uint32_t vel, uint32_t seed)
{
    uint32_t i, z = sizeof *s;
    uint8_t *p = (uint8_t *)s;
    const dsnd_t *d;
    while (z--) *p++ = 0;
    lane &= 15u;
    s->lane = (uint8_t)lane;
    if (k % DS_NKIT == DS_KIT_ACOUSTIC) {       /* a sample */
        s->pcm_at = DS_PCM_LANE[lane].at; s->pcm_len = DS_PCM_LANE[lane].len; s->pcm_rate = DS_PCM_LANE[lane].rate;
        s->gain = (int32_t)vel * DS_PCM_LANE[lane].gain;   /* (Q8 x 127) */
        return;
    }
    k = k % DS_NKIT; k = k > DS_KIT_ACOUSTIC ? k - 1u : k;   /* (the synthesised four) */
    d = &DS_SYN[k].s[lane];
    s->d = d;
    s->crush = DS_SYN[k].crush;
    s->gain = (int32_t)vel * 258;
    {   /* level: quarter dB from 128; 24 quarters = 6 dB = x2 */
        static const uint16_t QDB[24] = {1024, 1054, 1085, 1116, 1149, 1182, 1217, 1252, 1289, 1326, 1365, 1405,
                                         1446, 1488, 1532, 1576, 1622, 1669, 1718, 1768, 1820, 1873, 1928, 1984};
        int32_t e = (int32_t)d->level - 128 + 192, q = e / 24 - 8;
        uint32_t g = QDB[e % 24];
        s->lg = (int32_t)(q >= 0 ? g << q : g >> -q);
    }
    s->base16 = ((int32_t)d->pitch + DS_SYN[k].semi[lane]) * 16 + d->fine;
    s->pe = d->bend || d->fenv ? 32767 : 0;
    s->kpe = ds_k32(d->btime);
    s->inc = s->inc_to = ds_inc(s->base16 + ((s->pe * (int32_t)d->bend * 16) >> 15));
    s->amp = s->amp_to = d->wave ? (int32_t)d->tlev * 258 : 0;
    s->ka = ds_k32(d->decay);
    s->hold = ds_blocks(d->hold);
    s->nz = s->nz_to = (d->src & 15u) ? (int32_t)d->nlev * 258 : 0;
    s->kn = (d->src & DN_CLAP) ? ds_k32(12) : ds_k32(d->ndec);   /* CLAP: short bursts first */
    s->nhold = (d->src & DN_CLAP) ? 0 : ds_blocks(d->nhold);
    s->ck = s->ck_to = (int32_t)d->click * 258;
    s->bursts = 1;
    s->fmode = d->flt & 7u;
    s->fk = 8192 - (int32_t)(d->flt >> 3) * 245;
    s->cut = ((int32_t)d->fcut << 8) + ((int32_t)vel - 110) * 40;   /* softer hits are darker */
    s->ahp = d->hpf ? ds_onepole(d->hpf) : 0;
    if (s->fmode & 3u) ds_filter(s);
    s->rnd = (int32_t)(0x9E3779B9u ^ (lane * 2654435761u) ^ seed);
    if (!s->rnd) s->rnd = 1;
    s->lfsr = 0x4001u;
    {
        uint32_t ci = ds_pitch_inc((uint32_t)ds_clamp((int32_t)d->chip, 0, 127) * 16u);
        s->cinc = ci >= 0x20000000u ? 0xFFFFFFFFu : ci << 3;
    }
    for (i = 0; i < 6u; i++) s->minc[i] = ds_inc(s->base16 + DS_METAL[i]);
    ds_block(s);
}

static void ds_control(dsv_t *s)                /* a control block ends: the envelopes' next targets */
{
    const dsnd_t *d = s->d;
    s->amp = s->amp_to; s->nz = s->nz_to; s->ck = s->ck_to; s->inc = s->inc_to;
    if (s->hold) s->hold--;
    else s->amp_to = (int32_t)(((uint32_t)s->amp * s->ka) >> 16);
    if ((d->src & DN_CLAP) && s->bursts < 4u && s->t >= s->bursts * 420u) {
        s->nz = (int32_t)d->nlev * 258;         /* bursts at 0, 9.5, 19 ms; the 4th is the tail */
        if (++s->bursts == 4u) { s->kn = ds_k32(d->ndec); s->nhold = ds_blocks(d->nhold); }
    }
    if (s->nhold) s->nhold--;
    else s->nz_to = (int32_t)(((uint32_t)s->nz * s->kn) >> 16);
    s->ck_to = (s->ck * 3) >> 3;
    s->pe = (int32_t)(((uint32_t)s->pe * s->kpe) >> 16);
    s->inc_to = ds_inc(s->base16 + ((s->pe * (int32_t)d->bend * 16) >> 15));
    if ((s->fmode & 3u) && d->fenv) ds_filter(s);
    ds_block(s);
}
static int ds_alive(const dsv_t *s)
{
    if (!s->d) return s->pcm_pos >> 16 < s->pcm_len;
    if ((s->d->src & DN_CLAP) && s->bursts < 4u) return 1;
    return s->hold || s->amp > 8 || s->amp_to > 8 || s->nz > 8 || s->nz_to > 8 || s->ck > 8;
}

/* n frames of voice s added into out (mono); lvl: the track's level (127 = x 1); returns 0 once it has ended */
static int ds_render(dsv_t *s, int32_t *out, uint32_t n, int32_t lvl)
{
    const dsnd_t *d = s->d;
    uint32_t i;
    if (!d) {                                   /* ACOUSTIC: the sample, linearly interpolated */
        int32_t g = s->gain * lvl >> 7;         /* (Q8 x 127) */
        uint32_t pos = s->pcm_pos, end = s->pcm_len << 16;
        const uint8_t *pcm = DS_PCM + s->pcm_at;
        for (i = 0; i < n && pos < end; i++) {
            uint32_t j = pos >> 16, nj = j + 1u < s->pcm_len ? j + 1u : j;
            int32_t a = DS_MULAW[pcm[j]], b = DS_MULAW[pcm[nj]], fr = (int32_t)(pos >> 1 & 0x7FFFu);
            int32_t x = a + (((b - a) * fr) >> 15);
            out[i] += (x * (g >> 5) * 5) >> 14;   /* (127 x 256 = 32512: x x 0.6 at the most) */
            pos += s->pcm_rate;
        }
        s->pcm_pos = pos;
        return pos < end;
    }
    {
        uint32_t src = d->src & 15u, wave = d->wave, fmode = s->fmode & 3u, fall = s->fmode & DF_ALL;
        int32_t drive = 16 + d->drive, bits = s->crush & 15, hold = (s->crush >> 4) + 1;
        int32_t t2l = (int32_t)d->t2lev * 258, gl = s->gain * lvl >> 7;
        for (i = 0; i < n; i++) {
            uint32_t bp = s->bpos;
            int32_t a = s->ba0 + ((s->bra * (int32_t)bp) >> DS_CTL_LOG2);
            int32_t z = s->bz0 + ((s->brn * (int32_t)bp) >> DS_CTL_LOG2);
            int32_t c = s->bc0 + ((s->brc * (int32_t)bp) >> DS_CTL_LOG2);
            int32_t inc = (int32_t)s->inc + s->bdi * (int32_t)bp;
            int32_t tone = 0, nz = 0, x;
            if (wave) {
                switch (wave) {
                case DW_SINE: tone = ds_sine(s->ph); break;
                case DW_TRI: tone = ds_tri(s->ph); break;
                case DW_SQUARE: tone = (int32_t)s->ph < 0 ? -24000 : 24000; break;
                case DW_FM:
                    tone = ds_sine(s->ph + ((uint32_t)(ds_sine(s->ph2) * a) << 1));
                    s->ph2 += (uint32_t)inc + ((uint32_t)inc >> 2) + ((uint32_t)inc >> 3) + ((uint32_t)inc >> 5);
                    break;
                default:
                    tone = ((int32_t)s->ph < 0 ? -12000 : 12000) + ((int32_t)s->ph2 < 0 ? -12000 : 12000);
                    s->ph2 += (uint32_t)inc + ((uint32_t)inc >> 1) - ((uint32_t)inc >> 6);
                    break;
                }
                s->ph += (uint32_t)inc;
                tone = ds_mulq15(tone, a);
                if (d->t2) {
                    s->ph3 += ((uint32_t)inc >> 5) * d->t2;
                    tone += ds_mulq15(ds_mulq15(ds_sine(s->ph3), ds_mulq15(a, a)), t2l);
                }
            }
            if (src) {
                if (src == DN_WHITE) nz = (int32_t)ds_noise(&s->rnd) >> 17;
                else if (src == DN_CHIP) {
                    s->cacc += s->cinc;
                    if (s->cacc < s->cinc) { uint32_t b = (s->lfsr ^ (s->lfsr >> 1)) & 1u; s->lfsr = (s->lfsr >> 1) | (b << 14); }
                    nz = (s->lfsr & 1u) ? 20000 : -20000;
                } else {
                    s->mph[0] += s->minc[0]; s->mph[1] += s->minc[1]; s->mph[2] += s->minc[2];
                    s->mph[3] += s->minc[3]; s->mph[4] += s->minc[4]; s->mph[5] += s->minc[5];
                    nz = (int32_t)(((s->mph[0] >> 31) + (s->mph[1] >> 31) + (s->mph[2] >> 31) +
                                    (s->mph[3] >> 31) + (s->mph[4] >> 31) + (s->mph[5] >> 31)) * 9600u) - 28800;
                    if (src == DN_CYM) nz += (int32_t)ds_noise(&s->rnd) >> 18;
                }
                if (wave == DW_BELL) nz += tone, tone = 0;
                if (s->ahp) {
                    s->hp1 += ds_mulq15(nz - s->hp1, s->ahp); nz -= s->hp1;
                    s->hp2 += ds_mulq15(nz - s->hp2, s->ahp); nz -= s->hp2;
                }
                nz = ds_mulq15(nz, z);
                if (d->src & DN_CLAP) nz <<= 1;
            }
            if (c) {
                int32_t w = (int32_t)ds_noise(&s->rnd) >> 17;
                nz += ds_mulq15(w - s->cprev, c);
                s->cprev = w;
            }
            x = fall ? tone + nz : nz;
            if (fmode) {
                int32_t v3 = x - s->f2;
                int32_t v1 = (s->a1 * s->f1 + s->a2 * v3) >> 13;
                int32_t v2 = s->f2 + ((s->a2 * s->f1 + s->a3 * v3) >> 13);
                s->f1 = ds_clamp(2 * v1 - s->f1, -150000, 150000);
                s->f2 = ds_clamp(2 * v2 - s->f2, -150000, 150000);
                x = fmode == DF_LP ? v2 : fmode == DF_BP ? v1 : x - ((s->fk * v1) >> 12) - v2;
            }
            x += fall ? 0 : tone;
            if (d->drive) x = ds_softclip((x * drive) >> 4);
            if (s->crush) {
                if (--s->holdn <= 0) { s->holdn = hold; s->held = (x >> bits) << bits; }
                x = s->held;
            }
            out[i] += ((ds_mulq15(x, gl) >> 2) * s->lg) >> 10;   /* (a quarter of SLOOP's: our voices sit lower) */
            s->t++;
            if (++s->bpos >= DS_CTL) { ds_control(s); if (!ds_alive(s)) return 0; }
        }
    }
    return ds_alive(s);
}
