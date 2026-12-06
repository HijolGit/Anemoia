/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia: the voice pool and the engines.
 *
 * One pool of ANM_NV voices, allocated once, shared by the four tracks. A track takes as many as it plays; a mono
 * track (the sequencer's default) always reuses its own. When the pool is full the oldest voice is taken (its note
 * ends there): never a crackle, never more work than ANM_NV voices. The worst case is known: ANM_NV voices of the
 * dearest engine (SUB).
 *
 * Everything here runs in the audio interrupt (the sequencer ticks there too). The main loop (the keys) does not
 * touch the voices: it posts events with vp_post(), and the interrupt takes them at the start of its next block.
 * The sound of each track is its patch (anm_patch[t]): the main loop may change a field at any time (one byte each,
 * read once per chunk).
 *
 * Engines (integers only, the chip has no float):
 *   SUB    subtractive: a saw or a pulse (PWM) with polyBLEP (no aliasing whine), a square one octave down, noise;
 *          a 2-pole state-variable filter (TPT: stable at every cutoff and resonance), low-, band- or high-pass,
 *          with its own decay envelope; the amp envelope (attack, decay, sustain, release).
 *   CHIP   a pulse (50 %, 25 %), a noise (LFSR) or a 4-bit triangle, through the amp envelope: costs next to nothing.
 * Envelopes and the filter's coefficients move once per 16-frame chunk (0.36 ms). */
#pragma once
#include <stdint.h>
#include "anm_tables.h"

#define ANM_NV 8u                               /* the pool: voices for all tracks together */
#define VP_CHUNK 16u

enum { ENG_SUB, ENG_CHIP, ENG_N };
enum { SUBW_SAW, SUBW_PULSE, SUBW_N };          /* SUB's oscillator */
enum { WAVE_PULSE50, WAVE_PULSE25, WAVE_NOISE, WAVE_TRI4, WAVE_N };   /* CHIP's */
enum { FLT_LP, FLT_BP, FLT_HP, FLT_N };

typedef struct {                                /* a track's sound; every field 0..127 unless said */
    uint8_t engine;                             /* ENG_... */
    uint8_t wave;                               /* SUBW_... or WAVE_... */
    uint8_t pw;                                 /* SUB pulse width: 64 = square, 0 / 127 thin (6 % / 94 %) */
    uint8_t sub;                                /* SUB: the octave-down square's level */
    uint8_t noise;                              /* SUB: the noise's level */
    uint8_t cutoff, reso;                       /* SUB filter */
    uint8_t fmode;                              /* FLT_... */
    uint8_t envamt;                             /* how far the filter envelope opens the cutoff */
    uint8_t fdecay;                             /* the filter envelope's decay time (index: 1 ms .. 8 s) */
    uint8_t attack, decay, sustain, release;    /* the amp envelope: times (index), the sustain level */
} anm_patch_t;

static anm_patch_t anm_patch[ANM_TRACKS] = {
    /* T1: an acid-ish bass, T2: a pulse lead, T3: chip noise ticks, T4: chip triangle */
    {ENG_SUB, SUBW_SAW, 64, 70, 0, 30, 95, FLT_LP, 85, 40, 0, 50, 70, 30},
    {ENG_SUB, SUBW_PULSE, 40, 0, 0, 62, 40, FLT_LP, 45, 55, 4, 60, 80, 45},
    {ENG_CHIP, WAVE_NOISE, 64, 0, 0, 127, 0, FLT_LP, 0, 0, 0, 30, 0, 20},
    {ENG_CHIP, WAVE_TRI4, 64, 0, 0, 127, 0, FLT_LP, 0, 0, 2, 70, 90, 50},
};

typedef struct {
    uint32_t ph, inc, sub_ph, lfsr, age;
    int32_t amp, peak, fenv;                    /* Q15 */
    int32_t ic1, ic2;                           /* the filter's state */
    uint8_t track, note, gate, stage;           /* stage: 0 attack, 1 decay / sustain (release: !gate) */
} anm_voice_t;

static anm_voice_t vp[ANM_NV];
static uint32_t vp_ages;
static uint8_t vp_poly[ANM_TRACKS];             /* the sequencer: 1 the track plays chords (CHORD), 0 mono; the keyboard
                                                 * always plays chords */
static volatile uint32_t vp_active;             /* voices sounding after the last block (the screen shows it) */
static uint32_t vp_frames;                      /* frames rendered since power-on (the tests time the notes by it) */

static const uint32_t VP_INC_C9[12] = {         /* MIDI 120..131; lower octaves shift right (from dinghy.c) */
    815363807u, 863847862u, 915214929u, 969636441u, 1027294024u, 1088380105u,
    1153098554u, 1221665363u, 1294309365u, 1371273005u, 1452813141u, 1539201906u};

static void vp_note_on(uint32_t t, uint32_t note, uint32_t vel, uint32_t poly)   /* poly 0: the track's own voice */
{
    uint32_t v, pick = 0, best = 0xFFFFFFFFu;
    for (v = 0; v < ANM_NV; v++) {
        uint32_t score;
        if (vp[v].track == t && (vp[v].note == note || !poly) && (vp[v].gate || vp[v].amp))
            score = 0;                          /* the same note again, or a mono track's own voice */
        else if (!vp[v].gate && !vp[v].amp)
            score = 1;                          /* free */
        else if (!vp[v].gate)
            score = 0x40000000u + vp[v].age;    /* releasing: the oldest first */
        else
            score = 0x80000000u + vp[v].age;    /* held: only when nothing else is left, the oldest */
        if (score < best) { best = score; pick = v; }
    }
    if (note > 127u) note = 127u;
    if (!vp[pick].gate && !vp[pick].amp) { vp[pick].ic1 = vp[pick].ic2 = 0; vp[pick].ph = 0; }   /* (from silence: clean) */
    vp[pick].track = (uint8_t)t;
    vp[pick].note = (uint8_t)note;
    vp[pick].inc = VP_INC_C9[note % 12u] >> (10u - note / 12u);
    vp[pick].peak = (int32_t)vel * 64;          /* 127 -> 8128 */
    vp[pick].fenv = 32767;                      /* the filter envelope: open, then its decay */
    vp[pick].stage = 0;
    vp[pick].age = ++vp_ages;
    if (!vp[pick].lfsr) vp[pick].lfsr = 0xACE1u + pick * 7919u;
    vp[pick].gate = 1;
}

static void vp_note_off(uint32_t t, uint32_t note)
{
    uint32_t v;
    for (v = 0; v < ANM_NV; v++)
        if (vp[v].track == t && vp[v].note == note)
            vp[v].gate = 0;
}

static void vp_all_off(void)
{
    uint32_t v;
    for (v = 0; v < ANM_NV; v++)
        vp[v].gate = 0;
}

/* ---- the main loop's events: a ring the interrupt empties (one writer, one reader) */
static volatile uint32_t vp_q[64], vp_qw, vp_qr;
static void vp_post(uint32_t on, uint32_t t, uint32_t note, uint32_t vel)   /* main loop */
{
    uint32_t w = vp_qw;
    if (w - vp_qr >= 64u) return;               /* (full: dropped; 64 events in 5.8 ms do not happen) */
    vp_q[w % 64u] = on << 24 | (t & 3u) << 16 | (note & 127u) << 8 | (vel & 127u);
    vp_qw = w + 1u;
}
static void vp_drain(void)                      /* audio interrupt */
{
    while (vp_qr != vp_qw) {
        uint32_t e = vp_q[vp_qr % 64u];
        vp_qr++;
        if (e >> 24) vp_note_on(e >> 16 & 3u, e >> 8 & 127u, e & 127u, 1);   /* (the keyboard: chords) */
        else if ((e & 127u) == 127u && (e >> 8 & 127u) == 127u) vp_all_off();   /* (the panic: note 127, vel 127, off) */
        else vp_note_off(e >> 16 & 3u, e >> 8 & 127u);
    }
}

/* ---- the amp envelope, once per chunk; 0 = the voice is done */
static int vp_env(anm_voice_t *x, const anm_patch_t *p)
{
    int32_t target;
    uint32_t c;
    if (x->gate && x->stage == 0) {             /* attack: towards 1.25 x the peak, stops at the peak (a soft knee) */
        c = ANM_ENV_C[p->attack & 127u];
        target = x->peak + (x->peak >> 2);
        x->amp += (int32_t)(((int64_t)(target - x->amp) * c) >> 16) + 1;
        if (x->amp >= x->peak) { x->amp = x->peak; x->stage = 1; }
    } else if (x->gate) {                       /* decay to the sustain */
        c = ANM_ENV_C[p->decay & 127u];
        target = (int32_t)(((int64_t)x->peak * p->sustain) >> 7);
        x->amp += (int32_t)(((int64_t)(target - x->amp) * c) >> 16);
    } else {                                    /* release */
        c = ANM_ENV_C[p->release & 127u];
        x->amp -= (int32_t)(((int64_t)x->amp * c) >> 16) + 1;
        if (x->amp < 8) { x->amp = 0; return 0; }
    }
    return 1;
}

/* ---- CHIP */
static void vp_chip(anm_voice_t *x, const anm_patch_t *p, int32_t *out, uint32_t n)
{
    uint32_t i, ph = x->ph, inc = x->inc, lfsr = x->lfsr, wave = p->wave;
    int32_t a = x->amp;
    for (i = 0; i < n; i++) {
        uint32_t before = ph;
        int32_t s;
        ph += inc;
        switch (wave) {
        case WAVE_PULSE25: s = ph < 0x40000000u ? 32767 : -32767; break;
        case WAVE_NOISE:
            if (ph < before) lfsr = (lfsr >> 1) ^ (-(lfsr & 1u) & 0xB400u);   /* a step per cycle: the note sets the rate */
            s = lfsr & 1u ? 32767 : -32767;
            break;
        case WAVE_TRI4: {
            uint32_t q = ph >> 27;              /* 0..31 */
            q = q < 16u ? q : 31u - q;          /* 0..15..0: 16 steps, the NES's grain */
            s = (int32_t)q * 4369 - 32767;
            break;
        }
        default: s = ph < 0x80000000u ? 32767 : -32767;
        }
        s = (s * a) >> 15;
        out[2u * i] += s;
        out[2u * i + 1u] += s;
    }
    x->ph = ph; x->lfsr = lfsr;
}

/* ---- SUB */
static int32_t vp_blep(uint32_t ph, uint32_t inc)   /* polyBLEP at a saw's wrap (ph = 0), Q15: near it only (VP_BLEP) */
{
    uint32_t d = inc >> 16, x;
    if (!d) return 0;                           /* (below ~0.7 Hz: nothing to smooth) */
    if (ph < inc) {                             /* just after the wrap: x = t / dt, x + x - x^2 - 1 */
        x = ((ph >> 16) << 15) / d;
        if (x > 32768u) x = 32768u;
        return (int32_t)(x + x) - (int32_t)((x * x) >> 15) - 32768;
    }
    if (ph > 0u - inc) {                        /* just before it: x = (t - 1) / dt, x^2 + x + x + 1 */
        int32_t y;
        x = (((0u - ph) >> 16) << 15) / d;
        if (x > 32768u) x = 32768u;
        y = -(int32_t)x;
        return ((y * y) >> 15) + y + y + 32768;
    }
    return 0;
}

#define VP_BLEP(ph, inc) ((ph) < (inc) || (ph) > 0u - (inc) ? vp_blep((ph), (inc)) : 0)   /* (most samples: one compare) */
#define SVF_LIM 3000000                         /* the filter's state bound (a resonance cannot run away) */
static void vp_sub(anm_voice_t *x, const anm_patch_t *p, int32_t *out, uint32_t n)
{
    uint32_t i, ph = x->ph, inc = x->inc, sph = x->sub_ph, lfsr = x->lfsr;
    uint32_t pwph = 0x80000000u + ((uint32_t)p->pw - 64u) * 0x01C00000u;   /* the pulse's second edge: 6 %..94 % */
    int32_t a = x->amp, ic1 = x->ic1, ic2 = x->ic2, idx;
    int32_t sub_a = (8192 * p->sub * 129) >> 14, noi_l = p->noise * 100, pulse = p->wave == SUBW_PULSE, mode = p->fmode;
    uint32_t g, k, den, h, a2, a3;

    /* the cutoff now: the knob, the filter envelope, half the keyboard (2.1 index steps a semitone: 1 a semitone) */
    idx = p->cutoff * 2 + (int32_t)(((int64_t)x->fenv * p->envamt) >> 14) + ((int32_t)x->note - 60);
    idx = idx < 0 ? 0 : idx > 255 ? 255 : idx;
    g = ANM_SVF_G[idx];
    k = 131072u - (uint32_t)p->reso * 1010u;    /* 2 (no resonance) .. ~0.04 (on the edge of ringing), Q16 */
    den = 65536u + (uint32_t)(((uint64_t)g * (g + k)) >> 16);
    h = 0xFFFFFFFFu / den;                      /* 1 / (1 + g (g + k)), Q16 (a 32-bit division, once a chunk) */
    a2 = (uint32_t)(((uint64_t)g * h) >> 16);
    a3 = (uint32_t)(((uint64_t)g * a2) >> 16);

    for (i = 0; i < n; i++) {
        int32_t s, v1, v2, v3, y;
        ph += inc;
        sph += inc >> 1;
        s = (int32_t)(ph >> 17) - 16384 - (VP_BLEP(ph, inc) >> 1);   /* the saw, +-16384 */
        if (pulse) {                            /* a saw minus a shifted saw = a pulse of width pw */
            uint32_t q = ph + pwph;
            s -= (int32_t)(q >> 17) - 16384 - (VP_BLEP(q, inc) >> 1);
            s >>= 1;
        }
        s += sph & 0x80000000u ? -sub_a : sub_a;
        if (noi_l) { lfsr = lfsr * 1664525u + 1013904223u; s += (((int32_t)lfsr >> 18) * noi_l) >> 13; }
        /* the TPT state-variable filter (Zavalishin): v1 band, v2 low */
        v3 = s - ic2;
        v1 = (int32_t)(((int64_t)h * ic1 + (int64_t)a2 * v3) >> 16);
        v2 = ic2 + (int32_t)(((int64_t)a2 * ic1 + (int64_t)a3 * v3) >> 16);
        ic1 = 2 * v1 - ic1;
        ic2 = 2 * v2 - ic2;
        y = mode == FLT_LP ? v2 : mode == FLT_BP ? v1 : s - (int32_t)(((int64_t)k * v1) >> 16) - v2;
        y = (int32_t)(((int64_t)y * a) >> 14);  /* (the amp: x 2, the saw sits at half scale) */
        y = y > 32767 ? 32767 : y < -32767 ? -32767 : y;   /* (a screaming resonance stays one voice loud) */
        out[2u * i] += y;
        out[2u * i + 1u] += y;
    }
    if (ic1 > SVF_LIM) ic1 = SVF_LIM; else if (ic1 < -SVF_LIM) ic1 = -SVF_LIM;   /* (once a chunk: a resonance cannot */
    if (ic2 > SVF_LIM) ic2 = SVF_LIM; else if (ic2 < -SVF_LIM) ic2 = -SVF_LIM;   /* run away, 16 frames cannot overflow) */
    x->ph = ph; x->sub_ph = sph; x->lfsr = lfsr; x->ic1 = ic1; x->ic2 = ic2;
}

static void vp_render(int32_t *out, uint32_t n)
{
    uint32_t v, i, active = 0;
    for (v = 0; v < ANM_NV; v++) {
        anm_voice_t *x = &vp[v];
        const anm_patch_t *p = &anm_patch[x->track % ANM_TRACKS];
        if (!x->gate && !x->amp)
            continue;                           /* silent: costs nothing */
        active++;
        for (i = 0; i < n; i += VP_CHUNK) {
            uint32_t m = n - i < VP_CHUNK ? n - i : VP_CHUNK;
            if (!vp_env(x, p)) break;
            x->fenv -= (int32_t)(((int64_t)x->fenv * ANM_ENV_C[p->fdecay & 127u]) >> 16);
            if (p->engine == ENG_SUB) vp_sub(x, p, out + 2u * i, m);
            else vp_chip(x, p, out + 2u * i, m);
        }
    }
    vp_active = active;
    vp_frames += n;
}
