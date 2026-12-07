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

enum { ANM_MODE_STEP, ANM_MODE_TURING, ANM_MODE_CHORD, ANM_MODE_ATLAS, ANM_NMODE };   /* (ARP, EUCLID, MARKOV, ANSWER to come) */

/* the drums (a track whose sound is the DRUM engine): a scale degree is one of the 16 sounds, as the white keys from F3
 * lay them out (SLOOP's): KICK, KICK 2, SNARE, CLAP, HAT, OPEN HAT, PEDAL, RIM, SNARE 2, LOW TOM, HI TOM, CRASH, RIDE,
 * SHAKER, CONGA, COWBELL; their notes F3 .. G5 */
static const uint8_t ANM_DRUM_NOTE[16] = {53, 55, 57, 59, 60, 62, 64, 65, 67, 69, 71, 72, 74, 76, 77, 79};
enum { ANM_DR_KICK = 0, ANM_DR_SNARE = 2, ANM_DR_CLAP = 3, ANM_DR_HAT = 4, ANM_DR_OHAT = 5, ANM_DR_RIM = 7,
       ANM_DR_LTOM = 9, ANM_DR_HTOM = 10, ANM_DR_RIDE = 12 };
static uint32_t anm_drum_lane(uint32_t note)    /* a note -> its sound: F3..G5 the keys (a black key: the white on its
                                                 * left), a few General MIDI notes, the rest round the 16 */
{
    static const int8_t GM[47] = {   /* 35 .. 81 */
        1, 0, 7, 2, 3, 8, 9, 4, 9, 6, 10, 5, 10, 10, 11, 10, 12, 11, 12, 15, 15, 11, 15, 12, 14, 14, 14, 14, 14, 15, 15,
        15, 15, 15, 13, 13, 15, 15, 15, 13, 13, 13, 13, 13, 13, 13, 13};
    if (note >= 53u && note <= 79u) {
        uint32_t i = note - 53u, w = 0, j;
        if (0x54Au >> (note % 12u) & 1u) i--;   /* (a black key: the white on its left) */
        for (j = 0; j < i; j++) if (!(0x54Au >> ((53u + j) % 12u) & 1u)) w++;
        return w > 15u ? 15u : w;
    }
    if (note >= 35u && note <= 81u) return (uint32_t)GM[note - 35u];
    return note % 16u;
}

/* ATLAS, after Tessera's (itself after Mutable Instruments' Grids, Emilie Gillet): a map of 3 x 3 drum patterns, each
 * step of each part an intensity; X and Y pick a point between them, DENS how much of it plays: a part hits where the
 * intensity there is over 255 - DENS. KICK, SNARE, HAT; a fourth part, TOMS, plays the kick's and the snare's near
 * misses (the fills follow the groove). The patterns are Anemoia's own (one digit a step, 0..9) */
enum { ANM_AT_KICK, ANM_AT_SNARE, ANM_AT_HAT, ANM_AT_NPART };

/* CHORD, after Tessera's: a progression of chords drawn from the scale (PROG), each BARS long, struck as HIT says;
 * what a chord is (CHRD) and how it is spread (VOIC) belong to the song (SEL 2/2), for every CHORD track */
enum { ANM_PROG_POP, ANM_PROG_50S, ANM_PROG_251, ANM_PROG_CIRCLE, ANM_PROG_TWO, ANM_PROG_DRONE, ANM_PROG_WALK, ANM_NPROG };
enum { ANM_HIT_HOLD, ANM_HIT_BEAT, ANM_HIT_STEP, ANM_HIT_OFFBEAT, ANM_NHIT };
enum { ANM_CHRD_DIA3, ANM_CHRD_DIA7, ANM_CHRD_MAJ, ANM_CHRD_MIN, ANM_CHRD_DOM7, ANM_CHRD_MAJ7, ANM_CHRD_MIN7, ANM_CHRD_SUS4,
       ANM_CHRD_POW, ANM_NCHRD };
enum { ANM_VOIC_CLOSE, ANM_VOIC_OPEN, ANM_VOIC_INV1, ANM_VOIC_INV2, ANM_VOIC_OCT, ANM_NVOIC };
#define ANM_CHORD_MAX 5u                        /* notes a chord at most (a 7th and +OCT) */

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
    uint16_t reg;                               /* the register (WALK draws its chords from it too) */
    uint8_t prog, bars, hit;                    /* CHORD: ANM_PROG_..., 0..3 = 1/2, 1, 2, 4 bars a chord, ANM_HIT_... */
    uint8_t ax, ay, adens;                      /* ATLAS: the point on the map (0..127 each), the density */
    uint8_t arand;                              /* ATLAS: RANDOM, 0..127: how far each step's intensity is pushed about,
                                                 * anew each time round (0: the map as it is) */
    uint8_t drum;                               /* 1: the track's sound is the DRUM engine (kept so by the firmware) */
} anm_track_t;

typedef struct {
    uint8_t swing;                              /* 0..127: every second step late by up to half a step (50 % .. 75 %) */
    uint8_t solo;                               /* bit t: track t soloed (any set: only those play) */
    uint8_t root;                               /* 0..11: C .. B */
    uint8_t scale;                              /* ANM_SCALE_... */
    uint8_t chrd, voic;                         /* CHORD tracks: the chord's kind (ANM_CHRD_...), its voicing (ANM_VOIC_...) */
    anm_track_t trk[ANM_TRACKS];
} anm_song_t;

/* what the sequencer is playing, per track (read by the screen: a 32-bit store each, safe to read) */
typedef struct {
    volatile uint32_t pos;                      /* the step now, 0..len-1 */
    uint32_t rng;                               /* the generators' dice (xorshift: the same seed, the same music) */
    uint8_t gen_on[ANM_STEPS];                  /* what a generator played at each step, the last time round (the */
    int8_t gen_deg[ANM_STEPS];                  /* screen draws it) */
    uint32_t gate_left;                         /* ticks until the held notes end, 0 = none held */
    uint8_t held[ANM_CHORD_MAX], nheld;         /* the notes held (one, or a chord's) */
    uint8_t chord;                              /* CHORD: which chord of the progression sounds (the screen shows it) */
    uint8_t skip;                               /* REC: step skip-1 was just played by hand: not again this time round */
} anm_play_t;

static anm_song_t anm;
static anm_play_t anm_pl[ANM_TRACKS];
static const char *const ANM_MODE_NAME[ANM_NMODE] = {"STEP", "TURING", "CHORDS", "ATLAS"};
static const char ANM_ATLAS_MAP[9][ANM_AT_NPART][17] = {   /* [y * 3 + x]: x from straight to broken, y from sparse to busy */
    {"9000000090000000", "0000000000000000", "0090009000900090"},   /* (0,0) a pulse */
    {"9000000030500000", "0000000090000000", "7050705070507050"},   /* (1,0) half time */
    {"9000003000900000", "0000900000005000", "5030503050305030"},   /* (2,0) dub */
    {"9000900090009000", "0000900000009000", "3090309030903090"},   /* (0,1) house */
    {"9000005090300000", "0000900000009003", "9070907090709070"},   /* (1,1) boom bap */
    {"9030000090300500", "0000903000009030", "9595959595959595"},   /* (2,1) breakbeat */
    {"9000900090009050", "0030903000309030", "9799979997999799"},   /* (0,2) techno */
    {"9000000000903000", "0000900300009000", "9797979797979797"},   /* (1,2) drum & bass */
    {"9050030090500300", "0090900309009090", "9959959959959959"},   /* (2,2) jungle */
};
static const uint8_t ANM_AT_LANE[ANM_AT_NPART] = {ANM_DR_KICK, ANM_DR_SNARE, ANM_DR_HAT};
/* the intensity (0..255) of part p at step i, at the point x, y (0..127): between the four patterns around it */
static uint32_t anm_atlas_level(uint32_t x, uint32_t y, uint32_t p, uint32_t i)
{
    uint32_t xs = x * 2u, ys = y * 2u, cx = xs / 128u, cy = ys / 128u, fx, fy, a, b, c, d;
    if (cx > 1u) cx = 1u;
    if (cy > 1u) cy = 1u;
    fx = xs - cx * 128u; fy = ys - cy * 128u;   /* 0..127 between the two (127: the far one, almost) */
    if (fx > 127u) fx = 127u;
    if (fy > 127u) fy = 127u;
    i %= 16u;
#define ANM_AT(xx, yy) ((uint32_t)(ANM_ATLAS_MAP[(yy) * 3u + (xx)][p][i] - '0') * 255u / 9u)
    a = ANM_AT(cx, cy); b = ANM_AT(cx + 1u, cy); c = ANM_AT(cx, cy + 1u); d = ANM_AT(cx + 1u, cy + 1u);
#undef ANM_AT
    a = (a * (127u - fx) + b * fx) / 127u;
    c = (c * (127u - fx) + d * fx) / 127u;
    return (a * (127u - fy) + c * fy) / 127u;
}
static const char *const ANM_PROG_NAME[ANM_NPROG] = {"POP", "50S", "2-5-1", "CIRCLE", "TWO", "DRONE", "WALK"};
static const uint8_t ANM_PROG_LEN[ANM_NPROG] = {4, 4, 4, 8, 2, 1, 4};
static const int8_t ANM_PROG_DEG[ANM_NPROG][8] = {   /* scale degrees, 0 = I (WALK: drawn from the register) */
    {0, 4, 5, 3}, {0, 5, 3, 4}, {1, 4, 0, 0}, {0, 3, 6, 2, 5, 1, 4, 0}, {0, 3}, {0}, {0}};
static const char *const ANM_PROG_ROMAN[ANM_NPROG] = {"I V vi IV", "I vi IV V", "ii V I I", "I IV vii iii vi ii V I", "I IV",
                                                       "I", "FROM THE SEED"};
static const uint16_t ANM_BARS_TICKS[4] = {48, 96, 192, 384};   /* (a bar: 4 quarters of 24) */
static const char *const ANM_BARS_NAME[4] = {"1/2", "1", "2", "4"};
static const char *const ANM_HIT_NAME[ANM_NHIT] = {"HOLD", "BEAT", "STEP", "OFFBEAT"};
static const char *const ANM_CHRD_NAME[ANM_NCHRD] = {"DIA3", "DIA7", "MAJ", "MIN", "DOM7", "MAJ7", "MIN7", "SUS4", "POW"};
static const char *const ANM_VOIC_NAME[ANM_NVOIC] = {"CLOSE", "OPEN", "INV1", "INV2", "+OCT"};
static const int8_t ANM_CHRD_ST[ANM_NCHRD][4] = {   /* the fixed kinds, semitones over the root (-1: none) */
    {-1, -1, -1, -1}, {-1, -1, -1, -1}, {0, 4, 7, -1}, {0, 3, 7, -1}, {0, 4, 7, 10}, {0, 4, 7, 11}, {0, 3, 7, 10}, {0, 5, 7, -1},
    {0, 7, 12, -1}};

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
    if (anm.trk[t % ANM_TRACKS].drum) return ANM_DRUM_NOTE[(uint32_t)deg & 15u];   /* (a drum track: its 16 sounds) */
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
    if (anm.trk[t % ANM_TRACKS].drum) return (int32_t)anm_drum_lane(note);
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

/* CHORD: the degree of chord i of track t's progression */
static int32_t anm_prog_deg(uint32_t t, uint32_t i)
{
    const anm_track_t *k = &anm.trk[t % ANM_TRACKS];
    uint32_t p = k->prog < ANM_NPROG ? k->prog : 0u, n = ANM_PROG_LEN[p];
    i %= n;
    if (p == ANM_PROG_WALK) {                   /* four chords from the register: the first on I, then where it says */
        uint32_t h = (uint32_t)k->reg * 2654435761u >> (8u * i);
        return i ? (int32_t)(h % 7u) : 0;
    }
    return ANM_PROG_DEG[p][i];
}
/* the notes of the chord on degree deg for track t (CHRD, VOIC), lowest first; how many */
static uint32_t anm_chord_notes(uint32_t t, int32_t deg, uint8_t *out)
{
    uint32_t c = anm.chrd < ANM_NCHRD ? anm.chrd : 0u, n = 0, i, j;
    int32_t nt[ANM_CHORD_MAX + 1];
    uint32_t root = anm_note(t, deg);
    if (c == ANM_CHRD_DIA3 || c == ANM_CHRD_DIA7) {   /* stacked thirds of the scale (a 5-note scale: its own steps) */
        uint32_t m = c == ANM_CHRD_DIA7 ? 4u : 3u;
        for (i = 0; i < m; i++) nt[n++] = (int32_t)anm_note(t, deg + 2 * (int32_t)i);
    } else
        for (i = 0; i < 4u && ANM_CHRD_ST[c][i] >= 0; i++) nt[n++] = (int32_t)root + ANM_CHRD_ST[c][i];
    switch (anm.voic) {
    case ANM_VOIC_OPEN: if (n >= 3u) nt[1] += 12; break;   /* the third up an octave: wider */
    case ANM_VOIC_INV1: nt[0] += 12; break;
    case ANM_VOIC_INV2: nt[0] += 12; if (n >= 3u) nt[1] += 12; break;
    case ANM_VOIC_OCT: nt[n] = nt[0] + 12; n++; break;
    default: break;
    }
    for (i = 1; i < n; i++)                     /* lowest first (an insertion: five at most) */
        for (j = i; j > 0 && nt[j] < nt[j - 1]; j--) { int32_t x = nt[j]; nt[j] = nt[j - 1]; nt[j - 1] = x; }
    for (i = 0, j = 0; i < n && j < ANM_CHORD_MAX; i++) {
        int32_t v = nt[i] < 0 ? 0 : nt[i] > 127 ? 127 : nt[i];
        if (j && out[j - 1] == (uint8_t)v) continue;   /* (no note twice) */
        out[j++] = (uint8_t)v;
    }
    return j;
}

static void anm_release(uint32_t t)
{
    uint32_t i;
    if (anm_pl[t].gate_left) {
        anm_pl[t].gate_left = 0;
        for (i = 0; i < anm_pl[t].nheld; i++) ANM_NOTE_OFF(t, anm_pl[t].held[i]);
        anm_pl[t].nheld = 0;
    }
}

static uint32_t anm_dice(uint32_t t);
/* ATLAS, one step: each part that hits there, the toms where the kick or the snare only just miss */
static void anm_atlas_step(uint32_t t, uint32_t n)
{
    anm_track_t *k = &anm.trk[t];
    uint32_t len = anm_len(t), pos = n % len, thr = 255u - (uint32_t)k->adens * 2u, p, near = 0, i;
    uint8_t vel[ANM_CHORD_MAX];
    anm_pl[t].pos = pos;
    anm_pl[t].gen_on[pos] = 0;
    if (k->mute || (anm.solo && !(anm.solo >> t & 1u)))
        return;
    anm_release(t);
    for (p = 0; p < ANM_AT_NPART; p++) {
        uint32_t lv = anm_atlas_level(k->ax, k->ay, p, pos);
        if (k->arand) {                         /* RANDOM: up to +-128 on the intensity, a new throw each step */
            int32_t r = (int32_t)lv + ((int32_t)(anm_dice(t) >> 7) - 128) * k->arand / 127;
            lv = r < 0 ? 0u : r > 255 ? 255u : (uint32_t)r;
        }
        if (lv > thr && lv) {
            vel[anm_pl[t].nheld] = (uint8_t)(60u + lv * 67u / 255u);   /* (the accent: how strong the map is there) */
            anm_pl[t].held[anm_pl[t].nheld++] = (uint8_t)anm_note(t, ANM_AT_LANE[p]);
            anm_pl[t].gen_on[pos] = 1; anm_pl[t].gen_deg[pos] = (int8_t)p;
        } else if (p < ANM_AT_HAT && lv + 70u > thr && lv > 60u && k->adens > 40u) near = 1;
    }
    if (near) { vel[anm_pl[t].nheld] = 80; anm_pl[t].held[anm_pl[t].nheld++] = (uint8_t)anm_note(t, pos & 2u ? ANM_DR_HTOM : ANM_DR_LTOM); }
    if (!anm_pl[t].nheld) return;
    if (pos & 1u && anm.swing) {                /* (the swing, as the steps have it) */
        uint32_t q8 = (uint32_t)anm.swing * (k->div ? k->div : 6u) * 128u / 127u;
        anm_pl[t].gate_left = 1u + ((q8 + 255u) >> 8);
        for (i = 0; i < anm_pl[t].nheld; i++) ANM_NOTE_ON_LATER(t, anm_pl[t].held[i], vel[i], q8);
        return;
    }
    anm_pl[t].gate_left = 1;
    for (i = 0; i < anm_pl[t].nheld; i++) ANM_NOTE_ON(t, anm_pl[t].held[i], vel[i]);
}

/* CHORD, one tick: a new chord every BARS; struck as HIT says (STEP: on the track's steps that are on, or every step
 * when none is) */
static void anm_chord_tick(uint32_t t, uint32_t tick)
{
    anm_track_t *k = &anm.trk[t];
    uint32_t div = k->div ? k->div : 6u, len = anm_len(t), bt = ANM_BARS_TICKS[k->bars & 3u], strike = 0, gate = 1, vel = 90, i;
    uint32_t hit = k->hit < ANM_NHIT ? k->hit : 0u;
    anm_pl[t].chord = (uint8_t)(tick / bt % ANM_PROG_LEN[k->prog < ANM_NPROG ? k->prog : 0u]);
    if (tick % div == 0u) {                     /* the steps go on (the screen; STEP's rhythm) */
        anm_pl[t].pos = tick / div % len;
        anm_pl[t].gen_on[anm_pl[t].pos] = 0;
    }
    switch (hit) {
    case ANM_HIT_HOLD: strike = tick % bt == 0u; gate = bt - 2u; vel = 85; break;
    case ANM_HIT_BEAT: strike = tick % 24u == 0u; gate = 18; vel = tick % 96u ? 75u : 95u; break;
    case ANM_HIT_OFFBEAT: strike = tick % 24u == 12u; gate = 5; vel = 90; break;
    default:
        if (tick % div == 0u) {
            uint32_t any = 0;
            const anm_step_t *s = &k->step[anm_pl[t].pos];
            for (i = 0; i < len; i++) any |= k->step[i].on;
            strike = any ? s->on : 1u;
            gate = any && s->gate ? s->gate : div / 2u ? div / 2u : 1u;
            vel = any && s->vel ? s->vel : 85u;
        }
    }
    if (!strike || k->mute || (anm.solo && !(anm.solo >> t & 1u)))
        return;
    anm_release(t);
    anm_pl[t].nheld = (uint8_t)anm_chord_notes(t, anm_prog_deg(t, anm_pl[t].chord), anm_pl[t].held);
    anm_pl[t].gen_on[anm_pl[t].pos] = 1; anm_pl[t].gen_deg[anm_pl[t].pos] = (int8_t)anm_prog_deg(t, anm_pl[t].chord);
    anm_pl[t].gate_left = gate ? gate : 1u;
    for (i = 0; i < anm_pl[t].nheld; i++) ANM_NOTE_ON(t, anm_pl[t].held[i], vel);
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
        if (anm_pl[t].gate_left == 1u) anm_release(t);   /* (the held note, or chord, ends) */
        else if (anm_pl[t].gate_left) anm_pl[t].gate_left--;
        if (k->mode == ANM_MODE_CHORD) { anm_chord_tick(t, tick); continue; }
        if (k->mode == ANM_MODE_ATLAS) { if (tick % div == 0u) anm_atlas_step(t, tick / div); continue; }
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
            anm_pl[t].held[0] = (uint8_t)anm_note(t, deg); anm_pl[t].nheld = 1;
            if (pos & 1u && anm.swing) {        /* the swing: the second step of each pair, late by a part of a step */
                uint32_t q8 = (uint32_t)anm.swing * div * 128u / 127u;   /* (ticks, Q8: at most half a step) */
                anm_pl[t].gate_left = gate + ((q8 + 255u) >> 8);   /* (it ends as late as it starts) */
                ANM_NOTE_ON_LATER(t, anm_pl[t].held[0], vel, q8);
            } else {
                anm_pl[t].gate_left = gate;
                ANM_NOTE_ON(t, anm_pl[t].held[0], vel);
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
        k->prog = ANM_PROG_POP; k->bars = 1; k->hit = ANM_HIT_HOLD;
        k->ax = 64; k->ay = 64; k->adens = 70; k->arand = 0; k->drum = 0;
        for (i = 0; i < ANM_STEPS; i++) k->step[i].on = 0;
        anm_pl[t].pos = 0; anm_pl[t].gate_left = 0;
    }
    anm.root = 9; anm.scale = ANM_SCALE_MINOR;  /* A minor */
    anm.solo = 0; anm.swing = 0; anm.chrd = ANM_CHRD_DIA3; anm.voic = ANM_VOIC_CLOSE;
    anm.trk[0].oct = -1;                        /* bass */
    anm.trk[1].oct = 0;                         /* lead */
    anm.trk[2].oct = 1;
    anm.trk[2].mode = ANM_MODE_ATLAS; anm.trk[2].drum = 1;   /* the drums: ATLAS on the 808 (anm_voice.h) */
    anm.trk[2].ax = 64; anm.trk[2].ay = 56; anm.trk[2].adens = 66;
    anm.trk[3].oct = -1;                        /* a slow line */
    for (i = 0; i < 16u; i++) {
        if (BASS[i] >= 0) anm_set_step(0, i, BASS[i], 110, 5);
        if (LEAD[i] >= 0) anm_set_step(1, i, LEAD[i], 90, 4);
        if (i % 4u == 2u) anm_set_step(2, i, 7, 60, 1);
    }
    anm_set_step(3, 0, 0, 80, 20); anm_set_step(3, 4, 2, 70, 20); anm_set_step(3, 8, 4, 75, 20); anm_set_step(3, 12, 3, 70, 20);
}
