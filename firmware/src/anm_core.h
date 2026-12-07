/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia: the brain. Four tracks, a shared scale, the step sequencer (the generators come next).
 *
 * Portable C, integers only, no platform: the same file runs in the firmware, in the host simulator and in
 * tests/core_test.c. It knows nothing of sound or the screen: it only sends events.
 *
 * Before including it, define:
 *   ANM_NOTE_ON(track, note, vel)   a note starts (MIDI note 0..127, velocity 1..127)
 *   ANM_NOTE_OFF(track, note)       that note ends
 *   ANM_NOTE_ON_LATER(t, note, vel, q8)  (optional) the same, q8 / 256 ticks later: the swing (the firmware plays it
 *                                   on its sample; without it the note starts on the tick)
 * Then:
 *   anm_init()          defaults (a demo pattern on each track)
 *   anm_tick(tick)      24 times a quarter while the transport runs (tick 0 = the downbeat): in the firmware the
 *                       clock's CLOCK_TICK, in the audio interrupt, so the steps land on the sample
 *   anm_stop()          the transport stopped: every note the sequencer holds ends
 *   anm_note(t, deg)    the MIDI note of scale degree deg on track t (the keyboard and the generators use it too)
 *
 * TURING: a looping shift register that locks or drifts (after Music Thing's Turing Machine, and Tessera's).
 * The step sequencer: each track has up to ANM_STEPS steps; a step is on or off and carries a scale degree, a
 * velocity and a gate length in ticks. Steps are placed by the tick itself (step = tick / div % len), so every track
 * finds its place again from any tick: a start is always in time, and nothing drifts. */
#pragma once
#include <stdint.h>
#ifndef ANM_NOTE_ON_LATER
#define ANM_NOTE_ON_LATER(t, note, vel, q8) ((void)(q8), ANM_NOTE_ON((t), (note), (vel)))
#endif

#define ANM_TRACKS 4u
#define ANM_STEPS 64u                           /* a STEP track: 4, 8, 16, 32 or 64 steps */
#define ANM_TURING_MAX 16u                      /* TURING: a register of at most 16 bits */
#define ANM_PPQN 24u

enum { ANM_MODE_STEP, ANM_MODE_TURING, ANM_NMODE };   /* (ARP, EUCLID, MARKOV, ATLAS, ANSWER, CHORD to come) */

typedef struct {
    uint8_t on;                                 /* 1: plays */
    int8_t deg;                                 /* scale degree, 0 = the root (negative: below) */
    uint8_t vel;                                /* 1..127 */
    uint8_t gate;                               /* ticks the note lasts, 1..96 */
} anm_step_t;

typedef struct {
    uint8_t mode;                               /* ANM_MODE_... */
    uint8_t len;                                /* steps in the loop, 1..ANM_STEPS */
    uint8_t div;                                /* ticks a step: 6 = a 16th, 12 = an 8th, 3 = a 32nd */
    int8_t oct;                                 /* the track's octave: 0 = the root's octave (C4 when root is C) */
    uint8_t mute;
    anm_step_t step[ANM_STEPS];                 /* (kept whatever the mode: back to STEP, they are there) */
    /* TURING: a shift register of len bits that loops; at each step its last bit comes round to the front, flipped
     * with the CHANGE probability (0: the loop is locked, it repeats; 127: a coin each time) */
    uint8_t change;                             /* 0..127 */
    uint8_t range;                              /* 0..127: how many scale degrees the notes span (1 .. 3 octaves of 7) */
    uint8_t density;                            /* 0..127: how many steps play (127: all) */
    uint16_t reg;                               /* the register */
} anm_track_t;

typedef struct {
    uint8_t swing;                              /* 0..127: every second step late by up to half a step (50 % .. 75 %) */
    uint8_t solo;                               /* bit t: track t soloed (any set: only those play) */
    uint8_t root;                               /* 0..11: C .. B */
    uint8_t scale;                              /* ANM_SCALE_... */
    anm_track_t trk[ANM_TRACKS];
} anm_song_t;

/* what the sequencer is playing, per track (read by the screen: a 32-bit store each, safe to read) */
typedef struct {
    volatile uint32_t pos;                      /* the step now, 0..len-1 */
    uint32_t rng;                               /* the generators' dice (xorshift: the same seed, the same music) */
    uint8_t gen_on[ANM_STEPS];                  /* what a generator played at each step, the last time round (the */
    int8_t gen_deg[ANM_STEPS];                  /* screen draws it) */
    uint32_t gate_left;                         /* ticks until the held note ends, 0 = none held */
    uint8_t held;                               /* the note held */
    uint8_t skip;                               /* REC: step skip-1 was just played by hand: not again this time round */
} anm_play_t;

static anm_song_t anm;
static anm_play_t anm_pl[ANM_TRACKS];
static const char *const ANM_MODE_NAME[ANM_NMODE] = {"STEP", "TURING"};

/* ---- scales: the semitones of each degree in one octave */
enum { ANM_SCALE_MAJOR, ANM_SCALE_MINOR, ANM_SCALE_DORIAN, ANM_SCALE_PENTA_MIN, ANM_SCALE_PENTA_MAJ,
       ANM_SCALE_CHROMATIC, ANM_NSCALE };
static const uint8_t ANM_SCALE_N[ANM_NSCALE] = {7, 7, 7, 5, 5, 12};
static const uint8_t ANM_SCALE_ST[ANM_NSCALE][12] = {
    {0, 2, 4, 5, 7, 9, 11},
    {0, 2, 3, 5, 7, 8, 10},
    {0, 2, 3, 5, 7, 9, 10},
    {0, 3, 5, 7, 10},
    {0, 2, 4, 7, 9},
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11},
};
static const char *const ANM_SCALE_NAME[ANM_NSCALE] = {"MAJOR", "MINOR", "DORIAN", "PENTA-", "PENTA+", "CHROMA"};
static const char *const ANM_SCALE_LONG[ANM_NSCALE] = {"MAJOR", "MINOR", "DORIAN", "MINOR PENTATONIC", "MAJOR PENTATONIC",
                                                       "CHROMATIC"};

static uint32_t anm_note(uint32_t t, int32_t deg)
{
    uint32_t sc = anm.scale < ANM_NSCALE ? anm.scale : 0u, n = ANM_SCALE_N[sc];
    int32_t o = 0, note;
    while (deg < 0) { deg += (int32_t)n; o--; }  /* (no division of negatives: their rounding is a trap) */
    o += deg / (int32_t)n;
    note = 60 + (int32_t)(anm.root % 12u) + 12 * (o + anm.trk[t % ANM_TRACKS].oct) + ANM_SCALE_ST[sc][deg % (int32_t)n];
    return note < 0 ? 0u : note > 127 ? 127u : (uint32_t)note;
}

/* the other way round (REC): the scale degree of a note on track t; a note between two of the scale's takes the one
 * under it */
static int32_t anm_deg_of(uint32_t t, uint32_t note)
{
    uint32_t sc = anm.scale < ANM_NSCALE ? anm.scale : 0u, n = ANM_SCALE_N[sc], i = 0;
    int32_t d = (int32_t)note - (60 + (int32_t)(anm.root % 12u) + 12 * anm.trk[t % ANM_TRACKS].oct), o = 0;
    while (d < 0) { d += 12; o--; }
    o += d / 12; d %= 12;
    while (i + 1u < n && ANM_SCALE_ST[sc][i + 1u] <= d) i++;
    return o * (int32_t)n + (int32_t)i;
}

/* the steps track t loops over: its length, TURING's at most 16 */
static uint32_t anm_len(uint32_t t)
{
    const anm_track_t *k = &anm.trk[t % ANM_TRACKS];
    uint32_t len = k->len ? k->len : 1u, cap = k->mode == ANM_MODE_TURING ? ANM_TURING_MAX : ANM_STEPS;
    return len > cap ? cap : len;
}

static void anm_release(uint32_t t)
{
    if (anm_pl[t].gate_left) {
        anm_pl[t].gate_left = 0;
        ANM_NOTE_OFF(t, anm_pl[t].held);
    }
}

static uint32_t anm_dice(uint32_t t)           /* 0 .. 32767 */
{
    uint32_t r = anm_pl[t].rng ? anm_pl[t].rng : 0x9E3779B9u + t;
    r ^= r << 13; r ^= r >> 17; r ^= r << 5;
    anm_pl[t].rng = r;
    return r >> 17;
}

/* TURING, one step: the register turns by one (its last bit to the front, maybe flipped); eight of its bits make the
 * note (spread over RANGE degrees), the same eight, swapped round, say whether the step plays (under DENSITY) */
static int anm_turing(uint32_t t, uint32_t len, int32_t *deg, uint32_t *vel)
{
    anm_track_t *k = &anm.trk[t];
    uint32_t mask = (1u << len) - 1u, r = k->reg & mask, top = r >> (len - 1u) & 1u, v = 0, b, g, span;
    if (anm_dice(t) < (uint32_t)k->change * 16384u / 127u) top ^= 1u;   /* (127: one chance in two: a coin) */
    r = ((r << 1) | top) & mask;
    k->reg = (uint16_t)r;
    for (b = 0; b < 8u; b++) v |= (r >> (b % len) & 1u) << b;   /* (a short loop repeats its bits) */
    g = (v >> 4 | v << 4) & 0xFFu;
    span = 1u + (uint32_t)k->range * 20u / 127u;
    *deg = (int32_t)(v * span >> 8);
    *vel = 70u + (v >> 6) * 15u;                /* (an accent from the top bits) */
    return g < (uint32_t)k->density * 2u + 2u;
}

static void anm_tick(uint32_t tick)
{
    uint32_t t;
    for (t = 0; t < ANM_TRACKS; t++) {
        anm_track_t *k = &anm.trk[t];
        uint32_t div = k->div ? k->div : 6u, len = anm_len(t);
        if (anm_pl[t].gate_left && !--anm_pl[t].gate_left)
            ANM_NOTE_OFF(t, anm_pl[t].held);
        if (tick % div)
            continue;
        anm_pl[t].pos = tick / div % len;
        {
            uint32_t pos = anm_pl[t].pos, vel, gate, on;
            int32_t deg;
            if (k->mode == ANM_MODE_TURING) {
                on = (uint32_t)anm_turing(t, len, &deg, &vel);
                gate = div / 2u ? div / 2u : 1u;
                anm_pl[t].gen_on[pos] = (uint8_t)on; anm_pl[t].gen_deg[pos] = (int8_t)deg;
            } else {
                const anm_step_t *s = &k->step[pos];
                if (anm_pl[t].skip == pos + 1u) { anm_pl[t].skip = 0; continue; }   /* (played by hand a moment ago) */
                on = s->on; deg = s->deg; vel = s->vel ? s->vel : 100u; gate = s->gate ? s->gate : 1u;
            }
            if (!on || k->mute || (anm.solo && !(anm.solo >> t & 1u)))   /* (muted, or another soloed) */
                continue;
            anm_release(t);                     /* (a mono track: the step before ends here at the latest) */
            anm_pl[t].held = (uint8_t)anm_note(t, deg);
            if (pos & 1u && anm.swing) {        /* the swing: the second step of each pair, late by a part of a step */
                uint32_t q8 = (uint32_t)anm.swing * div * 128u / 127u;   /* (ticks, Q8: at most half a step) */
                anm_pl[t].gate_left = gate + ((q8 + 255u) >> 8);   /* (it ends as late as it starts) */
                ANM_NOTE_ON_LATER(t, anm_pl[t].held, vel, q8);
            } else {
                anm_pl[t].gate_left = gate;
                ANM_NOTE_ON(t, anm_pl[t].held, vel);
            }
        }
    }
}

static void anm_stop(void)
{
    uint32_t t;
    for (t = 0; t < ANM_TRACKS; t++) {
        anm_release(t);
        anm_pl[t].pos = 0;
    }
}

static void anm_set_step(uint32_t t, uint32_t i, int32_t deg, uint32_t vel, uint32_t gate)
{
    anm_step_t *s = &anm.trk[t].step[i];
    s->on = 1; s->deg = (int8_t)deg; s->vel = (uint8_t)vel; s->gate = (uint8_t)gate;
}

static void anm_init(void)
{
    static const int8_t BASS[16] = {0, -1, -1, 0, -1, -1, 0, -1, 3, -1, -1, 2, -1, -1, 4, -1};   /* -1: rest */
    static const int8_t LEAD[16] = {4, -1, 6, 7, -1, 6, 4, -1, 2, -1, 4, -1, 1, 2, -1, -1};
    uint32_t t, i;
    for (t = 0; t < ANM_TRACKS; t++) {
        anm_track_t *k = &anm.trk[t];
        k->mode = ANM_MODE_STEP; k->len = 16; k->div = 6; k->mute = 0;
        k->change = 20; k->range = 50; k->density = 90; k->reg = (uint16_t)(0xB5A3u >> t);
        for (i = 0; i < ANM_STEPS; i++) k->step[i].on = 0;
        anm_pl[t].pos = 0; anm_pl[t].gate_left = 0;
    }
    anm.root = 9; anm.scale = ANM_SCALE_MINOR;  /* A minor */
    anm.solo = 0; anm.swing = 0;
    anm.trk[0].oct = -1;                        /* bass */
    anm.trk[1].oct = 0;                         /* lead */
    anm.trk[2].oct = 1;                         /* ticks, high and short */
    anm.trk[3].oct = -1;                        /* a slow line */
    for (i = 0; i < 16u; i++) {
        if (BASS[i] >= 0) anm_set_step(0, i, BASS[i], 110, 5);
        if (LEAD[i] >= 0) anm_set_step(1, i, LEAD[i], 90, 4);
        if (i % 4u == 2u) anm_set_step(2, i, 7, 60, 1);
    }
    anm_set_step(3, 0, 0, 80, 20); anm_set_step(3, 4, 2, 70, 20); anm_set_step(3, 8, 4, 75, 20); anm_set_step(3, 12, 3, 70, 20);
}
