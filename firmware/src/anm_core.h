/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia: the brain. Four tracks, a shared scale, the step sequencer (the generators come next).
 *
 * Portable C, integers only, no platform: the same file runs in the firmware, in the host simulator and in
 * tests/core_test.c. It knows nothing of sound or the screen: it only sends events.
 *
 * Before including it, define:
 *   ANM_NOTE_ON(track, note, vel)   a note starts (MIDI note 0..127, velocity 1..127)
 *   ANM_NOTE_OFF(track, note)       that note ends
 * Then:
 *   anm_init()          defaults (a demo pattern on each track)
 *   anm_tick(tick)      24 times a quarter while the transport runs (tick 0 = the downbeat): in the firmware the
 *                       clock's CLOCK_TICK, in the audio interrupt, so the steps land on the sample
 *   anm_stop()          the transport stopped: every note the sequencer holds ends
 *   anm_note(t, deg)    the MIDI note of scale degree deg on track t (the keyboard and the generators use it too)
 *
 * The step sequencer: each track has up to ANM_STEPS steps; a step is on or off and carries a scale degree, a
 * velocity and a gate length in ticks. Steps are placed by the tick itself (step = tick / div % len), so every track
 * finds its place again from any tick: a start is always in time, and nothing drifts. */
#pragma once
#include <stdint.h>

#define ANM_TRACKS 4u
#define ANM_STEPS 16u
#define ANM_PPQN 24u

enum { ANM_MODE_STEP = 0 };                     /* (ARP, TURING, EUCLID, MARKOV, ATLAS, ANSWER, CHORD to come) */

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
    anm_step_t step[ANM_STEPS];
} anm_track_t;

typedef struct {
    uint8_t solo;                               /* bit t: track t soloed (any set: only those play) */
    uint8_t root;                               /* 0..11: C .. B */
    uint8_t scale;                              /* ANM_SCALE_... */
    anm_track_t trk[ANM_TRACKS];
} anm_song_t;

/* what the sequencer is playing, per track (read by the screen: a 32-bit store each, safe to read) */
typedef struct {
    volatile uint32_t pos;                      /* the step now, 0..len-1 */
    uint32_t gate_left;                         /* ticks until the held note ends, 0 = none held */
    uint8_t held;                               /* the note held */
} anm_play_t;

static anm_song_t anm;
static anm_play_t anm_pl[ANM_TRACKS];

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

static uint32_t anm_note(uint32_t t, int32_t deg)
{
    uint32_t sc = anm.scale < ANM_NSCALE ? anm.scale : 0u, n = ANM_SCALE_N[sc];
    int32_t o = 0, note;
    while (deg < 0) { deg += (int32_t)n; o--; }  /* (no division of negatives: their rounding is a trap) */
    o += deg / (int32_t)n;
    note = 60 + (int32_t)(anm.root % 12u) + 12 * (o + anm.trk[t % ANM_TRACKS].oct) + ANM_SCALE_ST[sc][deg % (int32_t)n];
    return note < 0 ? 0u : note > 127 ? 127u : (uint32_t)note;
}

static void anm_release(uint32_t t)
{
    if (anm_pl[t].gate_left) {
        anm_pl[t].gate_left = 0;
        ANM_NOTE_OFF(t, anm_pl[t].held);
    }
}

static void anm_tick(uint32_t tick)
{
    uint32_t t;
    for (t = 0; t < ANM_TRACKS; t++) {
        anm_track_t *k = &anm.trk[t];
        uint32_t div = k->div ? k->div : 6u, len = k->len ? k->len : 1u;
        if (anm_pl[t].gate_left && !--anm_pl[t].gate_left)
            ANM_NOTE_OFF(t, anm_pl[t].held);
        if (tick % div)
            continue;
        if (len > ANM_STEPS) len = ANM_STEPS;
        anm_pl[t].pos = tick / div % len;
        if (k->mode == ANM_MODE_STEP) {
            const anm_step_t *s = &k->step[anm_pl[t].pos];
            if (!s->on || k->mute || (anm.solo && !(anm.solo >> t & 1u)))   /* (muted, or another soloed) */
                continue;
            anm_release(t);                     /* (a mono track: the step before ends here at the latest) */
            anm_pl[t].held = (uint8_t)anm_note(t, s->deg);
            anm_pl[t].gate_left = s->gate ? s->gate : 1u;
            ANM_NOTE_ON(t, anm_pl[t].held, s->vel ? s->vel : 100u);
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
        for (i = 0; i < ANM_STEPS; i++) k->step[i].on = 0;
        anm_pl[t].pos = 0; anm_pl[t].gate_left = 0;
    }
    anm.root = 9; anm.scale = ANM_SCALE_MINOR;  /* A minor */
    anm.solo = 0;
    anm.trk[0].oct = -2;                        /* bass */
    anm.trk[1].oct = 0;                         /* lead */
    anm.trk[2].oct = 1;                         /* ticks, high and short */
    anm.trk[3].oct = -1;                        /* a slow line, 8ths over 12 steps: drifts against the others */
    anm.trk[3].div = 12; anm.trk[3].len = 12;
    for (i = 0; i < 16u; i++) {
        if (BASS[i] >= 0) anm_set_step(0, i, BASS[i], 110, 5);
        if (LEAD[i] >= 0) anm_set_step(1, i, LEAD[i], 90, 4);
        if (i % 4u == 2u) anm_set_step(2, i, 7, 60, 1);
    }
    anm_set_step(3, 0, 0, 80, 20); anm_set_step(3, 3, 2, 70, 20); anm_set_step(3, 6, 4, 75, 20); anm_set_step(3, 9, 3, 70, 20);
}
