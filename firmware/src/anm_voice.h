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
 * A voice: an oscillator, a filter, an amp. ALGO picks the oscillator (integers only, the chip has no float):
 *   SUB    sine, triangle, square, saw, pulse (square, saw and pulse with polyBLEP: no aliasing whine); a square one
 *          octave down and noise can be mixed in
 *   CHIP   a triangle quantized to 1, 2, 4 or 8 bits (1 bit is a square; 4 bits the NES's): the grain is the sound
 * then for both: a 2-pole state-variable filter (TPT: stable at every cutoff and resonance), low-, band- or high-pass,
 * with its own ADSR; the amp's ADSR. Envelopes and the filter's coefficients move once per 16-frame chunk. */
#pragma once
#include <stdint.h>
#include "anm_tables.h"
#include "anm_drums.h"                         /* the DRUM engine (SLOOP's drum sounds) */

#define ANM_NV 12u                              /* the pool: voices for all tracks together */
#define VP_CHUNK 16u

enum { ENG_SUB, ENG_CHIP, ENG_DRUM, ENG_FM, ENG_N };   /* (FM: Felucca's DIGITAL, four operators) */
#define FM_NALG 8u
#define FM_NRATIO 15u
enum { SUBW_SINE, SUBW_TRI, SUBW_SQUARE, SUBW_SAW, SUBW_PULSE, SUBW_N };   /* SUB's oscillator */
enum { CHIPW_1B, CHIPW_2B, CHIPW_4B, CHIPW_8B, CHIPW_N };   /* CHIP's: a triangle at 1, 2, 4 or 8 bits (1 bit: a square) */
enum { FLT_LP, FLT_BP, FLT_HP, FLT_N };

typedef struct {                                /* a track's sound; every field 0..127 unless said */
    uint8_t engine;                             /* ENG_... (ALGO) */
    uint8_t swave, cwave;                       /* SUB's wave, CHIP's (each engine keeps its own) */
    uint8_t pw;                                 /* PULSE's width: 64 = square, 0 / 127 thin (6 % / 94 %) */
    uint8_t sub, noise;                         /* SUB: the octave-down square's level, the noise's */
    uint8_t fmode, cutoff, reso, envamt;        /* the filter (both engines): type, cutoff, resonance, how far its
                                                 * envelope opens it */
    uint8_t a, d, s, r;                         /* the amp envelope: times (index: 1 ms .. 8 s), the sustain level */
    uint8_t fa, fd, fs, fr;                     /* the filter's envelope, the same way */
    uint8_t kit;                                /* DRUM: the kit (808, 909, ACOUSTIC, LOFI, GAMEBOY) */
    uint8_t fmalg, fmr2, fmr3, fmr4, fmidx, fmdec, fmfb;   /* FM: the algorithm (0..7), operators 2..4's ratios
                                                 * (FM_RATIO_Q8 indices), the index, its envelope's decay, op 4's feedback */
} anm_patch_t;

/* DUCKING (FX 5/5): the tracks that are not drums turned down at each beat (or each kick of a drum track), then back
 * up over RELEASE: the pump. vp_duck_amt Q15 (0: off), vp_duck_rel frames, vp_duck_src 0 beat, 1 kick */
static volatile uint32_t vp_duck_amt, vp_duck_rel = 11025u, vp_duck_src;
static uint32_t vp_duck_f = 0xFFFFFFFFu;        /* frames since the last hit */
static void vp_duck_hit(void) { vp_duck_f = 0; }
static anm_patch_t anm_patch[ANM_TRACKS] = {
    /* T1 an acid-ish bass, T2 a pulse lead, T3 the drums (the 808), T4 a chip triangle (4 bit, the NES's) */
    {ENG_SUB, SUBW_SAW, CHIPW_4B, 40, 70, 0, FLT_LP, 30, 95, 85, 0, 50, 70, 30, 0, 40, 0, 30},
    {ENG_SUB, SUBW_PULSE, CHIPW_4B, 40, 0, 0, FLT_LP, 62, 40, 45, 4, 60, 80, 45, 2, 55, 20, 45},
    {ENG_DRUM, SUBW_SAW, CHIPW_1B, 40, 0, 0, FLT_LP, 127, 0, 0, 0, 30, 0, 20, 0, 40, 0, 30, 0},   /* (the 808; its filter
                                                 * open) */
    {ENG_CHIP, SUBW_SAW, CHIPW_4B, 40, 0, 0, FLT_LP, 127, 0, 0, 2, 70, 90, 50, 0, 40, 0, 40},
};

typedef struct {
    uint32_t ph, inc, sub_ph, lfsr, age;
    int32_t amp, peak, fenv;                    /* Q15 */
    int32_t ic1, ic2;                           /* the filter's state */
    uint8_t track, note, gate, stage, fstage;   /* stages: 0 attack, 1 decay / sustain (release: !gate) */
    uint8_t drum;                               /* 1: a drum hit (vp_ds[v]): it plays to its end, the keys let go or not */
    uint32_t ph2, ph3, ph4;                     /* FM: operators 2..4's phases (1's is ph) */
    int32_t fb1, fb2, fme;                      /* FM: op 4's feedback history, the index's envelope (Q24) */
    uint32_t tinc, off_f;                       /* GLIDE: the pitch it slides to (inc: where it is); let go when (frames) */
    uint32_t phb;                               /* WIDTH: the second oscillator's phase */
    int32_t spr;                                /* WIDTH: this note to the left (-1) or the right (+1) */
    int32_t dp, dpt, dc, dct;                   /* DRIFT: the pitch's wander and where it heads (x 256, Q16 of the pitch),
                                                 * the cutoff's (x 256, filter steps) */
    uint32_t dn;                                /* DRIFT: chunks till it heads somewhere else */
} anm_voice_t;
static uint32_t vp_spr_flip;                    /* (WIDTH: each new note on the other side) */

static anm_voice_t vp[ANM_NV];
static dsv_t vp_ds[ANM_NV];                     /* the drum hits' state, voice by voice */
static uint32_t vp_ages;
static uint8_t vp_poly[ANM_TRACKS];             /* the sequencer: 1 the track plays chords (CHORD), 0 mono; the keyboard
                                                 * always plays chords */
static uint8_t vp_pitch[ANM_TRACKS] = {64, 64, 64, 64};   /* EDIT 5/5, TUNE: each track's PITCH (64: in tune; 0..127: one
                                                 * semitone down .. up, 100 cents each way) */
static uint8_t vp_level[ANM_TRACKS] = {127, 127, 127, 127};   /* the MIXER: each track's level (127 = x 1, the most) */
static uint8_t vp_pan[ANM_TRACKS] = {64, 64, 64, 64};   /* each track's pan: 0 left, 64 centre, 127 right */
/* INSERT (FX 6/6, and FX held: KNOB 4): each track's own, on all its sound, drums too: BITS (fewer of them), RATE
 * (each sample held longer), COMP (squeezed, then brought back up), FILTER (64: off; below, a low-pass closing; above,
 * a high-pass opening, a DJ's) */
enum { INS_BITS, INS_RATE, INS_COMP, INS_FLT, INS_N };
static uint8_t vp_ins[ANM_TRACKS][INS_N] = {{0, 0, 0, 64}, {0, 0, 0, 64}, {0, 0, 0, 64}, {0, 0, 0, 64}};
static uint8_t vp_tres[ANM_TRACKS];             /* the track FILTER's resonance (GLO 2/3) */
static uint8_t vp_mflt = 64, vp_mreso;          /* the MAIN FILTER, on the whole mix (GLO 2/3, FX held + KNOB 3): as a
                                                 * track's, 64 off; its resonance */
static int32_t vp_dfe[ANM_TRACKS], vp_dic[ANM_TRACKS][2];   /* (a drum track's FILTER: its envelope, its state) */
static uint8_t vp_dfst[ANM_TRACKS], vp_dhit[ANM_TRACKS];
typedef struct { int32_t ic1, ic2, sc1, sc2, hold, shold, env, g; uint32_t cnt; } vp_ins_t;
static vp_ins_t vp_is[ANM_TRACKS];
static int32_t vp_ins_gr[ANM_TRACKS];          /* COMP: how far down it is now (Q12: 4096 = not at all; the page shows it) */
static volatile uint32_t vp_meter[ANM_TRACKS];  /* the loudest sample of each track since the screen last looked */
static volatile uint32_t vp_active;             /* voices sounding after the last block (the screen shows it) */
static uint32_t vp_frames;                      /* frames rendered since power-on (the tests time the notes by it) */

static const uint32_t VP_INC_C9[12] = {         /* MIDI 120..131; lower octaves shift right (from dinghy.c) */
    815363807u, 863847862u, 915214929u, 969636441u, 1027294024u, 1088380105u,
    1153098554u, 1221665363u, 1294309365u, 1371273005u, 1452813141u, 1539201906u};

/* MONO, LEGATO: the keys held on a track, the last on top (let go of it: the one under sounds again, tied) */
static uint8_t vp_stk[ANM_TRACKS][8], vp_nstk[ANM_TRACKS];
static uint32_t vp_last_inc[ANM_TRACKS];        /* GLIDE: the pitch the track played last (a new note slides from it) */
static uint32_t vp_mode(uint32_t t)
{
    return anm_patch[t % ANM_TRACKS].engine == ENG_DRUM ? ANM_VM_POLY : anm.trk[t % ANM_TRACKS].vmode % ANM_NVM;
}
static void vp_stk_drop(uint32_t t, uint32_t note)
{
    uint32_t i, w = 0;
    for (i = 0; i < vp_nstk[t]; i++) if (vp_stk[t][i] != note) vp_stk[t][w++] = vp_stk[t][i];
    vp_nstk[t] = (uint8_t)w;
}
static void vp_note_on(uint32_t t, uint32_t note, uint32_t vel, uint32_t poly)   /* poly 0: the track's own voice */
{
    uint32_t v, pick = 0, best = 0xFFFFFFFFu, drum = anm_patch[t % ANM_TRACKS].engine == ENG_DRUM, lane = 0;
    uint32_t mode = vp_mode(t), tie, ninc, gl = drum ? 0u : anm.trk[t % ANM_TRACKS].glide;
    t %= ANM_TRACKS;
    if (mode != ANM_VM_POLY) {                  /* MONO, LEGATO: the track's one voice; the key on the stack */
        poly = 0;
        vp_stk_drop(t, note);
        if (vp_nstk[t] == 8u) { vp_stk[t][0] = vp_stk[t][1]; vp_stk[t][1] = vp_stk[t][2]; vp_stk[t][2] = vp_stk[t][3];
                                vp_stk[t][3] = vp_stk[t][4]; vp_stk[t][4] = vp_stk[t][5]; vp_stk[t][5] = vp_stk[t][6];
                                vp_stk[t][6] = vp_stk[t][7]; vp_nstk[t] = 7; }
        vp_stk[t][vp_nstk[t]++] = (uint8_t)note;
    }
    if (drum) {                                 /* a drum: its sound again takes its own voice (a hat cuts the last
                                                 * hat); a closed or pedal hat cuts the open one */
        lane = anm_drum_lane(note);
        if (lane == ANM_DR_KICK && vp_duck_src == 1u) vp_duck_hit();   /* (DUCKING on the kick) */
        note = ANM_DRUM_NOTE[lane];
        poly = 1;
        if (lane == ANM_DR_HAT || lane == 6u)
            for (v = 0; v < ANM_NV; v++)
                if (vp[v].drum && vp[v].track == t && vp[v].note == ANM_DRUM_NOTE[ANM_DR_OHAT]) vp[v].amp = 0;
    }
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
    ninc = VP_INC_C9[note % 12u] >> (10u - note / 12u);
    /* LEGATO: the voice still held (or let go this very moment, the note before it ending as it starts): tied */
    tie = mode == ANM_VM_LEGATO && !drum && vp[pick].track == t && vp[pick].amp && (vp[pick].gate || vp[pick].off_f == vp_frames);
    if (!vp[pick].gate && !vp[pick].amp) { vp[pick].ic1 = vp[pick].ic2 = 0; vp[pick].ph = 0; }   /* (from silence: clean) */
    if (gl && !drum) {                          /* GLIDE: from where its own voice is (mono), or the track's last note */
        uint32_t from = mode != ANM_VM_POLY && vp[pick].track == t && vp[pick].amp ? vp[pick].inc : vp_last_inc[t];
        vp[pick].inc = from ? from : ninc;
    } else vp[pick].inc = ninc;
    vp[pick].tinc = ninc;
    vp_last_inc[t] = ninc;
    vp[pick].track = (uint8_t)t;
    vp[pick].note = (uint8_t)note;
    if (tie) { vp[pick].gate = 1; vp[pick].age = ++vp_ages; return; }   /* (tied: the envelopes go on as they were) */
    vp[pick].peak = (int32_t)vel * 64;          /* 127 -> 8128 */
    vp[pick].stage = vp[pick].fstage = 0;       /* both envelopes attack again (from where they are: no click) */
    vp[pick].age = ++vp_ages;
    if (!vp[pick].lfsr) vp[pick].lfsr = 0xACE1u + pick * 7919u;
    vp_spr_flip ^= 1u; vp[pick].spr = vp_spr_flip ? 1 : -1;   /* WIDTH: left, right, left.. */
    if (!vp[pick].gate && !vp[pick].amp) vp[pick].phb = vp[pick].lfsr * 2654435761u;   /* (its own phase: no flanging start) */
    vp[pick].gate = 1;
    vp[pick].drum = (uint8_t)drum;
    if (drum) vp_dhit[t % ANM_TRACKS] = 1;      /* (the track's FILTER ENV starts again) */
    if (anm_patch[t % ANM_TRACKS].engine == ENG_FM) {   /* FM: every operator from 0, the index's envelope full */
        vp[pick].ph = vp[pick].ph2 = vp[pick].ph3 = vp[pick].ph4 = 0; vp[pick].fb1 = vp[pick].fb2 = 0;
        vp[pick].fme = 1 << 24;
    }
    if (drum) {                                 /* a hit: no gate to hold (as "releasing": the oldest goes first) */
        ds_on(&vp_ds[pick], anm_patch[t % ANM_TRACKS].kit, lane, vel ? vel : 1u, vp_ages * 2654435761u);
        vp[pick].gate = 0; vp[pick].amp = 1;
    }
}

static void vp_note_off(uint32_t t, uint32_t note)
{
    uint32_t v;
    t %= ANM_TRACKS;
    if (vp_mode(t) != ANM_VM_POLY) {            /* MONO, LEGATO: the key under it sounds again, tied (if still held) */
        vp_stk_drop(t, note);
        for (v = 0; v < ANM_NV; v++)
            if (vp[v].track == t && vp[v].note == note && vp[v].gate && vp_nstk[t]) {
                uint32_t nt = vp_stk[t][vp_nstk[t] - 1u], ninc = VP_INC_C9[nt % 12u] >> (10u - nt / 12u);
                vp[v].note = (uint8_t)nt; vp[v].tinc = ninc; vp_last_inc[t] = ninc;
                if (!anm.trk[t].glide) vp[v].inc = ninc;
                return;
            }
    }
    for (v = 0; v < ANM_NV; v++)
        if (vp[v].track == t && vp[v].note == note && vp[v].gate) {
            vp[v].gate = 0; vp[v].off_f = vp_frames;
        }
}

static void vp_track_off(uint32_t t)            /* every voice of a track let go, whatever note (its generator changed) */
{
    uint32_t v;
    t %= ANM_TRACKS;
    for (v = 0; v < ANM_NV; v++)
        if (vp[v].track == t && vp[v].gate) { vp[v].gate = 0; vp[v].off_f = vp_frames; }
    vp_nstk[t] = 0;
}

static void vp_all_off(void)
{
    uint32_t v;
    for (v = 0; v < ANM_NV; v++)
        vp[v].gate = 0;
    for (v = 0; v < ANM_TRACKS; v++) vp_nstk[v] = 0;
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

/* ---- an ADSR, once per chunk: *lvl moves towards its stage's target. 0 = released to silence */
static int vp_adsr(int32_t *lvl, uint8_t *stage, uint32_t gate, int32_t peak, uint32_t A, uint32_t D, uint32_t S, uint32_t R)
{
    int32_t target, l = *lvl;
    if (gate && *stage == 0) {                  /* attack: towards 1.25 x the peak, stops at the peak (a soft knee) */
        target = peak + (peak >> 2);
        l += (int32_t)(((int64_t)(target - l) * ANM_ENV_C[A & 127u]) >> 16) + 1;
        if (l >= peak) { l = peak; *stage = 1; }
    } else if (gate) {                          /* decay to the sustain */
        target = (int32_t)(((int64_t)peak * S) >> 7);
        l += (int32_t)(((int64_t)(target - l) * ANM_ENV_C[D & 127u]) >> 16);
    } else {                                    /* release */
        l -= (int32_t)(((int64_t)l * ANM_ENV_C[R & 127u]) >> 16) + 1;
        if (l < 8) { *lvl = 0; return 0; }
    }
    *lvl = l;
    return 1;
}

/* ---- the oscillators */
static int32_t vp_sine(uint32_t ph)             /* a full cycle over 2^32 -> -32767..32767 (dinghy.c's refined parabola) */
{
    int32_t x = (int32_t)ph >> 16, ax = x < 0 ? -x : x, y, ay;
    y = (x * (32768 - ax)) >> 13;
    ay = y < 0 ? -y : y;
    y += ((((y * ay) >> 15) - y) * 7373) >> 15;
    return y > 32767 ? 32767 : y < -32767 ? -32767 : y;
}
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

/* one sample of a wave at phase ph, +-16384 (the screen draws the same, inc = 0: no smoothing) */
static inline __attribute__((always_inline)) int32_t vp_osc(uint32_t engine, uint32_t wave, uint32_t pw, uint32_t ph, uint32_t inc)
{
    int32_t s;
    if (engine == ENG_CHIP) {                   /* a triangle, quantized to 1, 2, 4 or 8 bits */
        static const uint8_t BITS[CHIPW_N] = {1, 2, 4, 8};
        uint32_t b = BITS[wave % CHIPW_N], tri = ph < 0x80000000u ? ph << 1 : ~(ph << 1);   /* 0 .. 2^32 - 1 .. 0 */
        uint32_t q = tri >> (32u - b), steps = (1u << b) - 1u;
        return b == 1u ? (q ? 16384 : -16384) : (int32_t)(q * 32768u / steps) - 16384;
    }
    switch (wave) {
    case SUBW_SINE: return vp_sine(ph) >> 1;
    case SUBW_TRI: { uint32_t t = ph < 0x80000000u ? ph : ~ph; return (int32_t)(t >> 16) - 16384; }   /* (0..2^31: +-16384) */
    case SUBW_SAW: return (int32_t)(ph >> 17) - 16384 - (VP_BLEP(ph, inc) >> 1);
    default: {                                  /* SQUARE, PULSE: a saw minus a shifted saw */
        uint32_t q = ph + (wave == SUBW_SQUARE ? 0x80000000u : 0x80000000u + (pw - 64u) * 0x01C00000u);
        s = (int32_t)(ph >> 17) - 16384 - (VP_BLEP(ph, inc) >> 1);
        s -= (int32_t)(q >> 17) - 16384 - (VP_BLEP(q, inc) >> 1);
        return s;                               /* (+-16384 for the square; a thin pulse sits off centre) */
    }
    }
}

/* ---- FM (Felucca's DIGITAL, Leo Kuroshita, GPL-3.0-only): four sine operators, eight 4-operator algorithms, op 4 with
 * feedback, one modulation index shaped by its own envelope (it falls to a quarter at MDEC); the phase modulation
 * wraps in the 32-bit phase */
static const uint16_t FM_RATIO_Q8[FM_NRATIO] = {128, 256, 512, 768, 1024, 1280, 1536, 1792, 2048, 2304, 2560, 2816, 3072, 3584, 4096};
static const char *const FM_RATIO_NAME[FM_NRATIO] = {".5", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "14", "16"};
static const char *const FM_ALG_TEXT[FM_NALG] = {"4>3>2>1", "3+4>2>1", "3>2+4>1", "2+4>3>1", "2>1 4>3", "4>1,2,3", "4>3 2 1", "1 2 3 4"};
static inline uint32_t fm_ratio_inc(uint32_t inc, uint32_t r)   /* the carrier x a ratio (Q8), below Nyquist */
{
    uint32_t lim = 0x73000000u / r;
    return (inc >> 8) > lim ? 0x73000000u : (inc >> 8) * r;
}
#define FM_MOD(x, idx) ((uint32_t)((x) * (idx)) * 2065u)
/* one FM sample (+-32767) of algorithm alg; the phases move on */
static inline __attribute__((always_inline)) int32_t fm_sample(uint32_t alg, uint32_t *ph, int32_t idx, int32_t fb, int32_t *fb1, int32_t *fb2)
{
    int32_t o1, o2, o3, o4 = ds_sine(ph[3] + FM_MOD((*fb1 + *fb2) >> 1, fb)), s;
    *fb2 = *fb1; *fb1 = o4;
    switch (alg) {
    case 0: o3 = ds_sine(ph[2] + FM_MOD(o4, idx)); o2 = ds_sine(ph[1] + FM_MOD(o3, idx)); s = ds_sine(ph[0] + FM_MOD(o2, idx)); break;
    case 1: o3 = ds_sine(ph[2]); o2 = ds_sine(ph[1] + FM_MOD((o3 + o4) >> 1, idx)); s = ds_sine(ph[0] + FM_MOD(o2, idx)); break;
    case 2: o3 = ds_sine(ph[2]); o2 = ds_sine(ph[1] + FM_MOD(o3, idx)); s = ds_sine(ph[0] + FM_MOD((o2 + o4) >> 1, idx)); break;
    case 3: o3 = ds_sine(ph[2] + FM_MOD(o4, idx)); o2 = ds_sine(ph[1]); s = ds_sine(ph[0] + FM_MOD((o2 + o3) >> 1, idx)); break;
    case 4: o3 = ds_sine(ph[2] + FM_MOD(o4, idx)); o2 = ds_sine(ph[1]); o1 = ds_sine(ph[0] + FM_MOD(o2, idx)); s = (o1 + o3) >> 1; break;
    case 5: o3 = ds_sine(ph[2] + FM_MOD(o4, idx)); o2 = ds_sine(ph[1] + FM_MOD(o4, idx)); o1 = ds_sine(ph[0] + FM_MOD(o4, idx));
            s = ((o1 + o2 + o3) * 10923) >> 15; break;
    case 6: o3 = ds_sine(ph[2] + FM_MOD(o4, idx)); o2 = ds_sine(ph[1]); o1 = ds_sine(ph[0]); s = ((o1 + o2 + o3) * 10923) >> 15; break;
    default: o3 = ds_sine(ph[2]); o2 = ds_sine(ph[1]); o1 = ds_sine(ph[0]); s = (o1 + o2 + o3 + o4) >> 2; break;
    }
    return s;
}

/* ---- a voice: the oscillator (+ SUB's sub-octave and noise), the filter, the amp */
#define SVF_LIM 3000000                         /* the filter's state bound (a resonance cannot run away) */
typedef struct { uint32_t h, a2, a3, k; int32_t a, sub_a, noi_l, mode; uint32_t eng, wave, pw, inc, incb; int32_t sg; } vp_wide_ctx;
/* WIDTH's loop: vp_voice's, with a second oscillator a little higher, and the voice's share to its side (apart, so the
 * plain loop stays as lean as it was) */
static __attribute__((noinline)) void vp_voice_wide(const vp_wide_ctx *c, uint32_t *p_ph, uint32_t *p_phb, uint32_t *p_sph,
                                                    uint32_t *p_lfsr, int32_t *p_ic1, int32_t *p_ic2, int32_t *out,
                                                    int32_t *side, uint32_t n)
{
    uint32_t i, ph = *p_ph, phb = *p_phb, sph = *p_sph, lfsr = *p_lfsr, h = c->h, a2 = c->a2, a3 = c->a3, k = c->k;
    uint32_t eng = c->eng, wave = c->wave, pw = c->pw, inc = c->inc, incb = c->incb;
    int32_t ic1 = *p_ic1, ic2 = *p_ic2, a = c->a, sub_a = c->sub_a, noi_l = c->noi_l, mode = c->mode, sg = c->sg;
    for (i = 0; i < n; i++) {
        int32_t s, v1, v2, v3, y;
        ph += inc;
        s = vp_osc(eng, wave, pw, ph, inc);
        phb += incb; s = (s + vp_osc(eng, wave, pw, phb, incb)) * 5 >> 3;   /* (WIDTH: the two, beating) */
        if (sub_a) { sph += inc >> 1; s += sph & 0x80000000u ? -sub_a : sub_a; }
        if (noi_l) { lfsr = lfsr * 1664525u + 1013904223u; s += (((int32_t)lfsr >> 18) * noi_l) >> 13; }
        /* the TPT state-variable filter (Zavalishin): v1 band, v2 low */
        v3 = s - ic2;
        v1 = (int32_t)(((int64_t)h * ic1 + (int64_t)a2 * v3) >> 16);
        v2 = ic2 + (int32_t)(((int64_t)a2 * ic1 + (int64_t)a3 * v3) >> 16);
        ic1 = 2 * v1 - ic1;
        ic2 = 2 * v2 - ic2;
        y = mode == FLT_LP ? v2 : mode == FLT_BP ? v1 : s - (int32_t)(((int64_t)k * v1) >> 16) - v2;
        y = (int32_t)(((int64_t)y * a) >> 14);  /* (the amp: x 2, the waves sit at half scale) */
        y = y > 32767 ? 32767 : y < -32767 ? -32767 : y;   /* (a screaming resonance stays one voice loud) */
        out[i] += y;                            /* (mono, into its track's buffer: vp_render pans, sends) */
        side[i] += (y * sg) >> 8;               /* (WIDTH: and to its side: left or right of the track's place) */
    }
    *p_ph = ph; *p_phb = phb; *p_sph = sph; *p_lfsr = lfsr; *p_ic1 = ic1; *p_ic2 = ic2;
}
static void vp_voice(anm_voice_t *x, const anm_patch_t *p, int32_t *out, int32_t *side, uint32_t n)
{
    uint32_t i, ph = x->ph, inc = x->inc, sph = x->sub_ph, lfsr = x->lfsr, eng = p->engine, phb = x->phb, incb = 0;
    const anm_track_t *tk = &anm.trk[x->track % ANM_TRACKS];
    int32_t sg = side ? x->spr * (int32_t)tk->width * 200 / 127 : 0;   /* WIDTH: its share to one side (Q8) */
    uint32_t wave = eng == ENG_CHIP ? p->cwave : p->swave, pw = p->pw;
    int32_t a = (x->amp * vp_level[x->track % ANM_TRACKS]) >> 7, ic1 = x->ic1, ic2 = x->ic2, idx, mode = p->fmode;

    int32_t sub_a = eng == ENG_SUB ? (8192 * p->sub * 129) >> 14 : 0, noi_l = eng == ENG_SUB ? p->noise * 100 : 0;
    uint32_t g, k, den, h, a2, a3;

    if (x->dp) inc += (uint32_t)((int32_t)(inc >> 16) * (x->dp >> 8));   /* DRIFT: the pitch off a little */
    {                                           /* PITCH (TUNE): +-100 cents; a semitone up is x 1.0595 (3897 / 65536 a
                                                 * 100th), down x 0.9439 (3677) */
        int32_t c = ((int32_t)vp_pitch[x->track % ANM_TRACKS] - 64) * 100 / 63;
        if (c > 100) c = 100;
        if (c < -100) c = -100;
        if (c) inc += (uint32_t)((int32_t)(inc >> 16) * (c > 0 ? c * 3897 : c * 3677) / 100);
    }
    if (tk->width && eng != ENG_FM) incb = inc + (inc >> 16) * (uint32_t)tk->width * 6u;   /* WIDTH: up to ~20 cents above */
    /* the cutoff now: the knob, the filter envelope, half the keyboard (2.1 index steps a semitone: 1 a semitone) */
    idx = p->cutoff * 2 + (int32_t)(((int64_t)x->fenv * p->envamt) >> 14) + ((int32_t)x->note - 60) + (x->dc >> 8);
    idx = idx < 0 ? 0 : idx > 255 ? 255 : idx;
    g = ANM_SVF_G[idx];
    k = 131072u - (uint32_t)p->reso * 1010u;    /* 2 (no resonance) .. ~0.04 (on the edge of ringing), Q16 */
    den = 65536u + (uint32_t)(((uint64_t)g * (g + k)) >> 16);
    h = 0xFFFFFFFFu / den;                      /* 1 / (1 + g (g + k)), Q16 (a 32-bit division, once a chunk) */
    a2 = (uint32_t)(((uint64_t)g * h) >> 16);
    a3 = (uint32_t)(((uint64_t)g * a2) >> 16);

    if (eng == ENG_FM) {                        /* FM: its index's envelope once a chunk, then the operators */
        uint32_t fph[4], i2 = fm_ratio_inc(inc, FM_RATIO_Q8[p->fmr2 % FM_NRATIO]), i3 = fm_ratio_inc(inc, FM_RATIO_Q8[p->fmr3 % FM_NRATIO]);
        uint32_t i4 = fm_ratio_inc(inc, FM_RATIO_Q8[p->fmr4 % FM_NRATIO]), alg = p->fmalg % FM_NALG;
        int32_t fx, fb1 = x->fb1, fb2 = x->fb2;
        x->fme += (int32_t)(((int64_t)((1 << 22) - x->fme) * ANM_ENV_C[p->fmdec & 127u]) >> 16);
        fx = ((int32_t)p->fmidx * (x->fme >> 9)) >> 15;
        fx += (x->peak / 64 - 96) / 4;          /* (harder, brighter) */
        fx = fx < 0 ? 0 : fx > 127 ? 127 : fx;
        fph[0] = ph; fph[1] = x->ph2; fph[2] = x->ph3; fph[3] = x->ph4;
        if (sg) {                               /* (WIDTH: its side too; apart, so the plain loop stays lean) */
            for (i = 0; i < n; i++) {
                int32_t s = fm_sample(alg, fph, fx, p->fmfb, &fb1, &fb2) >> 1, v1, v2, v3, y;
                fph[0] += inc; fph[1] += i2; fph[2] += i3; fph[3] += i4;
                v3 = s - ic2;
                v1 = (int32_t)(((int64_t)h * ic1 + (int64_t)a2 * v3) >> 16);
                v2 = ic2 + (int32_t)(((int64_t)a2 * ic1 + (int64_t)a3 * v3) >> 16);
                ic1 = 2 * v1 - ic1;
                ic2 = 2 * v2 - ic2;
                y = mode == FLT_LP ? v2 : mode == FLT_BP ? v1 : s - (int32_t)(((int64_t)k * v1) >> 16) - v2;
                y = (int32_t)(((int64_t)y * a) >> 14);
                y = y > 32767 ? 32767 : y < -32767 ? -32767 : y;
                out[i] += y;
                side[i] += (y * sg) >> 8;
            }
        } else
        for (i = 0; i < n; i++) {
            int32_t s = fm_sample(alg, fph, fx, p->fmfb, &fb1, &fb2) >> 1, v1, v2, v3, y;
            fph[0] += inc; fph[1] += i2; fph[2] += i3; fph[3] += i4;
            v3 = s - ic2;
            v1 = (int32_t)(((int64_t)h * ic1 + (int64_t)a2 * v3) >> 16);
            v2 = ic2 + (int32_t)(((int64_t)a2 * ic1 + (int64_t)a3 * v3) >> 16);
            ic1 = 2 * v1 - ic1;
            ic2 = 2 * v2 - ic2;
            y = mode == FLT_LP ? v2 : mode == FLT_BP ? v1 : s - (int32_t)(((int64_t)k * v1) >> 16) - v2;
            y = (int32_t)(((int64_t)y * a) >> 14);
            y = y > 32767 ? 32767 : y < -32767 ? -32767 : y;
            out[i] += y;
        }
        ph = fph[0]; x->ph2 = fph[1]; x->ph3 = fph[2]; x->ph4 = fph[3]; x->fb1 = fb1; x->fb2 = fb2;
        n = 0;                                  /* (done: the loop below does nothing) */
    }
    /* WIDTH on: its own loop (the second oscillator, the side), apart: the plain one below costs what it did */
    if (incb && sg) {
        vp_wide_ctx c = {h, a2, a3, k, a, sub_a, noi_l, mode, eng, wave, pw, inc, incb, sg};
        vp_voice_wide(&c, &ph, &phb, &sph, &lfsr, &ic1, &ic2, out, side, n);
        n = 0;
    }
    for (i = 0; i < n; i++) {
        int32_t s, v1, v2, v3, y;
        ph += inc;
        s = vp_osc(eng, wave, pw, ph, inc);
        if (sub_a) { sph += inc >> 1; s += sph & 0x80000000u ? -sub_a : sub_a; }
        if (noi_l) { lfsr = lfsr * 1664525u + 1013904223u; s += (((int32_t)lfsr >> 18) * noi_l) >> 13; }
        /* the TPT state-variable filter (Zavalishin): v1 band, v2 low */
        v3 = s - ic2;
        v1 = (int32_t)(((int64_t)h * ic1 + (int64_t)a2 * v3) >> 16);
        v2 = ic2 + (int32_t)(((int64_t)a2 * ic1 + (int64_t)a3 * v3) >> 16);
        ic1 = 2 * v1 - ic1;
        ic2 = 2 * v2 - ic2;
        y = mode == FLT_LP ? v2 : mode == FLT_BP ? v1 : s - (int32_t)(((int64_t)k * v1) >> 16) - v2;
        y = (int32_t)(((int64_t)y * a) >> 14);  /* (the amp: x 2, the waves sit at half scale) */
        y = y > 32767 ? 32767 : y < -32767 ? -32767 : y;   /* (a screaming resonance stays one voice loud) */
        out[i] += y;                            /* (mono, into its track's buffer: vp_render pans, sends) */
    }
    if (ic1 > SVF_LIM) ic1 = SVF_LIM; else if (ic1 < -SVF_LIM) ic1 = -SVF_LIM;   /* (once a chunk: a resonance cannot */
    if (ic2 > SVF_LIM) ic2 = SVF_LIM; else if (ic2 < -SVF_LIM) ic2 = -SVF_LIM;   /* run away, 16 frames cannot overflow) */
    x->ph = ph; x->sub_ph = sph; x->lfsr = lfsr; x->ic1 = ic1; x->ic2 = ic2; x->phb = phb;
}

/* the voices into their tracks' buffers (mono), then each track panned into the output and sent to the effects'
 * buses (anm_fx.h): the pan and the sends cost per track, not per voice */
static int32_t vp_tb[ANM_TRACKS][256];          /* (a block is 256 frames at most) */
static int32_t vp_dk[256];
static int32_t vp_sb[ANM_TRACKS][256];          /* WIDTH: each track's side: to the left, and from the right */
static uint32_t vp_tb_dirty = 0xFu;             /* bit t: vp_tb[t] may hold a sound (else zeros) */
/* ---- a DJ's filter (a track's, the MAIN): v 64 off; below, a low-pass closing (to ~150 Hz); above, a high-pass opening;
 * reso 0 (a little) .. 127 (singing). The voices' TPT filter, its coefficients once a block */
typedef struct { uint32_t h, a2, a3, k, lp; } dj_co_t;
static void dj_coef(uint32_t v, uint32_t reso, dj_co_t *c)
{
    uint32_t lp = v < 64u, d = lp ? 64u - v : v - 64u, idx = lp ? 250u - d * 200u / 64u : 10u + d * 200u / 63u;
    uint32_t g = ANM_SVF_G[idx], den;
    c->k = 131072u - (40u + reso * 70u / 127u) * 1010u;
    den = 65536u + (uint32_t)(((uint64_t)g * (g + c->k)) >> 16);
    c->h = 0xFFFFFFFFu / den;
    c->a2 = (uint32_t)(((uint64_t)g * c->h) >> 16);
    c->a3 = (uint32_t)(((uint64_t)g * c->a2) >> 16);
    c->lp = lp;
}
static void dj_run(int32_t *b, uint32_t stride, uint32_t n, const dj_co_t *co, int32_t *ic1, int32_t *ic2)
{
    int32_t c1 = *ic1, c2 = *ic2;
    uint32_t i;
    for (i = 0; i < n; i++, b += stride) {
        int32_t x = *b, v1, v2, v3 = x - c2;
        v1 = (int32_t)(((int64_t)co->h * c1 + (int64_t)co->a2 * v3) >> 16);
        v2 = c2 + (int32_t)(((int64_t)co->a2 * c1 + (int64_t)co->a3 * v3) >> 16);
        c1 = 2 * v1 - c1; c2 = 2 * v2 - c2;
        *b = co->lp ? v2 : x - (int32_t)(((int64_t)co->k * v1) >> 16) - v2;
    }
    if (c1 > SVF_LIM) c1 = SVF_LIM; else if (c1 < -SVF_LIM) c1 = -SVF_LIM;
    if (c2 > SVF_LIM) c2 = SVF_LIM; else if (c2 < -SVF_LIM) c2 = -SVF_LIM;
    *ic1 = c1; *ic2 = c2;
}
static int32_t vp_mf_ic[2][2];                  /* (the MAIN FILTER's state, left and right) */
static void vp_main_filter(int32_t *out, uint32_t n)   /* the MAIN FILTER, on the whole mix (stereo, interleaved) */
{
    dj_co_t co;
    if (vp_mflt == 64u) { vp_mf_ic[0][0] = vp_mf_ic[0][1] = vp_mf_ic[1][0] = vp_mf_ic[1][1] = 0; return; }
    dj_coef(vp_mflt, vp_mreso, &co);
    dj_run(out, 2u, n, &co, &vp_mf_ic[0][0], &vp_mf_ic[0][1]);
    dj_run(out + 1, 2u, n, &co, &vp_mf_ic[1][0], &vp_mf_ic[1][1]);
}

static void vp_drum_open(anm_patch_t *p)        /* a drum track's FILTER open, its ENV at rest: the kit as it is */
{
    p->fmode = FLT_LP; p->cutoff = 127; p->reso = 0; p->envamt = 0; p->fa = 0; p->fd = 40; p->fs = 0; p->fr = 30;
}

/* ---- a drum track's FILTER (EDIT 3/5) and FILTER ENV (ENV 2/2): the kit's sounds have no filter of their own, so the
 * whole track goes through one, its envelope started again at each hit. Open (LP, 127, no ENV): nothing done */
static void vp_drum_filter(uint32_t t, int32_t *tb, uint32_t n)
{
    const anm_patch_t *p = &anm_patch[t];
    uint32_t i, mode = p->fmode % FLT_N;
    if (vp_dhit[t]) { vp_dhit[t] = 0; vp_dfst[t] = 0; }   /* (a hit: the envelope from its attack again) */
    if (mode == FLT_LP && p->cutoff >= 127u && !p->envamt) { vp_dic[t][0] = vp_dic[t][1] = 0; return; }
    for (i = 0; i < n; i += VP_CHUNK) {
        uint32_t m = n - i < VP_CHUNK ? n - i : VP_CHUNK, j, g, k, den, h, a2, a3;
        int32_t idx, c1 = vp_dic[t][0], c2 = vp_dic[t][1];
        vp_adsr(&vp_dfe[t], &vp_dfst[t], 1u, 32767, p->fa, p->fd, p->fs, p->fr);
        idx = p->cutoff * 2 + (int32_t)(((int64_t)vp_dfe[t] * p->envamt) >> 14);
        idx = idx < 0 ? 0 : idx > 255 ? 255 : idx;
        g = ANM_SVF_G[idx];
        k = 131072u - (uint32_t)p->reso * 1010u;
        den = 65536u + (uint32_t)(((uint64_t)g * (g + k)) >> 16);
        h = 0xFFFFFFFFu / den;
        a2 = (uint32_t)(((uint64_t)g * h) >> 16);
        a3 = (uint32_t)(((uint64_t)g * a2) >> 16);
        for (j = 0; j < m; j++) {
            int32_t x = tb[i + j], v1, v2, v3 = x - c2;
            v1 = (int32_t)(((int64_t)h * c1 + (int64_t)a2 * v3) >> 16);
            v2 = c2 + (int32_t)(((int64_t)a2 * c1 + (int64_t)a3 * v3) >> 16);
            c1 = 2 * v1 - c1; c2 = 2 * v2 - c2;
            tb[i + j] = mode == FLT_LP ? v2 : mode == FLT_BP ? v1 : x - (int32_t)(((int64_t)k * v1) >> 16) - v2;
        }
        if (c1 > SVF_LIM) c1 = SVF_LIM; else if (c1 < -SVF_LIM) c1 = -SVF_LIM;
        if (c2 > SVF_LIM) c2 = SVF_LIM; else if (c2 < -SVF_LIM) c2 = -SVF_LIM;
        vp_dic[t][0] = c1; vp_dic[t][1] = c2;
    }
}

static void vp_insert(uint32_t t, int32_t *tb, int32_t *sb, uint32_t n)   /* a track's INSERT, on its buffer (and
                                                 * its side, WIDTH's): COMP, RATE, BITS, then the FILTER */
{
    const uint8_t *q = vp_ins[t];
    vp_ins_t *z = &vp_is[t];
    uint32_t i, bits = q[INS_BITS], rate = q[INS_RATE], comp = q[INS_COMP], flt = q[INS_FLT];
    if (!z->g) z->g = 4096;
    if (comp) {                                 /* COMP: the peak followed (at once up, ~0.1 s down); over the threshold, a
                                                 * quarter of what is over; then up again (up to x 3) */
        int32_t thr = 12000 - (int32_t)comp * 86, mk = 256 + (int32_t)comp * 4;   /* (a track's peaks: ~4000 .. 16000;
                                                 * the threshold 12000 .. 1000, made up to x 3) */
        for (i = 0; i < n; i += 16u) {
            uint32_t m = n - i < 16u ? n - i : 16u, j;
            int32_t pk = 0, g, st;
            for (j = 0; j < m; j++) { int32_t a = tb[i + j] < 0 ? -tb[i + j] : tb[i + j]; if (a > pk) pk = a; }
            if (pk > z->env) z->env += (pk - z->env) >> 1; else z->env -= (z->env - pk) >> 8;
            g = z->env > thr ? (int32_t)((((int64_t)thr + ((z->env - thr) >> 2)) << 12) / z->env) : 4096;
            vp_ins_gr[t] = g;
            g = (g * mk) >> 8;
            st = (g - z->g) / (int32_t)m;       /* (glided across the chunk: no steps heard) */
            for (j = 0; j < m; j++) {
                z->g += st;
                tb[i + j] = (int32_t)(((int64_t)tb[i + j] * z->g) >> 12);
                if (sb) sb[i + j] = (int32_t)(((int64_t)sb[i + j] * z->g) >> 12);
            }
            z->g = g;
        }
    } else vp_ins_gr[t] = 4096;
    if (rate) {                                 /* RATE: each sample held 2 .. 32 frames (22 kHz .. 1.4 kHz) */
        uint32_t r = 1u + rate * 31u / 127u;
        for (i = 0; i < n; i++) {
            if (!z->cnt) { z->hold = tb[i]; if (sb) z->shold = sb[i]; z->cnt = r; }
            z->cnt--;
            tb[i] = z->hold;
            if (sb) sb[i] = z->shold;
        }
    }
    if (bits) {                                 /* BITS: 15 .. 4 of them (rounded to the nearest step) */
        uint32_t sh = 1u + bits * 11u / 127u;
        int32_t half = 1 << (sh - 1u);
        for (i = 0; i < n; i++) tb[i] = ((tb[i] + half) >> sh) << sh;
        if (sb) for (i = 0; i < n; i++) sb[i] = ((sb[i] + half) >> sh) << sh;
    }
    if (flt != 64u) {                           /* FILTER (GLO 2/3): a DJ's, its resonance the track's */
        dj_co_t co;
        dj_coef(flt, vp_tres[t], &co);
        dj_run(tb, 1u, n, &co, &z->ic1, &z->ic2);
        if (sb) dj_run(sb, 1u, n, &co, &z->sc1, &z->sc2);
    } else { z->ic1 = z->ic2 = z->sc1 = z->sc2 = 0; }
}
static void fx_render(int32_t *out, uint32_t n);
static void fx_sends(int32_t tb[][256], uint32_t used, uint32_t n);
static void vp_render(int32_t *out, uint32_t n)
{
    uint32_t v, i, t, active = 0, used = 0, sided = 0, ducking = 0;
    if (n > 256u) n = 256u;
    if (vp_duck_amt && vp_duck_f < 0x7FFFFFFFu) {   /* DUCKING: the gain, frame by frame: down in 64 frames, held, then up
                                                 * slowly at first, quicker at the end (the pump's curve) */
        uint32_t rel = vp_duck_rel ? vp_duck_rel : 1u, amt = vp_duck_amt;
        for (i = 0; i < n; i++, vp_duck_f++) {
            int32_t e;
            if (vp_duck_f < 64u) e = (int32_t)(vp_duck_f * 32767u / 64u);
            else if (vp_duck_f - 64u >= rel) e = 0;
            else { int32_t x = (int32_t)(((vp_duck_f - 64u) << 15) / rel); e = 32767 - ((x * x) >> 15); }
            vp_dk[i] = 32767 - (int32_t)((amt * (uint32_t)e) >> 15);
        }
        ducking = 1;
        if (vp_duck_f - 64u >= rel && vp_duck_f > 64u) vp_duck_f = 0x7FFFFFFFu;   /* (back up: nothing to do till the next) */
    } else if (vp_duck_f < 0x7FFFFFFFu) vp_duck_f += n;
    for (v = 0; v < ANM_NV; v++) {
        anm_voice_t *x = &vp[v];
        const anm_patch_t *p = &anm_patch[x->track % ANM_TRACKS];
        if (!x->gate && !x->amp)
            continue;                           /* silent: costs nothing */
        active++;
        t = x->track % ANM_TRACKS;
        if (!(used >> t & 1u)) { used |= 1u << t; for (i = 0; i < n; i++) vp_tb[t][i] = 0; }
        if (anm.trk[t].width && !(sided >> t & 1u)) { sided |= 1u << t; for (i = 0; i < n; i++) vp_sb[t][i] = 0; }
        if (x->drum) {                          /* a drum hit: to its end */
            if (!ds_render(&vp_ds[v], vp_tb[t], n, vp_level[t])) { x->amp = 0; x->gate = 0; }
            continue;
        }
        for (i = 0; i < n; i += VP_CHUNK) {
            uint32_t m = n - i < VP_CHUNK ? n - i : VP_CHUNK;
            if (!vp_adsr(&x->amp, &x->stage, x->gate, x->peak, p->a, p->d, p->s, p->r)) break;
            vp_adsr(&x->fenv, &x->fstage, x->gate, 32767, p->fa, p->fd, p->fs, p->fr);
            if (x->inc != x->tinc && x->tinc) {  /* GLIDE: a step of the slide each chunk (its time as an envelope's) */
                uint32_t gi = anm.trk[t].glide;
                int32_t d = (int32_t)(x->tinc - x->inc), st;
                if (!gi) x->inc = x->tinc;
                else {
                    st = (int32_t)(((int64_t)d * ANM_ENV_C[(gi * 100u / 127u) & 127u]) >> 16);
                    if (st == 0 || (d > 0 ? d - st : st - d) < 64) x->inc = x->tinc;
                    else x->inc += (uint32_t)st;
                }
            }
            if (anm.trk[t].drift) {             /* DRIFT: now and then somewhere else to head for, slowly there. Past
                                                 * 100 it wobbles: wider (up to +-35 cents at 127), quicker, a worn
                                                 * tape's or an old synth's */
                uint32_t d = anm.trk[t].drift, wob = d > 100u ? d - 100u : 0u;
                int32_t amp = (int32_t)(wob ? 100u + wob * 12u : d);
                if (!x->dn--) {
                    x->lfsr = x->lfsr * 1664525u + 1013904223u;
                    x->dpt = ((int32_t)(x->lfsr >> 16) - 32768) * amp / 127 * 300 / 128;   /* (+-300 x 256: 8 cents) */
                    x->dct = ((int32_t)(x->lfsr & 0xFFFFu) - 32768) * (int32_t)d / 127 / 16;   /* (+-8 filter steps x 256) */
                    x->dn = wob ? 90u + (x->lfsr >> 24) : 200u + (x->lfsr >> 24) * 2u;   /* (every 0.07 .. 0.25 s; wobbling:
                                                 * 0.03 .. 0.1 s) */
                }
                x->dp += (x->dpt - x->dp) >> (wob ? 6 : 8); x->dc += (x->dct - x->dc) >> 8;
            } else x->dp = x->dc = 0;
            vp_voice(x, p, vp_tb[t] + i, sided >> t & 1u ? vp_sb[t] + i : 0, m);
        }
    }
    for (t = 0; t < ANM_TRACKS; t++) {          /* each track that sounds: panned (a balance: the centre loses nothing) */
        uint32_t pan = vp_pan[t], peak = 0;
        int32_t gl = pan <= 64u ? 128 : (int32_t)(127u - pan) * 2, gr = pan >= 64u ? 128 : (int32_t)pan * 2;
        int32_t *tb = vp_tb[t], *sb = vp_sb[t];
        uint32_t sd = sided >> t & 1u;
        if (!(used >> t & 1u)) {               /* (silent: its INSERT starts afresh) */
            vp_is[t].ic1 = vp_is[t].ic2 = vp_is[t].sc1 = vp_is[t].sc2 = 0; vp_is[t].env = 0; vp_ins_gr[t] = 4096;
            continue;
        }
        if (anm_patch[t].engine == ENG_DRUM) vp_drum_filter(t, tb, n);
        if (vp_ins[t][INS_BITS] | vp_ins[t][INS_RATE] | vp_ins[t][INS_COMP] || vp_ins[t][INS_FLT] != 64u)
            vp_insert(t, tb, sd ? sb : 0, n);
        if (ducking && anm_patch[t].engine != ENG_DRUM) {   /* (DUCKING: this track down, its sends too) */
            for (i = 0; i < n; i++) tb[i] = (tb[i] * vp_dk[i]) >> 15;
            if (sd) for (i = 0; i < n; i++) sb[i] = (sb[i] * vp_dk[i]) >> 15;
        }
        if (sd) for (i = 0; i < n; i++) {       /* (WIDTH: the side, to the left and from the right) */
            int32_t z = sb[i];
            out[2u * i] += (z * gl) >> 7;
            out[2u * i + 1u] -= (z * gr) >> 7;
        }
        for (i = 0; i < n; i++) {
            int32_t y = tb[i];
            out[2u * i] += (y * gl) >> 7;
            out[2u * i + 1u] += (y * gr) >> 7;
            if ((uint32_t)(y < 0 ? -y : y) > peak) peak = (uint32_t)(y < 0 ? -y : y);
        }
        if (peak > vp_meter[t]) vp_meter[t] = peak;
    }
    for (t = 0; t < ANM_TRACKS; t++)            /* (a silent track's buffer: zeros, for the sends' one pass) */
        if (!(used >> t & 1u) && vp_tb_dirty >> t & 1u) { for (i = 0; i < n; i++) vp_tb[t][i] = 0; }
    vp_tb_dirty = used;
    fx_sends(vp_tb, used, n);
    fx_render(out, n);                          /* the effects, once for all the tracks: their returns into the output */
    vp_active = active;
    vp_frames += n;
}
