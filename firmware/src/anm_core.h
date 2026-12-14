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

enum { ANM_MODE_STEP, ANM_MODE_TURING, ANM_MODE_CHORD, ANM_MODE_ATLAS, ANM_MODE_MARKOV, ANM_MODE_ANSWER, ANM_MODE_BALLS,
       ANM_MODE_EUCLID, ANM_MODE_TREE, ANM_MODE_BLINE, ANM_MODE_CHORD2, ANM_NMODE };
#define ANM_C2_N 16u                            /* CHORD2: its steps at most */
#define ANM_CELL_HIST 8u                        /* TREE: the generations kept (the screen draws them) */
#define ANM_NRULE 9u
static const uint8_t ANM_RULE[ANM_NRULE] = {30, 45, 54, 60, 90, 105, 110, 150, 184};   /* TREE' rules (Wolfram's numbers) */
#define ANM_BALLS_MAX 4u                        /* BALLS: in their box, at most */
#define ANM_BOX (128 << 8)                      /* BALLS: the box's side (Q8) */
#define ANM_BAR 96u                             /* ticks a bar (4 quarters of 24) */
static const uint8_t ANM_EVERY_BARS[6] = {0, 1, 2, 4, 8, 16};   /* EVOLVE's EVERY: OFF, 1 .. 16 bars */
#define ANM_ANS_MAX 16u                         /* ANSWER: the notes of a phrase, at most */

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
       ANM_CHRD_POW, ANM_CHRD_SUS2, ANM_CHRD_DSUS2, ANM_CHRD_DSUS4, ANM_NCHRD };   /* (saved by number: new ones last) */
enum { ANM_VOIC_CLOSE, ANM_VOIC_OPEN, ANM_VOIC_INV1, ANM_VOIC_INV2, ANM_VOIC_OCT, ANM_NVOIC };
#define ANM_CHORD_MAX 5u                        /* notes a chord at most (a 7th and +OCT) */

typedef struct {
    uint8_t on;                                 /* 1: plays */
    int8_t deg;                                 /* scale degree, 0 = the root (negative: below) */
    uint8_t vel;                                /* 1..127 */
    uint8_t gate;                               /* ticks the note lasts, 1..96 */
} anm_step_t;

/* a track's fields as projects up to version 9 kept them (newer ones come after: an old track is the start of a new) */
#define ANM_TRACK_V9_FIELDS \
    uint8_t mode;                               /* ANM_MODE_... */                                                    \
    uint8_t len;                                /* steps in the loop, 1..ANM_STEPS */                                 \
    uint8_t div;                                /* ticks a step: 6 = a 16th, 12 = an 8th, 3 = a 32nd */               \
    int8_t oct;                                 /* the track's octave: 0 = the root's octave (C4 when root is C) */   \
    uint8_t mute;                                                                                                     \
    anm_step_t step[ANM_STEPS];                 /* (kept whatever the mode: back to STEP, they are there) */          \
    /* TURING: a shift register of len bits that loops; at each step its last bit comes round to the front, flipped   \
     * with the CHANGE probability (0: the loop is locked, it repeats; 127: a coin each time) */                      \
    uint8_t change;                             /* 0..127 */                                                          \
    uint8_t range;                              /* 0..127: how many scale degrees the notes span (1 .. 3 octaves of 7) */ \
    uint8_t density;                            /* 0..127: how many steps play (127: all) */                          \
    uint16_t reg;                               /* the register (WALK draws its chords from it too) */                \
    uint8_t prog, bars, hit;                    /* CHORD: ANM_PROG_..., 0..3 = 1/2, 1, 2, 4 bars a chord, ANM_HIT_... */ \
    uint8_t ax, ay, adens;                      /* ATLAS: the point on the map (0..127 each), the density */          \
    uint8_t arand;                              /* ATLAS: RANDOM, 0..127: how far each step's intensity is pushed about, \
                                                 * anew each time round (0: the map as it is) */                      \
    uint8_t mleap, mdens, mspan;                /* MARKOV: how far a step may leap (0..127), how many play, 1..3 octaves */ \
    uint8_t eevery, eamount, egrav;             /* EVOLVE (ARP 2/3): every OFF/1/2/4/8/16 bars (an index), how much   \
                                                 * changes, how often it goes back to what it was (0..127) */         \
    uint8_t alisten, avary, afade;              /* ANSWER: whom it listens to (0 the keys, 1..4 T1..T4), how much each \
                                                 * answer strays (0..127), how many answers to a phrase of the keys */ \
    uint8_t bspeed, bangle, bcount;             /* BALLS (after Tessera's BOUNCE): speed 1..64, angle 0..90 degrees, 1..4 balls */ \
    uint8_t arp, arprate, arpoct, arplatch, prevmode;   /* ARP (ARP 1/3): ANM_ARP_..., a DIV index, 1..3 octaves, latch; \
                                                 * prevmode: the mode ANSWER was switched on from (ARP 3/3) */        \
    uint8_t drum;                               /* 1: the track's sound is the DRUM engine (kept so by the firmware) */ \

#define ANM_TRACK_V10_FIELDS ANM_TRACK_V9_FIELDS uint8_t ehits, erot, enote, crule, cdens, cspan, vmode, glide;
/* what came after 9 (as 13 kept it; the newer after them):
 *   EUCLID: HITS spread as evenly as can be over the track's steps, turned by ROTATE, on one NOTE (a scale degree + 7; a
 *     drum track: its sound). TREE: a row of cells (one a step) that lives by a RULE, a generation each time round;
 *     DENS: how full a new row is sown; SPAN: 1..3 octaves the notes spread over
 *   VOICE (EDIT 4/4): POLY (as the mode has it), MONO (one voice, the last key held sounding), LEGATO (and a note tied
 *     to the last does not start its envelopes again); GLIDE: 0 off, else how long a note slides from the last one
 *   mdrop: MARKOV (SEQ 2/2), how many of the walk's notes are left out, anew each time round (0..127)
 *   WIDTH (EDIT 4/4): a second oscillator a little out of tune, and the notes spread left and right; DRIFT: each voice
 *     wanders a little in pitch and brightness, slowly, as old analogue ones
 *   OVERLAP (SEQ 3/3: TURING, MARKOV, TREE, EUCLID): how many of the notes are held long, sounding on under the next
 *     ones (0: none); HOLD: how long, in steps (2..8; 0 is taken as 4)
 *   ahold: ANSWER (SEQ 2/2), its notes held this many steps (0, 1: one), or till the next one comes
 *   dshift: a drum track (EDIT, OSC), the sounds its generator plays, moved this many along the 16 (-15 .. +15, round):
 *     KICK, SNARE, HAT become toms, rides..
 *   tkm: SEL 3/3, the track's own KEY and MODE: bits 0..3 its key, semitones up from the song's root (0..11, played at
 *     the nearest octave: -5 .. +6), bits 4..7 its scale (0: the song's, else ANM_SCALE_... + 1); 0: as the song
 *   sx: a STEP's chord, up to two more degrees on each step (ANM_SX_NONE: none), recorded from the keys held together */
#define ANM_TRACK_V13_FIELDS ANM_TRACK_V9_FIELDS                                                                       \
    uint8_t ehits, erot, enote, crule, cdens, cspan, vmode, glide, mdrop, width, drift, ovl, ohold, ahold;              \
    int8_t dshift;                                                                                                       \
    uint8_t tkm;                                                                                                         \
    int8_t sx[ANM_STEPS][2];
/* 14: CHORDS (SEL 2/3), the track's own chord kind and voicing, kept as a knob's 0..127 (so AUTOMATION and the LFOs
 * move them as any other): anm_chrd(), anm_voic() read the kind and the voicing from them */
#define ANM_TRACK_V14_FIELDS ANM_TRACK_V13_FIELDS uint8_t chrdv, voicv;
typedef struct {
    ANM_TRACK_V14_FIELDS
    /* 15: ROOT (SEQ 3/3: TURING, MARKOV, TREE), how often a note is pulled to the key's root, the nearest (0: never, as
     * before; 127: on every beat, and often between): anm_rootify() */
    uint8_t rootp;
    /* 15: ANSWER (ARP 4/4): DROP, how many of its notes are left out, anew each round (0..127); OFFSET, the answer moved
     * by so many scale degrees (-14..+14: a 3rd, a 5th, an octave..); DELAY, it starts so many steps after the bar
     * (0..15) */
    uint8_t adrop;
    int8_t aoff;
    uint8_t adel;
    /* 15: BLINE (SEQ): WANDER, how often the bass leaves the note it took for its 3rd or its 5th (0..127) */
    uint8_t bwander;
    /* 16: CHORD2, chords set by hand, a step each: [0] its root, semitones over the track's key + 1 (0: none there, the
     * chord before goes on), [1] its kind (ANM_C2_...), [2] its voicing (ANM_C2V_...), [3] its ROLL (0..127: the notes
     * one after another, up to an 8th apart) */
    uint8_t c2[ANM_C2_N][4];
} anm_track_t;
#define ANM_TRACK_V15_FIELDS ANM_TRACK_V14_FIELDS uint8_t rootp, adrop; int8_t aoff; uint8_t adel, bwander;
typedef struct { ANM_TRACK_V13_FIELDS } anm_track_v13_t;
typedef struct { ANM_TRACK_V14_FIELDS } anm_track_v14_t;
typedef struct { ANM_TRACK_V15_FIELDS } anm_track_v15_t;
#define ANM_SX_NONE (-128)
#define ANM_TRACK_V12_FIELDS ANM_TRACK_V10_FIELDS uint8_t mdrop, width, drift, rsv[5];   /* (ovl, ohold came in the rsv) */
#define ANM_OVL_MAX 3u                          /* OVERLAP: long notes a track holds at once (the oldest ends first) */
static uint32_t anm_seq3_mode(uint32_t m)        /* a mode with a SEQ 3/3: OVERLAP's (TURING..), or ANSWER's (as ARP 4/4) */
{
    return m == ANM_MODE_TURING || m == ANM_MODE_MARKOV || m == ANM_MODE_TREE || m == ANM_MODE_EUCLID || m == ANM_MODE_ANSWER;
}
static uint32_t anm_ovl_mode(uint32_t m)
{
    return m == ANM_MODE_TURING || m == ANM_MODE_MARKOV || m == ANM_MODE_TREE || m == ANM_MODE_EUCLID;
}
enum { ANM_VM_POLY, ANM_VM_MONO, ANM_VM_LEGATO, ANM_NVM };
typedef struct { ANM_TRACK_V9_FIELDS } anm_track_v9_t;
typedef struct { ANM_TRACK_V10_FIELDS } anm_track_v10_t;
typedef struct { ANM_TRACK_V12_FIELDS } anm_track_v12_t;

typedef struct {
    uint8_t swing;                              /* 0..127: every second step late by up to half a step (50 % .. 75 %) */
    uint8_t solo;                               /* bit t: track t soloed (any set: only those play) */
    uint8_t root;                               /* 0..11: C .. B */
    uint8_t scale;                              /* ANM_SCALE_... */
    uint8_t chrd, voic;                         /* CHORD tracks: the chord's kind (ANM_CHRD_...), its voicing (ANM_VOIC_...) */
    anm_track_t trk[ANM_TRACKS];
} anm_song_t;
typedef struct { uint8_t swing, solo, root, scale, chrd, voic; anm_track_v9_t trk[ANM_TRACKS]; } anm_song_v9_t;
typedef struct { uint8_t swing, solo, root, scale, chrd, voic; anm_track_v10_t trk[ANM_TRACKS]; } anm_song_v10_t;
typedef struct { uint8_t swing, solo, root, scale, chrd, voic; anm_track_v12_t trk[ANM_TRACKS]; } anm_song_v12_t;   /* (up to
                                                 * version 9) */

/* what the sequencer is playing, per track (read by the screen: a 32-bit store each, safe to read) */
typedef struct {
    volatile uint32_t pos;                      /* the step now, 0..len-1 */
    uint32_t rng;                               /* the generators' dice (xorshift: the same seed, the same music) */
    uint8_t gen_on[ANM_STEPS];                  /* what a generator played at each step, the last time round (the */
    int8_t gen_deg[ANM_STEPS];                  /* screen draws it) */
    uint32_t gate_left;                         /* ticks until the held notes end, 0 = none held */
    uint8_t held[ANM_CHORD_MAX], nheld;         /* the notes held (one, or a chord's) */
    uint8_t rl_note[ANM_CHORD_MAX], rl_n, rl_i, rl_gap, rl_wait;   /* CHORD2's ROLL: the chord's notes still to come */
    uint8_t c2_vel;
    uint8_t rt_lastm;                           /* BLINE under CHORD2: its last note (MIDI), for a steady line */
    uint8_t chord;                              /* CHORD: which chord of the progression sounds (the screen shows it) */
    uint32_t mk_sig;                            /* MARKOV: the knobs its phrase (gen_on, gen_deg) was walked with */
    /* EVOLVE: where it goes back to (GRAVITY): the track as last set by hand (taken at the first change after an edit) */
    uint8_t evo_dirty, home_x, home_y;
    uint16_t home_reg;
    anm_step_t home[ANM_STEPS];
    /* ANSWER: the phrase it answers (ticks from its start, scale degrees, velocities), its length, where it began, the
     * round; the keys' phrase rounds left (0: it answers the track it listens to, bar after bar) */
    uint16_t ans_pos[ANM_ANS_MAX];
    int8_t ans_deg[ANM_ANS_MAX];
    uint8_t ans_vel[ANM_ANS_MAX], ans_n, ans_round, ans_keys;
    uint32_t ans_len, ans_start;
    /* what this track played in the bar going on, for the tracks that listen to it (ticks into the bar, degrees) */
    uint8_t cap_pos[ANM_ANS_MAX], cap_vel[ANM_ANS_MAX], cap_n;
    /* BALLS: where each ball is, where it goes (Q8 in a box of 128), the knobs they were thrown with; the walls hit last
     * step (bit: 1 bottom, 2 top, 4 left, 8 right: the screen flashes them) */
    int32_t bx[ANM_BALLS_MAX], by[ANM_BALLS_MAX], bvx[ANM_BALLS_MAX], bvy[ANM_BALLS_MAX];
    uint32_t b_sig;
    uint8_t b_hit;
    int8_t cap_deg[ANM_ANS_MAX];
    uint8_t skip;                               /* REC: step skip-1 was just played by hand: not again this time round */
    /* TREE: the row now (64 cells in two words), the generations before it (the screen), how many lived, what it was
     * sown with */
    uint32_t cl[2], c_hist[ANM_CELL_HIST][2], c_gen, c_sig;
    /* OVERLAP: the long notes sounding, ticks left each (the oldest first) */
    uint8_t ov_note[ANM_OVL_MAX], ov_n;
    uint16_t ov_left[ANM_OVL_MAX];
    int8_t rt_last;                             /* BLINE: the degree it played last (the next one near it) */
    uint8_t rt_arm;                             /* BLINE: waiting for the first note of the track it follows (this DIV) */
    uint32_t rt_end;                            /* BLINE: where this DIV ends (the note held till there) */
} anm_play_t;

static anm_song_t anm;
static anm_play_t anm_pl[ANM_TRACKS];
static const char *const ANM_MODE_NAME[ANM_NMODE] = {"STEP", "TURING", "CHORDS", "ATLAS", "MARKOV", "ANSWER", "BALLS",
                                                     "EUCLID", "TREE", "BLINE", "CHORD2"};
/* ANSWER, a phrase from the keys: the main loop builds it (ms), the interrupt takes it at its next bar */
static struct { volatile uint8_t ready; uint8_t t, n; uint16_t pos[ANM_ANS_MAX]; int8_t deg[ANM_ANS_MAX]; uint8_t vel[ANM_ANS_MAX]; uint32_t len; } anm_seed;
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
static const char *const ANM_CHRD_NAME[ANM_NCHRD] = {"DIA3", "DIA7", "MAJ", "MIN", "DOM7", "MAJ7", "MIN7", "SUS4", "POW",
                                                     "SUS2", "DSUS2", "DSUS4"};
static const char *const ANM_VOIC_NAME[ANM_NVOIC] = {"CLOSE", "OPEN", "INV1", "INV2", "+OCT"};
static const int8_t ANM_CHRD_ST[ANM_NCHRD][4] = {   /* the fixed kinds, semitones over the root (-1: none) */
    {-1, -1, -1, -1}, {-1, -1, -1, -1}, {0, 4, 7, -1}, {0, 3, 7, -1}, {0, 4, 7, 10}, {0, 4, 7, 11}, {0, 3, 7, 10}, {0, 5, 7, -1},
    {0, 7, 12, -1}, {0, 2, 7, -1}, {-1, -1, -1, -1}, {-1, -1, -1, -1}};
/* the kinds made of the scale's own degrees (DIA3, DIA7: thirds stacked; DSUS2, DSUS4: the 2nd or the 4th in place of the
 * third, so they stay in the key on every degree): degrees over the chord's, up to four (-1: none) */
static const int8_t ANM_CHRD_DEG[ANM_NCHRD][4] = {
    {0, 2, 4, -1}, {0, 2, 4, 6}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {0, 1, 4, -1}, {0, 3, 4, -1}};
/* the order CHRD goes through them: of the scale first, then the fixed ones */
static const uint8_t ANM_CHRD_ORD[ANM_NCHRD] = {ANM_CHRD_DIA3, ANM_CHRD_DIA7, ANM_CHRD_DSUS2, ANM_CHRD_DSUS4, ANM_CHRD_MAJ,
    ANM_CHRD_MIN, ANM_CHRD_DOM7, ANM_CHRD_MAJ7, ANM_CHRD_MIN7, ANM_CHRD_SUS2, ANM_CHRD_SUS4, ANM_CHRD_POW};

/* ---- scales: the semitones of each degree in one octave */
enum { ANM_SCALE_MAJOR, ANM_SCALE_MINOR, ANM_SCALE_DORIAN, ANM_SCALE_PENTA_MIN, ANM_SCALE_PENTA_MAJ,
       ANM_SCALE_CHROMATIC, ANM_SCALE_PHRYGIAN, ANM_SCALE_LYDIAN, ANM_SCALE_MIXOLYDIAN, ANM_SCALE_LOCRIAN,
       ANM_SCALE_HARM_MIN, ANM_SCALE_DBL_HARM, ANM_SCALE_BLUES, ANM_NSCALE };   /* (saved by number: new ones go last) */
static const uint8_t ANM_SCALE_N[ANM_NSCALE] = {7, 7, 7, 5, 5, 12, 7, 7, 7, 7, 7, 7, 6};
static const uint8_t ANM_SCALE_ST[ANM_NSCALE][12] = {
    {0, 2, 4, 5, 7, 9, 11},
    {0, 2, 3, 5, 7, 8, 10},
    {0, 2, 3, 5, 7, 9, 10},
    {0, 3, 5, 7, 10},
    {0, 2, 4, 7, 9},
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11},
    {0, 1, 3, 5, 7, 8, 10},                     /* PHRYGIAN */
    {0, 2, 4, 6, 7, 9, 11},                     /* LYDIAN */
    {0, 2, 4, 5, 7, 9, 10},                     /* MIXOLYDIAN */
    {0, 1, 3, 5, 6, 8, 10},                     /* LOCRIAN */
    {0, 2, 3, 5, 7, 8, 11},                     /* HARMONIC MINOR */
    {0, 1, 4, 5, 7, 8, 11},                     /* DOUBLE HARMONIC MAJOR */
    {0, 3, 5, 6, 7, 10},                        /* BLUES */
};
static const char *const ANM_SCALE_NAME[ANM_NSCALE] = {"MAJOR", "MINOR", "DORIAN", "PENTA-", "PENTA+", "CHROMA",
                                                       "PHRYG", "LYDIAN", "MIXO", "LOCRIAN", "HARMMIN", "DBLHARM", "BLUES"};
static const char *const ANM_SCALE_LONG[ANM_NSCALE] = {"MAJOR", "MINOR", "DORIAN", "MINOR PENTATONIC", "MAJOR PENTATONIC",
                                                       "CHROMATIC", "PHRYGIAN", "LYDIAN", "MIXOLYDIAN", "LOCRIAN",
                                                       "HARMONIC MINOR", "DOUBLE HARMONIC", "BLUES"};
/* the order the knobs go through them: the major scale's modes, brightest first is not it: as they come from the major
 * (IONIAN .. LOCRIAN), then the harmonic ones, the pentatonics, the blues, the chromatic */
static const uint8_t ANM_SCALE_ORD[ANM_NSCALE] = {
    ANM_SCALE_MAJOR, ANM_SCALE_DORIAN, ANM_SCALE_PHRYGIAN, ANM_SCALE_LYDIAN, ANM_SCALE_MIXOLYDIAN, ANM_SCALE_MINOR,
    ANM_SCALE_LOCRIAN, ANM_SCALE_HARM_MIN, ANM_SCALE_DBL_HARM, ANM_SCALE_PENTA_MIN, ANM_SCALE_PENTA_MAJ, ANM_SCALE_BLUES,
    ANM_SCALE_CHROMATIC};
static uint32_t anm_scale_pos(uint32_t sc)      /* where scale sc is in that order */
{
    uint32_t i;
    for (i = 0; i < ANM_NSCALE; i++) if (ANM_SCALE_ORD[i] == sc) return i;
    return 0;
}

/* a track's own key and scale (SEL 3/3): its transpose from the song's root, its scale */
static uint32_t anm_tkpc(uint32_t t) { uint32_t v = anm.trk[t % ANM_TRACKS].tkm & 15u; return v < 12u ? v : 0u; }
static int32_t anm_tkey(uint32_t t) { int32_t v = (int32_t)anm_tkpc(t); return v > 6 ? v - 12 : v; }   /* (the nearest:
                                                 * up to 6 semitones up, 5 down) */
static uint32_t anm_tsc(uint32_t t)
{
    uint32_t m = anm.trk[t % ANM_TRACKS].tkm >> 4;
    return m && m <= ANM_NSCALE ? m - 1u : anm.scale < ANM_NSCALE ? anm.scale : 0u;
}
static int32_t anm_troot(uint32_t t) { return (int32_t)(anm.root % 12u) + anm_tkey(t); }   /* (-11 .. 22: the octave kept) */

static uint32_t anm_note(uint32_t t, int32_t deg)
{
    if (anm.trk[t % ANM_TRACKS].drum) {         /* (a drum track: its 16 sounds; a generator's moved by its SHIFT) */
        const anm_track_t *k = &anm.trk[t % ANM_TRACKS];
        if (k->mode != ANM_MODE_STEP) deg += k->dshift;
        return ANM_DRUM_NOTE[(uint32_t)deg & 15u];
    }
    uint32_t sc = anm_tsc(t), n = ANM_SCALE_N[sc];
    int32_t o = 0, note;
    while (deg < 0) { deg += (int32_t)n; o--; }  /* (no division of negatives: their rounding is a trap) */
    o += deg / (int32_t)n;
    note = 60 + anm_troot(t) + 12 * (o + anm.trk[t % ANM_TRACKS].oct) + ANM_SCALE_ST[sc][deg % (int32_t)n];
    return note < 0 ? 0u : note > 127 ? 127u : (uint32_t)note;
}

/* the other way round (REC): the scale degree of a note on track t; a note between two of the scale's takes the one
 * under it */
static int32_t anm_deg_of(uint32_t t, uint32_t note)
{
    if (anm.trk[t % ANM_TRACKS].drum) return (int32_t)anm_drum_lane(note);
    uint32_t sc = anm_tsc(t), n = ANM_SCALE_N[sc], i = 0;
    int32_t d = (int32_t)note - (60 + anm_troot(t) + 12 * anm.trk[t % ANM_TRACKS].oct), o = 0;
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
/* a track's chord kind and voicing, from their knobs (0..127: the kinds in their order, ANM_CHRD_ORD, a band each);
 * and the knob's value in the middle of a kind's band, a voicing's */
static uint32_t anm_chrd(uint32_t t) { return ANM_CHRD_ORD[(anm.trk[t % ANM_TRACKS].chrdv & 127u) * ANM_NCHRD / 128u]; }
static uint32_t anm_voic(uint32_t t) { return (anm.trk[t % ANM_TRACKS].voicv & 127u) * ANM_NVOIC / 128u; }
static uint8_t anm_chrd_v(uint32_t kind)
{
    uint32_t w = 0;
    while (w < ANM_NCHRD - 1u && ANM_CHRD_ORD[w] != kind) w++;
    return (uint8_t)((w * 128u + 64u) / ANM_NCHRD);
}
static uint8_t anm_voic_v(uint32_t v) { return (uint8_t)(((v % ANM_NVOIC) * 128u + 64u) / ANM_NVOIC); }
/* the notes of the chord on degree deg for track t (its CHRD, VOIC), lowest first; how many */
static uint32_t anm_chord_notes(uint32_t t, int32_t deg, uint8_t *out)
{
    uint32_t c = anm_chrd(t), n = 0, i, j;
    int32_t nt[ANM_CHORD_MAX + 1];
    uint32_t root = anm_note(t, deg);
    if (ANM_CHRD_DEG[c][0] >= 0) {              /* of the scale's degrees (a 5-note scale: its own steps) */
        for (i = 0; i < 4u && ANM_CHRD_DEG[c][i] >= 0; i++) nt[n++] = (int32_t)anm_note(t, deg + ANM_CHRD_DEG[c][i]);
    } else
        for (i = 0; i < 4u && ANM_CHRD_ST[c][i] >= 0; i++) nt[n++] = (int32_t)root + ANM_CHRD_ST[c][i];
    switch (anm_voic(t)) {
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

static void anm_ov_end(uint32_t t, uint32_t i)  /* OVERLAP: long note i ends */
{
    anm_play_t *p = &anm_pl[t];
    uint32_t j;
    ANM_NOTE_OFF(t, p->ov_note[i]);
    for (j = i; j + 1u < p->ov_n; j++) { p->ov_note[j] = p->ov_note[j + 1u]; p->ov_left[j] = p->ov_left[j + 1u]; }
    p->ov_n--;
}
static void anm_ov_drop(uint32_t t, uint32_t note)   /* (a note about to sound again: its long one ends first) */
{
    uint32_t i;
    for (i = 0; i < anm_pl[t].ov_n; i++) if (anm_pl[t].ov_note[i] == note) { anm_ov_end(t, i); return; }
}
static void anm_ov_all_end(uint32_t t)
{
    while (anm_pl[t].ov_n) anm_ov_end(t, 0);
}
static void anm_release(uint32_t t)
{
    uint32_t i;
    anm_pl[t].rl_n = 0;                         /* (a ROLL still coming: no more of it) */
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

/* CHORD2: chords set by hand, one a step (SEQ: STEP, then a key for its root; its KIND, VOICE, ROLL); a step without
 * one lets the chord before ring on. Each chord sounds till the next one */
enum { ANM_C2_MAJ, ANM_C2_MIN, ANM_C2_7, ANM_C2_MAJ7, ANM_C2_MIN7, ANM_C2_SUS2, ANM_C2_SUS4, ANM_C2_6, ANM_C2_MIN6, ANM_C2_ADD9,
       ANM_C2_MIN9, ANM_C2_DIM, ANM_C2_HDIM, ANM_C2_AUG, ANM_C2_POW, ANM_NC2 };
static const char *const ANM_C2_NAME[ANM_NC2] = {"MAJ", "MIN", "7", "MAJ7", "MIN7", "SUS2", "SUS4", "6", "MIN6", "ADD9",
                                                 "MIN9", "DIM", "M7B5", "AUG", "5"};
static const int8_t ANM_C2_ST[ANM_NC2][4] = {{0, 4, 7, -1}, {0, 3, 7, -1}, {0, 4, 7, 10}, {0, 4, 7, 11}, {0, 3, 7, 10},
    {0, 2, 7, -1}, {0, 5, 7, -1}, {0, 4, 7, 9}, {0, 3, 7, 9}, {0, 4, 7, 14}, {0, 3, 7, 14}, {0, 3, 6, -1}, {0, 3, 6, 10},
    {0, 4, 8, -1}, {0, 7, -1, -1}};
enum { ANM_C2V_CLOSE, ANM_C2V_OPEN, ANM_C2V_INV1, ANM_C2V_INV2, ANM_C2V_OCT, ANM_C2V_BASS, ANM_NC2V };
static const char *const ANM_C2V_NAME[ANM_NC2V] = {"CLOSE", "OPEN", "INV1", "INV2", "+OCT", "BASS"};
static uint32_t anm_c2_notes(uint32_t t, uint32_t i, uint8_t *out)   /* step i's chord, lowest first */
{
    const uint8_t *c = anm.trk[t].c2[i % ANM_C2_N];
    int32_t nt[ANM_CHORD_MAX + 1], root = (int32_t)anm_note(t, 0) + (int32_t)c[0] - 1;
    uint32_t kind = c[1] % ANM_NC2, n = 0, j, m;
    for (j = 0; j < 4u && ANM_C2_ST[kind][j] >= 0; j++) nt[n++] = root + ANM_C2_ST[kind][j];
    switch (c[2] % ANM_NC2V) {
    case ANM_C2V_OPEN: if (n >= 3u) nt[1] += 12; break;   /* the third up an octave: wider */
    case ANM_C2V_INV1: nt[0] += 12; break;
    case ANM_C2V_INV2: nt[0] += 12; if (n >= 3u) nt[1] += 12; break;
    case ANM_C2V_OCT: nt[n] = nt[0] + 12; n++; break;
    case ANM_C2V_BASS: nt[n] = nt[0] - 12; n++; break;   /* the root again, an octave down */
    default: break;
    }
    for (j = 1; j < n; j++)
        for (m = j; m > 0 && nt[m] < nt[m - 1]; m--) { int32_t x = nt[m]; nt[m] = nt[m - 1]; nt[m - 1] = x; }
    for (j = 0, m = 0; j < n && m < ANM_CHORD_MAX; j++) {
        int32_t v = nt[j] < 0 ? 0 : nt[j] > 127 ? 127 : nt[j];
        if (m && out[m - 1] == (uint8_t)v) continue;
        out[m++] = (uint8_t)v;
    }
    return m;
}
static void anm_c2_strike(uint32_t t, uint32_t i, uint32_t gate)   /* step i's chord: its notes, rolled or at once */
{
    anm_play_t *p = &anm_pl[t];
    uint32_t n, j, gap = anm.trk[t].c2[i % ANM_C2_N][3] * 12u / 127u;
    anm_release(t);
    n = anm_c2_notes(t, i, p->rl_note);
    p->gate_left = gate ? gate : 1u; p->nheld = 0; p->c2_vel = 92;
    for (j = 0; j < n && !gap; j++) { ANM_NOTE_ON(t, p->rl_note[j], 92u); p->held[p->nheld++] = p->rl_note[j]; }
    if (gap) {                                  /* ROLL: the lowest now, the others one by one */
        ANM_NOTE_ON(t, p->rl_note[0], 96u); p->held[p->nheld++] = p->rl_note[0];
        p->rl_n = (uint8_t)n; p->rl_i = 1; p->rl_gap = (uint8_t)gap; p->rl_wait = (uint8_t)gap;
    }
}
static void anm_chord2_tick(uint32_t t, uint32_t tick)
{
    anm_track_t *k = &anm.trk[t];
    anm_play_t *p = &anm_pl[t];
    uint32_t div = k->div ? k->div : 24u, len = anm_len(t), pos, j;
    if (len > ANM_C2_N) len = ANM_C2_N;
    if (p->rl_i < p->rl_n && !--p->rl_wait) {   /* (a ROLL: its next note) */
        ANM_NOTE_ON(t, p->rl_note[p->rl_i], 84u); p->held[p->nheld++] = p->rl_note[p->rl_i];
        p->rl_i++; p->rl_wait = p->rl_gap;
    }
    if (tick % div) return;
    pos = tick / div % len;
    p->pos = pos;
    if (!k->c2[pos][0] || k->mute || (anm.solo && !(anm.solo >> t & 1u))) return;
    for (j = 1; j <= len; j++) if (k->c2[(pos + j) % len][0]) break;   /* (it lasts till the next one) */
    anm_c2_strike(t, pos, j * div - 1u);
    p->gen_on[pos] = 1;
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

/* MARKOV: a random walk over the scale, walked once from the track's seed (its register) into gen_on / gen_deg: the
 * phrase loops until a knob moves (or EVOLVE changes it). LEAP 0: a step at most to a neighbour; 127: anywhere in
 * SPAN; DENS: how many steps play */
static void anm_markov_walk2(uint32_t t, uint32_t from, uint32_t reseed)   /* (reseed: from the seed again, the same
                                                 * walk; else, EVOLVE: on from the dice as they are, a new stretch) */
{
    anm_track_t *k = &anm.trk[t];
    uint32_t len = anm_len(t), n = ANM_SCALE_N[anm_tsc(t)], top, i;
    int32_t d = from ? anm_pl[t].gen_deg[from - 1u] : 0;
    top = n * (k->mspan ? (k->mspan > 3u ? 3u : k->mspan) : 1u);
    if (!from && reseed) anm_pl[t].rng = 0x51ED270Bu ^ (uint32_t)k->reg * 2654435761u ^ t;   /* (the same seed, the same walk) */
    for (i = from; i < len; i++) {
        uint32_t r = anm_dice(t);
        if ((r & 127u) < k->mleap) d = (int32_t)(anm_dice(t) % (top + 1u));   /* a leap */
        else d += (int32_t)((r >> 7) % 3u) - 1;   /* a neighbour, or stay */
        if (d < 0) d = 1;
        if (d > (int32_t)top) d = (int32_t)top - 1;
        anm_pl[t].gen_deg[i] = (int8_t)d;
        anm_pl[t].gen_on[i] = (uint8_t)((anm_dice(t) & 127u) < (uint32_t)k->mdens + (k->mdens >= 127u));   /* (127: every one) */
    }
}
static void anm_markov_walk(uint32_t t, uint32_t from) { anm_markov_walk2(t, from, 1u); }

/* BLINE r takes a note (a degree) of the track it follows: down to its own lowest octave, held till its DIV ends;
 * WANDER: now and then its 3rd or its 5th instead (in the scale: the chord's, on a CHORDS track's root) */
static uint32_t anm_bl_rng[ANM_TRACKS] = {0x2F6B1D3Bu, 0x8A51C3E7u, 0x5D3E9A17u, 0xC2B2AE35u};   /* (its own dice) */
static void anm_bline_take(uint32_t r, uint32_t tick, int32_t deg, uint32_t vel)
{
    anm_play_t *p = &anm_pl[r];
    const anm_track_t *k = &anm.trk[r];
    int32_t n = (int32_t)ANM_SCALE_N[anm_tsc(r)];
    p->rt_arm = 0;
    if (k->mute || (anm.solo && !(anm.solo >> r & 1u)) || n <= 0) return;
    if (k->bwander) {
        uint32_t *g = &anm_bl_rng[r];
        *g = *g * 1664525u + 1013904223u;
        if ((*g >> 24 & 127u) < k->bwander) deg += (*g >> 16 & 255u) < 102u ? 2 : 4;   /* (the 3rd 2 times in 5, the 5th 3) */
    }
    {                                           /* a steady line: the note where it is nearest the last one, in the
                                                 * octave below or its own (a 5th up from C is G, a 4th down if nearer) */
        int32_t b = ((deg % n) + n) % n, best = b, c;
        for (c = b - n; c <= b; c += n)
            if ((c - p->rt_last < 0 ? p->rt_last - c : c - p->rt_last) < (best - p->rt_last < 0 ? p->rt_last - best : best - p->rt_last)) best = c;
        p->rt_last = (int8_t)best;
        deg = best;
    }
    anm_release(r);
    p->held[0] = (uint8_t)anm_note(r, deg); p->nheld = 1;
    p->gate_left = p->rt_end > tick ? p->rt_end - tick : 1u;
    p->gen_on[p->pos] = 1; p->gen_deg[p->pos] = (int8_t)deg;
    ANM_NOTE_ON(r, p->held[0], vel < 70u ? 70u : vel);
}
/* BLINE following a CHORD2 track: the root of the chord sounding there (the last step with one, at or before this
 * one), held; WANDER to that chord's own 3rd or 5th. The note where it is nearest the last one (a steady line), in the
 * bass's octave or the one below */
static void anm_bline_c2(uint32_t r, uint32_t tick, uint32_t f)
{
    anm_play_t *p = &anm_pl[r];
    const anm_track_t *k = &anm.trk[r], *c = &anm.trk[f];
    uint32_t div = c->div ? c->div : 24u, len = anm_len(f), pos, j, kind = 0;
    int32_t semi = -1, pc, base, best, cand, ref;
    if (len > ANM_C2_N) len = ANM_C2_N;
    pos = tick / div % len;
    for (j = 0; j < len; j++) {
        const uint8_t *s = c->c2[(pos + len - j) % len];
        if (s[0]) { semi = s[0] - 1; kind = s[1] % ANM_NC2; break; }
    }
    p->rt_arm = 0;
    if (semi < 0 || k->mute || (anm.solo && !(anm.solo >> r & 1u))) return;
    if (k->bwander) {
        uint32_t *g = &anm_bl_rng[r];
        *g = *g * 1664525u + 1013904223u;
        if ((*g >> 24 & 127u) < k->bwander) {
            int32_t w = ANM_C2_ST[kind][(*g >> 16 & 255u) < 102u ? 1 : 2];   /* (its 3rd 2 times in 5, its 5th 3) */
            if (w >= 0) semi += w;
        }
    }
    pc = ((anm_troot(f) + semi) % 12 + 12) % 12;
    base = 60 + 12 * anm.trk[r].oct + pc;       /* (the bass's own octave, or the one below: as BLINE's other notes) */
    ref = p->rt_lastm ? p->rt_lastm : base;
    best = base;
    for (cand = base - 12; cand <= base; cand += 12)
        if ((cand - ref < 0 ? ref - cand : cand - ref) < (best - ref < 0 ? ref - best : best - ref)) best = cand;
    if (best < 0) best = pc; else if (best > 127) best = 127;
    p->rt_lastm = (uint8_t)best;
    anm_release(r);
    p->held[0] = (uint8_t)best; p->nheld = 1;
    p->gate_left = p->rt_end > tick ? p->rt_end - tick : 1u;
    p->gen_on[p->pos] = 1;
    ANM_NOTE_ON(r, p->held[0], 95u);
}
/* a note this track starts at tick: kept for the tracks that listen to it (ANSWER); a BLINE following it and waiting
 * takes it */
static void anm_hear(uint32_t t, uint32_t tick, int32_t deg, uint32_t vel)
{
    anm_play_t *p = &anm_pl[t];
    uint32_t r;
    if (p->cap_n < ANM_ANS_MAX) {
        p->cap_pos[p->cap_n] = (uint8_t)(tick % ANM_BAR); p->cap_deg[p->cap_n] = (int8_t)deg; p->cap_vel[p->cap_n] = (uint8_t)vel;
        p->cap_n++;
    }
    for (r = 0; r < ANM_TRACKS; r++)
        if (r != t && anm.trk[r].mode == ANM_MODE_BLINE && anm.trk[r].alisten == t + 1u && anm_pl[r].rt_arm && tick < anm_pl[r].rt_end)
            anm_bline_take(r, tick, deg, vel);
}

/* ANSWER, at a bar line: a phrase of the keys waiting starts; else, listening to a track, the bar it just played */
static void anm_answer_bar(uint32_t t, uint32_t tick)
{
    anm_track_t *k = &anm.trk[t];
    anm_play_t *p = &anm_pl[t];
    uint32_t i;
    if (anm_seed.ready && anm_seed.t == t) {    /* the keys' phrase: answered AFADE times, each further, softer */
        for (i = 0; i < anm_seed.n; i++) { p->ans_pos[i] = anm_seed.pos[i]; p->ans_deg[i] = anm_seed.deg[i]; p->ans_vel[i] = anm_seed.vel[i]; }
        p->ans_n = anm_seed.n; p->ans_len = anm_seed.len; p->ans_start = tick; p->ans_round = 0;
        p->ans_keys = (uint8_t)(k->afade ? k->afade : 1u);
        anm_seed.ready = 0;
        return;
    }
    if (p->ans_keys) return;                    /* (still answering the keys) */
    if (k->alisten >= 1u && k->alisten <= ANM_TRACKS && k->alisten - 1u != t) {   /* the bar the track just played */
        const anm_play_t *src = &anm_pl[k->alisten - 1u];
        for (i = 0; i < src->cap_n; i++) { p->ans_pos[i] = src->cap_pos[i]; p->ans_deg[i] = src->cap_deg[i]; p->ans_vel[i] = src->cap_vel[i]; }
        p->ans_n = src->cap_n; p->ans_len = ANM_BAR; p->ans_start = tick; p->ans_round = 1;
    } else p->ans_n = 0;
}

/* ANSWER, one tick: the phrase's notes due now, each perhaps strayed (a degree or two, an octave, left out) */
static void anm_answer_tick(uint32_t t, uint32_t tick)
{
    anm_track_t *k = &anm.trk[t];
    anm_play_t *p = &anm_pl[t];
    uint32_t len = anm_len(t), div = k->div ? k->div : 6u, rel, i, nh = 0;
    if (tick % div == 0u) { p->pos = tick / div % len; p->gen_on[p->pos] = 0; }
    if (!p->ans_n || !p->ans_len) return;
    rel = tick - p->ans_start;
    if (rel && rel % p->ans_len == 0u && p->ans_keys) {   /* a round of the keys' answers ends */
        if (++p->ans_round >= p->ans_keys) { p->ans_n = 0; p->ans_keys = 0; return; }
    }
    rel %= p->ans_len;
    if (k->mute || (anm.solo && !(anm.solo >> t & 1u))) return;
    for (i = 0; i < p->ans_n && nh < ANM_CHORD_MAX; i++) {
        uint32_t vel, stray = (uint32_t)k->avary * (1u + p->ans_round) / 2u, r;
        int32_t d;
        if ((p->ans_pos[i] + (uint32_t)k->adel * div) % p->ans_len != rel) continue;   /* (DELAY: so many steps later) */
        if (k->adrop && (anm_dice(t) & 127u) < k->adrop) continue;   /* DROP: left out this time round */
        if (!nh) anm_release(t);
        d = p->ans_deg[i] + k->aoff;            /* OFFSET: moved, in the scale */
        r = anm_dice(t);
        if ((r & 255u) < stray) {               /* strays: */
            uint32_t w = r >> 8 & 7u;
            if (w == 0u) continue;              /* left out */
            d += w < 4u ? (int32_t)(w & 1u ? 1 : -1) : w < 6u ? (int32_t)(w & 1u ? 2 : -2) : (w & 1u ? 7 : -7);
        }
        vel = p->ans_vel[i] ? p->ans_vel[i] : 90u;
        if (p->ans_keys) vel = vel * (uint32_t)(p->ans_keys - p->ans_round) / p->ans_keys;   /* (softer each time) */
        else vel = vel * 7u / 8u;
        if (vel < 8u) vel = 8u;
        p->held[nh] = (uint8_t)anm_note(t, d);
        if (nh && p->held[nh] == p->held[nh - 1u]) continue;
        ANM_NOTE_ON(t, p->held[nh], vel);
        anm_hear(t, tick, d, vel);              /* (heard in turn: an ANSWER can answer an ANSWER, a canon) */
        nh++;
        p->gen_on[p->pos] = 1; p->gen_deg[p->pos] = (int8_t)d;
    }
    if (nh) { p->nheld = (uint8_t)nh; p->gate_left = div * (k->ahold ? k->ahold : 1u); }   /* (HOLD: long, till the next) */
}

/* EVOLVE, at its bar: AMOUNT of the track changes a little; GRAVITY of it goes back to what it was */
static void anm_evolve(uint32_t t)
{
    anm_track_t *k = &anm.trk[t];
    anm_play_t *p = &anm_pl[t];
    uint32_t len = anm_len(t), amt = (uint32_t)k->eamount * 2u, grav = k->egrav, i;
    if (p->evo_dirty || (!p->home_reg && !p->home_x)) {   /* (the first change since an edit: that is home) */
        for (i = 0; i < ANM_STEPS; i++) p->home[i] = k->step[i];
        p->home_reg = k->reg ? k->reg : 1u; p->home_x = k->ax ? k->ax : 1u; p->home_y = k->ay;
        if (k->mode == ANM_MODE_BALLS) p->home_x = (uint8_t)(k->bangle + 1u);   /* (BALLS: its angle) */
        if (k->mode == ANM_MODE_EUCLID) { p->home_x = (uint8_t)(k->erot + 1u); p->home_y = k->ehits; }   /* (EUCLID: its turn, its hits) */
        p->evo_dirty = 0;
    }
    switch (k->mode) {
    case ANM_MODE_TURING: case ANM_MODE_CHORD:  /* the register (TURING; CHORDS' WALK): a few bits flip */
        if ((anm_dice(t) & 127u) < grav) { k->reg = p->home_reg; break; }
        for (i = 0; i < 16u; i++) if ((anm_dice(t) & 511u) < amt) k->reg ^= (uint16_t)(1u << i);
        break;
    case ANM_MODE_ATLAS: {                      /* the point wanders on the map */
        int32_t dx = (int32_t)(anm_dice(t) % (amt / 8u + 1u)) - (int32_t)(amt / 16u);
        int32_t dy = (int32_t)(anm_dice(t) % (amt / 8u + 1u)) - (int32_t)(amt / 16u);
        int32_t x = k->ax + dx, y = k->ay + dy;
        x += ((int32_t)p->home_x - x) * (int32_t)grav / 127; y += ((int32_t)p->home_y - y) * (int32_t)grav / 127;
        k->ax = (uint8_t)(x < 0 ? 0 : x > 127 ? 127 : x); k->ay = (uint8_t)(y < 0 ? 0 : y > 127 ? 127 : y);
        break;
    }
    case ANM_MODE_BALLS: {                      /* the angle leans a little (or back to what was set) */
        int32_t a = k->bangle + (int32_t)(anm_dice(t) % (amt / 16u + 1u)) - (int32_t)(amt / 32u);
        if ((anm_dice(t) & 127u) < grav) a = p->home_x ? p->home_x - 1 : a;
        k->bangle = (uint8_t)(a < 0 ? 0 : a > 90 ? 90 : a);
        break;
    }
    case ANM_MODE_EUCLID:                       /* turned a step, a hit more or less; or back to what was set */
        if ((anm_dice(t) & 127u) < grav) { k->erot = (uint8_t)(p->home_x ? p->home_x - 1u : 0u); k->ehits = p->home_y; break; }
        if ((anm_dice(t) & 255u) < amt) k->erot = (uint8_t)((k->erot + (anm_dice(t) & 1u ? 1u : len - 1u)) % len);
        if ((anm_dice(t) & 511u) < amt) {
            int32_t h = k->ehits + (anm_dice(t) & 1u ? 1 : -1);
            k->ehits = (uint8_t)(h < 1 ? 1 : h > (int32_t)len ? (int32_t)len : h);
        }
        break;
    case ANM_MODE_TREE:                        /* a few cells of the row flip */
        for (i = 0; i < len; i++) if ((anm_dice(t) & 1023u) < amt) p->cl[i >> 5] ^= 1u << (i & 31u);
        break;
    case ANM_MODE_MARKOV:                       /* a stretch walked anew; or, falling back, the whole walk as it was */
        if ((anm_dice(t) & 127u) < grav) { anm_markov_walk(t, 0); break; }
        for (i = 0; i < len; i++) if ((anm_dice(t) & 255u) < amt / 2u) { anm_markov_walk2(t, i, 0u); break; }   /* (from any
                                                 * step, the first too: a new stretch, not the seed's) */
        break;
    case ANM_MODE_STEP:                         /* steps move a degree or two, a few come and go */
        for (i = 0; i < len; i++) {
            anm_step_t *s = &k->step[i];
            uint32_t r = anm_dice(t);
            if ((r & 255u) >= amt) continue;
            if ((r >> 8 & 127u) < grav) { *s = p->home[i]; continue; }
            if (s->on) {
                uint32_t w = r >> 15 & 7u;
                if (w == 0u) s->on = 0;
                else s->deg = (int8_t)(s->deg + (w < 4u ? (w & 1u ? 1 : -1) : w < 6u ? (w & 1u ? 2 : -2) : 0));
            } else if ((r >> 15 & 7u) == 0u) {
                s->on = 1; s->deg = i ? k->step[i - 1u].deg : 0; if (!s->vel) s->vel = 90; if (!s->gate) s->gate = 4;
            }
        }
        break;
    default: break;
    }
}

/* BALLS, after Tessera's BOUNCE: balls in a box; where one hits a wall, a note: the bottom and the top play along x, the
 * sides along y (low down, high up), two octaves of the scale. Each ball starts from its own place, at its own angle */
static int32_t anm_sin_deg(int32_t d)           /* sin of d degrees (0..90), Q15, from a table every 6 degrees */
{
    static const uint16_t S6[16] = {0, 3425, 6813, 10126, 13328, 16384, 19261, 21926, 24351, 26509, 28378, 29935, 31164,
                                    32052, 32588, 32767};
    int32_t i = d / 6, f = d % 6;
    if (d <= 0) return 0;
    if (d >= 90) return 32767;
    return S6[i] + (S6[i + 1] - S6[i]) * f / 6;
}
static void anm_balls_throw(uint32_t t)
{
    anm_track_t *k = &anm.trk[t];
    anm_play_t *p = &anm_pl[t];
    uint32_t i, n = k->bcount ? (k->bcount > ANM_BALLS_MAX ? ANM_BALLS_MAX : k->bcount) : 1u;
    int32_t sp = (k->bspeed ? k->bspeed : 1) * 64;
    for (i = 0; i < n; i++) {
        int32_t a = ((int32_t)k->bangle + (int32_t)i * 23) % 91;
        if (a < 4) a = 4;                       /* (a ball flat along a wall would never hit the other two) */
        if (a > 86) a = 86;
        p->bx[i] = (int32_t)(20u + 29u * i) << 8; p->by[i] = (int32_t)(36u + 23u * i) << 8;
        p->bvx[i] = sp * anm_sin_deg(90 - a) >> 15; p->bvy[i] = sp * anm_sin_deg(a) >> 15;
        if (i & 1u) p->bvx[i] = -p->bvx[i];
        if (i & 2u) p->bvy[i] = -p->bvy[i];
    }
}
static uint32_t anm_gen_gate(uint32_t div)     /* a generator's note: half its step; a long step (1/2 and longer): most
                                                 * of it, the notes almost joined (the release tails over) */
{
    return div >= 48u ? div * 7u / 8u : div / 2u ? div / 2u : 1u;
}
static void anm_balls_step(uint32_t t, uint32_t n)
{
    anm_track_t *k = &anm.trk[t];
    anm_play_t *p = &anm_pl[t];
    uint32_t len = anm_len(t), pos = n % len, i, nb = k->bcount ? (k->bcount > ANM_BALLS_MAX ? ANM_BALLS_MAX : k->bcount) : 1u;
    uint32_t sig = (uint32_t)k->bspeed | (uint32_t)k->bangle << 8 | (uint32_t)nb << 16, div = k->div ? k->div : 6u;
    int8_t deg[3];
    uint32_t nd = 0;
    if (p->b_sig != sig) { p->b_sig = sig; anm_balls_throw(t); }
    p->pos = pos; p->gen_on[pos] = 0; p->b_hit = 0;
    for (i = 0; i < nb; i++) {                  /* each ball moves on; a wall sends it back and plays */
        int32_t x = p->bx[i] + p->bvx[i], y = p->by[i] + p->bvy[i], d = -1;
        if (y < 0) { y = -y; p->bvy[i] = -p->bvy[i]; d = x >> 11; p->b_hit |= 1u; }
        else if (y > ANM_BOX) { y = 2 * ANM_BOX - y; p->bvy[i] = -p->bvy[i]; d = x >> 11; p->b_hit |= 2u; }
        if (x < 0) { x = -x; p->bvx[i] = -p->bvx[i]; d = y >> 11; p->b_hit |= 4u; }
        else if (x > ANM_BOX) { x = 2 * ANM_BOX - x; p->bvx[i] = -p->bvx[i]; d = y >> 11; p->b_hit |= 8u; }
        p->bx[i] = x; p->by[i] = y;
        if (d >= 0 && nd < 3u) { uint32_t j, dup = 0; for (j = 0; j < nd; j++) dup |= deg[j] == d; if (!dup) deg[nd++] = (int8_t)(d > 15 ? 15 : d); }
    }
    if (!nd || k->mute || (anm.solo && !(anm.solo >> t & 1u))) return;
    anm_release(t);
    for (i = 0; i < nd; i++) {
        anm_pl[t].held[i] = (uint8_t)anm_note(t, deg[i]);
        ANM_NOTE_ON(t, anm_pl[t].held[i], 100u - 10u * i);
        anm_hear(t, n * div, deg[i], 100u);
    }
    anm_pl[t].nheld = (uint8_t)nd;
    anm_pl[t].gate_left = anm_gen_gate(div);
    p->gen_on[pos] = 1; p->gen_deg[pos] = deg[0];
}

/* EUCLID: is step pos one of the hits? (spread evenly: Bresenham's line, the same as Bjorklund's up to a turn) */
static uint32_t anm_euclid_on(const anm_track_t *k, uint32_t len, uint32_t pos)
{
    uint32_t h = k->ehits > len ? len : k->ehits, i = (pos + len - k->erot % len) % len;
    return h && (i * h) % len < h;
}
static uint32_t anm_cell(const uint32_t *r, uint32_t i) { return r[i >> 5 & 1u] >> (i & 31u) & 1u; }
static void anm_cells_sow(uint32_t t)           /* TREE: a new row, DENS full (a cell at least) */
{
    anm_track_t *k = &anm.trk[t];
    anm_play_t *p = &anm_pl[t];
    uint32_t len = anm_len(t), i, d = k->cdens;
    p->cl[0] = p->cl[1] = 0;
    for (i = 0; i < len; i++) if ((anm_dice(t) & 127u) < d) p->cl[i >> 5] |= 1u << (i & 31u);
    if (!p->cl[0] && !p->cl[1]) { i = anm_dice(t) % len; p->cl[i >> 5] |= 1u << (i & 31u); }
}
static void anm_cells_live(uint32_t t)          /* TREE: the next generation (the row wraps round); dead or stuck: sown anew */
{
    anm_track_t *k = &anm.trk[t];
    anm_play_t *p = &anm_pl[t];
    uint32_t len = anm_len(t), i, rule = ANM_RULE[k->crule % ANM_NRULE], nx[2] = {0, 0}, g;
    for (g = ANM_CELL_HIST - 1u; g; g--) { p->c_hist[g][0] = p->c_hist[g - 1u][0]; p->c_hist[g][1] = p->c_hist[g - 1u][1]; }
    p->c_hist[0][0] = p->cl[0]; p->c_hist[0][1] = p->cl[1];
    for (i = 0; i < len; i++) {
        uint32_t nb = anm_cell(p->cl, (i + len - 1u) % len) << 2 | anm_cell(p->cl, i) << 1 | anm_cell(p->cl, (i + 1u) % len);
        if (rule >> nb & 1u) nx[i >> 5] |= 1u << (i & 31u);
    }
    if ((!nx[0] && !nx[1]) || (nx[0] == p->cl[0] && nx[1] == p->cl[1])) { anm_cells_sow(t); p->c_gen = 0; }
    else { p->cl[0] = nx[0]; p->cl[1] = nx[1]; p->c_gen++; }
}
static int anm_cells_step(uint32_t t, uint32_t len, uint32_t pos, int32_t *deg, uint32_t *vel)
{
    anm_track_t *k = &anm.trk[t];
    anm_play_t *p = &anm_pl[t];
    uint32_t sig = ((uint32_t)k->crule | (uint32_t)k->cdens << 8 | len << 16) ^ (uint32_t)k->reg * 2654435761u, n, top, c = 0, j;   /* (SEED too) */
    if (p->c_sig != sig) {                      /* (its knobs moved: sown anew, the generations before forgotten) */
        p->c_sig = sig; p->rng = 0xC311u ^ (uint32_t)k->reg * 2654435761u ^ t; anm_cells_sow(t); p->c_gen = 0;
        for (j = 0; j < ANM_CELL_HIST; j++) p->c_hist[j][0] = p->c_hist[j][1] = 0;
    } else if (pos == 0u) anm_cells_live(t);
    if (!anm_cell(p->cl, pos)) return 0;
    n = ANM_SCALE_N[anm_tsc(t)];
    top = n * (k->cspan ? (k->cspan > 3u ? 3u : k->cspan) : 1u);
    for (j = 0; j < 5u; j++) c += anm_cell(p->cl, (pos + len + j - 2u) % len);   /* (its neighbourhood: how crowded) */
    *deg = (int32_t)((c - 1u) * top / 4u);
    *vel = 70u + c * 10u;
    return 1;
}

/* ROOT: a generator's note pulled to the nearest root (the key's, in the track's own key), by the track's ROOT: on a
 * beat (every 4th step) as often as ROOT says, between beats half as often. The key centre heard, the line kept */
static uint32_t anm_root_rng[ANM_TRACKS] = {0x9E3779B9u, 0x7F4A7C15u, 0x94D049BBu, 0xBF58476Du};   /* (its own dice: the
                                                 * generators' draws, and so their lines, stay as they were) */
static int32_t anm_rootify(uint32_t t, uint32_t pos, int32_t deg)
{
    uint32_t r = anm.trk[t].rootp, n = ANM_SCALE_N[anm_tsc(t)], *g = &anm_root_rng[t % ANM_TRACKS];
    int32_t o;
    if (!r || !n) return deg;
    if (pos % 4u) r /= 2u;
    *g = *g * 1664525u + 1013904223u;
    if ((*g >> 24 & 127u) >= r) return deg;
    o = deg >= 0 ? (deg + (int32_t)n / 2) / (int32_t)n : -((-deg + (int32_t)n / 2) / (int32_t)n);   /* (the nearest) */
    return o * (int32_t)n;
}

static void anm_tick(uint32_t tick)
{
    uint32_t t;
    if (tick % ANM_BAR == 0u) {                 /* a bar line: EVOLVE, the answers' new bar; the bar heard is forgotten */
        for (t = 0; t < ANM_TRACKS; t++) {
            anm_track_t *k = &anm.trk[t];
            uint32_t ev = ANM_EVERY_BARS[k->eevery % 6u];
            if (ev && tick && (tick / ANM_BAR) % ev == 0u && k->eamount) anm_evolve(t);
            if (k->mode == ANM_MODE_ANSWER) anm_answer_bar(t, tick);
        }
        for (t = 0; t < ANM_TRACKS; t++) anm_pl[t].cap_n = 0;
    }
    for (t = 0; t < ANM_TRACKS; t++) {
        anm_track_t *k = &anm.trk[t];
        uint32_t div = k->div ? k->div : 6u, len = anm_len(t);
        if (anm_pl[t].gate_left == 1u) anm_release(t);   /* (the held note, or chord, ends) */
        else if (anm_pl[t].gate_left) anm_pl[t].gate_left--;
        {                                       /* OVERLAP: the long notes, a tick less each; at 0 they end */
            uint32_t i = 0;
            while (i < anm_pl[t].ov_n) {
                if (anm_pl[t].ov_left[i] <= 1u) anm_ov_end(t, i);
                else { anm_pl[t].ov_left[i]--; i++; }
            }
            if (!anm_ovl_mode(k->mode) && anm_pl[t].ov_n) anm_ov_all_end(t);
        }
        if (k->mode == ANM_MODE_CHORD) { anm_chord_tick(t, tick); continue; }
        if (k->mode == ANM_MODE_CHORD2) { anm_chord2_tick(t, tick); continue; }
        if (k->mode == ANM_MODE_ATLAS) { if (tick % div == 0u) anm_atlas_step(t, tick / div); continue; }
        if (k->mode == ANM_MODE_ANSWER) { anm_answer_tick(t, tick); continue; }
        if (k->mode == ANM_MODE_BALLS) { if (tick % div == 0u) anm_balls_step(t, tick / div); continue; }
        if (tick % div)
            continue;
        anm_pl[t].pos = tick / div % len;
        {
            uint32_t pos = anm_pl[t].pos, vel, gate, on;
            int32_t deg;
            if (k->mode == ANM_MODE_MARKOV) {
                uint32_t sig = ((uint32_t)k->mleap | (uint32_t)k->mdens << 7 | (uint32_t)k->mspan << 14 | len << 16 | anm_tsc(t) << 24) ^ (uint32_t)k->reg * 2654435761u;   /* (SEED too) */
                if (anm_pl[t].mk_sig != sig) { anm_pl[t].mk_sig = sig; anm_markov_walk(t, 0); }
                on = anm_pl[t].gen_on[pos]; deg = anm_pl[t].gen_deg[pos]; vel = 80u + (anm_pl[t].gen_deg[pos] & 3u) * 10u;
                if (on) deg = anm_rootify(t, pos, deg);   /* ROOT (the walk itself kept as it was) */
                if (on && k->mdrop && (k->mdrop >= 127u || (anm_dice(t) & 127u) < k->mdrop)) on = 0;   /* DROP: left out this time round */
                gate = anm_gen_gate(div);
            } else if (k->mode == ANM_MODE_EUCLID) {
                on = anm_euclid_on(k, len, pos);
                deg = (int32_t)k->enote - 7;
                vel = on && anm_euclid_on(k, len, pos) && (pos + len - k->erot % len) % len == 0u ? 115u : 88u;   /* (the
                                                 * first hit: an accent) */
                gate = anm_gen_gate(div);
                anm_pl[t].gen_on[pos] = (uint8_t)on; anm_pl[t].gen_deg[pos] = (int8_t)deg;
            } else if (k->mode == ANM_MODE_TREE) {
                on = (uint32_t)anm_cells_step(t, len, pos, &deg, &vel);
                if (on) deg = anm_rootify(t, pos, deg);   /* ROOT */
                gate = anm_gen_gate(div);
                anm_pl[t].gen_on[pos] = (uint8_t)on; anm_pl[t].gen_deg[pos] = (int8_t)(on ? deg : 0);
            } else if (k->mode == ANM_MODE_BLINE) {   /* BLINE: each DIV, the note of the track it FOLLOWs, held till the
                                                 * next DIV: a CHORDS track's chord root at once; another's, the first
                                                 * note it plays in this DIV (already played at this tick: that one) */
                uint32_t f = k->alisten % 5u, j;
                anm_play_t *p = &anm_pl[t];
                anm_release(t); p->rt_arm = 0; p->rt_end = tick + div; p->gen_on[pos] = 0;
                if (!f || f - 1u == t) continue;
                if (anm.trk[f - 1u].mode == ANM_MODE_CHORD2) { anm_bline_c2(t, tick, f - 1u); continue; }
                if (anm.trk[f - 1u].mode == ANM_MODE_CHORD) {
                    const anm_track_t *c = &anm.trk[f - 1u];
                    uint32_t bt = ANM_BARS_TICKS[c->bars & 3u];
                    anm_bline_take(t, tick, anm_prog_deg(f - 1u, tick / bt % ANM_PROG_LEN[c->prog < ANM_NPROG ? c->prog : 0u]), 95u);
                    continue;
                }
                p->rt_arm = 1;
                for (j = anm_pl[f - 1u].cap_n; j-- > 0u;)   /* (it played at this very tick, before: that note) */
                    if (anm_pl[f - 1u].cap_pos[j] == tick % ANM_BAR) { anm_bline_take(t, tick, anm_pl[f - 1u].cap_deg[j], anm_pl[f - 1u].cap_vel[j]); break; }
                continue;
            } else if (k->mode == ANM_MODE_TURING) {
                on = (uint32_t)anm_turing(t, len, &deg, &vel);
                if (on) deg = anm_rootify(t, pos, deg);   /* ROOT */
                gate = anm_gen_gate(div);
                anm_pl[t].gen_on[pos] = (uint8_t)on; anm_pl[t].gen_deg[pos] = (int8_t)deg;
            } else {
                const anm_step_t *s = &k->step[pos];
                if (anm_pl[t].skip == pos + 1u) { anm_pl[t].skip = 0; continue; }   /* (played by hand a moment ago) */
                on = s->on; deg = s->deg; vel = s->vel ? s->vel : 100u; gate = s->gate ? s->gate : 1u;
                if (div >= 48u && gate < div * 7u / 8u) gate = div * 7u / 8u;   /* (a long step: held most of it) */
            }
            if (!on || k->mute || (anm.solo && !(anm.solo >> t & 1u)))   /* (muted, or another soloed) */
                continue;
            anm_release(t);                     /* (a mono track: the step before ends here at the latest) */
            anm_pl[t].held[0] = (uint8_t)anm_note(t, deg); anm_pl[t].nheld = 1;
            anm_ov_drop(t, anm_pl[t].held[0]);
            if (k->ovl && anm_ovl_mode(k->mode) && (anm_dice(t) & 127u) < k->ovl) {   /* OVERLAP: this one held long,
                                                 * out of the step's way (the next ones sound over it) */
                anm_play_t *p = &anm_pl[t];
                uint32_t hold = (k->ohold ? (k->ohold < 2u ? 2u : k->ohold > 8u ? 8u : k->ohold) : 4u) * div;
                uint32_t sw = pos & 1u && anm.swing && div < 48u ? (uint32_t)anm.swing * div * 128u / 127u : 0u;
                if (p->ov_n >= ANM_OVL_MAX) anm_ov_end(t, 0);
                p->ov_note[p->ov_n] = p->held[0]; p->ov_left[p->ov_n] = (uint16_t)(hold + ((sw + 255u) >> 8)); p->ov_n++;
                p->nheld = 0;
                anm_hear(t, tick, deg, vel);
                if (sw) ANM_NOTE_ON_LATER(t, p->ov_note[p->ov_n - 1u], vel, sw); else ANM_NOTE_ON(t, p->ov_note[p->ov_n - 1u], vel);
                continue;
            }
            if (k->mode == ANM_MODE_STEP) {     /* (its chord, if one was recorded there) */
                uint32_t j;
                for (j = 0; j < 2u; j++)
                    if (k->sx[pos][j] != ANM_SX_NONE) anm_pl[t].held[anm_pl[t].nheld++] = (uint8_t)anm_note(t, k->sx[pos][j]);
            }
            anm_hear(t, tick, deg, vel);
            if (pos & 1u && anm.swing && div < 48u) {   /* the swing: the second step of each pair, late by a part of a
                                                 * step (not the long ones) */
                uint32_t q8 = (uint32_t)anm.swing * div * 128u / 127u;   /* (ticks, Q8: at most half a step) */
                uint32_t j;
                anm_pl[t].gate_left = gate + ((q8 + 255u) >> 8);   /* (it ends as late as it starts) */
                for (j = 0; j < anm_pl[t].nheld; j++) ANM_NOTE_ON_LATER(t, anm_pl[t].held[j], vel, q8);
            } else {
                uint32_t j;
                anm_pl[t].gate_left = gate;
                for (j = 0; j < anm_pl[t].nheld; j++) ANM_NOTE_ON(t, anm_pl[t].held[j], vel);
            }
        }
    }
}

static void anm_stop(void)
{
    uint32_t t;
    for (t = 0; t < ANM_TRACKS; t++) {
        anm_release(t);
        anm_ov_all_end(t);
        anm_pl[t].pos = 0;
    }
}

static void anm_set_step(uint32_t t, uint32_t i, int32_t deg, uint32_t vel, uint32_t gate)   /* (its chord gone) */
{
    anm_step_t *s = &anm.trk[t].step[i];
    s->on = 1; s->deg = (int8_t)deg; s->vel = (uint8_t)vel; s->gate = (uint8_t)gate;
    anm.trk[t].sx[i][0] = anm.trk[t].sx[i][1] = ANM_SX_NONE;
}
static int anm_step_add(uint32_t t, uint32_t i, int32_t deg)   /* a note more on step i (a chord, three at most); 0: done */
{
    anm_track_t *k = &anm.trk[t];
    uint32_t j;
    if (!k->step[i].on || k->step[i].deg == deg) return -1;
    for (j = 0; j < 2u; j++) if (k->sx[i][j] == deg) return -1;
    for (j = 0; j < 2u; j++) if (k->sx[i][j] == ANM_SX_NONE) { k->sx[i][j] = (int8_t)deg; return 0; }
    return -1;
}
static uint32_t anm_has_chords(uint32_t t)      /* a STEP track with a chord on a step (it plays with its voices together) */
{
    uint32_t i;
    for (i = 0; i < ANM_STEPS; i++) if (anm.trk[t].step[i].on && anm.trk[t].sx[i][0] != ANM_SX_NONE) return 1;
    return 0;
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
        k->mleap = 30; k->mdens = 90; k->mspan = 1; k->eevery = 0; k->eamount = 40; k->egrav = 30;
        k->bspeed = 24; k->bangle = 37; k->bcount = 3; anm_pl[t].b_sig = 0;
        k->alisten = 0; k->avary = 30; k->afade = 4; k->arp = 0; k->arprate = 3; k->arpoct = 1; k->arplatch = 0;
        k->prevmode = ANM_MODE_STEP;
        k->ehits = 5; k->erot = 0; k->enote = 7; k->crule = 6; k->cdens = 40; k->cspan = 2;
        k->vmode = ANM_VM_POLY; k->glide = 0; k->mdrop = 0; anm_pl[t].c_sig = 0;
        k->width = 0; k->drift = 0; k->ovl = 0; k->ohold = 4;
        k->ahold = 1;
        k->dshift = 0; k->tkm = 0; k->chrdv = anm_chrd_v(ANM_CHRD_DIA3); k->voicv = anm_voic_v(ANM_VOIC_CLOSE); k->rootp = 0; k->adrop = 0; k->aoff = 0; k->adel = 0; k->bwander = 0;
        for (i = 0; i < ANM_STEPS; i++) k->sx[i][0] = k->sx[i][1] = ANM_SX_NONE;
        anm_pl[t].evo_dirty = 1; anm_pl[t].ans_n = 0; anm_pl[t].ans_keys = 0; anm_pl[t].cap_n = 0; anm_pl[t].mk_sig = 0;
        for (i = 0; i < ANM_STEPS; i++) k->step[i].on = 0;
        anm_pl[t].pos = 0; anm_pl[t].gate_left = 0;
    }
    anm.root = 9; anm.scale = ANM_SCALE_MINOR;  /* A minor */
    anm.solo = 0; anm.swing = 0; anm.chrd = ANM_CHRD_DIA3; anm.voic = ANM_VOIC_CLOSE;   /* (the song's: before 14) */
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
