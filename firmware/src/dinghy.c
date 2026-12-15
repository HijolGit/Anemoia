/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia: a light generative firmware for the M-VAVE FM-1, built on Dinghy (zvenson), itself on Felucca (Leo
 * Kuroshita, Hügelton Instruments) and SLOOP (isod89). The platform below (platform.c, the kit_*.h) is Dinghy's,
 * unchanged; Anemoia is this file, anm_core.h (the brain) and anm_voice.h (the voices).
 *
 *   The screen, as SLOOP's: the four KNOBs' dials, labels and values on top; the page's picture under them.
 *   PLAY       starts / stops the four tracks (our tempo; a MIDI clock coming in leads)
 *   SELECT     on the STEPS page: the tempo; in a menu (EDIT, ENV, SEQ): its panels    ALGO  the track (T1..T4)
 *   PRESETS    the sound bank (anm_presets.h): turned, the next sound for the selected track, heard at once; its
 *              page lists the bank (KNOB 1..4: WAVE, CUTOFF, ATTACK, RELEASE, to bend it; a * once bent)
 *              Every list (scale, root, engine, wave, type, track) stops at its ends.
 *   SEL        tap 1: the SCALE page: KNOB 1 the scale, 2 the root (all tracks share them); tap 2: CHORD, for the CHORD
 *              tracks: KNOB 1 CHRD the chords' kind (the scale's triads or sevenths, or a fixed kind), 2 VOIC the voicing;
 *              tap 3: TRACK KEY, the selected track's own KEY (-11..+11, 0 SONG) and MODE (SONG or a scale).
 *              Held: QUICK, KNOB 1 the tempo, 2 the root, 3 the scale, 4 SYNC (let go: back to the page)
 *   HOME       the home screen, as Tessera's: each track a square of 4 x 4 steps, its volume a bar under it
 *              (KNOB 1 the selected track's volume, 2 its OCTAVE -2..+2, 3 the SWING of all, 4 the track's PAN; SELECT:
 *              the tempo);
 *              HOME again: a scene (anm_scene.h; SELECT: SUNSET, CAMPFIRE or CAT), its
 *              trees in a wind that follows the tempo (HOME again, or any page: back)
 *   SEQ        tap 1: the track's SEQ page: KNOB 1 MODE (STEP, TURING, CHORDS, ATLAS, MARKOV: KNOB 2 LEAP, 3 DENS, 4 SPAN;
 *              ANSWER: as ARP 3/3; EUCLID: KNOB 2 HITS, 3 ROTATE, 4 the NOTE; TREE: KNOB 2 the RULE, 3 DENS, 4 SPAN);
 *              SEQ 3/3 (TURING, MARKOV, TREE, EUCLID): KNOB 1 OVERLAP (some notes held long under the next ones; turning
 *              it on: a warning, CPU), 2 HOLD (2..8 steps)
 *              TURING: KNOB 2 CHANGE (0 locked .. a
 *              coin), 3 RANGE (1..21 scale degrees), 4 DENSITY; CHORDS (after Tessera's): KNOB 2 PROG the progression,
 *              3 BARS a chord, 4 HIT (HOLD, BEAT, STEP: on the track's steps, OFFBEAT); tap 2: STEPS, KNOB 1 DIV (1/4 .. 1/32, triplets too), the
 *              16 white keys are the track's steps (tap = on / off); KNOB 2 STEPS (a STEP track: 4, 8, 16, 32, 64; longer,
 *              the loop is repeated into the new steps if they are empty), KNOB 3 the PAGE of 16 the keys edit
 *   EDIT       tap 1: OSC (KNOB 1 the engine, SUB or CHIP; KNOB 2 its wave: SUB sine, triangle, square, saw,
 *              pulse; CHIP a triangle at 1, 2, 4 or 8 bits)
 *              tap 2: MIX, SUB only (KNOB 1 the SUB octave's level, 2 the NOISE, 3 PULSE's width: PW)
 *              tap 3: FILTER (KNOB 1 type LP / BP / HP, 2 cutoff, 3 resonance, 4 how far its envelope opens it)
 *              tap 4: VOICE (KNOB 1 POLY, MONO: one voice, the last key held; LEGATO: and tied notes do not attack
 *              again; 2 GLIDE: OFF, or how long a note slides from the last; 3 WIDTH: a second oscillator out of tune,
 *              the notes spread left and right; 4 DRIFT: each voice wandering in pitch and brightness)
 *   ENV        tap 1: the AMP envelope, tap 2: the FILTER's (KNOB 1..4: attack, decay, sustain, release)
 *   FX         tap 1: the selected track's SENDS (KNOB 1..4: DIST, CHORUS, REVERB, DELAY); tap 2: the REVERB (TYPE,
 *              DECAY, TONE, MOD); tap 3: the DELAY (TIME in note values, FEEDBACK, TONE, WIDE: the right's repeats
 *              later); tap 4: COLOR (DRIVE, the chorus's RATE, TAPE: saturation, wow, flutter on the whole mix; AGE: the
 *              highs dulled, a hiss)
 *              held: PUNCH-IN on the whole mix while a white key is held (anm_punch.h): 1-5 LOOP 1/4, 1/8, 1/16, 1/32,
 *              1/8T, 6 STUTTER, 7 LP SWEEP, 8 HP SWEEP
 *   GLO        tapped: the MIXER (KNOB 1..4 the tracks' volumes, PRESETS the MASTER); again: GLOBAL (KNOB 1 the MIDI
 *              channel, 2 SYNC AUTO / INTERNAL / MASTER (our clock out on USB), 3 the METRONOME OFF / REC / ON; the CPU,
 *              mean and peaks); again: back
 *              held: MUTE / SOLO, as SLOOP's: white keys 1-4 mute T1..T4, keys 5-8 solo them (no notes meanwhile)
 *   REC        tapped: REC on, and its page for the selected track (tap again, from any page: off). Meanwhile every
 *              knob that sweeps, turned while the music plays, is recorded: AUTOMATION (LFO 2/2). KNOB 1 the MODE:
 *              STEP: each key played is written at the cursor, which moves on (OCT- back a step, OCT+ a rest);
 *                    KNOB 2 the cursor, 3 the GATE of what is written
 *              LIVE: what is played goes in on the track's grid (its SEQ DIV, KNOB 2 here too), held as long as held;
 *                    stopped, REC waits: the first key starts PLAY and the recording (Pause, Rec, Play)
 *              held: CLEAR the track's steps, after a warning (let go before the bar is full: nothing happens); on
 *              LFO 2/2: the lane picked
 *   LFO        tap 1: the LFOs: four (white keys 1-4 pick one), KNOB 1 its TARGET (a knob that sweeps, on the selected
 *              track), 2 SHAPE (SINE, TRIANGLE, SAW, SQUARE, S&H, DRIFT, SMOOTH), 3 RATE (8 bars .. 1/16, on the tempo), 4
 *              DEPTH; tap 2: AUTOMATION, the lanes (KNOB 1 one of them, 2 its MUTE; white keys 1-8 mute them)
 *   ARP        tap 1: ARP, the selected track's arpeggiator over the keys held (KNOB 1 OFF, UP, DOWN, UP-DN, RANDOM,
 *              PLAYED; 2 RATE; 3 OCTAVES; 4 LATCH); tap 2: EVOLVE (KNOB 1 EVERY OFF..16 bars, 2 AMOUNT of the track that
 *              changes then, 3 GRAVITY: how much goes back to what it was); tap 3: ANSWER (KNOB 1 OFF / ON, the track's
 *              mode; 2 LISTEN: the KEYS or T1..T4; 3 VARY; 4 FADE: how many answers to a phrase of the keys). A phrase
 *              played on the keys of an ANSWER track (a bar without a key ends it) is answered, whatever it listens to
 *   HOME held  SETUP: KNOB 1 the PALETTE (pastel inks: DUSK, EMBER, SAKURA, LILAC, MINT, SEA, LEMON; PAPER, light),
 *              2 the TEXT (PIXEL: a 5 x 7 face; SMOOTH), 3 the SCENE; SELECT: LIGHTS, KNOB 1 the KEYS (PLAYED, SCALE:
 *              its notes glow, TRACK: and the track's notes light up, OFF, DARK: all glow, the notes played bright), 2
 *              the BUTTONS (ON, DIM, OFF, GLOW: all glow, the page's bright) (HOME: back)
 *   (always)   the music as it is is kept by itself (stopped, silent, 2 s after a change) and comes back at power-on
 *   SAVE       the 8 PROJECTS, as SLOOP's: a white key 1..8 tapped loads that project (in time, the music goes on),
 *              held a second saves into it (the sound drops out ~50 ms: a flash sector erased); SAVE again: back
 *              OCT+: NEW PROJECT, from a template (NONE, ALL MELODIC, COMBO, ALL ANSWERS: proj_new)
 *              (a project: the four tracks, their sounds and presets, the mixer, the sends and the effects, the tempo,
 *              the scale and the root)
 *   keys       play the selected track (chords too), and go out over USB-MIDI; OCT- OCT+ their octave (-2..+2)
 *   MASTER     the volume          MIDI in  notes play the selected track; a MIDI clock runs the transport
 * Every knob is heard at once: nothing to confirm.
 *
 * The rules of the chip (docs/RULES.md): integers only, no float, no 64-bit division. */
#include <stdint.h>
static void app_idle(void);
static void clock_rt(uint32_t st);
#define LCD_IDLE app_idle                       /* while the screen's DMA runs: MIDI in (platform.c) */
#define MIDI_RT_HOOK(st) clock_rt(st)           /* clock and transport as they arrive: kit_clock.h */
#define LCD_MIRROR 1                            /* what is painted also goes to FM-1 Mirror: kit_mirror.h */
#define CV_MAX (240u * 240u)                    /* a whole screen: the sunset (anm_scene.h) */
#define APP_NAME "ANEMOIA"
#include "platform.c"

/* ---- the brain and the voices: the sequencer's notes go straight to the pool (both in the audio ISR) */
#define ANM_TRACKS 4u
static void vp_note_on_mono(uint32_t t, uint32_t note, uint32_t vel);
static void vp_note_off(uint32_t t, uint32_t note);
#define ANM_NOTE_ON(t, note, vel) vp_note_on_mono((t), (note), (vel))
#define ANM_NOTE_OFF(t, note) vp_note_off((t), (note))
static void note_later(uint32_t t, uint32_t note, uint32_t vel, uint32_t q8);
#define ANM_NOTE_ON_LATER(t, note, vel, q8) note_later((t), (note), (vel), (q8))
#include "anm_core.h"
#include "anm_voice.h"
#include "anm_fx.h"                            /* the effects: DIST, CHORUS, REVERB, DELAY on sends */
#include "anm_punch.h"                          /* PUNCH-IN: FX held + a key, on the whole mix */
#include "anm_presets.h"                       /* the sound bank (PRESETS) */
#include "anm_scene.h"                         /* the sunset (HOME twice) */
static void vp_note_on_mono(uint32_t t, uint32_t note, uint32_t vel)
{
#if defined(DINGHY_HOST) && !defined(DINGHY_WEB)
    static int trace = -1;
    if (trace < 0) trace = getenv("ANM_TRACE") != 0;
    if (trace) printf("NOTE frame %u track %u note %u\n", vp_frames, t, note);   /* (tests/timing_test.py) */
#endif
    vp_note_on(t, note, vel, vp_poly[t]);
}

/* 24 a quarter, in the ISR, with the frame of this block where the tick falls. The ticks are kept, and the block is
 * rendered in pieces between them: each step starts on its own sample, not at the block's start */
#define TICKQ 32u
static uint32_t tickq_t[TICKQ], tickq_ofs[TICKQ], tickq_n;
static volatile uint32_t co_ticks;              /* SYNC MASTER: the ticks counted, sent as MIDI clock by clk_out() */
static void app_tick(uint32_t tick, uint32_t ofs)
{
    co_ticks++;
    if (tickq_n < TICKQ) { tickq_t[tickq_n] = tick; tickq_ofs[tickq_n] = ofs; tickq_n++; }
    else anm_tick(tick);                        /* (more than 32 ticks in one block: does not happen; in time anyway) */
}
#define CLOCK_TICK(tick, ofs) app_tick(tick, ofs)
#include "kit_clock.h"

/* MIDI in and the panel's keys play the selected track (kit_midi.h applies the pedal and the channel) */
static volatile uint32_t sel;                   /* the selected track, 0..3 */
#define MIDI_NOTE(on, note, vel) vp_post((on), sel, (note), (vel))
#define MIDI_PANIC() vp_post(0, 0, 127, 127)
#include "kit_midi.h"
#include "kit_mirror.h"                         /* FM-1 Mirror: the screen on a computer */
#define BACKUP_STOP() (vp_post(0, 0, 127, 127), clock_stop())
#include "kit_backup.h"
#include "anm_default.h"                        /* the project a new FM-1 finds in slot 1 (tools/default_project.py) */                         /* the backup page: settings, blobs, slots to a file and back */

/* the swing's late notes, on their own frame: q8 / 256 ticks after now (a tick: a 24th of the clock's quarter) */
static struct { uint32_t due; uint8_t t, note, vel; } pend[16];
static uint32_t pend_n;
static void note_later(uint32_t t, uint32_t note, uint32_t vel, uint32_t q8)
{
    uint32_t per_tick = (clk_q ? clk_q : 22050u) / 24u;
    if (pend_n >= 16u) { vp_note_on_mono(t, note, vel); return; }
    pend[pend_n].due = vp_frames + q8 * per_tick / 256u;
    pend[pend_n].t = (uint8_t)t; pend[pend_n].note = (uint8_t)note; pend[pend_n].vel = (uint8_t)vel;
    pend_n++;
}
static void pend_fire(uint32_t now)             /* the late notes due by now */
{
    uint32_t i = 0;
    while (i < pend_n)
        if ((int32_t)(pend[i].due - now) <= 0) {
            vp_note_on_mono(pend[i].t, pend[i].note, pend[i].vel);
            pend[i] = pend[--pend_n];
        } else i++;
}

static uint32_t was_running;
static volatile uint32_t audio_us;              /* the last block's render time, microseconds (the screen shows it) */
static volatile uint32_t cpu_acc, cpu_n, cpu_pk;  /* the blocks' times added up, how many, the longest (GLOBAL reads them) */

#ifdef DINGHY_HOST                              /* (the host has no tick counter: DINGHY_PERF=1 measures there) */
#define AUDIO_T0() 0u
#define AUDIO_US(t0) ((void)(t0), 0u)
#else
#define AUDIO_T0() fm1_ticks()
#define AUDIO_US(t0) ((fm1_ticks() - (t0)) / FM1_TICKS_PER_US)
#endif

/* ---- the PROJECTS: 8, one 4 KB flash sector each (blob_*). A load is handed to the audio interrupt (proj_req): it
 * takes the new song between two blocks, so the sequencer never reads half of one and half of another */
#define AT_COUNT 48u                            /* (the AUTOMATION targets, AT_N: proj_take checks against it) */
#define PROJ_VER 18u                            /* (2: 64 steps; 3: CHORD; 4: DRUM, ATLAS; 5: RANDOM; 6: MARKOV, ARP, EVOLVE,
                                                 * ANSWER; 7: 1.0; 8: the reverb's kinds; 9: 1.1, AUTOMATION; 10: LFOs, EUCLID,
                                                 * TREE; 11: MARKOV's DROP, room in the tracks; 12: the delay's TONE and WIDE,
                                                 * TAPE, AGE: the same size as 11, those four bytes then kept empty; 13: the
                                                 * STEP chords; 14: CHRD, VOIC a track's, as knobs; 15: ROOT, ANSWER's
                                                 * DROP, OFFSET, DELAY, BLINE's WANDER; 16: CHORD2's chords; 17: the
                                                 * tracks' INSERT; 18: the FILTERS' resonances, the MAIN FILTER) */
#define NPROJ 8u
/* AUTOMATION: up to 8 lanes, each a knob's value step by step on a track's steps (0xFF: nothing there), recorded
 * while REC is on and the music plays; LFO 2/2 lists them, each can be muted */
#define NLANE 8u
typedef struct { uint8_t tgt, trk, mute, used; uint8_t v[ANM_STEPS]; } lane_t;
static lane_t lane[NLANE];
static uint32_t arec;                           /* REC on: the knobs moved while the music plays are recorded */
static uint32_t lane_sel;                       /* LFO 2/2: the lane the knobs act on */
/* LFOs (LFO 1/2): four, each sways a knob's value (a target, as AUTOMATION's, on a track) by a SHAPE, at a RATE on the
 * tempo, DEPTH up and down (0: off) */
#define NLFO 4u
typedef struct { uint8_t tgt, trk, shape, rate, depth, rsv[3]; } lfo_t;   /* (tgt 0xFF: none) */
static lfo_t lfo[NLFO];
static volatile uint8_t lfo_new[NLFO];          /* its target just set (or a project taken): its base taken anew */
#define PROJ_HEAD_FIELDS                                                                                                 \
    anm_patch_t patch[ANM_TRACKS];                                                                                        \
    uint8_t level[ANM_TRACKS], pan[ANM_TRACKS], send[ANM_TRACKS][FX_N], pre_idx[ANM_TRACKS], pre_mod[ANM_TRACKS];
typedef struct { uint8_t ver, tempo, fx[8]; anm_song_t song; PROJ_HEAD_FIELDS lane_t lane[NLANE]; lfo_t lfo[NLFO];
                 uint8_t fxb[8], rsv[8]; uint8_t ins[ANM_TRACKS][4]; uint8_t flt[8]; } proj_t;   /* (ins: BITS, RATE, COMP, the FILTER ^ 64;
                                                 * flt: the four tracks' FILTER resonances, the MAIN FILTER ^ 64, its resonance; fxb: the delay's TONE, WIDE; TAPE, AGE; DUCK, its SOURCE,
                                                 * RELEASE: these three in 13's rsv, kept empty: off) */
typedef struct { uint8_t swing, solo, root, scale, chrd, voic; anm_track_v13_t trk[ANM_TRACKS]; } anm_song_v13_t;
typedef struct { uint8_t ver, tempo, fx[8]; anm_song_v13_t song; PROJ_HEAD_FIELDS lane_t lane[NLANE]; lfo_t lfo[NLFO];
                 uint8_t fxb[8], rsv[8]; } proj13_t;   /* (2.0 .. 2.2.1's) */
typedef struct { uint8_t swing, solo, root, scale, chrd, voic; anm_track_v14_t trk[ANM_TRACKS]; } anm_song_v14_t;
typedef struct { uint8_t ver, tempo, fx[8]; anm_song_v14_t song; PROJ_HEAD_FIELDS lane_t lane[NLANE]; lfo_t lfo[NLFO];
                 uint8_t fxb[8], rsv[8]; } proj14_t;   /* (2.3's) */
typedef struct { uint8_t swing, solo, root, scale, chrd, voic; anm_track_v15_t trk[ANM_TRACKS]; } anm_song_v15_t;
typedef struct { uint8_t ver, tempo, fx[8]; anm_song_v15_t song; PROJ_HEAD_FIELDS lane_t lane[NLANE]; lfo_t lfo[NLFO];
                 uint8_t fxb[8], rsv[8]; } proj15_t;   /* (2.3.1 .. 2.3.2's) */
typedef struct { uint8_t ver, tempo, fx[8]; anm_song_t song; PROJ_HEAD_FIELDS lane_t lane[NLANE]; lfo_t lfo[NLFO];
                 uint8_t fxb[8], rsv[8]; } proj16_t;   /* (2.4's: no INSERT) */
typedef struct { uint8_t ver, tempo, fx[8]; anm_song_t song; PROJ_HEAD_FIELDS lane_t lane[NLANE]; lfo_t lfo[NLFO];
                 uint8_t fxb[8], rsv[8]; uint8_t ins[ANM_TRACKS][4]; } proj17_t;   /* (2.4.1's tests: no FILTERS page) */
typedef struct { uint8_t ver, tempo, fx[4]; anm_song_v9_t song; PROJ_HEAD_FIELDS } proj7_t;   /* (1.0's) */
typedef struct { uint8_t ver, tempo, fx[8]; anm_song_v9_t song; PROJ_HEAD_FIELDS } proj8_t;
typedef struct { uint8_t ver, tempo, fx[8]; anm_song_v9_t song; PROJ_HEAD_FIELDS lane_t lane[NLANE]; } proj9_t;   /* (1.1's) */
typedef struct { uint8_t ver, tempo, fx[8]; anm_song_v10_t song; PROJ_HEAD_FIELDS lane_t lane[NLANE]; lfo_t lfo[NLFO];
                 uint8_t rsv[16]; } proj10_t;
typedef struct { uint8_t ver, tempo, fx[8]; anm_song_v12_t song; PROJ_HEAD_FIELDS lane_t lane[NLANE]; lfo_t lfo[NLFO];
                 uint8_t fxb[4], rsv[12]; } proj12_t;   /* (11's and 12's) */
_Static_assert(sizeof(proj_t) <= 4000u, "a project fits its 4 KB block");
static union {                                  /* an older project or autosave, read before it is brought up to date */
    proj7_t a; proj8_t b; proj9_t c; proj10_t d; proj12_t e; proj13_t f; proj14_t g; proj15_t h; proj16_t i; proj17_t j;
    struct { proj7_t p; uint8_t cur, sel, rsv[2]; } sa;
    struct { proj8_t p; uint8_t cur, sel, rsv[2]; } sb;
    struct { proj9_t p; uint8_t cur, sel, rsv[2]; } sc;
    struct { proj10_t p; uint8_t cur, sel, rsv[2]; } sd;
    struct { proj12_t p; uint8_t cur, sel, rsv[2]; } se;
    struct { proj13_t p; uint8_t cur, sel, rsv[2]; } sf;
    struct { proj14_t p; uint8_t cur, sel, rsv[2]; } sg;
    struct { proj15_t p; uint8_t cur, sel, rsv[2]; } sh;
    struct { proj16_t p; uint8_t cur, sel, rsv[2]; } si;
    struct { proj17_t p; uint8_t cur, sel, rsv[2]; } sj;
} legacy;
static void proj_fxb_old(proj_t *o)             /* a project from before 12: the delay as it was (that tone, in the
                                                 * middle), no TAPE, no AGE: it sounds as it did */
{
    o->fxb[0] = 58; o->fxb[1] = 0; o->fxb[2] = 0; o->fxb[3] = 0; o->fxb[4] = 0; o->fxb[5] = 0; o->fxb[6] = 50;
}
static void song_up_n(const uint8_t *head, const uint8_t *trk, uint32_t tsz, anm_song_t *o)   /* an older song: its
                                                 * tracks as they were (an old track is the start of a new one), what came
                                                 * since at its start */
{
    uint32_t t, j;
    o->swing = head[0]; o->solo = head[1]; o->root = head[2]; o->scale = head[3]; o->chrd = head[4]; o->voic = head[5];
    for (t = 0; t < ANM_TRACKS; t++) {
        anm_track_t *k = &o->trk[t];
        memset(k, 0, sizeof *k);
        k->ehits = 5; k->erot = 0; k->enote = 7; k->crule = 6; k->cdens = 40; k->cspan = 2; k->vmode = ANM_VM_POLY;
        k->glide = 0; k->mdrop = 0;
        k->width = 0; k->drift = 0; k->ovl = 0; k->ohold = 4; k->ahold = 1;
        k->dshift = 0; k->tkm = 0;
        for (j = 0; j < ANM_STEPS; j++) k->sx[j][0] = k->sx[j][1] = ANM_SX_NONE;
        memcpy(k, trk + t * tsz, tsz);
        if (tsz < sizeof(anm_track_v14_t)) {     /* (before 14: the song's chords, on each) */
            k->chrdv = anm_chrd_v(head[4] % ANM_NCHRD); k->voicv = anm_voic_v(head[5]);
        }
        if (tsz < sizeof(anm_track_v15_t)) { k->rootp = 0; k->adrop = 0; k->aoff = 0; k->adel = 0; k->bwander = 0; }   /* (before 15:
                                                 * no ROOT, no ANSWER DROP..; before 16, no CHORD2: its chords empty) */
    }
}
#define song_up(i, o) song_up_n(&(i)->swing, (const uint8_t *)(i)->trk, sizeof (i)->trk[0], (o))
static void proj_drum_open(proj_t *o)           /* before 2.4.1 a drum track's filter did nothing: open, so it sounds as it did */
{
    uint32_t t;
    for (t = 0; t < ANM_TRACKS; t++)
        if (o->patch[t].engine == ENG_DRUM) vp_drum_open(&o->patch[t]);
}
#define PROJ_COPY(o, i)                                                                                                  \
    do {                                                                                                                 \
        memset((o), 0, sizeof *(o));                                                                                     \
        (o)->tempo = (i)->tempo; song_up(&(i)->song, &(o)->song);                                                        \
        memcpy((o)->patch, (i)->patch, sizeof (o)->patch); memcpy((o)->level, (i)->level, sizeof (o)->level);            \
        memcpy((o)->pan, (i)->pan, sizeof (o)->pan); memcpy((o)->send, (i)->send, sizeof (o)->send);                     \
        memcpy((o)->pre_idx, (i)->pre_idx, sizeof (o)->pre_idx); memcpy((o)->pre_mod, (i)->pre_mod, sizeof (o)->pre_mod);\
        for (u = 0; u < NLFO; u++) { (o)->lfo[u].tgt = 0xFF; (o)->lfo[u].rate = 3; }                                    \
        proj_fxb_old(o); proj_drum_open(o);                                                                              \
        (o)->ver = PROJ_VER;                                                                                             \
    } while (0)
static void proj_up7(const proj7_t *i, proj_t *o)   /* 1.0's: the reverb a HALL, the chorus at its old rate */
{
    uint32_t u;
    PROJ_COPY(o, i);
    memcpy(o->fx, i->fx, 4); o->fx[4] = 1; o->fx[5] = 70; o->fx[6] = 50; o->fx[7] = 40;
}
static void proj_up8(const proj8_t *i, proj_t *o) { uint32_t u; PROJ_COPY(o, i); memcpy(o->fx, i->fx, 8); }
static void proj_up9(const proj9_t *i, proj_t *o)
{
    uint32_t u;
    PROJ_COPY(o, i); memcpy(o->fx, i->fx, 8); memcpy(o->lane, i->lane, sizeof o->lane);
}
static void proj_up12(const proj12_t *i, proj_t *o)   /* 11's and 12's (11: its delay, TAPE, AGE as they sounded) */
{
    uint32_t u;
    PROJ_COPY(o, i); memcpy(o->fx, i->fx, 8); memcpy(o->lane, i->lane, sizeof o->lane); memcpy(o->lfo, i->lfo, sizeof o->lfo);
    if (i->ver == 12u) memcpy(o->fxb, i->fxb, 4);
}
static void proj_up17(const proj17_t *i, proj_t *o)   /* 2.4.1's tests': the FILTERS page's at rest */
{
    memset(o, 0, sizeof *o);
    memcpy(o, i, sizeof *i);
    proj_drum_open(o);
    o->ver = PROJ_VER;
}
static void proj_up16(const proj16_t *i, proj_t *o)   /* 2.4's: all of it as it was, the INSERTs off */
{
    memset(o, 0, sizeof *o);
    memcpy(o, i, sizeof *i);
    proj_drum_open(o);
    o->ver = PROJ_VER;
}
static void proj_up15(const proj15_t *i, proj_t *o)   /* 2.3.1 .. 2.3.2's: the same but no CHORD2 */
{
    uint32_t u;
    PROJ_COPY(o, i); memcpy(o->fx, i->fx, 8); memcpy(o->lane, i->lane, sizeof o->lane); memcpy(o->lfo, i->lfo, sizeof o->lfo);
    memcpy(o->fxb, i->fxb, 8); memcpy(o->rsv, i->rsv, sizeof o->rsv);
}
static void proj_up14(const proj14_t *i, proj_t *o)   /* 2.3's: the same but no ROOT */
{
    uint32_t u;
    PROJ_COPY(o, i); memcpy(o->fx, i->fx, 8); memcpy(o->lane, i->lane, sizeof o->lane); memcpy(o->lfo, i->lfo, sizeof o->lfo);
    memcpy(o->fxb, i->fxb, 8); memcpy(o->rsv, i->rsv, sizeof o->rsv);   /* (rsv: the PITCH) */
}
static void proj_up13(const proj13_t *i, proj_t *o)   /* 2.0 .. 2.2.1's: the same but CHRD, VOIC the song's */
{
    uint32_t u;
    PROJ_COPY(o, i); memcpy(o->fx, i->fx, 8); memcpy(o->lane, i->lane, sizeof o->lane); memcpy(o->lfo, i->lfo, sizeof o->lfo);
    memcpy(o->fxb, i->fxb, 8);
}
static void proj_up10(const proj10_t *i, proj_t *o)
{
    uint32_t u;
    PROJ_COPY(o, i); memcpy(o->fx, i->fx, 8); memcpy(o->lane, i->lane, sizeof o->lane); memcpy(o->lfo, i->lfo, sizeof o->lfo);
}
_Static_assert(sizeof(proj_t) <= SECTOR_MAX, "a project fits a sector");
static proj_t proj_io;                          /* read into, written from (the main loop's) */
static volatile uint32_t proj_req;              /* 1: proj_io waits for the interrupt to take it */
static uint32_t proj_used, proj_cur = 0xFFu;    /* bit i: project i saved; the one loaded or saved last */
static uint8_t proj_tempo[NPROJ], proj_root[NPROJ], proj_scale[NPROJ];   /* (the page shows them) */
static uint8_t pre_idx[ANM_TRACKS] = {0xFF, 0xFF, 0xFF, 0xFF};   /* each track's preset (0xFF: its own sound, the demo's) */
static uint8_t pre_mod[ANM_TRACKS];             /* ...bent since (a knob of OSC, FILTER, ENV or PRESETS turned) */
static void proj_take(void)                     /* (in the interrupt) the loaded project becomes the music: the notes
                                                 * playing end, the steps go on from where the beat is */
{
    uint32_t t, f;
    anm_stop(); pend_n = 0;
    anm = proj_io.song;
    for (t = 0; t < ANM_TRACKS; t++) {
        anm_patch[t] = proj_io.patch[t];
        vp_level[t] = proj_io.level[t]; vp_pan[t] = proj_io.pan[t];
        vp_pitch[t] = (uint8_t)((proj_io.rsv[t] ^ 64u) & 127u);   /* (PITCH: kept as pitch ^ 64, an older one's 0 in tune) */
        for (f = 0; f < FX_N; f++) vp_send[t][f] = proj_io.send[t][f];
        pre_idx[t] = proj_io.pre_idx[t]; pre_mod[t] = proj_io.pre_mod[t];
        for (f = 0; f < INS_N; f++) vp_ins[t][f] = (uint8_t)((proj_io.ins[t][f] ^ (f == INS_FLT ? 64u : 0u)) & 127u);
        vp_tres[t] = (uint8_t)(proj_io.flt[t] & 127u);
    }
    vp_mflt = (uint8_t)((proj_io.flt[4] ^ 64u) & 127u); vp_mreso = (uint8_t)(proj_io.flt[5] & 127u);
    fxp.drive = proj_io.fx[0]; fxp.size = proj_io.fx[1]; fxp.dtime = proj_io.fx[2] % FX_NDT; fxp.dfb = proj_io.fx[3];
    fxp.rtype = proj_io.fx[4] % RV_NTYPE; fxp.rtone = proj_io.fx[5]; fxp.rmod = proj_io.fx[6]; fxp.crate = proj_io.fx[7];
    fxp.dtone = proj_io.fxb[0]; fxp.dwide = proj_io.fxb[1]; fxp.tape = proj_io.fxb[2]; fxp.age = proj_io.fxb[3];
    fxp.duck = proj_io.fxb[4]; fxp.dsrc = proj_io.fxb[5] & 1u; fxp.drel = proj_io.fxb[6] ? proj_io.fxb[6] : 50u;
    for (f = 0; f < NLANE; f++) { lane[f] = proj_io.lane[f]; if (lane[f].tgt >= AT_COUNT || lane[f].trk >= ANM_TRACKS) lane[f].used = 0; }
    for (f = 0; f < NLFO; f++) {
        lfo[f] = proj_io.lfo[f];
        if (lfo[f].tgt >= AT_COUNT || lfo[f].trk >= ANM_TRACKS) lfo[f].tgt = 0xFF;
        lfo_new[f] = 1;                         /* (the main loop takes its base again) */
    }
    for (t = 0; t < ANM_TRACKS; t++) { anm_pl[t].evo_dirty = 1; anm_pl[t].ans_n = 0; anm_pl[t].ans_keys = 0; anm_pl[t].mk_sig = 0; }
    proj_req = 0;
}

static void arp_tick(void);
static uint32_t arp_ft, arp_tk;                 /* ARP: frames into its tick, its ticks */
/* the master limiter: the output's ceiling is a hard clip, and a clipped mix crackles (a long reverb's tail over
 * the voices gets there). Each block's own peak is known before it leaves: the gain glides across the block to
 * what keeps that peak under LIM_CEIL, at once down, back up in ~0.3 s */
#define LIM_CEIL 30000
static int32_t lim_g = 32767;                   /* Q15 */
static void lim_block(int32_t *out, uint32_t n)
{
    uint32_t i, pk = 0, span;
    int32_t want = 32767, g0 = lim_g, g1, step;
    for (i = 0; i < 2u * n; i++) {
        uint32_t m = (uint32_t)(out[i] < 0 ? -out[i] : out[i]);
        if (m > pk) pk = m;
    }
    if (pk > LIM_CEIL) want = (int32_t)(((uint32_t)LIM_CEIL << 15) / pk);
    g1 = g0 + 64 > want ? want : g0 + 64;       /* (64 a block: from -6 dB back to 0 in ~0.3 s) */
    if (g1 > 32767) g1 = 32767;
    if ((g0 == 32767 && g1 == 32767) || !n) { lim_g = g1; return; }
    /* down: a glide over the first 32 frames, then held (a peak in those few is the hard clip's); up: over the block */
    span = g1 < g0 ? (n < 32u ? n : 32u) : n;
    step = (g1 - g0) / (int32_t)span;
    for (i = 0; i < n; i++) {
        int32_t g = i < span ? g0 + step * (int32_t)i : g1, a = out[2u * i], b = out[2u * i + 1u];
        a = a > 524287 ? 524287 : a < -524287 ? -524287 : a;   /* (32-bit: 3 bits off the top, the gain in Q12) */
        b = b > 524287 ? 524287 : b < -524287 ? -524287 : b;
        out[2u * i] = (a >> 3) * g >> 12;
        out[2u * i + 1u] = (b >> 3) * g >> 12;
    }
    lim_g = g1;
}

/* the METRONOME's clicks: each beat's tick, where it falls in the block; a click a short sine (1.76 kHz, the bar's first
 * 2.64 kHz), dying in ~25 ms; on while asked (GLOBAL: ON, or REC while REC is on) */
static uint32_t met_at[4], met_acc[4], met_n, met_ph, met_inc, met_left, met_on;   /* (met_on: the main loop says) */
static int32_t met_amp;
static void met_render(int32_t *out, uint32_t n)
{
    uint32_t i, c = 0, on = met_on;
    for (i = 0; i < n; i++) {
        int32_t y;
        if (c < met_n && met_at[c] <= i) {      /* (a beat here: a click starts) */
            if (on && clk_run) { met_inc = met_acc[c] ? 256850000u : 171400000u; met_amp = met_acc[c] ? 14000 : 9000; met_left = 1100u; met_ph = 0; }
            c++;
        }
        if (!met_left) continue;
        met_left--;
        met_ph += met_inc;
        y = vp_sine(met_ph) * met_amp >> 15;
        met_amp -= met_amp >> 8;                /* (~25 ms) */
        out[2u * i] += y; out[2u * i + 1u] += y;
    }
    met_n = 0;
}
static volatile int32_t mst_q15 = 32767;        /* GLO 1/2, the MIXER's MASTER: the whole mix (the MASTER knob after it) */
static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t t0 = AUDIO_T0();
    int32_t vol;
    uint32_t i;
    uint32_t at = 0, q = 0, base;
    if (proj_req) proj_take();                  /* a project loaded: between two blocks */
    {                                           /* the arps: their ticks from the tempo (in step with PLAY) */
        uint32_t fpt = clk_q ? clk_q / 24u : 110250u / (clk_tempo ? clk_tempo : 120u);
        if (clk_run && !was_running) { arp_ft = 0; arp_tk = 0; }
        arp_ft += n;
        while (fpt && arp_ft >= fpt) { arp_ft -= fpt; arp_tick(); }
    }
    {                                           /* a track's generator changed (by hand, a project): what it held ends
                                                 * now, all of it (a chord the new one would not know to let go) */
        static uint8_t gm[ANM_TRACKS] = {0xFFu, 0xFFu, 0xFFu, 0xFFu};
        for (i = 0; i < ANM_TRACKS; i++)
            if (anm.trk[i].mode != gm[i]) {
                if (gm[i] != 0xFFu) { anm_release(i); anm_ov_all_end(i); vp_track_off(i); }
                gm[i] = anm.trk[i].mode;
            }
    }
    for (i = 0; i < ANM_TRACKS; i++) {          /* (CHORDS, ATLAS: their voices together; a drum track: its kit's notes) */
        vp_poly[i] = anm.trk[i].mode == ANM_MODE_CHORD || anm.trk[i].mode == ANM_MODE_CHORD2 || anm.trk[i].mode == ANM_MODE_ATLAS || anm.trk[i].mode == ANM_MODE_ANSWER
                     || anm.trk[i].mode == ANM_MODE_BALLS || (anm.trk[i].mode == ANM_MODE_STEP && anm_has_chords(i))
                     || (anm.trk[i].ovl && anm_ovl_mode(anm.trk[i].mode));   /* (OVERLAP: the long notes under the next) */
        anm.trk[i].drum = anm_patch[i].engine == ENG_DRUM;
    }
    vp_duck_amt = (uint32_t)fxp.duck * 258u; vp_duck_src = fxp.dsrc;   /* (DUCKING: how much, on what, how long) */
    vp_duck_rel = (50u + (uint32_t)fxp.drel * 550u / 127u) * 441u / 10u;
    vp_drain();                                 /* the keys and MIDI since the last block */
    tickq_n = 0;
    clock_audio(n);                             /* the transport: the ticks of this block, with their frames */
    if (was_running && !clk_run) { anm_stop(); pend_n = 0; vp_all_off(); }   /* stopped: the held notes end, the late
                                                 * ones too, and any note still ringing (lost or not) */
    was_running = clk_run;
    base = vp_frames;
    pk_gate = clk_run ? -1 : 0;                 /* (PUNCH-IN: on the next 16th; stopped, at once) */
    while (at < n || q < tickq_n) {             /* render up to the next tick or late note, then let it play */
        uint32_t next = n, i;
        if (q < tickq_n) next = tickq_ofs[q] < n ? tickq_ofs[q] : n;
        for (i = 0; i < pend_n; i++) {
            int32_t d = (int32_t)(pend[i].due - base);
            if (d < (int32_t)at) d = (int32_t)at;
            if ((uint32_t)d < next) next = (uint32_t)d;
        }
        if (next > at) { vp_render(out + 2u * at, next - at); at = next; }
        pend_fire(base + at);
        while (q < tickq_n && (tickq_ofs[q] < n ? tickq_ofs[q] : n) <= at) {
            if (tickq_t[q] % 24u == 0u && met_n < 4u) { met_at[met_n] = at; met_acc[met_n++] = tickq_t[q] % 96u == 0u; }
            if (tickq_t[q] % 24u == 0u && fxp.duck && !fxp.dsrc) vp_duck_hit();   /* (DUCKING on the beat) */
            if (tickq_t[q] % 6u == 0u && pk_gate < 0) pk_gate = (int32_t)at;   /* (a 16th: PUNCH-IN may begin here) */
            anm_tick(tickq_t[q++]);
        }
        pend_fire(base + at);                   /* (a swing of 0 frames: at once) */
        if (at >= n && q >= tickq_n) break;
    }
    vol = (int32_t)(((int64_t)midi_vol_q15() * mst_q15) >> 15);
    if (vol < 32767)
        for (i = 0; i < 2u * n; i++) out[i] = (out[i] * vol) >> 15;
    punch_block(out, n);                        /* (FX held + a key: on the whole mix) */
    vp_main_filter(out, n);                     /* (the MAIN FILTER) */
    fx_tape(out, n);                            /* (TAPE, AGE: the cassette's colour) */
    met_render(out, n);                         /* (the METRONOME: clean, after the colour) */
    lim_block(out, n);
    audio_us = AUDIO_US(t0);
    cpu_acc += audio_us; cpu_n++;
    if (audio_us > cpu_pk) cpu_pk = audio_us;
}

/* ---- what survives a power-off (the song is not saved yet: next step) */
static uint32_t dirty, t_change;                /* the settings changed, and when */
#define SET_VER 2u
#define NTHEME 8u                               /* the palettes (THEMES, below) */
enum { SYNC_AUTO, SYNC_INT, SYNC_MASTER };      /* GLO 2/2: a MIDI clock leads; ours alone; ours, sent out too */
static const char *const SYNC_NAME[3] = {"AUTO", "INT", "MASTER"};
/* QUICK (SEL held): its four knobs, the FM-1's own (not a project's): each a page, a knob on it (4: SELECT), the track
 * and the LFO it was taken on (0xFF: the slot's own, out of the box: QK_DEF) */
static struct { uint8_t ver, oct, ch, tempo, root, scale, sync, scene, pal, font, keyl, btnl, metro, rsv[3], qk[4][4]; } set =
    {SET_VER, 0, 0, 120, 9, 1, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0},
     {{0xFF, 0, 0, 0}, {0xFF, 0, 0, 0}, {0xFF, 0, 0, 0}, {0xFF, 0, 0, 0}}};   /* (metro and after: since 1.3; older settings, 12 bytes,
                                                 * read as the start of these) */
/* the METRONOME (GLOBAL): OFF; REC: while REC is on; ON. A click on each beat, higher on the bar's first */
enum { MT_OFF, MT_REC, MT_ON, MT_N };
static const char *const MT_NAME[MT_N] = {"OFF", "REC", "ON"};
/* LIGHTS (SETUP 2/2): the keys lit as they are PLAYED; and the SCALE glowing; and the TRACK's notes lit as it plays them;
 * or OFF; or DARK, to play in the dark: every key glows, those played and the track's notes lit bright. The buttons'
 * lights ON, DIM, OFF, or GLOW: all glowing, the page's bright */
enum { KL_PLAYED, KL_SCALE, KL_TRACK, KL_OFF, KL_DARK, KL_N };
static const char *const KL_NAME[KL_N] = {"PLAYED", "SCALE", "TRACK", "OFF", "DARK"};
#define NBL 4u
static const char *const BL_NAME[NBL] = {"ON", "DIM", "OFF", "GLOW"};

#define MST_VOL() (127u - (set.rsv[0] & 127u))   /* the MASTER, 0..127 (kept as how far down: old settings, 0, are full) */
static void mst_set(void) { uint32_t v = MST_VOL(); mst_q15 = (int32_t)(v * v * 32767u / 16129u); }
static void set_check(void)
{
    if ((int8_t)set.oct < -2 || (int8_t)set.oct > 2) set.oct = 0;
    if (set.ch > 16u) set.ch = 0;
    if (set.tempo < 40u || set.tempo > 240u) set.tempo = 120;
    if (set.root > 11u) set.root = 9;
    if (set.scale >= ANM_NSCALE) set.scale = ANM_SCALE_MINOR;
    if (set.sync > SYNC_MASTER) set.sync = 0;
    if (set.scene >= SCENE_N) set.scene = 0;
    if (set.pal >= NTHEME) set.pal = 0;
    set.font &= 1u; set.keyl %= KL_N; set.btnl %= NBL; set.metro %= MT_N;
    {
        uint32_t i;
        for (i = 0; i < 4u; i++)                /* (a slot that makes no sense: back to its own) */
            if (set.qk[i][0] != 0xFFu && (set.qk[i][1] > 4u || set.qk[i][2] >= ANM_TRACKS || set.qk[i][3] >= 4u)) set.qk[i][0] = 0xFF;
    }
}

/* ---- the screen, as SLOOP lays it out: the four knobs on top (a dial, a label, a value: 62 px), the picture under
 * them (176 px). Each page says what its knobs are (page_knobs) and draws its picture (draw_visual) */
/* the palette: a dusk (the sunset's colours, anm_scene.h): plum for black, cream for white, mauve for grey */
/* the palettes (HOME held: SETUP): pastel inks on a dark ground (PAPER: the other way round). Each: the ground, the
 * text, the dimmed, the brightest, the grid, a selection, the accent, then the four tracks' colours */
typedef struct { const char *name; uint8_t c[11][3]; } theme_t;
static const theme_t THEMES[] = {
    {"DUSK", {{21, 12, 26}, {240, 216, 200}, {122, 96, 128}, {255, 236, 214}, {46, 32, 54}, {36, 23, 48}, {255, 170, 128},
              {255, 138, 106}, {184, 150, 224}, {240, 154, 184}, {255, 207, 122}}},
    {"EMBER", {{20, 12, 10}, {250, 222, 190}, {140, 100, 80}, {255, 240, 214}, {52, 32, 26}, {44, 26, 20}, {255, 160, 90},
               {255, 132, 84}, {255, 196, 120}, {232, 120, 104}, {250, 226, 160}}},
    {"SAKURA", {{24, 14, 22}, {252, 226, 236}, {150, 110, 130}, {255, 244, 248}, {56, 34, 50}, {44, 24, 40}, {255, 170, 200},
                {255, 160, 190}, {250, 206, 222}, {220, 150, 210}, {255, 196, 170}}},
    {"LILAC", {{16, 14, 30}, {230, 224, 250}, {120, 112, 160}, {246, 242, 255}, {40, 36, 66}, {32, 28, 56}, {190, 170, 255},
               {196, 170, 255}, {160, 190, 255}, {236, 170, 236}, {200, 230, 255}}},
    {"MINT", {{10, 22, 20}, {220, 250, 236}, {100, 150, 136}, {240, 255, 248}, {28, 52, 46}, {20, 42, 38}, {150, 240, 200},
              {140, 236, 196}, {190, 240, 150}, {150, 220, 240}, {240, 240, 160}}},
    {"SEA", {{10, 16, 28}, {220, 236, 252}, {100, 130, 160}, {240, 248, 255}, {26, 40, 62}, {20, 32, 52}, {140, 200, 255},
             {130, 196, 255}, {150, 240, 230}, {190, 170, 255}, {255, 220, 170}}},
    {"LEMON", {{18, 16, 10}, {252, 244, 200}, {150, 140, 96}, {255, 252, 230}, {50, 46, 30}, {40, 36, 22}, {255, 230, 140},
               {255, 226, 120}, {255, 190, 120}, {200, 236, 140}, {255, 246, 190}}},
    {"PAPER", {{238, 228, 210}, {64, 44, 52}, {150, 128, 126}, {32, 20, 26}, {214, 200, 182}, {224, 212, 194}, {200, 104, 84},
               {204, 96, 72}, {120, 96, 176}, {196, 90, 130}, {184, 136, 40}}},
};
_Static_assert(sizeof THEMES / sizeof THEMES[0] == NTHEME, "NTHEME: the palettes");
static uint16_t th_c[7], TRACK_COL[4], KNOB_COL[4], th_band[4], th_sun[4], th_keyg, th_keyd;
#define C_BG th_c[0]
#define C_TXT th_c[1]
#define C_OFF th_c[2]
#define C_HOT th_c[3]
#define C_GRID th_c[4]
#define C_SEL th_c[5]
#define C_ACC th_c[6]
#define C_EDIT th_band[2]
static uint16_t mix565(const uint8_t *a, const uint8_t *b, uint32_t t)   /* a towards b, t / 256 of the way */
{
    return RGB((a[0] * (256u - t) + b[0] * t) >> 8, (a[1] * (256u - t) + b[1] * t) >> 8, (a[2] * (256u - t) + b[2] * t) >> 8);
}
static uint32_t key_in_scale(uint32_t note)     /* a note of the scale (from its root)? */
{
    uint32_t sc = anm_tsc(sel), n = ANM_SCALE_N[sc], j, d = (note + 120u - (uint32_t)(anm_troot(sel) + 12) % 12u) % 12u;
    for (j = 0; j < n; j++) if (ANM_SCALE_ST[sc][j] == d) return 1;
    return 0;
}
static void led_btn(uint32_t id, int on)        /* a button's light, as LIGHTS sets: ON, DIM (the dim layer), OFF */
{
    fm1_led_key(id, on && (set.btnl == 0u || set.btnl == 3u));
    fm1_led_key_glow(id, set.btnl == 3u ? !on : on && set.btnl == 1u);
}
static void theme_set(uint32_t i)
{
    const theme_t *T = &THEMES[i % NTHEME];
    uint32_t k;
    for (k = 0; k < 7u; k++) th_c[k] = RGB(T->c[k][0], T->c[k][1], T->c[k][2]);
    for (k = 0; k < 4u; k++) TRACK_COL[k] = RGB(T->c[7 + k][0], T->c[7 + k][1], T->c[7 + k][2]);
    for (k = 0; k < 4u; k++) KNOB_COL[k] = TRACK_COL[(k + 1u) & 3u];
    for (k = 0; k < 4u; k++) th_band[k] = mix565(T->c[0], T->c[6], 14u + 18u * k);   /* the glow at the foot: ground to accent */
    th_keyg = mix565(T->c[0], T->c[6], 110u);   /* (LIGHTS: a key glowing, as drawn; a black one) */
    th_keyd = mix565(T->c[0], T->c[6], 60u);
    for (k = 0; k < 4u; k++) {                  /* the home's sun, faint: gold on top to coral at the horizon */
        uint8_t m[3]; uint32_t j;
        for (j = 0; j < 3u; j++) m[j] = (uint8_t)((T->c[10][j] * (3u - k) + T->c[7][j] * k) / 3u);
        th_sun[k] = mix565(T->c[0], m, 150u - 14u * k);
    }
}
/* ---- text: the 5 x 7 pixel face (TEXT PIXEL) or the smooth one (Terminus 16, TEXT SMOOTH); both sit in a 16 px line */
#include "anm_font5.h"
static int32_t tw(const char *s)                /* its width */
{
    int32_t w = 0;
    if (set.font) return text_w(&FONT_S, s);
    while (*s++) w += 6;
    return w ? w - 1 : 0;
}
static int32_t tx(int32_t x, int32_t y, const char *s, uint16_t c)   /* drawn at x, its line at y; the end x */
{
    if (set.font) return cv_text(x, y, &FONT_S, s, c);
    y += 5;
    for (; *s; s++, x += 6) {
        uint32_t ch = (uint8_t)*s, r, b;
        if (ch < 32u || ch > 126u) ch = '?';
        for (r = 0; r < 7u; r++) {
            uint32_t bits = FONT5[ch - 32u][r];
            for (b = 0; b < 5u; b++) if (bits >> (4u - b) & 1u) cv_pset(x + (int32_t)b, y + (int32_t)r, c);
        }
    }
    return x;
}
#define KEY0 53u                                /* key 0 = F3 */
#define STRIP_H 62
#define VIS_Y 64
#define VIS_H 176
static int black(uint32_t note) { return (0x54Au >> (note % 12u)) & 1u; }
static const char *const NOTE_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

static char *put(char *p, const char *a) { while (*a) *p++ = *a++; *p = 0; return p; }
static char *put_u(char *p, uint32_t v)
{
    char b[10];
    uint32_t n = 0;
    do { b[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (n) *p++ = b[--n];
    *p = 0;
    return p;
}
static void put_ms(char *p, uint32_t ms)        /* 12ms, 340ms, 1.2s */
{
    if (ms < 1000u) { p = put_u(p, ms); put(p, "ms"); }
    else { p = put_u(p, ms / 1000u); *p++ = '.'; *p++ = (char)('0' + ms / 100u % 10u); *p = 0; put(p, "s"); }
}
static void put_hz(char *p, uint32_t hz)        /* 440Hz, 2.4k, 12k */
{
    if (hz < 1000u) { p = put_u(p, hz); put(p, "Hz"); }
    else if (hz < 10000u) { p = put_u(p, hz / 1000u); *p++ = '.'; *p++ = (char)('0' + hz / 100u % 10u); *p = 0; put(p, "k"); }
    else { p = put_u(p, hz / 1000u); put(p, "k"); }
}

enum { PG_STEPS, PG_OSC, PG_MIX, PG_FILTER, PG_VOICE, PG_AMP, PG_FENV, PG_GLOBAL, PG_SCALE, PG_SCALE2, PG_TKEY, PG_SEQ, PG_SEQ2, PG_SEQ3, PG_FX, PG_FX2, PG_FXR, PG_FXD, PG_FXK, PG_PRESET, PG_SAVE, PG_REC, PG_ARP, PG_EVO, PG_ANS, PG_LFO, PG_AUTO, PG_SETUP, PG_SETUP2, PG_SCENE, PG_MIXER, PG_QUICK, PG_NEW, PG_TUNE, PG_ANS2, PG_FXI, PG_FLT, PG_N };
static const char *const PAGE_NAME[PG_N] = {"STEPS", "OSC", "MIX", "FILTER", "VOICE", "AMP ENV", "FILTER ENV", "GLOBAL", "SCALE", "CHORD", "TRACK KEY", "SEQ", "STEPS", "OVERLAP", "SENDS", "COLOR", "REVERB", "DELAY", "DUCKING", "PRESETS", "PROJECTS", "REC", "ARP", "EVOLVE", "ANSWER", "LFO", "AUTOMATION", "SETUP", "LIGHTS", "", "MIXER", "QUICK", "NEW PROJECT", "TUNE", "ANSWER 2", "INSERT", "FILTERS"};
/* SAVE, OCT+: the NEW PROJECT page's templates (proj_new) */
enum { TPL_NONE, TPL_MELODIC, TPL_COMBO, TPL_ANSWERS, TPL_N };
static const char *const TPL_NAME[TPL_N] = {"NONE", "ALL MELODIC", "COMBO", "ALL ANSWERS"};
static uint32_t tpl_sel;
static const char *const SUBW_NAME[SUBW_N] = {"SINE", "TRI", "SQUARE", "SAW", "PULSE"};
static const char *const CHIPW_NAME[CHIPW_N] = {"1-BIT", "2-BIT", "4-BIT", "8-BIT"};
static const char *const FLT_NAME[FLT_N] = {"LP", "BP", "HP"};
static const char *const ENG_NAME[ENG_N] = {"SUB", "CHIP", "DRUM", "FM"};

typedef struct { const char *label; char value[10]; int32_t bar; } knob_t;
/* a track's division: ticks a step (24 a quarter), slowest to fastest */
static const uint8_t DIV_TICKS[] = {192, 96, 48, 24, 12, 8, 6, 4, 3};   /* (2 bars, a bar, a half: for slow, held notes) */
static const char *const DIV_NAME[] = {"2 BARS", "1 BAR", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
#define NDIV 9
#define ARP_DIV 3u                              /* (the ARP's rates: from 1/4, as they were) */
#define NARPDIV 6
static const uint8_t LEN_OPT[] = {4, 8, 16, 32, 64};
#define NLEN 5
static uint32_t len_index(uint32_t l) { uint32_t i; for (i = 0; i < NLEN; i++) if (LEN_OPT[i] >= l) return i; return NLEN - 1u; }
static uint32_t seq_page;                       /* SEQ 2/2: which 16 steps the white keys are (0..3) */
static uint32_t c2_sel;                         /* CHORD2 (SEQ): the step its knobs and the keys set */
static uint32_t seq_pages(void) { uint32_t l = anm_len(sel); return l > 16u ? l / 16u : 1u; }
static uint32_t div_index(uint32_t d) { uint32_t i; for (i = 0; i < NDIV; i++) if (DIV_TICKS[i] == d) return i; return 6; }   /* bar 0..127, -1: a choice (no dial) */
static uint32_t sel_down, sel_t, quick_prev;   /* SEL: held since sel_t (QUICK); the page to go back to */
static uint32_t hold_lock;                      /* a held menu locked by HOME: 1 FX, 2 GLO, 3 SEL (0: none) */
static uint32_t glo_down, glo_used, glo_t;     /* GLO: held since glo_t; a key used meanwhile (then no tap) */
static uint32_t fx_down, fx_used, fx_t, pk_key = 0xFFu;
static const char *toast;                       /* a word shown a moment (OVERLAP's warning) */
static uint32_t toast_t;   /* FX held (its keys the PUNCH-IN), a key used meanwhile,
                                                 * since when; the key holding an effect */
static uint32_t scene_label_t = 0xFFFF0000u;    /* SELECT turned on a scene: when (its name shows a moment) */
static uint32_t page = PG_SCENE, edit, boot_title = 1;   /* power-on: the sunset with the name, then the steps */
static uint32_t rec_mode, rec_cur, rec_gate = 1, rec_back = 0;   /* REC: STEP (0) or LIVE (1), the cursor, the gate,
                                                 * the page to go back to */
#define REC_STEP 0u
#define REC_LIVE 1u
static const char *const REC_MODE_NAME[2] = {"STEP", "LIVE"};
static const char *const REC_GATE_NAME[4] = {"25%", "50%", "75%", "100%"};
static uint32_t rec_down, rec_t, rec_cleared, rec_clr_t = 0xFFFF0000u;   /* REC held since, the clear done, when */
static uint8_t rec_kstep[27];                   /* LIVE: the step key k wrote (+1), and the tick it began */
static uint32_t rec_ktick[27];
/* ARP: the keys held for each track (as played; the main loop writes, the interrupt reads), what sounds, when it ends */
static const char *const ARP_NAME[6] = {"OFF", "UP", "DOWN", "UP-DN", "RANDOM", "PLAYED"};
static volatile uint8_t arp_keys[ANM_TRACKS][8], arp_nk[ANM_TRACKS];
static uint32_t arp_i[ANM_TRACKS], arp_off[ANM_TRACKS], arp_rng = 0x2545F491u;
static volatile uint32_t arp_note[ANM_TRACKS];  /* the note sounding (+1), for the screen */
static uint32_t arp_held_any;                   /* (LATCH: a new chord once all the keys were let go) */
/* ANSWER: a phrase of the keys being heard (ms; the interrupt gets it as anm_seed) */
static struct { uint32_t n, t0, last; uint16_t pos[ANM_ANS_MAX]; int8_t deg[ANM_ANS_MAX]; } seed_b;
static const char *const LISTEN_NAME[5] = {"KEYS", "T1", "T2", "T3", "T4"};
/* ARP, one tick (24 a quarter, from the tempo, running or not): each track with its arp on and keys held steps on
 * at its RATE; a note lasts half a step */
static uint32_t arp_seq(uint32_t t, uint32_t i)   /* the i-th note of track t's arp (UP, DOWN, UP-DN, RANDOM, PLAYED) */
{
    const anm_track_t *k = &anm.trk[t];
    uint32_t nk = arp_nk[t], oct = k->arpoct ? (k->arpoct > 3u ? 3u : k->arpoct) : 1u, tot, j, a, b, srt[8];
    if (!nk) return 60u;
    if (nk > 8u) nk = 8u;
    for (j = 0; j < nk; j++) srt[j] = arp_keys[t][j];
    if (k->arp != 5u)                           /* (all but PLAYED: lowest first) */
        for (a = 1; a < nk; a++) for (b = a; b > 0 && srt[b] < srt[b - 1u]; b--) { uint32_t x = srt[b]; srt[b] = srt[b - 1u]; srt[b - 1u] = x; }
    if (k->drum) oct = 1u;                      /* (the drums: no octaves) */
    tot = nk * oct;
    switch (k->arp) {
    case 2u: i = tot - 1u - i % tot; break;     /* DOWN */
    case 3u: if (tot > 1u) { i %= 2u * tot - 2u; if (i >= tot) i = 2u * tot - 2u - i; } else i = 0; break;   /* UP-DN */
    case 4u: arp_rng ^= arp_rng << 13; arp_rng ^= arp_rng >> 17; arp_rng ^= arp_rng << 5; i = arp_rng % tot; break;
    default: i %= tot; break;
    }
    a = srt[i % nk] + 12u * (i / nk);
    return a > 127u ? 127u : a;
}
static void arp_tick(void)
{
    uint32_t t;
    for (t = 0; t < ANM_TRACKS; t++) {
        const anm_track_t *k = &anm.trk[t];
        uint32_t div = DIV_TICKS[ARP_DIV + k->arprate % NARPDIV];
        if (arp_off[t] && !--arp_off[t] && arp_note[t]) { vp_note_off(t, arp_note[t] - 1u); arp_note[t] = 0; }
        if (!k->arp || !arp_nk[t]) {
            if (arp_note[t]) { vp_note_off(t, arp_note[t] - 1u); arp_note[t] = 0; }
            arp_i[t] = 0;
            continue;
        }
        if (arp_tk % div) continue;
        if (arp_note[t]) vp_note_off(t, arp_note[t] - 1u);
        arp_note[t] = arp_seq(t, arp_i[t]++) + 1u;
        vp_note_on(t, arp_note[t] - 1u, 100, 0);
        arp_off[t] = div / 2u ? div / 2u : 1u;
    }
    arp_tk++;
}

static uint32_t redraw_all;                     /* the palette or the text changed: the whole screen again */
static uint32_t home_down, home_t, home_held;    /* HOME: pressed since home_t; held long enough: SETUP */
static uint32_t show_voices;                    /* the voices sounding (GLOBAL, 4 times a second) */

static int32_t clamp127(int32_t v) { return v < 0 ? 0 : v > 127 ? 127 : v; }
static int32_t step_in(int32_t v, int32_t e, int32_t n) { v += e; return v < 0 ? 0 : v >= n ? n - 1 : v; }   /* a list: stops at its ends */
static void ans_knob(anm_track_t *tk, uint32_t i, int32_t e)   /* ANSWER's knobs (SEQ, ARP 3/3): 1 LISTEN, 2 VARY, 3 FADE */
{
    if (i == 1u) tk->alisten = (uint8_t)step_in(tk->alisten, e, 5);
    if (i == 2u) tk->avary = (uint8_t)clamp127(tk->avary + 2 * e);
    if (i == 3u) tk->afade = (uint8_t)(1 + step_in(tk->afade ? tk->afade - 1 : 0, e, 16));
}

/* ---- AUTOMATION: what a knob moves (its target), recorded on a lane while REC is on and the music plays, played
 * back step by step. The generators' knobs (SEQ, ARP, EVOLVE, ANSWER) and the lists (waves, types) are not
 * recorded: only the knobs that sweep */
enum { AT_CUT, AT_RESO, AT_ENV, AT_A, AT_D, AT_S, AT_R, AT_FA, AT_FD, AT_FS, AT_FR, AT_SUB, AT_NOISE, AT_PW, AT_IDX,
       AT_FB, AT_MDEC, AT_VOL, AT_PAN, AT_S0, AT_S1, AT_S2, AT_S3,
       AT_SWING, AT_DECAY, AT_TONE, AT_MOD, AT_DRIVE, AT_CRATE, AT_FEED,
       AT_DTONE, AT_DWIDE, AT_TAPE, AT_AGE,     /* (12: the delay's TONE, WIDE; TAPE, AGE: all the tracks' too) */
       AT_WIDTH, AT_DRIFT,                      /* (12: a track's own again) */
       AT_DUCK, AT_DREL,                        /* (13: DUCK, its RELEASE: all the tracks') */
       AT_CHRD, AT_VOIC,                        /* (14: CHORDS, a track's chord kind and voicing) */
       AT_PITCH,                                /* (14: TUNE, a track's PITCH) */
       AT_BITS, AT_RATE, AT_COMP, AT_DJF,       /* (17: a track's INSERT) */
       AT_TRES, AT_MFLT, AT_MRESO,              /* (18: the track FILTER's resonance, the MAIN FILTER, its resonance) */
       AT_N };                                  /* (kept in the projects: new ones only ever at the end) */
_Static_assert(AT_N == AT_COUNT, "AT_COUNT is AT_N");
#define AT_IS_GLOBAL(t) (((t) >= AT_SWING && (t) < AT_WIDTH) || (t) == AT_DUCK || (t) == AT_DREL)   /* (all the tracks':
                                                 * not on one) */
#define AT_STEPPED(t) ((t) == AT_CHRD || (t) == AT_VOIC)   /* (a list, not a sweep: recorded where the knob comes to rest) */
static const char *const AT_NAME[AT_N] = {"CUTOFF", "RESO", "FLT ENV", "ATTACK", "DECAY", "SUSTAIN", "RELEASE",
    "F ATTACK", "F DECAY", "F SUSTAIN", "F RELEASE", "SUB", "NOISE", "PW", "FM INDEX", "FM FDBK", "FM DECAY", "VOLUME",
    "PAN", "DIST", "CHORUS", "REVERB", "DELAY", "SWING", "RV DECAY", "RV TONE", "RV MOD", "DRIVE", "CHO RATE", "FEEDBACK",
    "DLY TONE", "DLY WIDE", "TAPE", "AGE", "WIDTH", "DRIFT", "DUCK", "DUCK REL", "CHORD", "VOICING", "PITCH",
    "BITS", "RATE", "COMP", "FILTER", "RESO", "MAIN FILTER", "MAIN RESO"};
static uint8_t *at_ptr(uint32_t tgt, uint32_t t)   /* the byte a target is, on track t */
{
    anm_patch_t *p = &anm_patch[t & 3u];
    switch (tgt) {
    case AT_CUT: return &p->cutoff;   case AT_RESO: return &p->reso;    case AT_ENV: return &p->envamt;
    case AT_A: return &p->a;          case AT_D: return &p->d;          case AT_S: return &p->s;
    case AT_R: return &p->r;          case AT_FA: return &p->fa;        case AT_FD: return &p->fd;
    case AT_FS: return &p->fs;        case AT_FR: return &p->fr;        case AT_SUB: return &p->sub;
    case AT_NOISE: return &p->noise;  case AT_PW: return &p->pw;        case AT_IDX: return &p->fmidx;
    case AT_FB: return &p->fmfb;      case AT_MDEC: return &p->fmdec;   case AT_VOL: return &vp_level[t & 3u];
    case AT_PAN: return &vp_pan[t & 3u];
    case AT_S0: case AT_S1: case AT_S2: case AT_S3: return &vp_send[t & 3u][tgt - AT_S0];
    case AT_SWING: return &anm.swing; case AT_DECAY: return &fxp.size;  case AT_TONE: return &fxp.rtone;
    case AT_MOD: return &fxp.rmod;    case AT_DRIVE: return &fxp.drive; case AT_CRATE: return &fxp.crate;
    case AT_FEED: return &fxp.dfb;
    case AT_DTONE: return &fxp.dtone; case AT_DWIDE: return &fxp.dwide; case AT_TAPE: return &fxp.tape;
    case AT_AGE: return &fxp.age;       case AT_WIDTH: return &anm.trk[t & 3u].width;
    case AT_DUCK: return &fxp.duck;     case AT_DREL: return &fxp.drel;
    case AT_CHRD: return &anm.trk[t & 3u].chrdv;   case AT_VOIC: return &anm.trk[t & 3u].voicv;
    case AT_PITCH: return &vp_pitch[t & 3u];
    case AT_BITS: case AT_RATE: case AT_COMP: case AT_DJF: return &vp_ins[t & 3u][tgt - AT_BITS];
    case AT_TRES: return &vp_tres[t & 3u];
    case AT_MFLT: return &vp_mflt;
    case AT_MRESO: return &vp_mreso;
    default: return &anm.trk[t & 3u].drift;
    }
}
static uint32_t knob_tgt(uint32_t pg, uint32_t i)   /* what KNOB i sweeps on page pg (0xFF: nothing recorded) */
{
    const anm_patch_t *p = &anm_patch[sel];
    static const uint8_t AMP[4] = {AT_A, AT_D, AT_S, AT_R}, FENV[4] = {AT_FA, AT_FD, AT_FS, AT_FR};
    if (fx_down && pg == page) return i == 3u ? AT_DJF : i == 2u ? AT_MFLT : 0xFFu;   /* (FX held: KNOB 3 the MAIN FILTER,
                                                 * KNOB 4 the track's, the rest nothing) */
    switch (pg) {
    case PG_STEPS: return i == 0u ? AT_VOL : i == 2u ? AT_SWING : i == 3u ? AT_PAN : 0xFFu;
    case PG_FX: return AT_S0 + i;
    case PG_FXR: return i == 1u ? AT_DECAY : i == 2u ? AT_TONE : i == 3u ? AT_MOD : 0xFFu;
    case PG_FX2: return i == 0u ? AT_DRIVE : i == 1u ? AT_CRATE : i == 2u ? AT_TAPE : AT_AGE;
    case PG_FXD: return i == 1u ? AT_FEED : i == 2u ? AT_DTONE : i == 3u ? AT_DWIDE : 0xFFu;
    case PG_FXK: return i == 0u ? AT_DUCK : i == 2u ? AT_DREL : 0xFFu;
    case PG_FXI: return i < 3u ? AT_BITS + i : 0xFFu;
    case PG_FLT: return i == 0u ? AT_DJF : i == 1u ? AT_TRES : i == 2u ? AT_MFLT : AT_MRESO;
    case PG_SCALE2: return i == 0u ? AT_CHRD : i == 1u ? AT_VOIC : 0xFFu;
    case PG_TUNE: return i == 0u ? AT_PITCH : 0xFFu;
    case PG_VOICE: return p->engine == ENG_DRUM ? 0xFFu : i == 2u ? AT_WIDTH : i == 3u ? AT_DRIFT : 0xFFu;
    case PG_PRESET:
        if (p->engine == ENG_DRUM) return 0xFFu;
        return i == 0u ? (p->engine == ENG_FM ? AT_IDX : 0xFFu) : i == 1u ? AT_CUT : i == 2u ? AT_A : AT_R;
    case PG_OSC: return p->engine == ENG_FM ? (i == 2u ? AT_IDX : i == 3u ? AT_FB : 0xFFu) : 0xFFu;
    case PG_MIX:
        if (p->engine == ENG_FM) return i == 3u ? AT_MDEC : 0xFFu;
        if (p->engine != ENG_SUB) return 0xFFu;
        return i == 0u ? AT_SUB : i == 1u ? AT_NOISE : i == 2u && p->swave == SUBW_PULSE ? AT_PW : 0xFFu;
    case PG_FILTER: return i == 1u ? AT_CUT : i == 2u ? AT_RESO : i == 3u ? AT_ENV : 0xFFu;
    case PG_AMP: return p->engine == ENG_DRUM ? 0xFFu : AMP[i & 3u];
    case PG_FENV: return FENV[i & 3u];          /* (a drum track's too: its FILTER's envelope, each hit) */
    default: return 0xFFu;
    }
}
static uint32_t lane_sw[NLANE];                 /* a stepped target (CHORD, VOICING) being recorded: the step its sweep
                                                 * began on (+1; 0: none) */
static uint32_t lane_touch[NLANE], lane_last[NLANE], lane_play[NLANE];   /* turned by hand when; the step written
                                                 * last (+1), played last (+1) */
static uint32_t lane_full_t = 0xFFFF0000u;      /* no lane left: when (the message shows a moment) */
static uint32_t lane_find(uint32_t tgt, uint32_t t)   /* the lane of a target (on track t), or NLANE */
{
    uint32_t l;
    for (l = 0; l < NLANE; l++)
        if (lane[l].used && lane[l].tgt == tgt && (AT_IS_GLOBAL(tgt) || lane[l].trk == t)) return l;
    return NLANE;
}
static void lane_clear(uint32_t l)
{
    memset(&lane[l], 0, sizeof lane[l]);
    lane_last[l] = lane_play[l] = 0;
}
static void auto_knob(uint32_t i)               /* KNOB i was turned: its lane is held by hand a moment (it plays
                                                 * nothing meanwhile); REC on and playing: recorded where the track is */
{
    uint32_t tgt = knob_tgt(page, i), l, pos;
    if (tgt == 0xFFu) return;
    l = lane_find(tgt, sel);
    if (l == NLANE) {
        if (!arec || !clk_run) return;
        for (l = 0; l < NLANE && lane[l].used; l++) {}
        if (l == NLANE) { lane_full_t = fm1_ms; return; }
        memset(lane[l].v, 0xFF, sizeof lane[l].v);
        lane[l].tgt = (uint8_t)tgt; lane[l].trk = (uint8_t)sel; lane[l].mute = 0; lane[l].used = 1;
        lane_last[l] = 0;
    }
    lane_touch[l] = fm1_ms;
    if (!arec || !clk_run) return;
    pos = anm_pl[lane[l].trk].pos % ANM_STEPS;
    lane[l].v[pos] = *at_ptr(tgt, lane[l].trk);
    lane_last[l] = lane_play[l] = pos + 1u;
}
static void auto_run(void)                      /* the main loop's: each lane, at each new step of its track */
{
    uint32_t l;
    for (l = 0; l < NLANE; l++) {
        lane_t *a = &lane[l];
        uint32_t pos, len, held;
        if (!a->used) continue;
        len = anm_len(a->trk); len = len ? (len > ANM_STEPS ? ANM_STEPS : len) : 1u;
        pos = anm_pl[a->trk].pos % len;
        held = fm1_ms - lane_touch[l] < 350u;
        if (!clk_run) { lane_last[l] = lane_play[l] = 0; lane_sw[l] = 0; continue; }
        if (held && arec) {                     /* being recorded: every step passed takes the knob's value */
            uint8_t v = *at_ptr(a->tgt, a->trk);
            uint32_t j = lane_last[l] && lane_last[l] != pos + 1u ? lane_last[l] % len : pos, n = 0;   /* (from the step
                                                 * after the last one written) */
            if (!lane_sw[l]) lane_sw[l] = j + 1u;
            while (j != pos && n++ < len) { a->v[j] = v; j = (j + 1u) % len; }
            a->v[pos] = v;
            lane_last[l] = lane_play[l] = pos + 1u;
            continue;
        }
        if (lane_sw[l]) {                       /* the knob come to rest: a list's target (CHORD, VOICING) keeps only where
                                                 * it stopped, over all the steps its turn went by (not the kinds between) */
            if (AT_STEPPED(a->tgt) && lane_last[l]) {
                uint8_t v = *at_ptr(a->tgt, a->trk);
                uint32_t j = (lane_sw[l] - 1u) % len, end = lane_last[l] % len, n = 0;
                do { a->v[j] = v; j = (j + 1u) % len; } while (j != end && n++ < len);
            }
            lane_sw[l] = 0;
        }
        lane_last[l] = 0;
        if (held || a->mute || lane_play[l] == pos + 1u) continue;
        lane_play[l] = pos + 1u;
        if (a->v[pos] != 0xFFu) *at_ptr(a->tgt, a->trk) = a->v[pos] > 127u ? 127u : a->v[pos];
    }
}
static uint32_t lane_count(void) { uint32_t l, n = 0; for (l = 0; l < NLANE; l++) n += lane[l].used; return n; }
/* ---- LFOs: each sways its target round a base: the value as last set by anything else (a knob, AUTOMATION, a preset,
 * a project), taken back whenever the value is found other than the LFO left it. The phase runs on the tempo, and
 * starts again with PLAY and at each of its cycles' starts on the clock */
enum { LS_SINE, LS_TRI, LS_SAW, LS_SQUARE, LS_SH, LS_DRIFT, LS_SMOOTH, LS_N };
static const char *const LS_NAME[LS_N] = {"SINE", "TRIANGLE", "SAW", "SQUARE", "S&H", "DRIFT", "SMOOTH"};
#define NLRATE 8u
static const uint16_t LR_TICKS[NLRATE] = {768, 384, 192, 96, 48, 24, 12, 6};
static const char *const LR_NAME[NLRATE] = {"8 BARS", "4 BARS", "2 BARS", "1 BAR", "1/2", "1/4", "1/8", "1/16"};
static uint32_t lfo_sel;                        /* LFO 1/2: the one the knobs set (white keys 1-4) */
static uint32_t lfo_ph[NLFO], lfo_t0, lfo_rnd = 0x2545F491u;
static int32_t lfo_sh[NLFO][2], lfo_out[NLFO];  /* S&H, DRIFT: the value now and the next; the swing now (+-32767) */
static int16_t lfo_base[NLFO], lfo_wrote[NLFO]; /* the value it sways round; what it wrote last (-1: nothing) */
static int32_t lfo_wave(uint32_t l)             /* its shape at its phase: -32767 .. 32767 */
{
    uint32_t ph = lfo_ph[l], x = ph >> 16;
    switch (lfo[l].shape % LS_N) {
    case LS_TRI: return x < 32768u ? (int32_t)x * 2 - 32767 : (int32_t)(65535u - x) * 2 - 32767;
    case LS_SAW: return 32767 - (int32_t)x;
    case LS_SQUARE: return ph < 0x80000000u ? 32767 : -32767;
    case LS_SH: return lfo_sh[l][0];
    case LS_DRIFT: return lfo_sh[l][0] + (((lfo_sh[l][1] - lfo_sh[l][0]) >> 1) * (int32_t)(x >> 1) >> 14);
    case LS_SMOOTH: {                           /* SMOOTH: to the next random value along a curve (3t^2 - 2t^3), no
                                                 * corners */
        int32_t t = (int32_t)(x >> 1), t2 = t * t >> 15, w = (3 * t2 - (2 * t2 * t >> 15));
        return lfo_sh[l][0] + (int32_t)((int64_t)(lfo_sh[l][1] - lfo_sh[l][0]) * w >> 15);
    }
    default: return vp_sine(ph);
    }
}
static int32_t lfo_rand(void) { lfo_rnd ^= lfo_rnd << 13; lfo_rnd ^= lfo_rnd >> 17; lfo_rnd ^= lfo_rnd << 5; return (int32_t)(lfo_rnd >> 16) - 32768; }
static void lfo_park(void)                      /* each target back on its base (before the music is kept) */
{
    uint32_t l;
    for (l = 0; l < NLFO; l++)
        if (lfo[l].tgt < AT_N && lfo_wrote[l] >= 0) {
            uint8_t *v = at_ptr(lfo[l].tgt, lfo[l].trk);
            if (*v == (uint8_t)lfo_wrote[l]) *v = (uint8_t)lfo_base[l];
            lfo_wrote[l] = -1;
        }
}
static void lfo_run(void)                       /* the main loop's: the phases on, the targets swayed */
{
    uint32_t l, dt = fm1_ms - lfo_t0, bpm10 = clock_bpm10(), run = clk_run;
    uint64_t pos = run ? clock_pos() : 0;       /* (playing: the phase is where the music is, not counted up in ms:
                                                 * it cannot drift off, at any rate, however late the loop comes) */
    lfo_t0 = fm1_ms;
    if (dt > 100u) dt = 100u;
    if (!bpm10) bpm10 = 1200u;
    for (l = 0; l < NLFO; l++) {
        lfo_t *f = &lfo[l];
        uint32_t cyc = LR_TICKS[f->rate % NLRATE], before = lfo_ph[l];
        uint8_t *v;
        int32_t base, off, out;
        if (run) lfo_ph[l] = (uint32_t)(pos * 24u / cyc);   /* (the cycles fit in 32 beats: the bar's start, the cycle's) */
        else lfo_ph[l] += 7158u * bpm10 * 24u / cyc * dt;   /* (stopped: on its own, at the tempo) */
        if (lfo_ph[l] < before || lfo_ph[l] == 0u) { lfo_sh[l][0] = lfo_sh[l][1]; lfo_sh[l][1] = lfo_rand(); }
        if (f->shape % LS_N == LS_SH && (lfo_ph[l] < before || lfo_ph[l] == 0u)) lfo_sh[l][0] = lfo_sh[l][1];
        lfo_out[l] = lfo_wave(l);
        if (f->tgt >= AT_N) continue;
        v = at_ptr(f->tgt, f->trk);
        if (lfo_new[l] || lfo_wrote[l] < 0 || *v != (uint8_t)lfo_wrote[l]) { lfo_base[l] = *v; lfo_new[l] = 0; }   /* (set
                                                 * by something else: that is its base now) */
        if (!f->depth) { if (lfo_wrote[l] >= 0) { *v = (uint8_t)lfo_base[l]; lfo_wrote[l] = -1; } continue; }
        base = lfo_base[l];
        off = lfo_out[l] * (int32_t)f->depth / 66040;   /* (+-63 at the most) */
        out = base + off;
        out = out < 0 ? 0 : out > 127 ? 127 : out;
        *v = (uint8_t)out; lfo_wrote[l] = (int16_t)out;
    }
}
static void lfo_clear(uint32_t l)               /* REC held on LFO 1/2: this one off, its target back on its base */
{
    if (lfo[l].tgt < AT_N && lfo_wrote[l] >= 0) {
        uint8_t *v = at_ptr(lfo[l].tgt, lfo[l].trk);
        if (*v == (uint8_t)lfo_wrote[l]) *v = (uint8_t)lfo_base[l];
    }
    memset(&lfo[l], 0, sizeof lfo[l]);
    lfo[l].tgt = 0xFF; lfo[l].rate = 3; lfo_wrote[l] = -1; lfo_out[l] = 0;
}
static void lfo_target(uint32_t l, int32_t e)   /* KNOB 1: the target, OFF and the list (on the selected track) */
{
    lfo_t *f = &lfo[l];
    int32_t c = f->tgt >= AT_N ? 0 : f->tgt + 1;
    lfo_park();
    c = step_in(c, e, AT_N + 1);
    f->tgt = c ? (uint8_t)(c - 1) : 0xFFu; f->trk = (uint8_t)sel;
    lfo_new[l] = 1;
}

/* ---- QUICK (SEL held): four knobs the FM-1 keeps across the projects, any knob of any page. A slot is a place: the
 * page, the knob, the track (and the LFO) it was taken on; turned on QUICK, it is that page's own knob that turns,
 * page and track set for the moment, and its name and value are what that page shows (so a list steps as there, a
 * knob that AUTOMATION records is recorded). ALGO turned on QUICK: PICK, the slot (1..4) to fill; then on any page the
 * knob turned is put in it, and PICK ends (HOME: leaves it as it was) */
static uint32_t qpick, qslot;                   /* picking (1), for which slot */
static void page_knobs(knob_t k[4]);
static void knob_turn(uint32_t i, int32_t e);
static void auto_knob(uint32_t i);
static const uint8_t QK_DEF[4][4] = {{PG_STEPS, 4, 0, 0}, {PG_SCALE, 1, 0, 0}, {PG_SCALE, 0, 0, 0}, {PG_GLOBAL, 1, 0, 0}};   /* (the
                                                 * tempo, the key, the scale, SYNC) */
static const uint8_t *quick_slot(uint32_t i) { return set.qk[i & 3u][0] == 0xFFu ? QK_DEF[i & 3u] : set.qk[i & 3u]; }
static uint32_t quick_ok(uint32_t pg)           /* a page whose knobs QUICK can hold (not those of a moment's state) */
{
    return pg < PG_N && pg != PG_REC && pg != PG_SAVE && pg != PG_NEW && pg != PG_QUICK && pg != PG_SCENE;
}
static uint32_t quick_trk(uint32_t pg)          /* a track's page (QUICK says which track) */
{
    return pg != PG_GLOBAL && pg != PG_MIXER && pg != PG_SETUP && pg != PG_SETUP2 && pg != PG_FXR && pg != PG_FXD
        && pg != PG_FX2 && pg != PG_FXK && pg != PG_SCALE && pg != PG_LFO && pg != PG_AUTO && pg != PG_SCENE;
}
static uint32_t qs_page, qs_sel, qs_lfo, qs_edit;   /* (the page, the track.. as they were, put back after) */
static void quick_in(const uint8_t *q)
{
    qs_page = page; qs_sel = sel; qs_lfo = lfo_sel; qs_edit = edit;
    page = q[0]; sel = q[2] & 3u; lfo_sel = q[3] & 3u; edit = 0;
}
static void quick_out(void) { page = qs_page; sel = qs_sel; lfo_sel = qs_lfo; edit = qs_edit; }
static void quick_knob(uint32_t i, knob_t *k)
{
    const uint8_t *q = quick_slot(i);
    knob_t all[4];
    if (q[1] == 4u) { k->label = "BPM"; put_u(k->value, set.tempo); return; }   /* (SELECT on the home page: the tempo) */
    memset(all, 0, sizeof all);
    quick_in(q);
    page_knobs(all);
    quick_out();
    *k = all[q[1] & 3u];
    if (!k->label) { k->label = "--"; k->value[0] = 0; }
}
static void quick_turn(uint32_t i, int32_t e)
{
    const uint8_t *q = quick_slot(i);
    if (q[1] == 4u) {
        int32_t c = (int32_t)set.tempo + e;
        set.tempo = (uint8_t)(c < 40 ? 40 : c > 240 ? 240 : c); clk_tempo = set.tempo; dirty = 1; t_change = fm1_ms;
        return;
    }
    quick_in(q);
    knob_turn(q[1] & 3u, e); auto_knob(q[1] & 3u);   /* (as on its page: heard, and recorded if it records) */
    quick_out();
}
static void quick_put(uint32_t knob)            /* PICK: the knob just turned (4: SELECT) on this page goes in the slot */
{
    static char msg[40];
    knob_t all[4];
    char *w;
    const char *name = "BPM";
    if (!quick_ok(page) || knob > 4u || (knob == 4u && page != PG_STEPS)) { toast = "NOT THIS ONE: ANOTHER KNOB"; toast_t = fm1_ms; return; }
    if (knob < 4u) {
        page_knobs(all);
        if (!all[knob].label) { toast = "NOT THIS ONE: ANOTHER KNOB"; toast_t = fm1_ms; return; }
        name = all[knob].label;
    }
    set.qk[qslot & 3u][0] = (uint8_t)page; set.qk[qslot & 3u][1] = (uint8_t)knob;
    set.qk[qslot & 3u][2] = (uint8_t)sel; set.qk[qslot & 3u][3] = (uint8_t)lfo_sel;
    dirty = 1; t_change = fm1_ms; qpick = 0;
    w = put(msg, "QUICK "); w = put_u(w, (qslot & 3u) + 1u); w = put(w, ": ");
    if (knob < 4u && quick_trk(page)) { w[0] = 'T'; w[1] = (char)('1' + sel); w[2] = ' '; w += 3; *w = 0; }
    if (page == PG_LFO) { w = put(w, "LFO"); w = put_u(w, lfo_sel + 1u); w = put(w, " "); }
    put(w, name);
    toast = msg; toast_t = fm1_ms;
}
static void ans2_knobs(knob_t k[4])            /* ANSWER's DROP, OFFSET, DELAY (ARP 4/4; SEQ 3/3 of an ANSWER) */
{
    const anm_track_t *tk = &anm.trk[sel];
    k[0].label = "DROP"; k[0].bar = tk->adrop;
    if (tk->adrop) put(put_u(k[0].value, tk->adrop * 100u / 127u), "%"); else put(k[0].value, "OFF");
    k[1].label = "OFFSET"; k[1].bar = (tk->aoff + 14) * 127 / 28;
    if (tk->aoff) put_u(put(k[1].value, tk->aoff > 0 ? "DEG +" : "DEG -"), (uint32_t)(tk->aoff > 0 ? tk->aoff : -tk->aoff));
    else put(k[1].value, "0");
    k[2].label = "DELAY"; put(put_u(k[2].value, tk->adel), tk->adel == 1u ? " STEP" : " STEPS");
}
static void ins_flt_put(char *w, uint32_t v)    /* the INSERT's FILTER, said: OFF, LP 40 (closing), HP 40 (opening) */
{
    if (v == 64u) put(w, "OFF");
    else put_u(put(w, v < 64u ? "LP " : "HP "), v < 64u ? (64u - v) * 100u / 64u : (v - 64u) * 100u / 63u);
}
static void ins_knobs(knob_t k[4])              /* FX 6/6: the selected track's INSERT */
{
    const uint8_t *q = vp_ins[sel];
    k[0].label = "BITS"; k[0].bar = q[INS_BITS];
    if (q[INS_BITS]) put_u(k[0].value, 15u - q[INS_BITS] * 11u / 127u); else put(k[0].value, "OFF");
    k[1].label = "RATE"; k[1].bar = q[INS_RATE];
    if (q[INS_RATE]) { char *w = put_u(k[1].value, 44100u / (1u + q[INS_RATE] * 31u / 127u) / 100u); w[0] = w[-1]; w[-1] = '.'; w[1] = 'K'; w[2] = 0; }
    else put(k[1].value, "OFF");
    k[2].label = "COMP"; k[2].bar = q[INS_COMP];
    if (q[INS_COMP]) put(put_u(k[2].value, q[INS_COMP] * 100u / 127u), "%"); else put(k[2].value, "OFF");
}
static void flt_knobs(knob_t k[4])              /* GLO 2/3: the selected track's FILTER, its resonance; the MAIN's */
{
    k[0].label = "FILTER"; k[0].bar = vp_ins[sel][INS_FLT]; ins_flt_put(k[0].value, vp_ins[sel][INS_FLT]);
    k[1].label = "RESO"; k[1].bar = vp_tres[sel]; put(put_u(k[1].value, vp_tres[sel] * 100u / 127u), "%");
    k[2].label = "MAIN"; k[2].bar = vp_mflt; ins_flt_put(k[2].value, vp_mflt);
    k[3].label = "M RESO"; k[3].bar = vp_mreso; put(put_u(k[3].value, vp_mreso * 100u / 127u), "%");
}
static void page_knobs(knob_t k[4])             /* what the four knobs are on this page, and their values now */
{
    const anm_patch_t *p = &anm_patch[sel];
    uint32_t i;
    for (i = 0; i < 4u; i++) { k[i].label = 0; k[i].value[0] = 0; k[i].bar = -1; }
    if (fx_down) {                              /* FX held: KNOB 3 the MAIN FILTER, KNOB 4 the track's, the others nothing */
        k[2].label = "MAIN"; k[2].bar = vp_mflt; ins_flt_put(k[2].value, vp_mflt);
        k[3].label = "FILTER"; k[3].bar = vp_ins[sel][INS_FLT]; ins_flt_put(k[3].value, vp_ins[sel][INS_FLT]);
        return;
    }
    switch (page) {
    case PG_FXI: ins_knobs(k); break;
    case PG_FLT: flt_knobs(k); break;
    case PG_STEPS:
        k[0].label = "VOLUME"; put_u(k[0].value, (uint32_t)vp_level[sel] * 100u / 127u); k[0].bar = vp_level[sel];
        {                                       /* the track's octave: -2 .. +2 */
            int32_t o = anm.trk[sel].oct;
            k[1].label = "OCTAVE"; k[1].bar = (o + 2) * 127 / 4;
            if (o > 0) put_u(put(k[1].value, "+"), (uint32_t)o); else if (o < 0) put_u(put(k[1].value, "-"), (uint32_t)-o); else put(k[1].value, "0");
        }
        k[2].label = "SWING"; put(put_u(k[2].value, (anm.swing * 100u + 63u) / 127u), "%"); k[2].bar = anm.swing;   /* (all tracks) */
        k[3].label = "PAN"; k[3].bar = vp_pan[sel];
        if (vp_pan[sel] == 64u) put(k[3].value, "C");
        else { char *w = put(k[3].value, vp_pan[sel] < 64u ? "L" : "R"); put_u(w, vp_pan[sel] < 64u ? 64u - vp_pan[sel] : vp_pan[sel] - 64u); }
        break;
    case PG_SCALE:                              /* SEL: the scale all the tracks share */
        k[0].label = "SCALE"; put(k[0].value, ANM_SCALE_NAME[anm.scale % ANM_NSCALE]);
        k[1].label = "ROOT"; put(k[1].value, NOTE_NAME[anm.root % 12u]);
        break;
    case PG_TKEY:                               /* SEL 3/3: the selected track's own key and mode */
        k[0].label = "KEY";
        if (!anm_tkey(sel)) put(k[0].value, "SONG");
        else { char *w = put(k[0].value, NOTE_NAME[(uint32_t)(anm_troot(sel) + 12) % 12u]); w = put(w, anm_tkey(sel) > 0 ? " +" : " -");
               put_u(w, (uint32_t)(anm_tkey(sel) > 0 ? anm_tkey(sel) : -anm_tkey(sel))); }
        k[0].bar = (uint8_t)(anm_tkpc(sel) * 127u / 11u);
        k[1].label = "MODE"; put(k[1].value, anm.trk[sel].tkm >> 4 ? ANM_SCALE_NAME[anm_tsc(sel)] : "SONG");
        break;
    case PG_SCALE2:                             /* SEL 2/3: what the CHORD tracks' chords are */
        k[0].label = "CHRD"; put(k[0].value, ANM_CHRD_NAME[anm_chrd(sel)]); k[0].bar = anm.trk[sel].chrdv;
        k[1].label = "VOIC"; put(k[1].value, ANM_VOIC_NAME[anm_voic(sel)]); k[1].bar = anm.trk[sel].voicv;
        break;
    case PG_FX:                                 /* FX 1/2: the selected track's four sends */
        for (i = 0; i < FX_N; i++) { k[i].label = FX_NAME[i]; put_u(k[i].value, vp_send[sel][i] * 100u / 127u); k[i].bar = vp_send[sel][i]; }
        break;
    case PG_FXR:                                /* FX 2/3: the reverb (all tracks) */
        k[0].label = "TYPE"; put(k[0].value, RV_NAME[fxp.rtype % RV_NTYPE]);
        k[1].label = "DECAY"; put_u(k[1].value, fxp.size * 100u / 127u); k[1].bar = fxp.size;
        k[2].label = "TONE"; put_u(k[2].value, fxp.rtone * 100u / 127u); k[2].bar = fxp.rtone;
        k[3].label = "MOD"; put_u(k[3].value, fxp.rmod * 100u / 127u); k[3].bar = fxp.rmod;
        break;
    case PG_FXK:                                /* FX 5/5: DUCKING (the tracks not drums, all together) */
        k[0].label = "DUCK"; k[0].bar = fxp.duck;
        if (fxp.duck) put(put_u(k[0].value, fxp.duck * 100u / 127u), "%"); else put(k[0].value, "OFF");
        k[1].label = "SOURCE"; put(k[1].value, fxp.dsrc ? "KICK" : "BEAT");
        k[2].label = "RELEASE"; put_ms(k[2].value, 50u + fxp.drel * 550u / 127u); k[2].bar = fxp.drel;
        break;
    case PG_FXD:                                /* FX 3/4: the delay (all tracks) */
        k[0].label = "TIME"; put(k[0].value, FX_DT_NAME[fxp.dtime % FX_NDT]);
        k[1].label = "FEEDBK"; put_u(k[1].value, fxp.dfb * 100u / 127u); k[1].bar = fxp.dfb;
        k[2].label = "TONE"; put_u(k[2].value, fxp.dtone * 100u / 127u); k[2].bar = fxp.dtone;
        k[3].label = "WIDE"; put_u(k[3].value, fxp.dwide * 100u / 127u); k[3].bar = fxp.dwide;
        break;
    case PG_FX2:                                /* FX 4/4: the colour: DIST's drive, the chorus's rate; TAPE, AGE on all */
        k[0].label = "DRIVE"; put_u(k[0].value, fxp.drive * 100u / 127u); k[0].bar = fxp.drive;
        k[1].label = "CHO RATE"; put_u(k[1].value, fxp.crate * 100u / 127u); k[1].bar = fxp.crate;
        k[2].label = "TAPE"; put_u(k[2].value, fxp.tape * 100u / 127u); k[2].bar = fxp.tape;
        k[3].label = "AGE"; put_u(k[3].value, fxp.age * 100u / 127u); k[3].bar = fxp.age;
        break;
    case PG_SEQ2:                               /* SEQ 2/2: the track's division; the white keys edit its steps */
        k[0].label = "DIV"; put(k[0].value, DIV_NAME[div_index(anm.trk[sel].div)]);
        if (anm.trk[sel].mode != ANM_MODE_TURING) { k[1].label = "STEPS"; put_u(k[1].value, anm_len(sel)); }
        if (anm.trk[sel].mode == ANM_MODE_MARKOV) {   /* MARKOV 2/2: DROP, notes left out anew each time round */
            k[3].label = "DROP"; put(put_u(k[3].value, anm.trk[sel].mdrop * 100u / 127u), "%"); k[3].bar = anm.trk[sel].mdrop;
        }
        if (anm.trk[sel].mode == ANM_MODE_ANSWER) {   /* ANSWER 2/2: HOLD, its notes long (long basses) */
            k[3].label = "HOLD"; put(put_u(k[3].value, anm.trk[sel].ahold ? anm.trk[sel].ahold : 1u), anm.trk[sel].ahold > 1u ? " STEPS" : " STEP");
            k[3].bar = (int32_t)((anm.trk[sel].ahold ? anm.trk[sel].ahold : 1u) - 1u) * 127 / 15;
        }
        if (anm.trk[sel].mode == ANM_MODE_CHORD2) {   /* CHORD2 2/2: the step's ROLL, then DIV, STEPS */
            const uint8_t *c = anm.trk[sel].c2[c2_sel % ANM_C2_N];
            k[2] = k[1]; k[1] = k[0];
            k[0].label = "ROLL"; k[0].bar = c[3]; k[0].value[0] = 0;
            if (c[3]) put(put_u(k[0].value, c[3] * 100u / 127u), "%"); else put(k[0].value, "OFF");
        }
        if (anm.trk[sel].mode == ANM_MODE_ATLAS) {   /* ATLAS 2/2: RANDOM, the map bent a little each time round */
            k[3].label = "RANDOM"; put(put_u(k[3].value, anm.trk[sel].arand * 100u / 127u), "%"); k[3].bar = anm.trk[sel].arand;
        }
        if (seq_pages() > 1u && anm.trk[sel].mode != ANM_MODE_CHORD2) {
            if (seq_page >= seq_pages()) seq_page = 0;
            k[2].label = "PAGE"; put_u(put(put_u(k[2].value, seq_page + 1u), "/"), seq_pages());
        }
        break;
    case PG_ANS2:                               /* ARP 4/4 (and SEQ 3/3 of an ANSWER): ANSWER's DROP, OFFSET, DELAY */
        ans2_knobs(k);
        break;
    case PG_SEQ3: {                             /* SEQ 3/3 (TURING, MARKOV, TREE, EUCLID): OVERLAP, HOLD, ROOT; ANSWER:
                                                 * as ARP 4/4 */
        const anm_track_t *tk = &anm.trk[sel];
        if (tk->mode == ANM_MODE_ANSWER) { ans2_knobs(k); break; }
        if (!anm_ovl_mode(tk->mode)) break;
        k[0].label = "OVERLAP"; k[0].bar = tk->ovl;
        if (tk->ovl) put(put_u(k[0].value, tk->ovl * 100u / 127u), "%"); else put(k[0].value, "OFF");
        k[1].label = "HOLD"; put(put_u(k[1].value, tk->ohold ? tk->ohold : 4u), " STEPS");
        if (tk->mode != ANM_MODE_EUCLID) {      /* ROOT: how often a note is pulled to the key's root (EUCLID: one note) */
            k[2].label = "ROOT"; k[2].bar = tk->rootp;
            if (tk->rootp) put(put_u(k[2].value, tk->rootp * 100u / 127u), "%"); else put(k[2].value, "OFF");
        }
        if (tk->mode == ANM_MODE_TURING || tk->mode == ANM_MODE_MARKOV || tk->mode == ANM_MODE_TREE) {
            static const char HX[] = "0123456789ABCDEF";   /* SEED: the register it starts from, in hex */
            uint32_t j;
            k[3].label = "SEED";
            for (j = 0; j < 4u; j++) k[3].value[j] = HX[tk->reg >> (12u - 4u * j) & 15u];
            k[3].value[4] = 0;
        }
        break;
    }
    case PG_SEQ: {                              /* SEQ: what plays the track (STEP, or a generator, and its knobs) */
        const anm_track_t *tk = &anm.trk[sel];
        k[0].label = "MODE"; put(k[0].value, ANM_MODE_NAME[tk->mode % ANM_NMODE]);
        if (tk->mode == ANM_MODE_TURING) {
            k[1].label = "CHANGE"; put_u(k[1].value, tk->change); k[1].bar = tk->change;
            k[2].label = "RANGE"; put_u(k[2].value, 1u + tk->range * 20u / 127u); k[2].bar = tk->range;
            k[3].label = "DENSITY"; put_u(k[3].value, tk->density); k[3].bar = tk->density;
        }
        if (tk->mode == ANM_MODE_BALLS) {
            k[1].label = "SPEED"; put_u(k[1].value, tk->bspeed); k[1].bar = (tk->bspeed - 1) * 127 / 63;
            k[2].label = "ANGLE"; put(put_u(k[2].value, tk->bangle), "DEG"); k[2].bar = tk->bangle * 127 / 90;
            k[3].label = "BALLS"; put_u(k[3].value, tk->bcount ? tk->bcount : 1u);
        }
        if (tk->mode == ANM_MODE_MARKOV) {
            k[1].label = "LEAP"; put(put_u(k[1].value, tk->mleap * 100u / 127u), "%"); k[1].bar = tk->mleap;
            k[2].label = "DENS"; put(put_u(k[2].value, tk->mdens * 100u / 127u), "%"); k[2].bar = tk->mdens;
            k[3].label = "SPAN"; put(put_u(k[3].value, tk->mspan ? tk->mspan : 1u), " OCT");
        }
        if (tk->mode == ANM_MODE_ANSWER) {
            k[1].label = "LISTEN"; put(k[1].value, LISTEN_NAME[tk->alisten % 5u]);
            k[2].label = "VARY"; put(put_u(k[2].value, tk->avary * 100u / 127u), "%"); k[2].bar = tk->avary;
            k[3].label = "FADE"; put_u(k[3].value, tk->afade ? tk->afade : 1u);
        }
        if (tk->mode == ANM_MODE_ATLAS) {
            k[1].label = "X"; put_u(k[1].value, tk->ax); k[1].bar = tk->ax;
            k[2].label = "Y"; put_u(k[2].value, tk->ay); k[2].bar = tk->ay;
            k[3].label = "DENS"; put(put_u(k[3].value, tk->adens * 100u / 127u), "%"); k[3].bar = tk->adens;
        }
        if (tk->mode == ANM_MODE_EUCLID) {
            uint32_t len = anm_len(sel);
            int32_t d = (int32_t)tk->enote - 7;
            k[1].label = "HITS"; put_u(k[1].value, tk->ehits > len ? len : tk->ehits); k[1].bar = (int32_t)(tk->ehits * 127u / len);
            k[2].label = "ROTATE"; put_u(k[2].value, tk->erot % len);
            k[3].label = "NOTE";
            if (anm_patch[sel].engine == ENG_DRUM) put(k[3].value, DS_LANE_SHORT[anm_drum_lane(anm_note(sel, d)) & 15u]);
            else if (d < 0) put_u(put(k[3].value, "DEG -"), (uint32_t)-d);
            else put_u(put(k[3].value, "DEG "), (uint32_t)d);
        }
        if (tk->mode == ANM_MODE_TREE) {
            k[1].label = "RULE"; put_u(k[1].value, ANM_RULE[tk->crule % ANM_NRULE]);
            k[2].label = "DENS"; put(put_u(k[2].value, tk->cdens * 100u / 127u), "%"); k[2].bar = tk->cdens;
            k[3].label = "SPAN"; put(put_u(k[3].value, tk->cspan ? tk->cspan : 1u), " OCT");
        }
        if (tk->mode == ANM_MODE_BLINE) {       /* BLINE: whose root; DIV (SEQ 2/2) how often */
            k[1].label = "FOLLOW"; put(k[1].value, tk->alisten % 5u ? LISTEN_NAME[tk->alisten % 5u] : "NONE");
            k[2].label = "WANDER"; k[2].bar = tk->bwander;
            if (tk->bwander) put(put_u(k[2].value, tk->bwander * 100u / 127u), "%"); else put(k[2].value, "OFF");
        }
        if (tk->mode == ANM_MODE_CHORD2) {      /* CHORD2: the step (a key gives it its root), its chord */
            uint32_t len = anm_len(sel) > ANM_C2_N ? ANM_C2_N : anm_len(sel);
            const uint8_t *c = tk->c2[c2_sel % ANM_C2_N];
            if (c2_sel >= len) c2_sel = 0;
            k[1].label = "STEP"; put_u(put(put_u(k[1].value, c2_sel + 1u), "/"), len);
            k[2].label = "KIND"; put(k[2].value, ANM_C2_NAME[c[1] % ANM_NC2]);
            k[3].label = "VOICE"; put(k[3].value, ANM_C2V_NAME[c[2] % ANM_NC2V]);
        }
        if (tk->mode == ANM_MODE_CHORD) {
            k[1].label = "PROG"; put(k[1].value, ANM_PROG_NAME[tk->prog % ANM_NPROG]);
            k[2].label = "BARS"; put(k[2].value, ANM_BARS_NAME[tk->bars & 3u]);
            k[3].label = "HIT"; put(k[3].value, ANM_HIT_NAME[tk->hit % ANM_NHIT]);
        }
        break;
    }
    case PG_NEW:                                /* the templates: KNOB 1 picks */
        k[0].label = "TEMPLATE"; put(k[0].value, TPL_NAME[tpl_sel % TPL_N]);
        break;
    case PG_SAVE:                               /* (the projects: no knobs) */
        break;
    case PG_LFO: {                              /* LFO 1/2: the LFO picked (white keys 1-4) */
        const lfo_t *f = &lfo[lfo_sel % NLFO];
        k[0].label = "TARGET"; put(k[0].value, f->tgt < AT_N ? AT_NAME[f->tgt] : "OFF");
        k[1].label = "SHAPE"; put(k[1].value, LS_NAME[f->shape % LS_N]);
        k[2].label = "RATE"; put(k[2].value, LR_NAME[f->rate % NLRATE]);
        k[3].label = "DEPTH"; put(put_u(k[3].value, f->depth * 100u / 127u), "%"); k[3].bar = f->depth;
        break;
    }
    case PG_AUTO: {                             /* LFO 2/2: the lanes; KNOB 1 one of them, 2 its MUTE */
        const lane_t *a = &lane[lane_sel % NLANE];
        k[0].label = "LANE"; put_u(k[0].value, lane_sel + 1u);
        if (a->used) { k[1].label = "MUTE"; put(k[1].value, a->mute ? "ON" : "OFF"); }
        break;
    }
    case PG_SETUP:                              /* HOME held: how Anemoia looks */
        k[0].label = "PALETTE"; put(k[0].value, THEMES[set.pal % NTHEME].name);
        k[1].label = "TEXT"; put(k[1].value, set.font ? "SMOOTH" : "PIXEL");
        k[2].label = "SCENE"; put(k[2].value, SCENE_NAME[set.scene % SCENE_N]);
        break;
    case PG_SETUP2:                             /* SETUP 2/2: the lights */
        k[0].label = "KEYS"; put(k[0].value, KL_NAME[set.keyl % KL_N]);
        k[1].label = "BUTTONS"; put(k[1].value, BL_NAME[set.btnl % NBL]);
        break;
    case PG_ARP: {                              /* ARP 1/3: the arpeggiator */
        const anm_track_t *tk = &anm.trk[sel];
        k[0].label = "ARP"; put(k[0].value, ARP_NAME[tk->arp % 6u]);
        k[1].label = "RATE"; put(k[1].value, DIV_NAME[ARP_DIV + tk->arprate % NARPDIV]);
        k[2].label = "OCTAVES"; put_u(k[2].value, tk->arpoct ? tk->arpoct : 1u);
        k[3].label = "LATCH"; put(k[3].value, tk->arplatch ? "ON" : "OFF");
        break;
    }
    case PG_EVO: {                              /* ARP 2/3: EVOLVE */
        const anm_track_t *tk = &anm.trk[sel];
        uint32_t ev = ANM_EVERY_BARS[tk->eevery % 6u];
        k[0].label = "EVERY"; if (ev) put(put_u(k[0].value, ev), ev == 1u ? " BAR" : " BARS"); else put(k[0].value, "OFF");
        k[1].label = "AMOUNT"; put(put_u(k[1].value, tk->eamount * 100u / 127u), "%"); k[1].bar = tk->eamount;
        k[2].label = "GRAVITY"; put(put_u(k[2].value, tk->egrav * 100u / 127u), "%"); k[2].bar = tk->egrav;
        break;
    }
    case PG_ANS: {                              /* ARP 3/4: ANSWER */
        const anm_track_t *tk = &anm.trk[sel];
        k[0].label = "ANSWER"; put(k[0].value, tk->mode == ANM_MODE_ANSWER ? "ON" : "OFF");
        k[1].label = "LISTEN"; put(k[1].value, LISTEN_NAME[tk->alisten % 5u]);
        k[2].label = "VARY"; put(put_u(k[2].value, tk->avary * 100u / 127u), "%"); k[2].bar = tk->avary;
        k[3].label = "FADE"; put_u(k[3].value, tk->afade ? tk->afade : 1u);
        break;
    }
    case PG_REC: {                              /* REC: the mode, then the cursor and gate (STEP) or the grid (LIVE) */
        const anm_track_t *tk = &anm.trk[sel];
        k[0].label = "MODE"; put(k[0].value, REC_MODE_NAME[rec_mode & 1u]);
        if (rec_mode == REC_STEP) {
            k[1].label = "STEP"; put_u(k[1].value, rec_cur + 1u); k[1].bar = (int32_t)(rec_cur * 127u / (anm_len(sel) > 1u ? anm_len(sel) - 1u : 1u));
            k[2].label = "GATE"; put(k[2].value, REC_GATE_NAME[rec_gate & 3u]);
        } else { k[1].label = "DIV"; put(k[1].value, DIV_NAME[div_index(tk->div)]); }
        break;
    }
    case PG_PRESET:                             /* PRESETS: the sound chosen, and four knobs to bend it */
        if (p->engine == ENG_DRUM) { k[0].label = "KIT"; put(k[0].value, DS_KIT_SHORT[p->kit % DS_NKIT]); break; }
        if (p->engine == ENG_FM) { k[0].label = "INDEX"; put_u(k[0].value, p->fmidx); k[0].bar = p->fmidx; }
        else {
        k[0].label = "WAVE";
        put(k[0].value, p->engine == ENG_CHIP ? CHIPW_NAME[p->cwave % CHIPW_N] : SUBW_NAME[p->swave % SUBW_N]);
        }
        k[1].label = "CUTOFF"; put_hz(k[1].value, ANM_CUT_HZ[p->cutoff & 127u]); k[1].bar = p->cutoff;
        k[2].label = "ATTACK"; put_ms(k[2].value, ANM_ENV_MS[p->a & 127u]); k[2].bar = p->a;
        k[3].label = "RELEASE"; put_ms(k[3].value, ANM_ENV_MS[p->r & 127u]); k[3].bar = p->r;
        break;
    case PG_OSC:                                /* the engine, then that engine's waves */
        k[0].label = "ENGINE"; put(k[0].value, ENG_NAME[p->engine % ENG_N]);
        if (p->engine == ENG_DRUM) {            /* DRUM: the kit; SHIFT, the sounds a generator plays moved along the 16 */
            int32_t d = anm.trk[sel].dshift;
            k[1].label = "KIT"; put(k[1].value, DS_KIT_SHORT[p->kit % DS_NKIT]);
            k[2].label = "SHIFT"; k[2].bar = (d + 15) * 127 / 30;
            if (d > 0) put_u(put(k[2].value, "+"), (uint32_t)d); else if (d < 0) put_u(put(k[2].value, "-"), (uint32_t)-d); else put(k[2].value, "0");
            break;
        }
        if (p->engine == ENG_FM) {              /* FM: the algorithm, the index, the feedback */
            k[1].label = "ALG"; put_u(k[1].value, (p->fmalg % FM_NALG) + 1u);
            k[2].label = "INDEX"; put_u(k[2].value, p->fmidx); k[2].bar = p->fmidx;
            k[3].label = "FDBK"; put_u(k[3].value, p->fmfb); k[3].bar = p->fmfb;
            break;
        }
        k[1].label = "WAVE";
        put(k[1].value, p->engine == ENG_CHIP ? CHIPW_NAME[p->cwave % CHIPW_N] : SUBW_NAME[p->swave % SUBW_N]);
        break;
    case PG_MIXER:                              /* GLO 1/2: the four tracks' volumes (PRESETS: the MASTER) */
        k[0].label = "T1"; k[1].label = "T2"; k[2].label = "T3"; k[3].label = "T4";
        for (i = 0; i < 4u; i++) { put_u(k[i].value, (uint32_t)vp_level[i] * 100u / 127u); k[i].bar = vp_level[i]; }
        break;
    case PG_QUICK:                              /* SEL held: the four the FM-1 keeps (ALGO: put another there) */
        for (i = 0; i < 4u; i++) quick_knob(i, &k[i]);
        break;
    case PG_GLOBAL:                             /* GLO 2/2: what holds for the whole instrument */
        k[0].label = "MIDI CH"; if (set.ch) put_u(k[0].value, set.ch); else put(k[0].value, "OMNI");
        k[1].label = "SYNC"; put(k[1].value, SYNC_NAME[set.sync % 3u]);
        k[2].label = "METRO"; put(k[2].value, MT_NAME[set.metro % MT_N]);
        break;
    case PG_MIX:                                /* what SUB mixes into its wave (CHIP: nothing); FM: its operators */
        if (p->engine == ENG_FM) {
            k[0].label = "R2"; put(k[0].value, FM_RATIO_NAME[p->fmr2 % FM_NRATIO]);
            k[1].label = "R3"; put(k[1].value, FM_RATIO_NAME[p->fmr3 % FM_NRATIO]);
            k[2].label = "R4"; put(k[2].value, FM_RATIO_NAME[p->fmr4 % FM_NRATIO]);
            k[3].label = "MDEC"; put_ms(k[3].value, ANM_ENV_MS[p->fmdec & 127u]); k[3].bar = p->fmdec;
            break;
        }
        if (p->engine != ENG_SUB) break;
        k[0].label = "SUB"; put_u(k[0].value, p->sub * 100u / 127u); k[0].bar = p->sub;
        k[1].label = "NOISE"; put_u(k[1].value, p->noise * 100u / 127u); k[1].bar = p->noise;
        if (p->swave == SUBW_PULSE) k[2].label = "PW";   /* (PULSE's alone) */
        put(put_u(k[2].value, 6u + p->pw * 88u / 127u), "%"); k[2].bar = p->pw;
        break;
    case PG_TUNE: {                             /* EDIT 5/5: the track's PITCH, +-100 cents (LFO, AUTOMATION: PITCH) */
        int32_t c = ((int32_t)vp_pitch[sel] - 64) * 100 / 63;
        if (anm_patch[sel].engine == ENG_DRUM) break;
        k[0].label = "PITCH"; k[0].bar = vp_pitch[sel];
        if (!c) put(k[0].value, "0"); else put(put_u(put(k[0].value, c > 0 ? "+" : "-"), (uint32_t)(c > 0 ? c : -c)), " CT");
        break;
    }
    case PG_VOICE: {                            /* EDIT 4/4: POLY, MONO, LEGATO; the GLIDE */
        static const char *const VM[ANM_NVM] = {"POLY", "MONO", "LEGATO"};
        const anm_track_t *tk = &anm.trk[sel];
        if (anm_patch[sel].engine == ENG_DRUM) break;
        k[0].label = "VOICE"; put(k[0].value, VM[tk->vmode % ANM_NVM]);
        k[1].label = "GLIDE"; k[1].bar = tk->glide;
        if (tk->glide) put_ms(k[1].value, ANM_ENV_MS[(tk->glide * 100u / 127u) & 127u]); else put(k[1].value, "OFF");
        k[2].label = "WIDTH"; k[2].bar = tk->width;
        if (tk->width) put(put_u(k[2].value, tk->width * 100u / 127u), "%"); else put(k[2].value, "OFF");
        k[3].label = tk->drift > 100u ? "WOBBLE" : "DRIFT"; k[3].bar = tk->drift;
        if (tk->drift) put(put_u(k[3].value, tk->drift * 100u / 127u), "%"); else put(k[3].value, "OFF");
        break;
    }
    case PG_FILTER:
        k[0].label = "TYPE"; put(k[0].value, FLT_NAME[p->fmode % FLT_N]);
        k[1].label = "CUTOFF"; put_hz(k[1].value, ANM_CUT_HZ[p->cutoff & 127u]); k[1].bar = p->cutoff;
        k[2].label = "RESO"; put_u(k[2].value, p->reso); k[2].bar = p->reso;
        k[3].label = "ENV"; put_u(k[3].value, p->envamt); k[3].bar = p->envamt;
        break;
    default: {                                  /* the two envelopes (a drum track: the filter's alone; the kit's sounds
                                                 * have their own) */
        const uint8_t *e = page == PG_AMP ? &p->a : &p->fa;
        if (page == PG_AMP && p->engine == ENG_DRUM) break;
        k[0].label = "ATK"; put_ms(k[0].value, ANM_ENV_MS[e[0] & 127u]); k[0].bar = e[0];
        k[1].label = "DEC"; put_ms(k[1].value, ANM_ENV_MS[e[1] & 127u]); k[1].bar = e[1];
        k[2].label = "SUS"; put(put_u(k[2].value, (uint32_t)e[2] * 100u / 127u), "%"); k[2].bar = e[2];
        k[3].label = "REL"; put_ms(k[3].value, ANM_ENV_MS[e[3] & 127u]); k[3].bar = e[3];
    }
    }
}

static void knob_turn(uint32_t i, int32_t e)    /* KNOB i turned e detents on this page: heard at once */
{
    anm_patch_t *p = &anm_patch[sel];
    if (fx_down) {                              /* FX held: KNOB 3 the MAIN FILTER, KNOB 4 the track's; the others nothing */
        if (i == 2u) vp_mflt = (uint8_t)clamp127(vp_mflt + e);
        if (i == 3u) vp_ins[sel][INS_FLT] = (uint8_t)clamp127(vp_ins[sel][INS_FLT] + e);
        fx_used = 1;                            /* (let go: no page turned) */
        return;
    }
    if (page == PG_PRESET || page == PG_OSC || page == PG_MIX || page == PG_FILTER || page == PG_AMP || page == PG_FENV) pre_mod[sel] = 1;
    switch (page) {
    case PG_FXI:
        if (i < 3u) vp_ins[sel][i] = (uint8_t)clamp127(vp_ins[sel][i] + 2 * e);
        break;
    case PG_FLT:                                /* (the FILTERS: a notch at a time, the middle easy to find) */
        if (i == 0u) vp_ins[sel][INS_FLT] = (uint8_t)clamp127(vp_ins[sel][INS_FLT] + e);
        if (i == 1u) vp_tres[sel] = (uint8_t)clamp127(vp_tres[sel] + 2 * e);
        if (i == 2u) vp_mflt = (uint8_t)clamp127(vp_mflt + e);
        if (i == 3u) vp_mreso = (uint8_t)clamp127(vp_mreso + 2 * e);
        break;
    case PG_REC: {
        anm_track_t *tk = &anm.trk[sel];
        uint32_t len = anm_len(sel);
        if (i == 0u) rec_mode = (uint32_t)step_in((int32_t)rec_mode, e, 2);
        else if (rec_mode == REC_STEP) {
            if (i == 1u) rec_cur = (uint32_t)step_in((int32_t)rec_cur, e, (int32_t)len);
            if (i == 2u) rec_gate = (uint32_t)step_in((int32_t)rec_gate, e, 4);
        } else if (i == 1u) tk->div = DIV_TICKS[step_in((int32_t)div_index(tk->div), e, NDIV)];
        break;
    }
    case PG_LFO: {
        lfo_t *f = &lfo[lfo_sel % NLFO];
        if (i == 0u) lfo_target(lfo_sel % NLFO, e);
        if (i == 1u) f->shape = (uint8_t)step_in(f->shape, e, LS_N);
        if (i == 2u) f->rate = (uint8_t)step_in(f->rate, e, NLRATE);
        if (i == 3u) f->depth = (uint8_t)clamp127(f->depth + 2 * e);
        break;
    }
    case PG_AUTO:
        if (i == 0u) lane_sel = (uint32_t)step_in((int32_t)lane_sel, e, NLANE);
        if (i == 1u && lane[lane_sel].used) lane[lane_sel].mute = e > 0;
        break;
    case PG_SETUP:
        if (i == 0u) { set.pal = (uint8_t)step_in(set.pal, e, NTHEME); theme_set(set.pal); }
        if (i == 1u) set.font = (uint8_t)step_in(set.font, e, 2);
        if (i == 2u) set.scene = (uint8_t)step_in(set.scene, e, SCENE_N);
        dirty = 1; t_change = fm1_ms; redraw_all = 1;   /* (everything again, in the new colours) */
        break;
    case PG_SETUP2:
        if (i == 0u) set.keyl = (uint8_t)step_in(set.keyl, e, KL_N);
        if (i == 1u) set.btnl = (uint8_t)step_in(set.btnl, e, NBL);
        dirty = 1; t_change = fm1_ms;
        break;
    case PG_ARP: {
        anm_track_t *tk = &anm.trk[sel];
        if (i == 0u) tk->arp = (uint8_t)step_in(tk->arp, e, 6);
        if (i == 1u) tk->arprate = (uint8_t)step_in(tk->arprate, e, NARPDIV);
        if (i == 2u) tk->arpoct = (uint8_t)(1 + step_in(tk->arpoct ? tk->arpoct - 1 : 0, e, 3));
        if (i == 3u) { tk->arplatch = (uint8_t)step_in(tk->arplatch, e, 2); if (!tk->arplatch) arp_nk[sel] = 0; }
        if (!tk->arp) arp_nk[sel] = 0;
        break;
    }
    case PG_EVO: {
        anm_track_t *tk = &anm.trk[sel];
        if (i == 0u) tk->eevery = (uint8_t)step_in(tk->eevery, e, 6);
        if (i == 1u) tk->eamount = (uint8_t)clamp127(tk->eamount + 2 * e);
        if (i == 2u) tk->egrav = (uint8_t)clamp127(tk->egrav + 2 * e);
        break;
    }
    case PG_ANS: {
        anm_track_t *tk = &anm.trk[sel];
        if (i == 0u) {                          /* ON: the track becomes an ANSWER; OFF: back to what it was */
            if (e > 0 && tk->mode != ANM_MODE_ANSWER) { tk->prevmode = tk->mode; tk->mode = ANM_MODE_ANSWER; }
            if (e < 0 && tk->mode == ANM_MODE_ANSWER) tk->mode = tk->prevmode < ANM_NMODE && tk->prevmode != ANM_MODE_ANSWER ? tk->prevmode : ANM_MODE_STEP;
        } else ans_knob(tk, i, e);
        break;
    }
    case PG_PRESET:
        if (p->engine == ENG_DRUM) { if (i == 0u) p->kit = (uint8_t)step_in(p->kit, e, DS_NKIT); break; }
        if (i == 0u && p->engine == ENG_FM) p->fmidx = (uint8_t)clamp127(p->fmidx + 2 * e);
        else if (i == 0u) {
            if (p->engine == ENG_CHIP) p->cwave = (uint8_t)step_in(p->cwave, e, CHIPW_N);
            else p->swave = (uint8_t)step_in(p->swave, e, SUBW_N);
        }
        if (i == 1u) p->cutoff = (uint8_t)clamp127(p->cutoff + 2 * e);
        if (i == 2u) p->a = (uint8_t)clamp127(p->a + 2 * e);
        if (i == 3u) p->r = (uint8_t)clamp127(p->r + 2 * e);
        break;
    case PG_STEPS:
        if (i == 0u) vp_level[sel] = (uint8_t)clamp127(vp_level[sel] + 2 * e);   /* the selected track's volume */
        if (i == 1u) anm.trk[sel].oct = (int8_t)(step_in(anm.trk[sel].oct + 2, e, 5) - 2);   /* its octave, -2 .. +2 */
        if (i == 2u) anm.swing = (uint8_t)clamp127(anm.swing + 2 * e);           /* the swing, all tracks */
        if (i == 3u) vp_pan[sel] = (uint8_t)clamp127(vp_pan[sel] + 2 * e);         /* the selected track's pan */
        break;
    case PG_TKEY:
        {
            anm_track_t *tk = &anm.trk[sel];
            uint32_t key = anm_tkpc(sel), m = tk->tkm >> 4, w;
            if (i == 0u) key = (uint32_t)step_in((int32_t)key, e, 12);   /* (SONG, then the 11 others going up) */
            if (i == 1u) {                      /* (SONG, then the scales in their order) */
                w = m && m <= ANM_NSCALE ? anm_scale_pos(m - 1u) + 1u : 0u;
                w = (uint32_t)step_in((int32_t)w, e, ANM_NSCALE + 1);
                m = w ? ANM_SCALE_ORD[w - 1u] + 1u : 0u;
            }
            tk->tkm = (uint8_t)(key | m << 4);
        }
        break;
    case PG_SCALE2:
        if (i == 0u) {                          /* (the selected track's: a kind a notch, in their order: of the scale,
                                                 * then the fixed) */
            uint32_t w = (anm.trk[sel].chrdv & 127u) * ANM_NCHRD / 128u;
            anm.trk[sel].chrdv = anm_chrd_v(ANM_CHRD_ORD[step_in((int32_t)w, e, ANM_NCHRD)]);
        }
        if (i == 1u) anm.trk[sel].voicv = anm_voic_v((uint32_t)step_in((int32_t)anm_voic(sel), e, ANM_NVOIC));
        break;
    case PG_NEW:
        if (i == 0u) tpl_sel = (uint32_t)step_in((int32_t)tpl_sel, e, TPL_N);
        break;
    case PG_MIXER:
        vp_level[i & 3u] = (uint8_t)clamp127(vp_level[i & 3u] + 2 * e);
        break;
    case PG_QUICK:
        quick_turn(i & 3u, e);
        break;
    case PG_SCALE:
        if (i == 0u) { set.scale = ANM_SCALE_ORD[step_in((int32_t)anm_scale_pos(set.scale), e, ANM_NSCALE)]; anm.scale = set.scale; }
        if (i == 1u) { set.root = (uint8_t)step_in(set.root, e, 12); anm.root = set.root; }
        dirty = 1; t_change = fm1_ms;
        break;
    case PG_FX:
        vp_send[sel][i] = (uint8_t)clamp127(vp_send[sel][i] + 2 * e);
        break;
    case PG_FXR:
        if (i == 0u) fxp.rtype = (uint8_t)step_in(fxp.rtype, e, RV_NTYPE);
        if (i == 1u) fxp.size = (uint8_t)clamp127(fxp.size + 2 * e);
        if (i == 2u) fxp.rtone = (uint8_t)clamp127(fxp.rtone + 2 * e);
        if (i == 3u) fxp.rmod = (uint8_t)clamp127(fxp.rmod + 2 * e);
        break;
    case PG_FXK:
        if (i == 0u) fxp.duck = (uint8_t)clamp127(fxp.duck + 2 * e);
        if (i == 1u) fxp.dsrc = (uint8_t)step_in(fxp.dsrc, e, 2);
        if (i == 2u) fxp.drel = (uint8_t)clamp127(fxp.drel + 2 * e);
        break;
    case PG_FXD:
        if (i == 0u) fxp.dtime = (uint8_t)step_in(fxp.dtime, e, FX_NDT);
        if (i == 1u) fxp.dfb = (uint8_t)clamp127(fxp.dfb + 2 * e);
        if (i == 2u) fxp.dtone = (uint8_t)clamp127(fxp.dtone + 2 * e);
        if (i == 3u) fxp.dwide = (uint8_t)clamp127(fxp.dwide + 2 * e);
        break;
    case PG_FX2:
        if (i == 0u) fxp.drive = (uint8_t)clamp127(fxp.drive + 2 * e);
        if (i == 1u) fxp.crate = (uint8_t)clamp127(fxp.crate + 2 * e);
        if (i == 2u) fxp.tape = (uint8_t)clamp127(fxp.tape + 2 * e);
        if (i == 3u) fxp.age = (uint8_t)clamp127(fxp.age + 2 * e);
        break;
    case PG_ANS2: {
        anm_track_t *tk = &anm.trk[sel];
        if (i == 0u) tk->adrop = (uint8_t)clamp127(tk->adrop + 2 * e);
        if (i == 1u) tk->aoff = (int8_t)(step_in(tk->aoff + 14, e, 29) - 14);
        if (i == 2u) tk->adel = (uint8_t)step_in(tk->adel, e, 16);
        break;
    }
    case PG_SEQ3: {
        anm_track_t *tk = &anm.trk[sel];
        if (tk->mode == ANM_MODE_ANSWER) {      /* (an ANSWER: DROP, OFFSET, DELAY, as ARP 4/4) */
            if (i == 0u) tk->adrop = (uint8_t)clamp127(tk->adrop + 2 * e);
            if (i == 1u) tk->aoff = (int8_t)(step_in(tk->aoff + 14, e, 29) - 14);
            if (i == 2u) tk->adel = (uint8_t)step_in(tk->adel, e, 16);
            break;
        }
        if (!anm_ovl_mode(tk->mode)) break;
        if (i == 0u) {
            uint32_t was = tk->ovl;
            tk->ovl = (uint8_t)clamp127(tk->ovl + 2 * e);
            if (!was && tk->ovl) { toast = "OVERLAP: MAY CAUSE CPU SPIKES"; toast_t = fm1_ms; }   /* (more voices at once) */
        }
        if (i == 1u) tk->ohold = (uint8_t)(2 + step_in((tk->ohold ? tk->ohold : 4) - 2, e, 7));
        if (i == 2u && tk->mode != ANM_MODE_EUCLID) tk->rootp = (uint8_t)clamp127(tk->rootp + 2 * e);
        if (i == 3u && (tk->mode == ANM_MODE_TURING || tk->mode == ANM_MODE_MARKOV || tk->mode == ANM_MODE_TREE)) {
            /* SEED: a new one each detent (a 16-bit LCG: back the other way, the same seeds again); MARKOV walks anew,
             * TREE is sown anew, TURING's register is the new one; EVOLVE's home with it */
            uint32_t r = tk->reg, n = (uint32_t)(e < 0 ? -e : e);
            while (n--) do r = (e > 0 ? r * 25173u + 13849u : (r - 13849u) * 35581u) & 0xFFFFu; while (!r);
            tk->reg = (uint16_t)r; anm_pl[sel].evo_dirty = 1;
        }
        break;
    }
    case PG_SEQ2: {
        anm_track_t *tk = &anm.trk[sel];
        if (tk->mode == ANM_MODE_CHORD2) {      /* CHORD2 2/2: the step's ROLL, the DIV, STEPS 1 .. 16 */
            uint8_t *c = tk->c2[c2_sel % ANM_C2_N];
            if (i == 0u) c[3] = (uint8_t)clamp127(c[3] + 2 * e);
            if (i == 1u) tk->div = DIV_TICKS[step_in((int32_t)div_index(tk->div), e, NDIV)];
            if (i == 2u) tk->len = (uint8_t)(1 + step_in((tk->len > ANM_C2_N ? ANM_C2_N : tk->len ? tk->len : 1u) - 1, e, ANM_C2_N));
            break;
        }
        if (i == 0u) tk->div = DIV_TICKS[step_in((int32_t)div_index(tk->div), e, NDIV)];
        if (i == 1u && tk->mode != ANM_MODE_TURING) {   /* the length: 4 .. 64, the loop copied into empty new steps */
            uint32_t old = anm_len(sel), nl = LEN_OPT[step_in((int32_t)len_index(old), e, NLEN)], j, empty = 1;
            for (j = old; j < nl; j++) if (tk->step[j].on) empty = 0;
            if (nl > old && empty) for (j = old; j < nl; j++) tk->step[j] = tk->step[j % old];
            tk->len = (uint8_t)nl;
            if (rec_cur >= nl) rec_cur = 0;
        }
        if (i == 3u && tk->mode == ANM_MODE_ATLAS) tk->arand = (uint8_t)clamp127(tk->arand + 2 * e);
        if (i == 3u && tk->mode == ANM_MODE_MARKOV) tk->mdrop = (uint8_t)clamp127(tk->mdrop + 2 * e);
        if (i == 3u && tk->mode == ANM_MODE_ANSWER) tk->ahold = (uint8_t)(1 + step_in((tk->ahold ? tk->ahold : 1) - 1, e, 16));
        if (i == 2u && seq_pages() > 1u) seq_page = (uint32_t)step_in((int32_t)seq_page, e, (int32_t)seq_pages());
        break;
    }
    case PG_SEQ: {
        anm_track_t *tk = &anm.trk[sel];
        if (tk->mode == ANM_MODE_CHORD2 && i) {   /* CHORD2: the STEP (a key: its root), its KIND, VOICE */
            uint32_t len = anm_len(sel) > ANM_C2_N ? ANM_C2_N : anm_len(sel);
            uint8_t *c = tk->c2[c2_sel % ANM_C2_N];
            if (i == 1u) c2_sel = (uint32_t)step_in((int32_t)(c2_sel < len ? c2_sel : 0u), e, (int32_t)len);
            if (i == 2u) c[1] = (uint8_t)step_in(c[1] % ANM_NC2, e, ANM_NC2);
            if (i == 3u) c[2] = (uint8_t)step_in(c[2] % ANM_NC2V, e, ANM_NC2V);
            break;
        }
        if (i == 0u) {
            tk->mode = (uint8_t)step_in(tk->mode, e, ANM_NMODE);
            if (tk->mode == ANM_MODE_CHORD2) {   /* (no chords yet: a bar a chord, four of them) */
                uint32_t j, any = 0;
                for (j = 0; j < ANM_C2_N; j++) any |= tk->c2[j][0];
                if (!any) { tk->div = 96; tk->len = 4; }
                c2_sel = 0;
            }
        }
        if (tk->mode == ANM_MODE_TURING) {
            if (i == 1u) tk->change = (uint8_t)clamp127(tk->change + 2 * e);
            if (i == 2u) tk->range = (uint8_t)clamp127(tk->range + 2 * e);
            if (i == 3u) tk->density = (uint8_t)clamp127(tk->density + 2 * e);
        }
        if (tk->mode == ANM_MODE_BALLS) {
            if (i == 1u) tk->bspeed = (uint8_t)(1 + step_in(tk->bspeed - 1, e, 64));
            if (i == 2u) tk->bangle = (uint8_t)step_in(tk->bangle, 2 * e, 91);
            if (i == 3u) tk->bcount = (uint8_t)(1 + step_in(tk->bcount ? tk->bcount - 1 : 0, e, (int32_t)ANM_BALLS_MAX));
        }
        if (tk->mode == ANM_MODE_MARKOV) {
            if (i == 1u) tk->mleap = (uint8_t)clamp127(tk->mleap + 2 * e);
            if (i == 2u) tk->mdens = (uint8_t)clamp127(tk->mdens + 2 * e);
            if (i == 3u) tk->mspan = (uint8_t)(1 + step_in(tk->mspan ? tk->mspan - 1 : 0, e, 3));
        }
        if (tk->mode == ANM_MODE_ANSWER) ans_knob(tk, i, e);
        anm_pl[sel].evo_dirty = 1;              /* (set by hand: EVOLVE's home) */
        if (tk->mode == ANM_MODE_ATLAS) {
            if (i == 1u) tk->ax = (uint8_t)clamp127(tk->ax + 2 * e);
            if (i == 2u) tk->ay = (uint8_t)clamp127(tk->ay + 2 * e);
            if (i == 3u) tk->adens = (uint8_t)clamp127(tk->adens + 2 * e);
        }
        if (tk->mode == ANM_MODE_EUCLID) {
            uint32_t len = anm_len(sel);
            if (i == 1u) tk->ehits = (uint8_t)(1 + step_in(tk->ehits ? (tk->ehits > len ? len : tk->ehits) - 1 : 0, e, (int32_t)len));
            if (i == 2u) tk->erot = (uint8_t)(((int32_t)(tk->erot % len) + e % (int32_t)len + (int32_t)len) % (int32_t)len);
            if (i == 3u) tk->enote = (uint8_t)step_in(tk->enote, e, 29);
        }
        if (tk->mode == ANM_MODE_TREE) {
            if (i == 1u) tk->crule = (uint8_t)step_in(tk->crule, e, ANM_NRULE);
            if (i == 2u) tk->cdens = (uint8_t)clamp127(tk->cdens + 2 * e);
            if (i == 3u) tk->cspan = (uint8_t)(1 + step_in(tk->cspan ? tk->cspan - 1 : 0, e, 3));
        }
        if (tk->mode == ANM_MODE_BLINE && i == 2u) tk->bwander = (uint8_t)clamp127(tk->bwander + 2 * e);
        if (tk->mode == ANM_MODE_BLINE && i == 1u) tk->alisten = (uint8_t)(1 + step_in(tk->alisten % 5u ? (int32_t)(tk->alisten % 5u) - 1 : 0, e, 4));
        if (tk->mode == ANM_MODE_CHORD) {
            if (i == 1u) tk->prog = (uint8_t)step_in(tk->prog, e, ANM_NPROG);
            if (i == 2u) tk->bars = (uint8_t)step_in(tk->bars, e, 4);
            if (i == 3u) tk->hit = (uint8_t)step_in(tk->hit, e, ANM_NHIT);
        }
        break;
    }
    case PG_OSC:
        if (i == 0u) {
            uint32_t was = p->engine;
            p->engine = (uint8_t)step_in(p->engine, e, ENG_N);
            if (p->engine == ENG_DRUM && was != ENG_DRUM) vp_drum_open(p);   /* (to the drums: the kit as it is, its filter
                                                 * open; the synth's would muffle it) */
        }
        if (i == 0u && p->engine == ENG_FM && !p->fmidx && !p->fmr2) {   /* (FM for the first time: a sound to start from) */
            p->fmalg = 4; p->fmr2 = 1; p->fmr3 = 1; p->fmr4 = 3; p->fmidx = 60; p->fmdec = 40; p->fmfb = 0;
        }
        if (i == 1u && p->engine == ENG_DRUM) { p->kit = (uint8_t)step_in(p->kit, e, DS_NKIT); break; }
        if (i == 2u && p->engine == ENG_DRUM) { anm.trk[sel].dshift = (int8_t)(step_in(anm.trk[sel].dshift + 15, e, 31) - 15); break; }
        if (p->engine == ENG_FM) {
            if (i == 1u) p->fmalg = (uint8_t)step_in(p->fmalg, e, FM_NALG);
            if (i == 2u) p->fmidx = (uint8_t)clamp127(p->fmidx + 2 * e);
            if (i == 3u) p->fmfb = (uint8_t)clamp127(p->fmfb + 2 * e);
            break;
        }
        if (i == 1u) {
            if (p->engine == ENG_CHIP) p->cwave = (uint8_t)step_in(p->cwave, e, CHIPW_N);
            else p->swave = (uint8_t)step_in(p->swave, e, SUBW_N);
        }
        break;
    case PG_GLOBAL:
        if (i == 0u) { set.ch = (uint8_t)step_in(set.ch, e, 17); }
        if (i == 1u) { set.sync = (uint8_t)step_in(set.sync, e, 3); clock_set_sync(set.sync != 0u); }
        if (i == 2u) set.metro = (uint8_t)step_in(set.metro, e, MT_N);
        dirty = 1; t_change = fm1_ms;
        break;
    case PG_MIX:
        if (p->engine == ENG_FM) {
            if (i == 0u) p->fmr2 = (uint8_t)step_in(p->fmr2, e, FM_NRATIO);
            if (i == 1u) p->fmr3 = (uint8_t)step_in(p->fmr3, e, FM_NRATIO);
            if (i == 2u) p->fmr4 = (uint8_t)step_in(p->fmr4, e, FM_NRATIO);
            if (i == 3u) p->fmdec = (uint8_t)clamp127(p->fmdec + 2 * e);
            break;
        }
        if (p->engine != ENG_SUB) break;
        if (i == 0u) p->sub = (uint8_t)clamp127(p->sub + 2 * e);
        if (i == 1u) p->noise = (uint8_t)clamp127(p->noise + 2 * e);
        if (i == 2u && p->swave == SUBW_PULSE) p->pw = (uint8_t)clamp127(p->pw + 2 * e);
        break;
    case PG_TUNE:
        if (p->engine == ENG_DRUM) break;
        if (i == 0u) vp_pitch[sel] = (uint8_t)clamp127(vp_pitch[sel] + e);   /* (a notch: about 1.6 cents) */
        break;
    case PG_VOICE:
        if (p->engine == ENG_DRUM) break;
        if (i == 0u) anm.trk[sel].vmode = (uint8_t)step_in(anm.trk[sel].vmode, e, ANM_NVM);
        if (i == 1u) anm.trk[sel].glide = (uint8_t)clamp127(anm.trk[sel].glide + 2 * e);
        if (i == 2u) anm.trk[sel].width = (uint8_t)clamp127(anm.trk[sel].width + 2 * e);
        if (i == 3u) anm.trk[sel].drift = (uint8_t)clamp127(anm.trk[sel].drift + 2 * e);
        break;
    case PG_FILTER:
        if (i == 0u) p->fmode = (uint8_t)step_in(p->fmode, e, FLT_N);
        if (i == 1u) p->cutoff = (uint8_t)clamp127(p->cutoff + 2 * e);
        if (i == 2u) p->reso = (uint8_t)clamp127(p->reso + 2 * e);
        if (i == 3u) p->envamt = (uint8_t)clamp127(p->envamt + 2 * e);
        break;
    default: {
        uint8_t *f = (page == PG_AMP ? &p->a : &p->fa) + i;
        if (page == PG_AMP && p->engine == ENG_DRUM) break;
        *f = (uint8_t)clamp127(*f + 2 * e);
    }
    }
}

/* ---- the dials strip */
static void dial(int32_t cx, int32_t cy, int32_t r, int32_t val, uint16_t c)   /* SLOOP's dial: a 270-degree ring lit up
                                                 * to the value, a needle */
{
    int32_t j, lit = val * 48 / 127;
    uint16_t dim = C_EDIT;
    for (j = 0; j < 49; j++) {
        int32_t x = cx + ANM_DIAL[j][0] * r / 256, y = cy + ANM_DIAL[j][1] * r / 256;
        cv_rect(x - 1, y - 1, 2, 2, j <= lit ? c : dim);   /* (2 x 2: a finer pixel ring) */
    }
    cv_line(cx, cy, cx + ANM_DIAL[lit][0] * (r - 4) / 256, cy + ANM_DIAL[lit][1] * (r - 4) / 256, C_HOT);
    cv_rect(cx - 1, cy - 1, 2, 2, C_HOT);       /* (the hub) */
}
static void text_c(int32_t cx, int32_t y, const char *s, uint16_t c) { tx(cx - tw(s) / 2, y, s, c); }

static uint32_t hot_k = 9, hot_t;               /* the knob turned last, and when: its value shows white a moment */
static void draw_strip(const knob_t k[4])
{
    uint32_t i;
    cv_begin(240, STRIP_H, C_BG);
    for (i = 0; i < 4u; i++) {
        int32_t cx = 30 + 60 * (int32_t)i;
        uint32_t hot = i == hot_k && fm1_ms - hot_t < 1500u;
        if (!k[i].label) continue;
        if (k[i].bar >= 0) dial(cx, 14, 12, k[i].bar, KNOB_COL[i]);
        else { cv_rect(cx - 12, 4, 24, 3, KNOB_COL[i]); cv_rect(cx - 12, 21, 24, 3, KNOB_COL[i]); }   /* (a choice: two bars) */
        text_c(cx, 28, k[i].label, C_OFF);
        text_c(cx, 44, k[i].value, hot ? C_ACC : C_TXT);
    }
    cv_rect(0, STRIP_H - 1, 240, 1, C_GRID);
    cv_blit(0, 0);
}

/* ---- the pictures */
static void vis_title(const char *left, const char *right, uint16_t c)
{
    int32_t x;                                  /* a rule under the title, dotted (pixel art's grey) */
    for (x = 6; x < 234; x += 2) cv_pset(x, 18, C_GRID);
    tx(6, 2, left, c);
    if (right) tx(234 - tw(right), 2, right, C_OFF);
}
/* the BATTERY: ADC channel 3 through the FM-1's divider (SLOOP 3.3.6's reading: 6.77 mV a step), the charge a Li-ion
 * cell holds at that voltage, smoothed, with 2 % of hysteresis; a USB host there: it charges (the bars fill in turn) */
static int32_t batt_raw, batt_pct = -1;
static uint32_t batt_t;
#if defined(DINGHY_HOST) || defined(DINGHY_WEB) || BOARD_SMK37
static int32_t batt_adc(void) { return 591; }    /* (no battery here: shown at 4.0 V) */
static uint32_t batt_usb(void) { return 0; }
#else
static int32_t batt_adc(void) { return fm1_adc_read(FM1_ADC_BATT); }
static uint32_t batt_usb(void) { return usb.config && !usb.suspended; }
#endif
static void batt_poll(void)                     /* once a second */
{
    static const uint16_t MV[12] = {3300, 3400, 3500, 3600, 3650, 3700, 3750, 3800, 3900, 4000, 4100, 4200};
    static const uint8_t PC[12] = {0, 2, 5, 12, 20, 30, 40, 50, 65, 80, 90, 100};
    int32_t b = batt_adc(), mv, pc = 100, i;
    if (fm1_ms - batt_t < 1000u && batt_pct >= 0) return;
    batt_t = fm1_ms;
    if (b <= 0) return;
    batt_raw = batt_raw ? batt_raw + (b - batt_raw) / 8 : b;
    mv = batt_raw * 677 / 100;
    if (mv <= MV[0]) pc = 0;
    else for (i = 1; i < 12; i++) if (mv < MV[i]) { pc = PC[i - 1] + (PC[i] - PC[i - 1]) * (mv - MV[i - 1]) / (MV[i] - MV[i - 1]); break; }
    if (batt_pct < 0 || pc > batt_pct + 1 || pc < batt_pct - 1) batt_pct = pc;
}
static void vis_battery(int32_t rx, int32_t y)  /* the icon, its right edge at rx: three bars (USB: filling in turn);
                                                 * under 15 %: red, blinking */
{
    int32_t bx = rx - 19, k, lvl;
    uint32_t usb_on = batt_usb();
    uint16_t c = C_OFF, f = C_TXT;
    lvl = usb_on ? (int32_t)(fm1_ms / 500u % 3u) + 1 : batt_pct < 0 ? 0 : batt_pct >= 60 ? 3 : batt_pct >= 30 ? 2 : batt_pct >= 8 ? 1 : 0;
    if (!usb_on && batt_pct >= 0 && batt_pct < 15) f = fm1_ms / 500u & 1u ? RGB(255, 90, 90) : C_OFF;
    cv_rect(bx, y, 17, 1, c); cv_rect(bx, y + 8, 17, 1, c); cv_rect(bx, y, 1, 9, c); cv_rect(bx + 16, y, 1, 9, c);
    cv_rect(bx + 17, y + 2, 2, 5, c);
    for (k = 0; k < lvl; k++) cv_rect(bx + 2 + k * 5, y + 2, 4, 5, f);
}
/* the home's sun: a half disc on the horizon, big and faint, in 2 x 2 pixels; its shades dithered into each other, its
 * rim soft, its lower half cut by the slits that widen downwards (the retro sun, vaguely) */
static void vis_sun(void)
{
    const int32_t cx = 120, cy = VIS_H + 8, r = 104, top = cy - r;
    int32_t x, y;
    for (y = top; y < VIS_H; y += 2) {
        int32_t rel = y - top, q = rel * 3 * 256 / r, b = q >> 8, dy = y + 1 - cy;
        if (rel > r * 11 / 20) {                /* the slits */
            int32_t lo = rel - r * 11 / 20, per = 12, gap = 2 + lo * 6 / (r / 2);
            if (((lo + 4) % per) < gap) continue;
        }
        for (x = cx - r; x < cx + r; x += 2) {
            int32_t dx = x + 1 - cx, d2 = dx * dx + dy * dy, c;
            if (d2 >= r * r) continue;
            if (d2 > (r - 7) * (r - 7) && ((x >> 1) + (y >> 1)) & 1) continue;   /* (the rim: one in two) */
            c = b + (b < 3 && (q & 255) > BAYER4[(y >> 1) & 3][(x >> 1) & 3] * 16 + 8);
            cv_rect(x, y, 2, 2, th_sun[c > 3 ? 3 : c]);
        }
    }
}
static void vis_steps(void)                     /* home, as Tessera's: each track a square of 4 x 4 steps, two by two;
                                                 * its volume a bar under it */
{
    uint32_t t, i;
    char s[40], *q;
    q = put_u(s, clock_bpm10() / 10u); q = put(q, " BPM  "); q = put(q, NOTE_NAME[anm.root % 12u]); q = put(q, " ");
    put(q, ANM_SCALE_NAME[anm.scale % ANM_NSCALE]);
    vis_sun();
    {                                           /* the BAR and the beat (running: 12.3), on the right */
        char bb[12], *w;
        uint32_t tk = clk_tick ? clk_tick - 1u : 0u, lp = 0, j;
        for (j = 0; j < ANM_TRACKS; j++) {      /* (counted round the longest loop of the four: its steps x division, in
                                                 * whole beats) */
            uint32_t d = anm.trk[j].div ? anm.trk[j].div : 6u, l = anm_len(j) * d;
            if (l > lp) lp = l;
        }
        lp = (lp + 23u) / 24u * 24u;
        if (lp) tk %= lp;
        w = put_u(bb, clk_run ? tk / 96u + 1u : 1u); w = put(w, "."); put_u(w, clk_run ? tk / 24u % 4u + 1u : 1u);
        vis_title(s, bb, clk_run ? C_TXT : C_OFF);
    }
    vis_battery(236, 160);
    for (t = 0; t < ANM_TRACKS; t++) {
        const anm_track_t *k = &anm.trk[t];
        const int32_t sq = 58;                  /* a square of 58 px: 4 x 4 cells of 13 for 16 steps; 2 x 2, 4 x 2, 8 x 4,
                                                 * 8 x 8 for 4, 8, 32, 64 */
        int32_t x0 = t & 1u ? 140 : 42, y0 = t & 2u ? 102 : 24;
        uint32_t len = anm_len(t), pos = anm_pl[t].pos;
        uint32_t cols = len <= 4u ? 2u : len <= 16u ? 4u : 8u, rows = len <= 4u ? 2u : len <= 8u ? 2u : len <= 16u ? 4u : len <= 32u ? 4u : 8u;
        int32_t gap = cols > 4u ? 1 : 2, cell = (sq - gap * (int32_t)(cols - 1u)) / (int32_t)cols;
        int32_t cellh = (sq - gap * (int32_t)(rows - 1u)) / (int32_t)rows;
        uint32_t heard = !k->mute && (!anm.solo || (anm.solo >> t & 1u));
        char lab[3] = {'T', (char)('1' + t), 0};
        if (t == sel) {                         /* the selected track: framed in its colour */
            cv_rect(x0 - 4, y0 - 4, sq + 8, 1, TRACK_COL[t]); cv_rect(x0 - 4, y0 + sq + 12, sq + 8, 1, TRACK_COL[t]);
            cv_rect(x0 - 4, y0 - 4, 1, sq + 17, TRACK_COL[t]); cv_rect(x0 + sq + 3, y0 - 4, 1, sq + 17, TRACK_COL[t]);
        }
        tx(t & 1u ? x0 + sq + 18 : x0 - 30, y0, lab, t == sel ? TRACK_COL[t] : C_OFF);   /* (T1, T3 on the left; T2, T4
                                                 * on the right: the four squares in the middle) */
        for (i = 0; i < len; i++) {
            int32_t x = x0 + (int32_t)(i % cols) * (cell + gap), y = y0 + (int32_t)(i / cols) * (cellh + gap);
            uint32_t on = k->mode != ANM_MODE_STEP ? anm_pl[t].gen_on[i] : k->step[i].on;   /* (a generator: what it played) */
            uint16_t col;
            col = on ? (heard ? TRACK_COL[t] : C_OFF) : C_GRID;
            if (clk_run && i == pos) col = on ? C_HOT : C_OFF;
            cv_rect(x, y, cell, cellh, col);
        }
        cv_rect(x0, y0 + sq + 5, sq, 4, C_GRID);    /* the volume */
        cv_rect(x0, y0 + sq + 5, vp_level[t] * sq / 127, 4, heard ? TRACK_COL[t] : C_OFF);
    }
}
static void vis_osc(const anm_patch_t *p)       /* two cycles of the wave, as the engine makes it */
{
    int32_t x, py = 0, yc = 84;
    uint32_t wave = p->engine == ENG_CHIP ? p->cwave : p->swave;
    cv_rect(10, yc, 220, 1, C_GRID);
    for (x = 0; x < 220; x++) {
        uint32_t ph = (uint32_t)x * (0xFFFFFFFFu / 110u);
        int32_t y = yc - vp_osc(p->engine, wave, p->pw, ph, 0) * 52 / 16384;
        y = y < 22 ? 22 : y > 146 ? 146 : y;    /* (a thin pulse sits off centre: kept in the frame) */
        if (x) cv_line(10 + x - 1, py, 10 + x, y, TRACK_COL[sel]);
        cv_pset(10 + x, y + 1, TRACK_COL[sel]);
        py = y;
    }
}

static void vis_kit(const anm_patch_t *p)       /* DRUM: the kit's 16 sounds as the white keys lay them out */
{
    uint32_t i;
    char s[16], *q;
    for (i = 0; i < 16u; i++) {
        int32_t x = 4 + (int32_t)(i % 4u) * 58, y = 24 + (int32_t)(i / 4u) * 30;
        cv_rect(x, y, 54, 26, C_SEL);
        q = put(s, NOTE_NAME[ANM_DRUM_NOTE[i] % 12u]); put_u(q, ANM_DRUM_NOTE[i] / 12u - 1u);
        tx(x + 3, y + 1, s, C_OFF);
        text_c(x + 27, y + 12, DS_LANE_SHORT[i], TRACK_COL[i / 4u]);
    }
    {                                           /* SHIFT: where a generator's kick, snare, hat go now (each's cell lit) */
        int32_t d = anm.trk[sel].dshift;
        if (d && anm.trk[sel].mode != ANM_MODE_STEP) {
            static const uint8_t L[3] = {ANM_DR_KICK, ANM_DR_SNARE, ANM_DR_HAT};
            for (i = 0; i < 3u; i++) {
                uint32_t j = (uint32_t)((int32_t)L[i] + d) & 15u;
                int32_t x = 4 + (int32_t)(j % 4u) * 58, y = 24 + (int32_t)(j / 4u) * 30;
                cv_rect(x, y, 54, 2, C_HOT); cv_rect(x, y + 24, 54, 2, C_HOT);
                cv_rect(x, y, 2, 26, C_HOT); cv_rect(x + 52, y, 2, 26, C_HOT);
            }
        }
    }
    (void)p;
}
static void vis_fm(const anm_patch_t *p, uint32_t ops) /* FM: two cycles of what it makes (its index at the strike);
                                                 * ops: the operators page (the algorithm and the ratios written) */
{
    uint32_t ph[4] = {0, 0, 0, 0}, inc = 0xFFFFFFFFu / 110u, i2, i3, i4, alg = p->fmalg % FM_NALG;
    int32_t x, py = 0, yc = ops ? 96 : 84, fb1 = 0, fb2 = 0, amp = ops ? 30 : 52;
    char s[32], *q;
    i2 = (uint32_t)(((uint64_t)inc * FM_RATIO_Q8[p->fmr2 % FM_NRATIO]) >> 8);
    i3 = (uint32_t)(((uint64_t)inc * FM_RATIO_Q8[p->fmr3 % FM_NRATIO]) >> 8);
    i4 = (uint32_t)(((uint64_t)inc * FM_RATIO_Q8[p->fmr4 % FM_NRATIO]) >> 8);
    if (ops) {
        q = put(s, "ALG "); q = put_u(q, alg + 1u); q = put(q, ": "); put(q, FM_ALG_TEXT[alg]);
        text_c(120, 26, s, C_TXT);
        text_c(120, 44, "(OP 1 IS THE CARRIER)", C_OFF);
    }
    cv_rect(10, yc, 220, 1, C_GRID);
    for (x = 0; x < 220; x++) {
        int32_t y = yc - fm_sample(alg, ph, p->fmidx, p->fmfb, &fb1, &fb2) * amp / 32767;
        ph[0] += inc; ph[1] += i2; ph[2] += i3; ph[3] += i4;
        if (x) cv_line(10 + x - 1, py, 10 + x, y, TRACK_COL[sel]);
        py = y;
    }
}
static void vis_mix(const anm_patch_t *p)       /* MIX: two cycles of the wave with the SUB octave and the noise in,
                                                 * as the voice adds them (CHIP: none) */
{
    int32_t x, py = 0, yc = 80;
    uint32_t lfsr = 22222u, sph = 0;
    int32_t sub_a = (8192 * p->sub * 129) >> 14, noi_l = p->noise * 100;
    if (p->engine == ENG_FM) { vis_fm(p, 1); return; }
    if (p->engine != ENG_SUB) { text_c(120, 70, "SUB ONLY", C_OFF); text_c(120, 88, "(CHIP HAS ITS BITS)", C_OFF); return; }
    cv_rect(10, yc, 220, 1, C_GRID);
    for (x = 0; x < 220; x++) {
        uint32_t ph = (uint32_t)x * (0xFFFFFFFFu / 110u);
        int32_t v = vp_osc(p->engine, p->swave, p->pw, ph, 0), y;
        sph = ph >> 1; if (x >= 110) sph += 0x80000000u;
        v += sph & 0x80000000u ? -sub_a : sub_a;
        lfsr = lfsr * 1664525u + 1013904223u; v += (((int32_t)lfsr >> 18) * noi_l) >> 13;
        y = yc - v * 40 / 16384;
        y = y < 22 ? 22 : y > 138 ? 138 : y;
        if (x) cv_line(10 + x - 1, py, 10 + x, y, TRACK_COL[sel]);
        py = y;
    }
}
static int32_t log2_q8(uint64_t v)              /* log2(v), Q8, roughly (the top bit and the next 8): for drawing */
{
    int32_t e = 0;
    if (!v) return -8192;
    while (v >> 40) { v >>= 8; e += 8; }
    while (v >> 9) { v >>= 1; e++; }
    while (v < 256u) { v <<= 1; e--; }
    return e * 256 + (int32_t)(v - 256u);      /* (log2 - 8: the same offset on both sides of a ratio) */
}
static void vis_filter(const anm_patch_t *p)    /* the response, 20 Hz .. 20 kHz, +18 .. -42 dB */
{
    int32_t c, py = 0, idx = p->cutoff * 2, k = 131072 - p->reso * 1010;   /* Q16 (as the engine) */
    int32_t y0 = 24, h = 128;                   /* the plot's top, its height */
    cv_rect(10, y0 + h * 18 / 60, 220, 1, C_GRID);   /* 0 dB */
    cv_rect(10 + idx * 219 / 255, y0, 1, h, C_GRID);   /* the cutoff */
    for (c = 0; c < 220; c++) {
        int32_t i = c * 255 / 219, xq = (i - idx) * 20 * 256 / 255;   /* log2(w^2), Q8 */
        int32_t ip = xq >> 8, fr = xq & 255, db, y;
        int64_t w2, one = 65536, d1, den, num;
        if (ip > 12) ip = 12, fr = 0;
        if (ip < -16) ip = -16, fr = 0;
        w2 = (65536 + (int64_t)fr * (168 + fr * 88 / 256)) ;   /* 2^(fr/256) ~ 1 + f (0.656 + 0.344 f), Q16 */
        w2 = ip >= 0 ? w2 << ip : w2 >> -ip;
        d1 = one - w2;
        den = ((d1 * d1) >> 16) + ((((w2 * k) >> 16) * k) >> 16);   /* (1 - w^2)^2 + w^2 k^2, Q16 */
        num = p->fmode == FLT_LP ? one : p->fmode == FLT_BP ? (((w2 * k) >> 16) * k) >> 16 : (w2 * w2) >> 16;
        db = (log2_q8((uint64_t)num + 1) - log2_q8((uint64_t)den + 1)) * 301 / 25600;   /* 10 log10(num / den), dB */
        db = db > 18 ? 18 : db < -42 ? -42 : db;
        y = y0 + (18 - db) * h / 60;
        if (c) cv_line(10 + c - 1, py, 10 + c, y, TRACK_COL[sel]);
        cv_pset(10 + c, y + 1, TRACK_COL[sel]);
        py = y;
    }
}
static void vis_env(const uint8_t *e)           /* attack, decay, sustain, release: widths by time, the level by S */
{
    int32_t x0 = 12, base = 126, top = 28, wa = 6 + e[0] * 50 / 127, wd = 6 + e[1] * 50 / 127, ws = 50, wr = 6 + e[3] * 50 / 127;
    int32_t sy = base - (base - top) * e[2] / 127, x1 = x0 + wa, x2 = x1 + wd, x3 = x2 + ws, x4 = x3 + wr, d;
    uint16_t c = TRACK_COL[sel];
    cv_rect(x0, base, x4 - x0, 1, C_GRID);
    for (d = 0; d < 2; d++) {
        cv_line(x0, base + d, x1, top + d, c);
        cv_line(x1, top + d, x2, sy + d, c);
        cv_line(x2, sy + d, x3, sy + d, c);
        cv_line(x3, sy + d, x4, base + d, c);
    }
    text_c((x0 + x1) / 2, base + 6, "A", C_OFF); text_c((x1 + x2) / 2, base + 6, "D", C_OFF);
    text_c((x2 + x3) / 2, base + 6, "S", C_OFF); text_c((x3 + x4) / 2, base + 6, "R", C_OFF);
}
static void vis_bg(void)                        /* the plum, warming towards the bottom: a horizon's glow, dithered */
{
    const uint16_t G[4] = {C_BG, th_band[0], th_band[1], th_band[2]};
    int32_t x, y;
    for (y = VIS_H - 64; y < VIS_H; y++) {
        int32_t q = (y - (VIS_H - 64)) * 3 * 256 / 64, b = q >> 8;
        for (x = 0; x < 240; x++) {
            int32_t c = b + (b < 3 && (q & 255) > BAYER4[y & 3][x & 3] * 16 + 8);
            if (c) cv_pset(x, y, G[c]);
        }
    }
}
#define CPU_NH 48u                              /* the CPU's last 12 s, 4 a second */
static uint8_t cpu_h_avg[CPU_NH], cpu_h_pk[CPU_NH];
static uint32_t cpu_hi, cpu_t;
static void cpu_sample(void)                    /* 4 times a second: the blocks' mean and longest since, in % of a block */
{
    uint32_t n = cpu_n, acc = cpu_acc, pk = cpu_pk, a, k;
    if (fm1_ms - cpu_t < 250u) return;
    cpu_t = fm1_ms;
    cpu_acc = 0; cpu_n = 0; cpu_pk = 0;
    a = n ? acc * 100u / (n * 5805u) : 0u;
    k = pk * 100u / 5805u;
    cpu_h_avg[cpu_hi] = (uint8_t)(a > 199u ? 199u : a); cpu_h_pk[cpu_hi] = (uint8_t)(k > 199u ? 199u : k);
    cpu_hi = (cpu_hi + 1u) % CPU_NH;
    show_voices = vp_active;
}
static void vis_mixer(void)                     /* GLO 1/2: a fader a track (muted: dim; soloed: S), and the MASTER */
{
    uint32_t t;
    const int32_t top = 30, h = 92;
    vis_title("MIXER", "1/3", C_ACC);
    for (t = 0; t < 5u; t++) {
        int32_t x = 14 + (int32_t)t * 44, lv = t < 4u ? vp_level[t] : (int32_t)MST_VOL(), f = lv * h / 127;
        int heard = t == 4u || (!anm.trk[t].mute && (!anm.solo || anm.solo >> t & 1u));
        uint16_t c = t == 4u ? C_ACC : heard ? TRACK_COL[t] : C_OFF;
        char v[8];
        cv_rect(x + 10, top, 12, h, C_SEL);
        cv_rect(x + 10, top + h - f, 12, f, c);
        cv_rect(x + 6, top + h - f - 2, 20, 4, t == 4u ? C_TXT : c);
        put_u(v, (uint32_t)lv * 100u / 127u);
        text_c(x + 16, top + h + 6, v, C_TXT);
        if (t < 4u) { v[0] = 'T'; v[1] = (char)('1' + t); v[2] = 0; } else put(v, "MST");
        text_c(x + 16, top + h + 22, v, t == sel ? TRACK_COL[t] : C_OFF);
        if (t < 4u && anm.solo >> t & 1u) text_c(x + 16, top - 2 - 0, "S", C_ACC);
        else if (t < 4u && anm.trk[t].mute) text_c(x + 16, top - 2, "M", C_OFF);
    }
}
static void vis_quick(void)                     /* SEL held: the four the FM-1 keeps, a row each; let go: back */
{
    knob_t k;
    uint32_t i;
    vis_title("QUICK", qpick ? "PICK" : 0, C_ACC);
    for (i = 0; i < 4u; i++) {
        int32_t y = 26 + (int32_t)i * 24;
        const uint8_t *q = quick_slot(i);
        uint16_t c = q[1] < 4u && quick_trk(q[0]) ? TRACK_COL[q[2] & 3u] : C_TXT;
        char n[12], *w;
        k.label = 0; k.value[0] = 0; k.bar = -1;
        quick_knob(i, &k);
        if (qpick && i == qslot) cv_rect(8, y - 4, 224, 22, C_SEL);
        n[0] = (char)('1' + i); n[1] = 0;
        tx(14, y, n, qpick && i == qslot ? C_ACC : C_OFF);
        w = n; *w = 0;                          /* (whose: a track's, an LFO's) */
        if (q[1] < 4u && quick_trk(q[0])) { w[0] = 'T'; w[1] = (char)('1' + (q[2] & 3u)); w[2] = 0; }
        else if (q[0] == PG_LFO) { w = put(w, "L"); put_u(w, (q[3] & 3u) + 1u); }
        tx(32, y, n, c);
        tx(60, y, k.label ? k.label : "", c);
        tx(150, y, k.value, C_TXT);
    }
    text_c(120, 128, qpick ? "GO TO A PAGE, TURN ITS KNOB (HOME: NO)" : hold_lock == 3u ? "LOCKED: SEL OR HOME CLOSES IT"
                                                                       : "ALGO: PUT ANOTHER KNOB HERE", C_OFF);
}
static void vis_global(void)                    /* GLO: the settings of the whole instrument; the CPU, its mean and its
                                                 * peaks (the longest block of each quarter second), the last 12 s */
{
    char l[40], *q;
    uint32_t j, top = 0, now = cpu_h_avg[(cpu_hi + CPU_NH - 1u) % CPU_NH];
    vis_title("GLOBAL", "3/3", C_ACC);
    q = put(l, "MIDI CHANNEL  "); if (set.ch) put_u(q, set.ch); else put(q, "OMNI");
    tx(12, 24, l, C_TXT);
    text_c(120, 40, set.ch ? "IN AND OUT ON THAT CHANNEL" : "IN: EVERY CHANNEL, OUT: 1", C_OFF);
    q = put(l, "SYNC  "); put(q, set.sync == SYNC_MASTER ? "MASTER" : set.sync ? "INTERNAL" : "AUTO");
    tx(12, 60, l, C_TXT);
    q = put(l, "METRO "); put(q, MT_NAME[set.metro % MT_N]);
    tx(228 - tw(l), 60, l, set.metro ? C_ACC : C_OFF);
    text_c(120, 76, set.sync == SYNC_MASTER ? "OUR CLOCK GOES OUT ON USB" : set.sync ? "A MIDI CLOCK IS IGNORED" : "A MIDI CLOCK LEADS", C_OFF);
    for (j = 0; j < CPU_NH; j++) if (cpu_h_pk[j] > top) top = cpu_h_pk[j];
    q = put(l, "CPU "); q = put_u(q, now); q = put(q, "%  VOICES "); put_u(q, show_voices);
    tx(12, 96, l, C_TXT);
    q = put(l, "PEAK "); q = put_u(q, top); put(q, "%");
    tx(228 - tw(l), 96, l, top >= 90u ? RGB(255, 90, 90) : C_ACC);
    {                                           /* the graph: the mean a bar, the peak a tick over it; 100 % on top */
        const int32_t x0 = 12, y0 = 114, h = 34;
        for (j = 12; j < 228; j += 4) { cv_pset((int32_t)j, y0, C_GRID); cv_pset((int32_t)j, y0 + h / 2, C_GRID); }
        cv_rect(x0, y0 + h, 216, 1, C_GRID);
        for (j = 0; j < CPU_NH; j++) {
            uint32_t i = (cpu_hi + j) % CPU_NH, a = cpu_h_avg[i] > 100u ? 100u : cpu_h_avg[i], p = cpu_h_pk[i] > 100u ? 100u : cpu_h_pk[i];
            int32_t x = x0 + (int32_t)j * 216 / (int32_t)CPU_NH, ha = (int32_t)a * h / 100, hp = (int32_t)p * h / 100;
            if (ha) cv_rect(x, y0 + h - ha, 3, ha, TRACK_COL[1]);
            if (p) cv_rect(x, y0 + h - hp, 3, 2, p >= 90u ? RGB(255, 90, 90) : C_ACC);
        }
    }
    text_c(120, 152, "MEAN: BARS  PEAKS: TICKS", C_OFF);
    {                                           /* the RAM: what the firmware keeps (its variables), of 96 KB; the POOL, the
                                                 * effects' and the screen's big buffers, of 336 KB (both fixed by the build) */
#if defined(DINGHY_HOST)
        tx(12, 164, "RAM: SHOWN ON THE FM-1", C_OFF);
#else
        extern uint32_t _data_start[], _bss_end[], _pool_start[], _pool_end[];
        uint32_t ram = (uint32_t)((uintptr_t)_bss_end - (uintptr_t)_data_start), pool = (uint32_t)((uintptr_t)_pool_end - (uintptr_t)_pool_start);
        uint32_t rp = ram * 100u / 98304u, pp = pool * 100u / 344064u;
        q = put(l, "RAM "); q = put_u(q, ram / 1024u); q = put(q, "."); q = put_u(q, ram % 1024u * 10u / 1024u); q = put(q, " KB ");
        put(put_u(q, rp), "%");
        tx(12, 164, l, rp >= 90u ? RGB(255, 90, 90) : C_TXT);
        q = put(l, "POOL "); put(put_u(q, pp), "%");
        tx(228 - tw(l), 164, l, pp >= 97u ? RGB(255, 90, 90) : C_ACC);
#endif
    }
    q = put(l, "ANEMOIA  "); put(q, APP_VER);
    tx(234 - tw(l), 2, l, C_OFF);
}
static void vis_mutes(void)                     /* GLO held: which key mutes or solos what, and what is on */
{
    uint32_t t;
    vis_title("MUTE / SOLO", 0, C_ACC);
    for (t = 0; t < 4u; t++) {
        int32_t y = 30 + (int32_t)t * 28, m = anm.trk[t].mute, so = anm.solo >> t & 1u;
        int32_t heard = !m && (!anm.solo || so);
        char lab[3] = {'T', (char)('1' + t), 0}, km[2] = {(char)('1' + t), 0}, ks[2] = {(char)('5' + t), 0};
        tx(12, y + 2, lab, heard ? TRACK_COL[t] : C_OFF);
        cv_rect(56, y, 64, 20, m ? C_ACC : C_GRID);
        text_c(88, y + 2, "MUTE", m ? C_BG : C_OFF);
        cv_rect(130, y, 64, 20, so ? TRACK_COL[3] : C_GRID);
        text_c(162, y + 2, "SOLO", so ? C_BG : C_OFF);
        tx(200, y + 2, km, C_OFF); tx(214, y + 2, ks, C_OFF);
    }
    text_c(120, 148, "WHITE KEYS 1-4 MUTE, 5-8 SOLO", C_OFF);
}
static void vis_tracks(void)                    /* the four tracks at the foot of a page, the selected one lit */
{
    uint32_t t;
    for (t = 0; t < 4u; t++) {
        char lab[3] = {'T', (char)('1' + t), 0};
        int32_t x = 36 + (int32_t)t * 48;
        if (t == sel) cv_rect(x - 12, 155, 36, 18, TRACK_COL[t]);   /* (the selected one inverted, as Tessera's tabs) */
        text_c(x + 6, 156, lab, t == sel ? C_BG : C_OFF);
    }
}
/* an octave of keys, C to B, the notes of scale sc from root marked (the root in col); the notes and their intervals
 * written under it (SEL 1/3: the song's; SEL 3/3: a track's) */
static void vis_keys(uint32_t root, uint32_t sc, uint16_t col)
{
    static const int8_t WK[7] = {0, 2, 4, 5, 7, 9, 11}, BK[5] = {1, 3, 6, 8, 10}, BX[5] = {1, 2, 4, 5, 6};
    static const char *const IV[12] = {"1", "b2", "2", "b3", "3", "4", "#4", "5", "b6", "6", "b7", "7"};
    uint32_t i, j, inscale[12] = {0};
    int32_t x0 = 15, kw = 30, top = 26, wh = 74, bh = 44;
    char s[48], *q;
    for (i = 0; i < ANM_SCALE_N[sc]; i++) inscale[(root + ANM_SCALE_ST[sc][i]) % 12u] = 1;
    for (i = 0; i < 7u; i++) {                  /* the white keys, a dot on the scale's */
        int32_t x = x0 + (int32_t)i * kw, n = WK[i];
        cv_rect(x, top, kw - 2, wh, C_TXT);
        if (inscale[n]) cv_rect(x + kw / 2 - 6, top + wh - 16, 10, 10, (uint32_t)n == root ? col : C_OFF);
    }
    for (j = 0; j < 5u; j++) {                  /* the black keys over them, a dot on the scale's */
        int32_t x = x0 + BX[j] * kw - 10, n = BK[j];
        cv_rect(x, top, 18, bh, C_BG);
        if (inscale[n]) cv_rect(x + 4, top + bh - 14, 10, 10, (uint32_t)n == root ? col : TRACK_COL[1]);
    }
    for (i = 0; i < 7u; i++) text_c(x0 + (int32_t)i * kw + kw / 2 - 1, top + wh + 2, NOTE_NAME[WK[i]], inscale[WK[i]] ? C_TXT : C_GRID);
    q = s; *q = 0;                              /* the notes, from the root */
    for (i = 0; i < ANM_SCALE_N[sc] && i < 7u; i++) { q = put(q, NOTE_NAME[(root + ANM_SCALE_ST[sc][i]) % 12u]); q = put(q, " "); }
    text_c(120, 126, ANM_SCALE_N[sc] > 7u ? "ALL TWELVE NOTES" : s, C_TXT);
    q = s; *q = 0;                              /* their intervals */
    for (i = 0; i < ANM_SCALE_N[sc] && i < 7u; i++) {
        uint32_t st = ANM_SCALE_ST[sc][i];      /* (the tritone: b5 where the 4th is there too, LOCRIAN, BLUES; else #4) */
        q = put(q, st == 6u && inscale[(root + 5u) % 12u] ? "b5" : IV[st]); q = put(q, " ");
    }
    if (col == C_ACC) text_c(120, 146, ANM_SCALE_N[sc] > 7u ? "" : s, C_OFF);
}
static void vis_scale(void)                     /* SEL 1/3: the scale all the tracks share (unless one has its own) */
{
    char s[48], *q;
    q = put(s, NOTE_NAME[anm.root % 12u]); q = put(q, " "); put(q, ANM_SCALE_LONG[anm.scale % ANM_NSCALE]);
    vis_title(s, "1/3", C_ACC);
    vis_keys(anm.root % 12u, anm.scale % ANM_NSCALE, C_ACC);
}
static void vis_tkey(void)                      /* SEL 3/3: the selected track's own key and mode (ALGO: another) */
{
    char s[48], *q;
    uint32_t root = (uint32_t)(anm_troot(sel) + 12) % 12u, sc = anm_tsc(sel);
    int32_t key = anm_tkey(sel);
    q = put(s, "T"); q = put_u(q, sel + 1u); q = put(q, "  "); q = put(q, NOTE_NAME[root]); q = put(q, " "); put(q, ANM_SCALE_LONG[sc]);
    vis_title(s, "3/3", TRACK_COL[sel]);
    if (anm.trk[sel].drum) { text_c(120, 70, "A DRUM TRACK: NO KEY", C_OFF); return; }
    vis_keys(root, sc, TRACK_COL[sel]);
    if (!anm.trk[sel].tkm) { q = put(s, "AS THE SONG: "); q = put(q, NOTE_NAME[anm.root % 12u]); q = put(q, " "); put(q, ANM_SCALE_NAME[anm.scale % ANM_NSCALE]); }
    else {
        q = put(s, "SONG "); q = put(q, NOTE_NAME[anm.root % 12u]); q = put(q, " "); q = put(q, ANM_SCALE_NAME[anm.scale % ANM_NSCALE]);
        q = put(q, key > 0 ? ", +" : key < 0 ? ", -" : ""); if (key) q = put_u(q, (uint32_t)(key > 0 ? key : -key));
    }
    text_c(120, 146, s, C_OFF);
}
/* a chord's name from its notes (CHRD, before the voicing): Am, F, Bdim, G7, Cmaj7, Dsus4, E5 */
static void chord_name(char *out, uint32_t t, int32_t deg)
{
    static const struct { uint16_t set; const char *suf; } NAMES[] = {
        {0x091, ""}, {0x089, "m"}, {0x049, "dim"}, {0x111, "+"}, {0x491, "7"}, {0x891, "maj7"}, {0x489, "m7"},
        {0x449, "m7b5"}, {0x249, "dim7"}, {0x0A1, "sus4"}, {0x081, "5"}, {0x889, "mM7"}, {0x911, "+maj7"},
        {0x085, "sus2"}, {0x045, "sus2b5"}, {0x061, "sus4b5"}, {0x083, "susb2"}, {0x0C1, "sus#4"}, {0x043, "susb2b5"}};
    uint8_t nt[ANM_CHORD_MAX];
    uint32_t c = anm_chrd(t), n = 0, i, set = 0, root = anm_note(t, deg);
    if (ANM_CHRD_DEG[c][0] >= 0)
        for (i = 0; i < 4u && ANM_CHRD_DEG[c][i] >= 0; i++) nt[n++] = (uint8_t)anm_note(t, deg + ANM_CHRD_DEG[c][i]);
    else for (i = 0; i < 4u && ANM_CHRD_ST[c][i] >= 0; i++) nt[n++] = (uint8_t)(root + (uint32_t)ANM_CHRD_ST[c][i]);
    for (i = 0; i < n; i++) set |= 1u << ((nt[i] + 12u - root % 12u) % 12u);
    out = put(out, NOTE_NAME[root % 12u]);
    for (i = 0; i < sizeof NAMES / sizeof NAMES[0]; i++) if (NAMES[i].set == set) { put(out, NAMES[i].suf); return; }
    put(out, "?");
}
static void vis_chords(void)                    /* SEL 2/3: the selected track's chords (its CHRD, VOIC, in its key), as
                                                 * its CHORDS generator builds them */
{
    static const char *const RN[7] = {"I", "II", "III", "IV", "V", "VI", "VII"};
    uint32_t i, n = ANM_SCALE_N[anm_tsc(sel)] < 7u ? ANM_SCALE_N[anm_tsc(sel)] : 7u, ct = sel;
    char s[16];
    s[0] = 'T'; s[1] = (char)('1' + sel); put(s + 2, "  ITS CHORDS");
    vis_title(s, "2/3", TRACK_COL[sel]);
    if (anm.trk[sel].drum) { text_c(120, 70, "A DRUM TRACK: NO CHORDS", C_OFF); return; }
    for (i = 0; i < n; i++) {
        int32_t x = 8 + (int32_t)(i % 4u) * 57, y = 28 + (int32_t)(i / 4u) * 56;
        cv_rect(x, y, 52, 48, C_SEL);
        text_c(x + 26, y + 6, RN[i], C_OFF);
        chord_name(s, ct, (int32_t)i);
        text_c(x + 26, y + 26, s, TRACK_COL[i % 4u]);
    }
    {
        char v[24], *q = put(v, "VOICING ");
        put(q, ANM_VOIC_NAME[anm_voic(sel)]);
        text_c(120, 146, v, C_OFF);
    }
}
static void vis_atlas(const anm_track_t *k)     /* SEQ, ATLAS: the map (its nine patterns, the point), and what plays
                                                 * there: KICK, SNARE, HAT, a row each (the brighter, the stronger) */
{
    static const char *const ROW[3] = {"K", "S", "H"};
    static const char *const NODE[9] = {"PULSE", "HALF", "DUB", "HOUSE", "BOOM", "BREAK", "TECHNO", "DNB", "JUNGL"};
    uint32_t p, i, thr = 255u - (uint32_t)k->adens * 2u, pos = anm_pl[sel].pos % 16u;
    int32_t mx = 8, my = 26, ms = 84;
    cv_rect(mx, my, ms, ms, C_SEL);
    for (i = 1; i < 3u; i++) { cv_rect(mx + (int32_t)i * ms / 3, my, 1, ms, C_GRID); cv_rect(mx, my + (int32_t)i * ms / 3, ms, 1, C_GRID); }
    {
        int32_t px = mx + 4 + k->ax * (ms - 8) / 127, py = my + 4 + k->ay * (ms - 8) / 127;
        uint32_t nx = (k->ax * 3u) / 128u, ny = (k->ay * 3u) / 128u;
        cv_rect(px - 3, py - 3, 7, 7, TRACK_COL[sel]);
        text_c(mx + ms / 2, my + ms + 4, NODE[ny * 3u + nx], C_OFF);
    }
    for (p = 0; p < ANM_AT_NPART; p++) {
        int32_t y = 30 + (int32_t)p * 26;
        tx(102, y + 3, ROW[p], C_OFF);
        for (i = 0; i < 16u; i++) {
            uint32_t lv = anm_atlas_level(k->ax, k->ay, p, i), on = lv > thr && lv;
            int32_t x = 114 + (int32_t)i * 7;
            uint16_t c = on ? (lv > 200u ? TRACK_COL[sel] : C_OFF) : C_GRID;
            if (clk_run && i == pos) c = on ? C_HOT : C_OFF;
            cv_rect(x, y + (i % 4u ? 4 : 0), 6, i % 4u ? 14 : 18, c);
        }
    }
    text_c(170, 112, anm.trk[sel].drum ? "" : "(BEST ON A DRUM TRACK)", C_OFF);
}
static void vis_prog(const anm_track_t *k)      /* SEQ, CHORDS: the progression, a box a chord, the one sounding lit */
{
    uint32_t p = k->prog % ANM_NPROG, n = ANM_PROG_LEN[p], i, cur = anm_pl[sel].chord;
    int32_t w = n > 4u ? 52 : 52, cols = n > 4u ? 4 : (int32_t)n, x0 = 120 - cols * (w + 4) / 2;
    char s[16];
    for (i = 0; i < n; i++) {
        int32_t x = x0 + (int32_t)(i % 4u) * (w + 4), y = 28 + (int32_t)(i / 4u) * 44;
        uint32_t lit = clk_run && i == cur;
        cv_rect(x, y, w, 38, lit ? TRACK_COL[sel] : C_SEL);
        chord_name(s, sel, anm_prog_deg(sel, i));
        text_c(x + w / 2, y + 12, s, lit ? C_BG : C_TXT);
    }
    text_c(120, 118, ANM_PROG_ROMAN[p], C_OFF);
    {
        char v[40], *q = put(v, ANM_BARS_NAME[k->bars & 3u]);
        q = put(q, (k->bars & 3u) == 1u ? " BAR A CHORD, " : " BARS A CHORD, ");
        put(q, ANM_HIT_NAME[k->hit % ANM_NHIT]);
        text_c(120, 136, v, C_TXT);
    }
}
/* a row of a track's steps across the picture: 14 px a step up to 16, narrower for 32 and 64 */
#define ROW_CW(len) ((len) <= 16u ? 14 : (int32_t)(220u / (len)))
#define ROW_W(len) ((len) <= 16u ? 12 : (len) <= 32u ? 5 : 2)
static void vis_answer(void);
static void vis_balls(void)                     /* SEQ, BALLS: the box, its balls; a wall just hit lit */
{
    const anm_play_t *p = &anm_pl[sel];
    const anm_track_t *k = &anm.trk[sel];
    uint32_t i, nb = k->bcount ? (k->bcount > ANM_BALLS_MAX ? ANM_BALLS_MAX : k->bcount) : 1u, hit = clk_run ? p->b_hit : 0u;
    int32_t bx0 = 56, by0 = 22, bs = 128;       /* the box: 128 px, one per unit */
    uint16_t c = TRACK_COL[sel];
    cv_rect(bx0 - 2, by0 - 2, bs + 4, bs + 4, C_GRID); cv_rect(bx0, by0, bs, bs, C_BG);
    if (hit & 1u) cv_rect(bx0, by0 + bs, bs, 2, c);    /* (y up: the bottom is y 0) */
    if (hit & 2u) cv_rect(bx0, by0 - 2, bs, 2, c);
    if (hit & 4u) cv_rect(bx0 - 2, by0, 2, bs, c);
    if (hit & 8u) cv_rect(bx0 + bs, by0, 2, bs, c);
    if (!p->b_sig) { text_c(120, 80, "PLAY: THEY START", C_OFF); return; }
    for (i = 0; i < nb; i++) {
        int32_t x = bx0 + (p->bx[i] >> 8), y = by0 + bs - (p->by[i] >> 8);
        cv_rect(x - 3, y - 3, 6, 6, c);
        cv_rect(x - 2, y - 4, 4, 1, c); cv_rect(x - 2, y + 3, 4, 1, c);
    }
    text_c(28, 30, "HIGH", C_OFF); text_c(28, 136, "LOW", C_OFF);
}
static void vis_euclid(const anm_track_t *k, uint32_t len, uint32_t pos)   /* EUCLID: the steps round a circle, the hits
                                                 * lit, a line from hit to hit; the step playing bright */
{
    uint32_t i, n = 0;
    int32_t px = 0, py = 0, fx = 0, fy = 0, have = 0;
    const int32_t cx = 120, cy = 84, r = 50, dsz = len <= 16u ? 8 : len <= 32u ? 5 : 3;
    char s[24], *q;
    for (i = 0; i < len; i++) {
        uint32_t ph = (uint32_t)(i * (0xFFFFFFFFu / len)) - 0x40000000u;   /* (12 o'clock first) */
        int32_t x = cx + vp_sine(ph + 0x40000000u) * r / 32767, y = cy + vp_sine(ph) * r / 32767;
        uint32_t on = anm_euclid_on(k, len, i);
        if (on) {
            if (have) {                         /* the polygon of the hits, dotted */
                int32_t st;
                for (st = 1; st < 12; st++) cv_pset(px + (x - px) * st / 12, py + (y - py) * st / 12, C_OFF);
            } else { fx = x; fy = y; }
            px = x; py = y; have = 1; n++;
        }
        cv_rect(x - dsz / 2, y - dsz / 2, dsz, dsz, on ? (clk_run && i == pos ? C_HOT : TRACK_COL[sel]) : (clk_run && i == pos ? C_OFF : C_GRID));
    }
    if (n > 1u) { int32_t st; for (st = 1; st < 12; st++) cv_pset(px + (fx - px) * st / 12, py + (fy - py) * st / 12, C_OFF); }
    q = put_u(s, n); q = put(q, " / "); put_u(q, len);
    text_c(cx, cy - 6, s, C_TXT);
}
static void tree_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, uint16_t c)   /* a branch: a line of
                                                 * w x w pixels */
{
    int32_t dx = x1 - x0, dy = y1 - y0, n = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? (dx < 0 ? -dx : dx) : (dy < 0 ? -dy : dy), k;
    if (!n) n = 1;
    for (k = 0; k <= n; k++) cv_rect(x0 + dx * k / n - w / 2, y0 + dy * k / n - w / 2, w, w, c);
}
/* TREE: the generations as a tree that grows: the trunk the oldest, each generation a level of branches up from the
 * one under it, a live cell a branch (from where its cell was a level down: a dead one there, from the nearest live
 * one, or the trunk); the newest level on top, its branches growing out over the first steps of the loop, the one
 * playing lit, a bud at each tip. Sown anew (dead, or stuck): a sapling again */
static void vis_cells(uint32_t len, uint32_t pos)
{
    const anm_play_t *p = &anm_pl[sel];
    const anm_track_t *k = &anm.trk[sel];
    uint32_t nh = p->c_gen < ANM_CELL_HIST ? p->c_gen : ANM_CELL_HIST, lv, i, nlev = nh + 1u;
    const int32_t cx = 120, ground = 140, trunk = 14, step = 9;
    int32_t px[64], ppx[64], has_prev = 0, top_y = ground - trunk;
    uint32_t grow = clk_run ? (pos + 1u) * 256u / (len / 4u + 1u) : 256u;   /* (the new level: out over a quarter) */
    char s[24], *q;
    if (grow > 256u) grow = 256u;
    cv_rect(cx - 70, ground, 140, 1, C_GRID);   /* (the ground) */
    cv_rect(cx - 2, ground - trunk, 4, trunk, C_OFF);   /* the trunk */
    for (lv = 0; lv < nlev; lv++) {             /* from the oldest kept (the lowest) up to the row now */
        const uint32_t *row = lv == nlev - 1u ? p->cl : p->c_hist[nlev - 2u - lv];
        int32_t y = ground - trunk - (int32_t)(lv + 1u) * step, wide = 24 + (int32_t)(lv + 1u) * 160 / (int32_t)(ANM_CELL_HIST + 1u);
        int32_t thick = lv + 3u < nlev ? 2 : 1;
        uint32_t top = lv == nlev - 1u;
        for (i = 0; i < len; i++) {
            int32_t x = cx + ((int32_t)(i * 2u + 1u) - (int32_t)len) * wide / (int32_t)(2u * len), fx, fy = y + step;
            px[i] = (row[i >> 5 & 1u] >> (i & 31u) & 1u) ? x : -1;
            if (px[i] < 0) continue;
            if (!has_prev) { fx = cx; fy = top_y; }   /* (the first level: from the trunk) */
            else {                              /* from its cell a level down, or the nearest live one */
                int32_t d, best = -1;
                for (d = 0; d < (int32_t)len && best < 0; d++) {
                    if ((int32_t)i - d >= 0 && ppx[i - (uint32_t)d] >= 0) best = (int32_t)i - d;
                    else if (i + (uint32_t)d < len && ppx[i + (uint32_t)d] >= 0) best = (int32_t)i + d;
                }
                fx = best >= 0 ? ppx[best] : cx; if (best < 0) fy = top_y;
            }
            if (top) {                          /* the newest: growing out, the one playing lit */
                uint16_t c = clk_run && i == pos ? C_HOT : TRACK_COL[sel];
                int32_t ex = fx + (x - fx) * (int32_t)grow / 256, ey = fy + (y - fy) * (int32_t)grow / 256;
                tree_line(fx, fy, ex, ey, 1, c);
                if (grow >= 256u) cv_rect(x - 1, y - 2, 3, 3, c);   /* (a bud) */
                if (clk_run && i == pos) cv_rect(ex - 2, ey - 3, 5, 5, C_HOT);
            } else tree_line(fx, fy, x, y, thick, lv + 3u < nlev ? C_GRID : C_OFF);
        }
        for (i = 0; i < len; i++) ppx[i] = px[i];
        has_prev = 1;
        { uint32_t any = 0; for (i = 0; i < len; i++) any |= ppx[i] >= 0; if (!any) has_prev = 0; }
    }
    q = put(s, "RULE "); q = put_u(q, ANM_RULE[k->crule % ANM_NRULE]); q = put(q, "  AGE "); put_u(q, p->c_gen);
    tx(8, 26, s, C_OFF);
}
static void vis_tune(void)                      /* EDIT 5/5: the PITCH, a needle on a scale of a semitone each way */
{
    int32_t c = ((int32_t)vp_pitch[sel] - 64) * 100 / 63, x0 = 20, w = 200, y = 64, x, i;
    uint16_t col = TRACK_COL[sel];
    if (anm_patch[sel].engine == ENG_DRUM) { text_c(120, 70, "DRUM KIT: ITS OWN PITCH", C_OFF); return; }
    cv_rect(x0, y, w, 2, C_GRID);
    for (i = -100; i <= 100; i += 25) {         /* the marks: every 25 cents, the middle and the ends taller */
        int32_t mx = x0 + (i + 100) * w / 200, h = i == 0 || i == 100 || i == -100 ? 14 : 6;
        cv_rect(mx, y - h, 1, h * 2 + 2, i ? C_GRID : C_OFF);
    }
    x = x0 + (c + 100) * w / 200;
    cv_rect(x - 1, y - 22, 3, 46, col);         /* the needle */
    tx(x0 - 6, y + 22, "-1", C_OFF); text_c(120, y + 22, "0", C_OFF); tx(x0 + w - 10, y + 22, "+1", C_OFF);
    text_c(120, 108, c ? "OFF TUNE A LITTLE" : "IN TUNE", C_OFF);
    text_c(120, 124, "AN LFO ON PITCH: WOW, VIBRATO", C_OFF);
}
static void vis_voice(void)                     /* EDIT 4/4: three notes, as they will be heard: apart (POLY: they may
                                                 * overlap), one after the other (MONO), tied (LEGATO); the GLIDE a slope */
{
    static const char *const DESC[ANM_NVM] = {"NOTES OVERLAP, AS THE MODE PLAYS", "ONE VOICE: THE LAST KEY HELD",
                                             "ONE VOICE, TIED NOTES SLIDE ON"};
    const anm_track_t *tk = &anm.trk[sel];
    static const int8_t LVL[3] = {0, 5, 2};      /* (the three notes' heights, in steps of 12 px) */
    uint32_t m = tk->vmode % ANM_NVM, j;
    int32_t gw = tk->glide ? 4 + tk->glide * 40 / 127 : 0, x0 = 16;
    for (j = 0; j < 3u; j++) {
        int32_t x = x0 + (int32_t)j * 70, y = 104 - LVL[j] * 11, w = m == ANM_VM_LEGATO ? 70 : 62, py = j ? 104 - LVL[j - 1u] * 11 : y, st;
        if (j && gw) for (st = 0; st < gw; st++) {   /* the slide from the note before */
            int32_t yy = py + (y - py) * st / gw;
            cv_rect(x + st, yy, 1, 4, TRACK_COL[sel]);
        }
        cv_rect(x + (j ? gw : 0), y, w - (j ? gw : 0) - (m == ANM_VM_LEGATO ? 0 : 6), 4, TRACK_COL[sel]);
        if (m != ANM_VM_LEGATO || !j) cv_rect(x, 114, 2, 6, C_ACC);   /* (each note's envelope starts again) */
    }
    if (m == ANM_VM_POLY) cv_rect(x0 + 50, 74, 40, 4, C_OFF);   /* (POLY: a note may ring under the next) */
    text_c(120, 26, DESC[m], C_OFF);
    text_c(120, 122, m == ANM_VM_LEGATO ? "ONE ATTACK, THE REST TIED" : "A TICK: A NOTE ATTACKS", C_OFF);
    {                                           /* WIDTH: the notes L and R apart; DRIFT: the line between them wavers */
        int32_t wv = tk->width * 40 / 127, x, dr = tk->drift;
        tx(12, 138, "L", C_OFF); tx(222, 138, "R", C_OFF);
        for (x = 24; x < 216; x += 2)
            cv_rect(x, 143 + (dr ? vp_sine((uint32_t)x * (5u << 24) + (uint32_t)x * (uint32_t)x * (1u << 20)) * dr / 127 * 3 / 32767 : 0), 2, 1, C_GRID);
        cv_rect(118 - wv, 139, 4, 9, TRACK_COL[sel]);
        if (wv) cv_rect(118 + wv, 139, 4, 9, TRACK_COL[sel]);
    }
}
static void vis_bline(const anm_track_t *k, uint32_t len, uint32_t pos)   /* BLINE: whose note, the note now, the steps */
{
    uint32_t f = k->alisten % 5u, i;
    char s[40], *q;
    if (!f || f - 1u == sel) put(s, "FOLLOW ANOTHER TRACK (KNOB 2)");
    else if (anm.trk[f - 1u].mode == ANM_MODE_CHORD || anm.trk[f - 1u].mode == ANM_MODE_CHORD2) { q = put(s, "THE ROOT OF T"); q = put_u(q, f); put(q, "'S CHORDS"); }
    else { q = put(s, "T"); q = put_u(q, f); put(q, "'S FIRST NOTE EACH DIV"); }
    text_c(120, 30, s, f && f - 1u != sel ? C_TXT : C_OFF);
    if (anm_pl[sel].nheld) {                    /* (the note now, big) */
        uint32_t n = anm_pl[sel].held[0];
        q = put(s, NOTE_NAME[n % 12u]); put_u(q, n / 12u - 1u);
        text_c(120, 54, s, TRACK_COL[sel]);
    }
    for (i = 0; i < len && i < 64u; i++) {      /* the steps: a note each DIV, held (lit: now) */
        int32_t x = 10 + (int32_t)i * ROW_CW(len);
        cv_rect(x, 84, ROW_W(len), 10, clk_run && i == pos ? C_HOT : anm_pl[sel].gen_on[i] ? TRACK_COL[sel] : C_GRID);
    }
    text_c(120, 104, k->bwander ? "WANDERS: ITS 3RD OR 5TH NOW AND THEN" : "TAKEN EACH DIV, HELD TILL THE NEXT", C_OFF);
    text_c(120, 120, "DIV: SEQ 2/2 (1 BAR: A PEDAL)", C_OFF);
}
static void vis_seq(void)                       /* SEQ: TURING's register and what it played; STEP: the steps */
{
    const anm_track_t *k = &anm.trk[sel];
    uint32_t len = anm_len(sel), i, pos = anm_pl[sel].pos;
    char s[24], *q;
    if (page == PG_SEQ2) {                      /* 2/2: the steps, as the white keys edit them; the division */
        q = put(s, "T"); q = put_u(q, sel + 1u); put(q, " SEQ STEPS");
        vis_title(s, anm_seq3_mode(anm.trk[sel].mode) ? "2/3" : "2/2", TRACK_COL[sel]);
        for (i = 0; i < len; i++) {
            int32_t x = 10 + (int32_t)i * ROW_CW(len);
            uint32_t on = k->mode == ANM_MODE_ATLAS ? anm_pl[sel].gen_on[i] : k->mode == ANM_MODE_CHORD2 ? k->c2[i % ANM_C2_N][0] != 0u
                        : k->step[i].on;        /* (ATLAS: what it played; CHORD2: where a chord is) */
            uint16_t c = on ? (clk_run && i == pos ? C_HOT : TRACK_COL[sel]) : (clk_run && i == pos ? C_OFF : C_GRID);
            cv_rect(x, 40 + (i % 4u ? 4 : 0), ROW_W(len), i % 4u ? 30 : 38, c);
        }
        if (seq_pages() > 1u) {                 /* the 16 the white keys are: underlined */
            uint32_t pg = seq_page < seq_pages() ? seq_page : 0u;
            cv_rect(10 + (int32_t)(pg * 16u) * ROW_CW(len), 80, 16 * ROW_CW(len) - 1, 3, C_ACC);
        }
        if (k->mode == ANM_MODE_CHORD2) text_c(120, 96, "ROLL: THE STEP'S (KNOB 2 ON 1/2)", C_ACC);
        else if (k->mode != ANM_MODE_ATLAS) text_c(120, 96, "WHITE KEYS = STEPS", C_ACC);
        if (k->mode == ANM_MODE_TURING) text_c(120, 116, "(PLAYED IN STEP MODE)", C_OFF);
        if (k->mode == ANM_MODE_CHORD) text_c(120, 116, "(CHORDS: THE RHYTHM OF HIT STEP)", C_OFF);
        if (k->mode == ANM_MODE_ATLAS) {
            text_c(120, 116, "ATLAS: KNOB 4 RANDOM", C_TXT);
            text_c(120, 132, "BENDS THE MAP EACH STEP", C_OFF);
        }
        vis_tracks();
        return;
    }
    q = put(s, "T"); q = put_u(q, sel + 1u); q = put(q, " SEQ "); put(q, ANM_MODE_NAME[k->mode % ANM_NMODE]);
    vis_title(s, k->mode == ANM_MODE_TURING ? (k->change ? "DRIFTS 1/3" : "LOCKED 1/3") : anm_seq3_mode(k->mode) ? "1/3" : "1/2", TRACK_COL[sel]);
    if (k->mode == ANM_MODE_CHORD) { vis_prog(k); vis_tracks(); return; }   /* (its chords alone: no steps over them) */
    if (k->mode == ANM_MODE_CHORD2) {           /* CHORD2: its steps, four by four, each chord's name; the one the
                                                 * knobs set framed, the one playing lit */
        uint32_t n = len > ANM_C2_N ? ANM_C2_N : len, ring = 0;
        for (i = 0; i < n; i++) if (k->c2[i][0]) ring = 1;
        for (i = 0; i < n; i++) {
            int32_t x = 10 + (int32_t)(i % 4u) * 56, y = 38 + (int32_t)(i / 4u) * 22;
            const uint8_t *c = k->c2[i];
            uint16_t bgc = clk_run && i == pos && c[0] ? TRACK_COL[sel] : C_GRID;
            char nm[12];
            cv_rect(x, y, 52, 19, bgc);
            if (i == c2_sel) { cv_rect(x, y, 52, 2, C_ACC); cv_rect(x, y + 17, 52, 2, C_ACC); cv_rect(x, y, 2, 19, C_ACC); cv_rect(x + 50, y, 2, 19, C_ACC); }
            if (c[0]) {
                q = put(nm, NOTE_NAME[(uint32_t)((anm_troot(sel) + (int32_t)c[0] - 1 + 1200) % 12)]);
                if (c[1] % ANM_NC2 != ANM_C2_MAJ) put(q, ANM_C2_NAME[c[1] % ANM_NC2]);
                text_c(x + 26, y + 6, nm, bgc == C_GRID ? C_TXT : C_BG);
            } else text_c(x + 26, y + 6, "-", C_OFF);
        }
        text_c(120, 128, ring ? "A KEY: THE STEP'S ROOT (AGAIN: NONE)" : "TURN KNOB 2 TO A STEP, PRESS A KEY", C_OFF);
        vis_tracks();
        return;
    }
    else if (k->mode == ANM_MODE_ATLAS) vis_atlas(k);
    else if (k->mode == ANM_MODE_ANSWER) vis_answer();
    else if (k->mode == ANM_MODE_BALLS) vis_balls();
    else if (k->mode == ANM_MODE_EUCLID) vis_euclid(k, len, pos);
    else if (k->mode == ANM_MODE_TREE) vis_cells(len, pos);
    else if (k->mode == ANM_MODE_BLINE) vis_bline(k, len, pos);
    else if (k->mode == ANM_MODE_TURING || k->mode == ANM_MODE_MARKOV) {
        if (k->mode == ANM_MODE_MARKOV) text_c(120, 26, "A WALK OVER THE SCALE", C_OFF);
        else
        for (i = 0; i < len; i++) {             /* the register: a cell a bit (the loop), lit where it is 1 */
            int32_t x = 10 + (int32_t)i * ROW_CW(len);
            cv_rect(x, 26, ROW_W(len), 12, k->reg >> i & 1u ? TRACK_COL[sel] : C_GRID);
        }
        if (k->mode == ANM_MODE_MARKOV) for (i = 0; i < len; i++) {   /* the walk, a bar a step */
            int32_t x = 10 + (int32_t)i * ROW_CW(len), h = 6 + anm_pl[sel].gen_deg[i] * 80 / 21;
            uint16_t c = anm_pl[sel].gen_on[i] ? (clk_run && i == pos ? C_HOT : TRACK_COL[sel]) : C_GRID;
            if (!anm_pl[sel].gen_on[i]) h = 3;
            cv_rect(x, 136 - h, ROW_W(len), h, c);
        }
        else
        for (i = 0; i < len; i++) {             /* (TURING) what it played, a bar a step, its height the pitch */
            int32_t x = 10 + (int32_t)i * ROW_CW(len), h = 6 + anm_pl[sel].gen_deg[i] * 80 / 21;
            uint16_t c = anm_pl[sel].gen_on[i] ? (clk_run && i == pos ? C_HOT : TRACK_COL[sel]) : C_GRID;
            if (!anm_pl[sel].gen_on[i]) h = 3;
            cv_rect(x, 136 - h, ROW_W(len), h, c);
        }
    } else {
        for (i = 0; i < len; i++) {
            int32_t x = 10 + (int32_t)i * ROW_CW(len);
            uint16_t c = k->step[i].on ? (clk_run && i == pos ? C_HOT : TRACK_COL[sel]) : (clk_run && i == pos ? C_OFF : C_GRID);
            cv_rect(x, 60 + (i % 4u ? 4 : 0), ROW_W(len), i % 4u ? 30 : 38, c);
        }
        text_c(120, 128, "SEQ AGAIN: THE STEPS, THE DIV", C_OFF);
    }
    vis_tracks();
}
/* a phrase drawn as a piano roll: notes at their time (x over len ticks) and degree (y); the play head */
static void vis_roll(const uint16_t *pos, const int8_t *deg, uint32_t n, uint32_t len, int32_t y0, int32_t h, int32_t head, uint16_t c)
{
    uint32_t i;
    int32_t lo = 127, hi = -128;
    cv_rect(10, y0, 220, h, C_SEL);
    for (i = 0; i < n; i++) { if (deg[i] < lo) lo = deg[i]; if (deg[i] > hi) hi = deg[i]; }
    if (hi - lo < 7) hi = lo + 7;
    for (i = 0; i < n && len; i++) {
        int32_t x = 10 + (int32_t)(pos[i] % len * 214u / len), y = y0 + h - 6 - (deg[i] - lo) * (h - 10) / (hi - lo);
        cv_rect(x, y, 6, 4, c);
    }
    if (head >= 0 && len) cv_rect(10 + head * 220 / (int32_t)len, y0, 1, h, C_HOT);
}
static void vis_answer(void)                    /* ANSWER: whom it listens to; the phrase it answers; where it is */
{
    const anm_track_t *k = &anm.trk[sel];
    const anm_play_t *p = &anm_pl[sel];
    char s[32], *q;
    uint32_t l = k->alisten % 5u;
    q = put(s, "LISTENS: "); put(q, LISTEN_NAME[l]);
    text_c(120, 22, s, l ? TRACK_COL[l - 1u] : C_ACC);
    if (p->ans_n)
        vis_roll(p->ans_pos, p->ans_deg, p->ans_n, p->ans_len, 40, 66,
                 clk_run ? (int32_t)(((clk_tick ? clk_tick - 1u : 0u) - p->ans_start) % p->ans_len) : -1, TRACK_COL[sel]);
    else cv_rect(10, 40, 220, 66, C_SEL);
    if (seed_b.n) { q = put(s, "HEARING "); q = put_u(q, seed_b.n); put(q, seed_b.n == 1u ? " NOTE" : " NOTES"); text_c(120, 114, s, C_ACC); }
    else if (p->ans_keys) { q = put(s, "ANSWER "); q = put_u(q, p->ans_round + 1u); q = put(q, " OF "); put_u(q, p->ans_keys); text_c(120, 114, s, C_TXT); }
    else if (l && l - 1u == sel) text_c(120, 114, "IT CANNOT ANSWER ITSELF", C_OFF);
    else if (l) { q = put(s, "ANSWERS "); q = put(q, LISTEN_NAME[l]); put(q, " A BAR LATER"); text_c(120, 114, s, C_TXT); }
    else text_c(120, 114, "PLAY A PHRASE ON THE KEYS", C_TXT);
    text_c(120, 130, k->mode == ANM_MODE_ANSWER ? (clk_run ? "" : "(PLAY: IT ANSWERS IN TIME)") : "ANSWER IS OFF ON THIS TRACK", C_OFF);
}
static void vis_arp(void)                       /* ARP 1/3: the keys held (as the arp plays them), the one sounding lit */
{
    const anm_track_t *k = &anm.trk[sel];
    uint32_t n = arp_nk[sel], i, now = arp_note[sel];
    char s[32], *q;
    if (!k->arp) text_c(120, 60, "ARP IS OFF", C_OFF);
    else if (!n) text_c(120, 60, k->arplatch ? "PLAY KEYS: THEY STAY" : "HOLD KEYS", C_TXT);
    for (i = 0; i < n && i < 8u; i++) {
        uint32_t nt = arp_keys[sel][i], lit = now && (now - 1u) % 12u == nt % 12u;
        int32_t x = 6 + (int32_t)(i % 4u) * 58, y = 30 + (int32_t)(i / 4u) * 40;
        cv_rect(x, y, 52, 34, lit ? TRACK_COL[sel] : C_SEL);
        if (anm.trk[sel].drum) q = put(s, DS_LANE_SHORT[anm_drum_lane(nt)]);
        else { q = put(s, NOTE_NAME[nt % 12u]); put_u(q, nt / 12u - 1u); }
        text_c(x + 26, y + 11, s, lit ? C_BG : C_TXT);
    }
    if (k->arp) {
        q = put(s, ARP_NAME[k->arp % 6u]); q = put(q, "  "); q = put(q, DIV_NAME[ARP_DIV + k->arprate % NARPDIV]); q = put(q, "  ");
        q = put_u(q, k->arpoct ? k->arpoct : 1u); put(q, k->arpoct > 1u ? " OCTAVES" : " OCTAVE");
        text_c(120, 118, s, C_OFF);
    }
}
static void vis_evo(void)                       /* ARP 2/3: EVOLVE: the track as it was set (home) and as it is now */
{
    const anm_track_t *k = &anm.trk[sel];
    const anm_play_t *p = &anm_pl[sel];
    uint32_t len = anm_len(sel), i, ev = ANM_EVERY_BARS[k->eevery % 6u];
    char s[40], *q;
    if (k->mode == ANM_MODE_STEP) {
        text_c(120, 22, "HOME", C_OFF); text_c(120, 70, "NOW", C_OFF);
        for (i = 0; i < len; i++) {
            int32_t x = 10 + (int32_t)i * ROW_CW(len);
            const anm_step_t *h = p->evo_dirty ? &k->step[i] : &p->home[i], *n = &k->step[i];
            int32_t hh = 4 + (h->deg + 7) * 2, nh = 4 + (n->deg + 7) * 2;
            hh = hh < 4 ? 4 : hh > 28 ? 28 : hh; nh = nh < 4 ? 4 : nh > 28 ? 28 : nh;
            cv_rect(x, 66 - hh, ROW_W(len), hh, h->on ? C_OFF : C_GRID);
            cv_rect(x, 114 - nh, ROW_W(len), nh, n->on ? (n->on != h->on || n->deg != h->deg ? C_ACC : TRACK_COL[sel]) : C_GRID);
        }
    } else {
        q = put(s, ANM_MODE_NAME[k->mode % ANM_NMODE]);
        put(q, k->mode == ANM_MODE_ATLAS ? ": THE POINT WANDERS" : k->mode == ANM_MODE_MARKOV ? ": ITS WALK STRAYS"
               : k->mode == ANM_MODE_ANSWER ? ": (VARY DOES IT)" : ": ITS REGISTER FLIPS");
        text_c(120, 60, s, C_TXT);
    }
    if (ev) { q = put(s, "EVERY "); q = put_u(q, ev); put(q, ev == 1u ? " BAR" : " BARS"); text_c(120, 124, s, C_ACC); }
    else text_c(120, 124, "EVOLVE IS OFF (KNOB 1)", C_OFF);
}
static void vis_reverb(void)                    /* FX 2/3: the reverb: its tail drawn (how long, how bright), its room */
{
    static const char *const ABOUT[RV_NTYPE] = {"SMALL AND CLOSE", "LARGE, A PRE-DELAY, A SWIRL", "DENSE AND BRIGHT", "A CHIRPING SPRING",
                                                          "DEEP AND DARK, AFTER TESSERA"};
    uint32_t ty = fxp.rtype % RV_NTYPE, i;
    int32_t len = (ty == RV_TESS ? 200 : ty == RV_HALL ? 130 : ty == RV_PLATE ? 100 : ty == RV_ROOM ? 40 : 50) * (40 + fxp.size) / 167;
    int32_t pre = ty == RV_HALL ? 10 : ty == RV_PLATE ? 3 : ty == RV_ROOM ? 1 : 0, x0 = 16, y0 = 120;
    vis_title("REVERB", "2/6", C_ACC);
    text_c(120, 24, RV_NAME[ty], TRACK_COL[1]);
    text_c(120, 40, ABOUT[ty], C_OFF);
    cv_rect(x0, y0, 208, 1, C_GRID);
    cv_rect(x0, y0 - 60, 2, 60, C_TXT);         /* the sound in */
    for (i = 0; i < 200u; i++) {                /* the tail: an echo density that fills, a level that falls */
        int32_t x = x0 + pre + 4 + (int32_t)i, h;
        if (x > 222) break;
        h = 56 - (int32_t)i * 56 / (len > 0 ? len * 2 : 1);
        if (h <= 0) break;
        if (ty == RV_SPRING ? (i % 5u) < 2u : (sc_hash(i * 7u + ty) % (i < 20u ? 4u : 1u)) == 0u)
            cv_rect(x, y0 - h * (int32_t)(60 + fxp.rtone / 3) / 102, 1, h * (int32_t)(60 + fxp.rtone / 3) / 102, i & 1u ? TRACK_COL[1] : KNOB_COL[1]);
    }
    if (fxp.rmod) {                             /* the swirl */
        for (i = 0; i < 100u; i++) cv_pset(120 + (int32_t)(vp_sine(i * 0x028F5C28u) * 40 / 32767), 136 + (int32_t)(vp_sine(i * 0x051EB851u) * (int32_t)fxp.rmod / 127 * 4 / 32767), C_OFF);
    }
}
static void vis_fx(void)                        /* FX 1/2: the sends, track by track (the selected one bright); 2/2: the
                                                 * effects drawn: the clip's curve, the reverb's size, the delay's echoes */
{
    uint32_t t, f;
    char s[24], *q;
    if (page == PG_FX) {
        q = put(s, "T"); q = put_u(q, sel + 1u); put(q, " SENDS");
        vis_title(s, "1/6", TRACK_COL[sel]);
        for (f = 0; f < FX_N; f++) text_c(64 + (int32_t)f * 46, 26, f == 0 ? "DST" : f == 1 ? "CHO" : f == 2 ? "REV" : "DLY", C_OFF);
        for (t = 0; t < 4u; t++) {
            int32_t y = 48 + (int32_t)t * 24;
            char lab[3] = {'T', (char)('1' + t), 0};
            if (t == sel) cv_rect(0, y - 3, 240, 22, C_SEL);
            tx(8, y, lab, t == sel ? TRACK_COL[t] : C_OFF);
            for (f = 0; f < FX_N; f++) {
                int32_t x = 46 + (int32_t)f * 46, w = vp_send[t][f] * 36 / 127;
                cv_rect(x, y + 6, 36, 4, C_GRID);
                if (w) cv_rect(x, y + 5, w, 6, t == sel ? TRACK_COL[t] : C_OFF);
            }
        }
        vis_tracks();
        return;
    }
    if (page == PG_FXD) {                       /* the delay: the echoes, a step of its time each, the left's on top, the
                                                 * right's under (later by WIDE); each darker by TONE, lower by FEEDBACK */
        int32_t e, step = FX_DT_16THS[fxp.dtime % FX_NDT] * 8, off = step * fxp.dwide / 254;
        int32_t a = 40, fb = fxp.dfb * 86 / 127;
        vis_title("DELAY", "3/6", C_ACC);
        tx(8, 46, "L", C_OFF); tx(8, 106, "R", C_OFF);
        cv_rect(20, 74, 210, 1, C_GRID); cv_rect(20, 134, 210, 1, C_GRID);
        for (e = 0; e < 10 && a > 2; e++) {
            int32_t x = 24 + e * step, sh = e * (127 - fxp.dtone) / 40;
            uint16_t c = e ? (sh > 2 ? C_GRID : sh > 0 ? C_OFF : TRACK_COL[1]) : C_TXT;
            if (x < 226) cv_rect(x, 74 - a, 5, a, c);
            if (x + off < 226) cv_rect(x + off, 134 - a, 5, a, c);
            a = a * fb / 100;
        }
        text_c(120, 146, fxp.dwide ? "THE RIGHT LATER: WIDE" : "BOTH SIDES TOGETHER", C_OFF);
        return;
    }
    vis_title("COLOR", "4/6", C_ACC);
    {                                           /* the clip: in to out, the drive bending it */
        int32_t x, py = 0, gain = 1 + fxp.drive / 8;
        cv_rect(14, 30, 96, 96, C_GRID); cv_rect(15, 31, 94, 94, C_BG);
        for (x = 0; x < 94; x++) {
            int32_t v = (x - 47) * 32767 / 47 * gain, y;
            v = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
            v = v - (((v * v) >> 15) * v) / 98304;
            y = 78 - v * 44 / 32767;
            if (x) cv_line(15 + x - 1, py, 15 + x, y, C_ACC);
            py = y;
        }
        text_c(62, 130, "DIST", C_OFF);
    }
    {                                           /* the tape: a cassette, its line wavering (TAPE), its hiss and dullness (AGE) */
        int32_t x, cx0 = 126, cw = 104, wob = fxp.tape * 8 / 127;
        cv_rect(cx0, 34, cw, 64, C_GRID); cv_rect(cx0 + 2, 36, cw - 4, 60, C_BG);
        cv_rect(cx0 + 22, 56, 14, 14, C_OFF); cv_rect(cx0 + cw - 36, 56, 14, 14, C_OFF);   /* (the reels) */
        cv_rect(cx0 + 25, 59, 8, 8, C_BG); cv_rect(cx0 + cw - 33, 59, 8, 8, C_BG);
        for (x = 0; x < cw - 8; x += 2) {       /* the sound on it, wavering */
            int32_t y = 112 + vp_sine((uint32_t)x * (1u << 25) + (uint32_t)(fm1_ms / 64u) * (1u << 26)) * wob / 32767;
            cv_rect(cx0 + 4 + x, y, 2, 2, fxp.tape ? TRACK_COL[1] : C_GRID);
        }
        if (fxp.age) {                          /* the hiss: specks, more with AGE */
            uint32_t r = 12345u + fm1_ms / 100u, k2, nsp = fxp.age / 4u;
            for (k2 = 0; k2 < nsp; k2++) {
                r = r * 1664525u + 1013904223u;
                cv_pset(cx0 + 4 + (int32_t)(r >> 24) * (cw - 8) / 256, 104 + (int32_t)(r >> 8 & 15u), C_OFF);
            }
        }
        text_c(cx0 + cw / 2, 130, "TAPE AND AGE", C_OFF);
    }
    q = put(s, "CHORUS RATE "); put_u(q, fxp.crate * 100u / 127u);
    text_c(120, 146, s, C_OFF);
}
static void vis_presets(void)                   /* PRESETS: the bank as a list, the track's sound in the middle (its own
                                                 * sound, the demo's, sits above the bank's first) */
{
    char s[24], *q;
    int32_t r, cur = pre_idx[sel] == 0xFFu ? -1 : (int32_t)pre_idx[sel];
    if (anm_patch[sel].engine == ENG_DRUM) {    /* a drum track: the five kits */
        uint32_t kc = anm_patch[sel].kit % DS_NKIT;
        q = put(s, "T"); q = put_u(q, sel + 1u); put(q, " DRUM KITS");
        vis_title(s, 0, TRACK_COL[sel]);
        for (r = 0; r < (int32_t)DS_NKIT; r++) {
            int32_t y = 40 + r * 20;
            if ((uint32_t)r == kc) cv_rect(20, y - 3, 200, 17, C_SEL);
            text_c(120, y, DS_KIT_NAME[r], (uint32_t)r == kc ? TRACK_COL[sel] : C_TXT);
        }
        vis_tracks();
        return;
    }
    q = put(s, "T"); q = put_u(q, sel + 1u); put(q, " PRESETS");
    if (cur < 0) vis_title(s, "OWN", TRACK_COL[sel]);
    else { char n[12]; q = put_u(n, (uint32_t)cur + 1u); q = put(q, "/"); put_u(q, ANM_NPRESET); vis_title(s, n, TRACK_COL[sel]); }
    for (r = -3; r <= 3; r++) {                 /* seven rows, the chosen one in the middle */
        int32_t i = cur + r, y = 76 + r * 18;
        const char *name = i == -1 ? "OWN SOUND" : i >= 0 && i < (int32_t)ANM_NPRESET ? ANM_PRESETS[i].name : 0;
        if (!name || (i == -1 && cur >= 0)) continue;   /* (the own sound is gone once a preset is chosen) */
        if (r == 0) {
            cv_rect(20, y - 3, 200, 17, C_SEL);
            q = put(s, name); if (pre_mod[sel] && cur >= 0) put(q, " *");
            text_c(120, y, s, TRACK_COL[sel]);
        } else text_c(120, y, name, r == -1 || r == 1 ? C_TXT : C_OFF);
    }
    vis_tracks();
}
static void vis_projects(void);
static void vis_new(void);
static void vis_setup(void)                     /* SETUP: the palettes, a swatch row each (the chosen one framed), and the
                                                 * text as it will look */
{
    uint32_t i, j;
    vis_title("SETUP", "1/2", C_ACC);
    for (i = 0; i < NTHEME; i++) {
        const theme_t *T = &THEMES[i];
        int32_t x = 8 + (int32_t)(i % 2u) * 116, y = 22 + (int32_t)(i / 2u) * 26;
        if (i == set.pal) cv_rect(x - 2, y - 2, 112, 24, C_ACC);
        cv_rect(x, y, 108, 20, RGB(T->c[0][0], T->c[0][1], T->c[0][2]));
        for (j = 0; j < 4u; j++) cv_rect(x + 60 + (int32_t)j * 11, y + 5, 9, 10, RGB(T->c[7 + j][0], T->c[7 + j][1], T->c[7 + j][2]));
        tx(x + 4, y + 2, T->name, RGB(T->c[1][0], T->c[1][1], T->c[1][2]));
    }
    text_c(120, 128, set.font ? "SMOOTH TEXT, AS ON SLOOP" : "PIXEL TEXT, 5 X 7, AS ON TESSERA", C_OFF);
    {                                           /* the version, and the identity installers see */
        char v[48], *q = put(v, "ANEMOIA ");
        q = put(q, APP_VER[0] == '0' && APP_VER[1] == '.' && APP_VER[2] == '0' && !APP_VER[3] ? "DEV BUILD" : APP_VER);
#ifdef FELUCCA_ID
        q = put(q, "  "); put(q, FELUCCA_ID);
#endif
        text_c(120, 142, v, C_TXT);
    }
    text_c(120, 156, "SELECT: THE LIGHTS  HOME: BACK", C_OFF);
}
static void vis_lights(void)                    /* SETUP 2/2: the lights, the keyboard drawn as they will be lit */
{
    static const char *const KL_DESC[KL_N] = {"LIT AS YOU PLAY THEM", "THE SCALE'S NOTES GLOW",
                                              "AND THE TRACK'S NOTES LIGHT UP", "THE KEYS STAY DARK",
                                              "ALL GLOW, THE NOTES PLAYED BRIGHT"};
    static const uint8_t BLACK[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
    uint32_t k;
    vis_title("LIGHTS", "2/2", C_ACC);
    tx(12, 26, "KEYS", C_TXT); tx(228 - tw(KL_NAME[set.keyl % KL_N]), 26, KL_NAME[set.keyl % KL_N], C_ACC);
    text_c(120, 42, KL_DESC[set.keyl % KL_N], C_OFF);
    for (k = 0; k < 15u; k++) {                 /* two octaves of white keys, from C */
        uint32_t semi = (uint32_t)"\0\2\4\5\7\11\13"[k % 7u] + 12u * (k / 7u), in = key_in_scale(60u + semi);
        uint16_t c = set.keyl == KL_DARK ? th_keyg : (set.keyl == KL_SCALE || set.keyl == KL_TRACK) && in ? th_keyg : C_GRID;
        if ((set.keyl == KL_TRACK || set.keyl == KL_DARK) && (k == 2u || k == 9u)) c = C_HOT;   /* (as if the track
                                                 * played them: bright) */
        cv_rect(14 + (int32_t)k * 14, 62, 12, 40, c);
    }
    for (k = 0; k < 24u; k++) {                 /* the black keys over them */
        uint32_t wi = (k / 12u) * 7u, j, x;
        if (!BLACK[k % 12u]) continue;
        for (j = 0; j < k % 12u; j++) wi += !BLACK[j];
        x = 14u + wi * 14u - 4u;
        cv_rect((int32_t)x - 1, 62, 10, 25, C_BG);
        cv_rect((int32_t)x, 62, 8, 24, set.keyl == KL_DARK || ((set.keyl == KL_SCALE || set.keyl == KL_TRACK) && key_in_scale(60u + k)) ? th_keyd : C_BG);
    }
    tx(12, 116, "BUTTONS", C_TXT); tx(228 - tw(BL_NAME[set.btnl % NBL]), 116, BL_NAME[set.btnl % NBL], C_ACC);
    text_c(120, 132, set.btnl == 0u ? "THE PAGE'S BUTTON LIT" : set.btnl == 1u ? "LIT DIMLY" : set.btnl == 2u ? "THE BUTTONS STAY DARK"
                     : "ALL GLOW, THE PAGE'S BRIGHT", C_OFF);
    text_c(120, 152, "SELECT: SETUP  HOME: BACK", C_OFF);
}
static void vis_rec(void)                       /* REC: the steps, each a bar as high as its note; the cursor (STEP) or
                                                 * the play head (LIVE); what to do now */
{
    const anm_track_t *k = &anm.trk[sel];
    uint32_t len = anm_len(sel), i, pos = anm_pl[sel].pos;
    char s[24], *q;
    q = put(s, "T"); q = put_u(q, sel + 1u); put(q, " REC");
    vis_title(s, REC_MODE_NAME[rec_mode & 1u], C_ACC);
    for (i = 0; i < len; i++) {
        int32_t x = 10 + (int32_t)i * ROW_CW(len), h = 4;
        uint16_t c = C_GRID;
        if (k->step[i].on) { h = 8 + (k->step[i].deg + 7) * 4; h = h < 6 ? 6 : h > 70 ? 70 : h; c = TRACK_COL[sel]; }
        if (clk_run && i == pos) c = k->step[i].on ? C_HOT : C_OFF;
        cv_rect(x, 104 - h, ROW_W(len), h, c);
        if (rec_mode == REC_STEP && i == rec_cur) cv_rect(x, 108, ROW_W(len), 4, C_ACC);   /* (the cursor) */
    }
    if (rec_mode == REC_STEP) {
        text_c(120, 120, "KEYS WRITE AT THE CURSOR", C_TXT);
        text_c(120, 136, "OCT- BACK   OCT+ A REST", C_OFF);
    } else if (!clk_run) text_c(120, 124, fm1_ms / 400u & 1u ? "PRESS A KEY TO START" : "", C_ACC);
    else { cv_rect(52, 125, 7, 7, fm1_ms / 300u & 1u ? RGB(255, 80, 80) : C_GRID); text_c(126, 122, "RECORDING", C_TXT); }
    text_c(120, 154, "HOLD REC: CLEAR THE TRACK", C_OFF);
}
static void vis_punch(void)                     /* FX held: the PUNCH-IN on the white keys, the one heard lit and how
                                                 * far it has gone */
{
    uint32_t i, cur = pk_cur, want = pk_want;
    vis_title("PUNCH-IN", "FX + KEY", C_ACC);
    for (i = 0; i < PK_N; i++) {
        int32_t x = 8 + (int32_t)(i / 4u) * 116, y = 26 + (int32_t)(i % 4u) * 22;
        char key[2] = {(char)('1' + i), 0};
        uint32_t on = i == cur || i == want;
        if (on) cv_rect(x - 2, y - 3, 112, 20, C_SEL);
        tx(x + 2, y, key, on ? C_HOT : C_OFF);
        tx(x + 16, y, PK_NAME[i], on ? C_TXT : C_OFF);
    }
    if (cur != PK_OFF) {                        /* how far: the loop's place in its slice, the sweep's in its two beats */
        int32_t w = (int32_t)pk_prog * 216 / 255;
        cv_rect(12, 118, 216, 6, C_GRID);
        cv_rect(12, 118, w, 6, C_ACC);
        text_c(120, 130, PK_NAME[cur], C_TXT);
    } else text_c(120, 124, "HOLD A WHITE KEY 1-8", C_OFF);
    text_c(120, 142, cur <= PK_STUTTER && cur != PK_OFF ? "THE DELAY RESTS MEANWHILE" : "THE KEY LET GO: BACK", C_OFF);
    {                                           /* KNOB 3: the MAIN FILTER; KNOB 4: the selected track's; each a bar from
                                                 * its middle */
        static const char *const NM[2] = {"MAIN ", "T1 "};
        uint32_t j;
        for (j = 0; j < 2u; j++) {
            char s[24], *q = put(s, NM[j]);
            uint32_t v = j ? vp_ins[sel][INS_FLT] : vp_mflt;
            int32_t x0 = j ? 126 : 12, c = x0 + 51, w = ((int32_t)v - 64) * 50 / 64;
            uint16_t col = j ? TRACK_COL[sel] : C_ACC;
            if (j) s[1] = (char)('1' + sel);
            ins_flt_put(q, v);
            tx(x0, 156, s, v == 64u ? C_OFF : col);
            cv_rect(x0, 170, 102, 1, C_GRID); cv_rect(c, 167, 1, 7, C_OFF);
            if (w) cv_rect(w > 0 ? c : c + w, 168, w > 0 ? w : -w, 5, col);
        }
    }
}
static void vis_flt_curve(int32_t x0, int32_t y0, uint32_t v, uint32_t reso, uint16_t col)   /* a DJ filter's curve, in a
                                                 * 104 x 56 box: flat, then falling past the cutoff (LP) or rising to it */
{
    uint32_t lp = v < 64u, d = lp ? 64u - v : v - 64u, idx = lp ? 250u - d * 200u / 64u : 10u + d * 200u / 63u;
    int32_t cx = (int32_t)idx * 100 / 255, x, py = 0, bump = 1 + (int32_t)reso * 10 / 127;
    cv_rect(x0, y0, 104, 56, C_GRID); cv_rect(x0 + 1, y0 + 1, 102, 54, C_BG);
    for (x = 0; x < 100; x++) {
        int32_t y = y0 + 18, dd = x - cx, ad = dd > 0 ? dd : -dd;
        if (v != 64u) {
            if (lp ? dd > 0 : dd < 0) y += ad * 2;
            if (ad < 8) y -= bump * (8 - ad) / 8;   /* (its resonance) */
        }
        if (y > y0 + 53) y = y0 + 53;
        if (y < y0 + 2) y = y0 + 2;
        if (x) cv_line(x0 + 2 + x - 1, py, x0 + 2 + x, y, v == 64u ? C_OFF : col);
        py = y;
    }
}
static void vis_filters(void)                   /* GLO 2/3: the selected track's FILTER and the MAIN one, their curves */
{
    char s[24], *q;
    vis_title("FILTERS", "2/3", C_ACC);
    q = put(s, "T"); q = put_u(q, sel + 1u); put(q, " FILTER");
    tx(12, 24, s, TRACK_COL[sel]); tx(124, 24, "MAIN FILTER", C_ACC);
    vis_flt_curve(12, 36, vp_ins[sel][INS_FLT], vp_tres[sel], TRACK_COL[sel]);
    vis_flt_curve(124, 36, vp_mflt, vp_mreso, C_ACC);
    ins_flt_put(s, vp_ins[sel][INS_FLT]); text_c(64, 98, s, vp_ins[sel][INS_FLT] == 64u ? C_OFF : C_TXT);
    ins_flt_put(s, vp_mflt); text_c(176, 98, s, vp_mflt == 64u ? C_OFF : C_TXT);
    text_c(120, 118, "LEFT: LOW-PASS   RIGHT: HIGH-PASS", C_OFF);
    text_c(120, 132, "ALSO FX HELD: KNOB 3 MAIN, 4 TRACK", C_OFF);
    vis_tracks();
}
static void vis_insert(void)                    /* FX 6/6: the selected track's INSERT: a wave as BITS and RATE leave it,
                                                 * the FILTER's curve, COMP squeezing now */
{
    const uint8_t *q = vp_ins[sel];
    uint16_t col = TRACK_COL[sel];
    char s[32], *w;
    int32_t x, py = 0;
    w = put(s, "T"); w = put_u(w, sel + 1u); put(w, " INSERT");
    vis_title(s, "6/6", col);
    tx(12, 24, "BITS  RATE", C_OFF);
    tx(228 - tw("FILTERS: GLO 2/3"), 24, "FILTERS: GLO 2/3", C_OFF);
    cv_rect(12, 36, 216, 56, C_GRID); cv_rect(13, 37, 214, 54, C_BG);
    {                                           /* the wave: four turns of a sine, held RATE's frames, stepped by BITS */
        int32_t hw = 1 + q[INS_RATE] * 12 / 127, lev = q[INS_BITS] ? 2 + (127 - q[INS_BITS]) * 14 / 127 : 0, hold = 0;
        for (x = 0; x < 212; x++) {
            int32_t y;
            if (x % hw == 0) hold = sc_sin((uint32_t)x * 81037118u);   /* (4 turns in 212) */
            y = hold;
            if (lev) y = (y * lev + (y >= 0 ? 16384 : -16384)) / 32768 * 32768 / lev;
            y = 64 - y * 24 / 32768;
            if (x) cv_line(14 + x - 1, py, 14 + x, y, q[INS_BITS] || q[INS_RATE] ? col : C_OFF);
            py = y;
        }
    }
    {                                           /* COMP: its squeeze now, a bar from the right */
        int32_t g = vp_ins_gr[sel], red = (4096 - (g > 4096 ? 4096 : g)) * 216 / 4096;
        tx(12, 112, "COMP", C_OFF);
        if (q[INS_COMP]) { w = put(s, "SQUEEZED "); put(put_u(w, (uint32_t)(4096 - (g > 4096 ? 4096 : g)) * 100u / 4096u), "%"); }
        else put(s, "OFF");
        tx(228 - tw(s), 112, s, q[INS_COMP] ? C_TXT : C_OFF);
        cv_rect(12, 126, 216, 6, C_GRID);
        if (red) cv_rect(228 - red, 126, red, 6, col);
    }
    text_c(120, 140, "ON ALL THE TRACK, DRUMS TOO", C_OFF);
    vis_tracks();
}
static void vis_ans3(void)                      /* SEQ 3/3 (ANSWER): DROP, OFFSET, DELAY, said plainly */
{
    const anm_track_t *k = &anm.trk[sel];
    char s[40], *q;
    q = put(s, "T"); q = put_u(q, sel + 1u); put(q, " ANSWER");
    vis_title(s, page == PG_SEQ3 ? "3/3" : "4/4", TRACK_COL[sel]);
    if (k->mode != ANM_MODE_ANSWER) text_c(120, 128, "(NOT AN ANSWER: TURN IT ON, ARP 3/4)", C_GRID);
    q = put(s, "DROP: "); if (k->adrop) put(put_u(q, k->adrop * 100u / 127u), "% LEFT OUT EACH ROUND"); else put(q, "EVERY NOTE ANSWERED");
    text_c(120, 34, s, C_TXT);
    if (k->aoff) {
        static const char *const IV[8] = {"", "A 2ND", "A 3RD", "A 4TH", "A 5TH", "A 6TH", "A 7TH", "AN OCTAVE"};
        int32_t a = k->aoff > 0 ? k->aoff : -k->aoff;
        q = put(s, "OFFSET: "); q = put(q, a <= 7 ? IV[a] : "OVER AN OCTAVE"); put(q, k->aoff > 0 ? " UP" : " DOWN");
    } else put(s, "OFFSET: THE SAME NOTES");
    text_c(120, 58, s, C_TXT);
    q = put(s, "DELAY: "); if (k->adel) put(put_u(q, k->adel), k->adel == 1u ? " STEP AFTER THE BAR" : " STEPS AFTER THE BAR"); else put(q, "ON THE BAR");
    text_c(120, 82, s, C_TXT);
    text_c(120, 112, "(SCALE DEGREES: IN THE TRACK'S KEY)", C_OFF);
}
static void vis_overlap(void)                   /* SEQ 3/3: the notes in a row, some held long under the next ones (as
                                                 * many as OVERLAP says, HOLD steps long); the long ones sounding now, lit */
{
    const anm_track_t *k = &anm.trk[sel];
    const anm_play_t *p = &anm_pl[sel];
    uint32_t j, hold = k->ohold ? k->ohold : 4u, n = 0;
    char s[24], *q;
    q = put(s, "T"); q = put_u(q, sel + 1u); q = put(q, " "); put(q, ANM_MODE_NAME[k->mode % ANM_NMODE]);
    vis_title(s, "3/3", TRACK_COL[sel]);
    for (j = 0; j < 16u; j++) {                 /* (a fixed scatter: which of 16 notes would be long at this OVERLAP) */
        int32_t x = 12 + (int32_t)j * 13, y = 96 - (int32_t)(sc_hash(j + 41u) % 7u) * 7;
        uint32_t lng = (sc_hash(j * 13u + 7u) & 127u) < k->ovl, w = lng ? hold * 13u - 2u : 9u;
        if (x + (int32_t)w > 228) w = (uint32_t)(228 - x);
        cv_rect(x, y, (int32_t)w, 4, lng ? TRACK_COL[sel] : C_OFF);
        n += lng;
    }
    q = put(s, "HELD NOW "); put_u(q, p->ov_n);
    text_c(120, 112, k->ovl ? s : "OVERLAP OFF: EACH NOTE ITS STEP", k->ovl ? C_TXT : C_OFF);
    text_c(120, 128, k->ovl ? "MORE VOICES AT ONCE: WATCH THE CPU" : "TURN OVERLAP: SOME NOTES HELD LONG", C_OFF);
    (void)n;
}
static void vis_duck(void)                      /* FX 5/5: the pump, a bar of it: the gain of the tracks (not the drums)
                                                 * along four beats (or kicks), the place now lit */
{
    int32_t x, py = 0, x0 = 14, w = 212, yt = 40, h = 70;
    uint32_t rel = (50u + fxp.drel * 550u / 127u) * 441u / 10u, amt = (uint32_t)fxp.duck * 258u;
    uint32_t beat = clk_q ? clk_q : 22050u, tk = clk_tick ? clk_tick - 1u : 0u;
    vis_title("DUCKING", "5/6", C_ACC);
    for (x = 0; x < 4; x++) cv_rect(x0 + x * w / 4, yt - 4, 1, h + 8, C_GRID);   /* (the beats) */
    for (x = 0; x < w; x++) {
        uint32_t f = (uint32_t)(x % (w / 4)) * beat / (uint32_t)(w / 4);
        int32_t e, g, y;
        if (f < 64u) e = (int32_t)(f * 32767u / 64u);
        else if (f - 64u >= rel) e = 0;
        else { int32_t q = (int32_t)(((f - 64u) << 15) / rel); e = 32767 - ((q * q) >> 15); }
        g = 32767 - (int32_t)((amt * (uint32_t)e) >> 15);
        y = yt + h - g * h / 32767;
        if (x) cv_line(x0 + x - 1, py, x0 + x, y, fxp.duck ? C_ACC : C_OFF);
        py = y;
    }
    if (clk_run) { x = x0 + (int32_t)(tk % 96u) * w / 96; cv_rect(x - 1, yt - 4, 3, h + 8, C_HOT); }
    text_c(120, 122, fxp.duck ? (fxp.dsrc ? "ON EACH KICK OF A DRUM TRACK" : "ON EACH BEAT") : "DUCK OFF", C_OFF);
    text_c(120, 138, "THE TRACKS THAT ARE NOT DRUMS PUMP", C_OFF);
}
static void vis_lfo(void)                       /* LFO 1/2: the one picked, its shape over a cycle (where it is now: a
                                                 * dot), its target swaying; under it the four, a row each */
{
    uint32_t l = lfo_sel % NLFO, j;
    const lfo_t *f = &lfo[l];
    uint32_t ph0 = lfo_ph[l];
    char s[24], *q;
    uint16_t col = f->tgt < AT_N ? (AT_IS_GLOBAL(f->tgt) ? C_TXT : TRACK_COL[f->trk & 3u]) : C_OFF;
    q = put(s, "LFO "); put_u(q, l + 1u);
    vis_title(s, "1/2", C_ACC);
    {                                           /* the shape: drawn from a scratch phase, the real one put back */
        const int32_t x0 = 12, w = 216, yc = 58, h = 28;
        cv_rect(x0, yc, w, 1, C_GRID);
        for (j = 0; j < (uint32_t)w; j += 2u) {
            int32_t y;
            lfo_ph[l] = j * (0xFFFFFFFFu / (uint32_t)w);
            y = yc - lfo_wave(l) * h / 32767;
            cv_rect(x0 + (int32_t)j, y, 2, 2, f->depth && f->tgt < AT_N ? col : C_OFF);
        }
        lfo_ph[l] = ph0;
        {
            int32_t x = x0 + (int32_t)((ph0 >> 16) * (uint32_t)w >> 16), y = yc - lfo_out[l] * h / 32767;
            cv_rect(x - 3, y - 3, 7, 7, C_HOT);
        }
    }
    for (j = 0; j < NLFO; j++) {                /* the four */
        const lfo_t *g = &lfo[j];
        int32_t y = 98 + (int32_t)j * 15;
        char key[2] = {(char)('1' + j), 0}, tl[4] = {'T', (char)('1' + (g->trk & 3u)), 0, 0};
        uint16_t c = g->tgt < AT_N && g->depth ? (AT_IS_GLOBAL(g->tgt) ? C_TXT : TRACK_COL[g->trk & 3u]) : C_OFF;
        if (j == l) cv_rect(2, y - 1, 236, 14, C_SEL);
        tx(6, y, key, j == l ? C_TXT : C_OFF);
        if (g->tgt >= AT_N) { tx(22, y, "OFF", C_GRID); continue; }
        tx(22, y, AT_IS_GLOBAL(g->tgt) ? "ALL" : tl, c);
        tx(50, y, AT_NAME[g->tgt], c);
        tx(126, y, LS_NAME[g->shape % LS_N], C_OFF);
        tx(234 - tw(LR_NAME[g->rate % NLRATE]), y, LR_NAME[g->rate % NLRATE], C_OFF);
        {                                       /* (its swing now: a tiny bar) */
            int32_t m = g->depth ? lfo_out[j] * (int32_t)g->depth / 127 * 10 / 32767 : 0;
            cv_rect(190 + (m < 0 ? m : 0), y + 4, m < 0 ? -m : m ? m : 1, 4, c);
        }
    }
    text_c(120, 160, f->tgt < AT_N ? "KEYS 1-4: AN LFO  HOLD REC: CLEAR" : "KNOB 1: WHAT IT SWAYS (THIS TRACK)", C_OFF);
}
static void vis_auto(void)                      /* LFO 2/2: the lanes, a row each: its key, its track, what it moves,
                                                 * its values step by step (the step playing lit); muted: dimmed */
{
    uint32_t l, j;
    vis_title("AUTOMATION", "2/2", C_ACC);
    for (l = 0; l < NLANE; l++) {
        const lane_t *a = &lane[l];
        int32_t y = 22 + (int32_t)l * 17;
        char key[2] = {(char)('1' + l), 0}, tl[4] = {'T', 0, 0, 0};
        if (l == lane_sel) cv_rect(2, y - 1, 236, 16, C_SEL);
        tx(6, y, key, l == lane_sel ? C_TXT : C_OFF);
        if (!a->used) { tx(22, y, "-", C_GRID); continue; }
        {
            uint16_t col = a->mute ? C_OFF : AT_IS_GLOBAL(a->tgt) ? C_TXT : TRACK_COL[a->trk & 3u];
            uint32_t len = anm_len(a->trk), pos = anm_pl[a->trk].pos;
            if (AT_IS_GLOBAL(a->tgt)) tx(22, y, "ALL", col); else { tl[1] = (char)('1' + a->trk); tx(22, y, tl, col); }
            tx(50, y, AT_NAME[a->tgt % AT_N], a->mute ? C_OFF : C_TXT);
            if (len > ANM_STEPS) len = ANM_STEPS;
            if (!len) len = 1;
            for (j = 0; j < len; j++) {
                int32_t x = 128 + (int32_t)(j * 104u / len), w = (int32_t)((j + 1u) * 104u / len) - (x - 128), hv;
                if (w > 1 && len <= 32u) w--;
                if (a->v[j] == 0xFFu) { cv_rect(x, y + 13, w, 1, C_GRID); continue; }
                hv = 1 + a->v[j] * 12 / 127;
                cv_rect(x, y + 14 - hv, w, hv, clk_run && j == pos % len ? C_HOT : a->mute ? C_GRID : col);
            }
            if (a->mute) tx(108, y, "M", C_ACC);
        }
    }
    if (fm1_ms - lane_full_t < 1500u) text_c(120, 158, "NO LANE LEFT: HOLD REC HERE", RGB(255, 90, 90));
    else if (!lane_count()) text_c(120, 158, "REC, PLAY, THEN TURN A KNOB", C_OFF);
    else text_c(120, 158, "KEYS 1-8: MUTE  HOLD REC: CLEAR", C_OFF);
}
static void vis_clear(void)                     /* REC held: the warning, a bar filling to the clear */
{
    char s[24], *q;
    if (rec_cleared) {
        if (page == PG_AUTO) { q = put(s, "LANE "); q = put_u(q, lane_sel + 1u); put(q, " CLEARED"); }
        else if (page == PG_LFO) { q = put(s, "LFO "); q = put_u(q, lfo_sel % NLFO + 1u); put(q, " CLEARED"); }
        else { q = put(s, "T"); q = put_u(q, sel + 1u); put(q, " CLEARED"); }
        text_c(120, 76, s, C_ACC);
        return;
    }
    if (page == PG_AUTO) {
        q = put(s, "CLEAR LANE "); q = put_u(q, lane_sel + 1u); put(q, "?");
        text_c(120, 46, s, C_ACC);
        text_c(120, 66, lane[lane_sel].used ? AT_NAME[lane[lane_sel].tgt % AT_N] : "(EMPTY)", C_TXT);
    } else if (page == PG_LFO) {
        const lfo_t *f = &lfo[lfo_sel % NLFO];
        q = put(s, "CLEAR LFO "); q = put_u(q, lfo_sel % NLFO + 1u); put(q, "?");
        text_c(120, 46, s, C_ACC);
        text_c(120, 66, f->tgt < AT_N ? AT_NAME[f->tgt] : "(OFF)", C_TXT);
    } else {
        q = put(s, "CLEAR T"); q = put_u(q, sel + 1u); put(q, "?");
        text_c(120, 46, s, TRACK_COL[sel]);
        text_c(120, 66, "ALL ITS STEPS GO", C_TXT);
    }
    {
        uint32_t w = (fm1_ms - rec_t - 400u) * 180u / 1500u;
        cv_rect(30, 92, 180, 10, C_GRID);
        cv_rect(30, 92, (int32_t)(w > 180u ? 180u : w), 10, RGB(255, 90, 90));
    }
    text_c(120, 116, "KEEP HOLDING REC", C_OFF);
    text_c(120, 132, "LET GO TO CANCEL", C_OFF);
}
static void draw_visual(void)
{
    const anm_patch_t *p = &anm_patch[sel];
    char s[32], *q;
    cv_begin(240, VIS_H, C_BG);
    vis_bg();
    if (glo_down && (glo_used || fm1_ms - glo_t >= 300u)) { vis_mutes(); goto out; }
    if ((fx_down && (fx_used || fm1_ms - fx_t >= 250u)) || pk_cur != PK_OFF) { vis_punch(); goto out; }
    if ((rec_down && fm1_ms - rec_t >= 400u) || fm1_ms - rec_clr_t < 1200u) { vis_clear(); goto out; }
    if (page == PG_STEPS) vis_steps();
    else {
        if (page == PG_GLOBAL) { vis_global(); goto out; }
        if (page == PG_MIXER) { vis_mixer(); goto out; }
        if (page == PG_QUICK) { vis_quick(); goto out; }
        if (page == PG_SCALE) { vis_scale(); goto out; }
        if (page == PG_SCALE2) { vis_chords(); goto out; }
        if (page == PG_TKEY) { vis_tkey(); goto out; }
        if (page == PG_SEQ || page == PG_SEQ2) { vis_seq(); goto out; }
        if (page == PG_ANS2 || (page == PG_SEQ3 && anm.trk[sel].mode == ANM_MODE_ANSWER)) { vis_ans3(); vis_tracks(); goto out; }
        if (page == PG_SEQ3) { vis_overlap(); goto out; }
        if (page == PG_FX || page == PG_FX2 || page == PG_FXD) { vis_fx(); goto out; }
        if (page == PG_FXK) { vis_duck(); goto out; }
        if (page == PG_FXI) { vis_insert(); goto out; }
        if (page == PG_FLT) { vis_filters(); goto out; }
        if (page == PG_FXR) { vis_reverb(); goto out; }
        if (page == PG_PRESET) { vis_presets(); goto out; }
        if (page == PG_SAVE) { vis_projects(); goto out; }
        if (page == PG_NEW) { vis_new(); goto out; }
        if (page == PG_SETUP) { vis_setup(); goto out; }
        if (page == PG_SETUP2) { vis_lights(); goto out; }
        if (page == PG_REC) { vis_rec(); goto out; }
        if (page == PG_LFO) { vis_lfo(); goto out; }
        if (page == PG_AUTO) { vis_auto(); goto out; }
        if (page == PG_ARP || page == PG_EVO || page == PG_ANS) {
            static const char *const NM[3] = {" ARP", " EVOLVE", " ANSWER"};
            static const char *const PN[3] = {"1/4", "2/4", "3/4"};
            uint32_t w = page - PG_ARP;
            q = put(s, "T"); q = put_u(q, sel + 1u); put(q, NM[w]);
            vis_title(s, PN[w], TRACK_COL[sel]);
            if (page == PG_ARP) vis_arp(); else if (page == PG_EVO) vis_evo(); else vis_answer();
            vis_tracks();
            goto out;
        }
        q = put(s, "T"); q = put_u(q, sel + 1u); q = put(q, " "); q = put(q, ENG_NAME[p->engine % ENG_N]); q = put(q, " ");
        put(q, page == PG_MIX && p->engine == ENG_FM ? "OPS" : PAGE_NAME[page]);
        vis_title(s, page == PG_OSC ? "1/5" : page == PG_MIX ? "2/5" : page == PG_FILTER ? "3/5" : page == PG_VOICE ? "4/5" : page == PG_TUNE ? "5/5" : page == PG_AMP ? "1/2" : "2/2", TRACK_COL[sel]);
        if (p->engine == ENG_DRUM && page == PG_VOICE) {
            text_c(120, 70, "DRUMS: EACH HIT ITS VOICE", C_OFF); text_c(120, 88, "NO MONO, NO GLIDE", C_OFF);
        }
        else if (p->engine == ENG_DRUM && page != PG_OSC && page != PG_FILTER && page != PG_FENV) {   /* (the kit shapes its
                                                 * own sounds; the FILTER, its ENV: the whole track's) */
            text_c(120, 70, "DRUM KIT: ITS SOUNDS", C_OFF); text_c(120, 88, "HAVE THEIR OWN SHAPE", C_OFF);
        }
        else if (page == PG_OSC && p->engine == ENG_DRUM) vis_kit(p);
        else if (page == PG_OSC && p->engine == ENG_FM) vis_fm(p, 0);
        else if (page == PG_OSC) vis_osc(p);
        else if (page == PG_MIX) vis_mix(p);
        else if (page == PG_FILTER) vis_filter(p);
        else if (page == PG_VOICE) vis_voice();
        else if (page == PG_TUNE) vis_tune();
        else vis_env(page == PG_AMP ? &p->a : &p->fa);
        vis_tracks();
    }
out:
    if (toast && fm1_ms - toast_t < 2500u) {    /* a word a moment: a box at the foot */
        int32_t w = tw(toast) + 16;
        cv_rect(120 - w / 2 - 1, 147, w + 2, 22, C_ACC);
        cv_rect(120 - w / 2, 148, w, 20, C_BG);
        text_c(120, 152, toast, C_ACC);
    }
    cv_blit(0, VIS_Y);
}

/* ---- MIDI in while the screen draws */
static uint32_t idle_ok;
/* SYNC MASTER (GLO 2/2): our tempo out on USB MIDI, START and STOP with PLAY, 24 clocks a quarter while it runs. The
 * ISR only counts the ticks; they go out from here (the main loop, and while the screen draws: within a millisecond) */
static uint32_t co_sent, co_on;
static void clk_out(void)
{
    uint32_t n = co_ticks;
    if (set.sync != SYNC_MASTER) { co_sent = n; if (co_on) { midi_send(0xFCu, 0, 0); co_on = 0; } return; }
    if (clk_run && !co_on) { midi_send(0xFAu, 0, 0); co_on = 1; }
    while (co_sent != n) { if (co_on) midi_send(0xF8u, 0, 0); co_sent++; }
    if (!clk_run && co_on) { midi_send(0xFCu, 0, 0); co_on = 0; }
}
static void lfo_run(void);
static void app_idle(void)
{
    if (idle_ok) { midi_poll(1); clk_out(); if (fm1_ms != lfo_t0) lfo_run(); }   /* (the LFOs too: a fast one moves
                                                 * every ms, not once a screen) */
}

static uint32_t white_index(uint32_t k)         /* key 0..26 -> white key 0..15, or 99 for a black key */
{
    uint32_t i, w = 0;
    if (black(KEY0 + k)) return 99u;
    for (i = 0; i < k; i++) if (!black(KEY0 + i)) w++;
    return w;
}

/* ---- the PROJECTS page's work (the main loop's) */
static const char *proj_msg;                    /* "LOADED", "SAVED", ...: shows a moment */
static uint32_t proj_msg_t = 0xFFFF0000u, proj_key = 0xFFu, proj_key_t, proj_key_done;   /* the key held, since, saved */
static void proj_note(uint32_t i)               /* the page's summary of project i, from proj_io */
{
    proj_used |= 1u << i;
    proj_tempo[i] = proj_io.tempo; proj_root[i] = proj_io.song.root; proj_scale[i] = proj_io.song.scale;
}
static int proj_read(uint32_t i)                /* project i into proj_io, whichever version it was saved by; 0: done */
{
    if (!blob_load(i, &proj_io, sizeof proj_io) && proj_io.ver == PROJ_VER) return 0;
    if (!blob_load(i, &legacy.j, sizeof legacy.j) && legacy.j.ver == 17u) { proj_up17(&legacy.j, &proj_io); return 0; }
    if (!blob_load(i, &legacy.i, sizeof legacy.i) && legacy.i.ver == 16u) { proj_up16(&legacy.i, &proj_io); return 0; }
    if (!blob_load(i, &legacy.h, sizeof legacy.h) && legacy.h.ver == 15u) { proj_up15(&legacy.h, &proj_io); return 0; }
    if (!blob_load(i, &legacy.g, sizeof legacy.g) && legacy.g.ver == 14u) { proj_up14(&legacy.g, &proj_io); return 0; }
    if (!blob_load(i, &legacy.f, sizeof legacy.f) && legacy.f.ver == 13u) { proj_up13(&legacy.f, &proj_io); return 0; }
    if (!blob_load(i, &legacy.e, sizeof legacy.e) && (legacy.e.ver == 11u || legacy.e.ver == 12u)) { proj_up12(&legacy.e, &proj_io); return 0; }
    if (!blob_load(i, &legacy.d, sizeof legacy.d) && legacy.d.ver == 10u) { proj_up10(&legacy.d, &proj_io); return 0; }
    if (!blob_load(i, &legacy.c, sizeof legacy.c) && legacy.c.ver == 9u) { proj_up9(&legacy.c, &proj_io); return 0; }
    if (!blob_load(i, &legacy.b, sizeof legacy.b) && legacy.b.ver == 8u) { proj_up8(&legacy.b, &proj_io); return 0; }
    if (!blob_load(i, &legacy.a, sizeof legacy.a) && legacy.a.ver == 7u) { proj_up7(&legacy.a, &proj_io); return 0; }
    return -1;
}
static void proj_scan(void)                     /* power-on: which projects are there */
{
    uint32_t i;
    for (i = 0; i < NPROJ; i++)
        if (!proj_read(i)) proj_note(i);
}
static void lfo_unsway(proj_t *o)               /* in a project being kept: the LFOs' targets at their bases, not as
                                                 * swayed (the live values left as they are: nothing heard) */
{
    uint32_t l;
    for (l = 0; l < NLFO; l++) {
        uint8_t *v, *w = 0;
        if (lfo[l].tgt >= AT_N || lfo_wrote[l] < 0) continue;
        v = at_ptr(lfo[l].tgt, lfo[l].trk);
        if (*v != (uint8_t)lfo_wrote[l]) continue;
        if (v >= (uint8_t *)anm_patch && v < (uint8_t *)(anm_patch + ANM_TRACKS)) w = (uint8_t *)o->patch + (v - (uint8_t *)anm_patch);
        else if (v >= vp_level && v < vp_level + ANM_TRACKS) w = o->level + (v - vp_level);
        else if (v >= vp_pitch && v < vp_pitch + ANM_TRACKS) { o->rsv[v - vp_pitch] = (uint8_t)(lfo_base[l] ^ 64); continue; }
        else if (v >= vp_pan && v < vp_pan + ANM_TRACKS) w = o->pan + (v - vp_pan);
        else if (v >= &vp_ins[0][0] && v < &vp_ins[0][0] + ANM_TRACKS * INS_N) {
            uint32_t at = (uint32_t)(v - &vp_ins[0][0]);
            o->ins[at / INS_N][at % INS_N] = (uint8_t)(lfo_base[l] ^ (at % INS_N == INS_FLT ? 64 : 0));
            continue;
        }
        else if (v >= vp_tres && v < vp_tres + ANM_TRACKS) w = o->flt + (v - vp_tres);
        else if (v == &vp_mflt) { o->flt[4] = (uint8_t)(lfo_base[l] ^ 64); continue; }
        else if (v == &vp_mreso) w = o->flt + 5;
        else if (v >= &vp_send[0][0] && v < &vp_send[0][0] + ANM_TRACKS * FX_N) w = &o->send[0][0] + (v - &vp_send[0][0]);
        else if (v >= (uint8_t *)&anm && v < (uint8_t *)(&anm + 1)) w = (uint8_t *)&o->song + (v - (uint8_t *)&anm);   /* (the
                                                 * swing, a track's WIDTH, DRIFT) */
        else if (v == &fxp.drive) w = &o->fx[0];
        else if (v == &fxp.size) w = &o->fx[1];
        else if (v == &fxp.dfb) w = &o->fx[3];
        else if (v == &fxp.rtone) w = &o->fx[5];
        else if (v == &fxp.rmod) w = &o->fx[6];
        else if (v == &fxp.crate) w = &o->fx[7];
        else if (v == &fxp.dtone) w = &o->fxb[0];
        else if (v == &fxp.dwide) w = &o->fxb[1];
        else if (v == &fxp.tape) w = &o->fxb[2];
        else if (v == &fxp.age) w = &o->fxb[3];
        else if (v == &fxp.duck) w = &o->fxb[4];
        else if (v == &fxp.drel) w = &o->fxb[6];
        if (w) *w = (uint8_t)lfo_base[l];
    }
}
static void proj_fill(proj_t *o)                 /* the music as it is now, into a project */
{
    uint32_t t, f;
    o->ver = PROJ_VER; o->tempo = set.tempo;
    o->fx[0] = fxp.drive; o->fx[1] = fxp.size; o->fx[2] = fxp.dtime; o->fx[3] = fxp.dfb;
    o->fx[4] = fxp.rtype; o->fx[5] = fxp.rtone; o->fx[6] = fxp.rmod; o->fx[7] = fxp.crate;
    o->fxb[0] = fxp.dtone; o->fxb[1] = fxp.dwide; o->fxb[2] = fxp.tape; o->fxb[3] = fxp.age;
    o->fxb[4] = fxp.duck; o->fxb[5] = fxp.dsrc; o->fxb[6] = fxp.drel; o->fxb[7] = 0;
    o->song = anm;
    for (t = 0; t < ANM_TRACKS; t++) {
        o->patch[t] = anm_patch[t];
        o->level[t] = vp_level[t]; o->pan[t] = vp_pan[t];
        for (f = 0; f < FX_N; f++) o->send[t][f] = vp_send[t][f];
        o->pre_idx[t] = pre_idx[t]; o->pre_mod[t] = pre_mod[t];
    }
    memcpy(o->lane, lane, sizeof o->lane);
    memcpy(o->lfo, lfo, sizeof o->lfo);
    memset(o->rsv, 0, sizeof o->rsv);
    for (t = 0; t < ANM_TRACKS; t++) o->rsv[t] = (uint8_t)(vp_pitch[t] ^ 64u);   /* (PITCH, as proj_take reads it) */
    for (t = 0; t < ANM_TRACKS; t++)
        for (f = 0; f < INS_N; f++) o->ins[t][f] = (uint8_t)(vp_ins[t][f] ^ (f == INS_FLT ? 64u : 0u));   /* (FILTER: 0 off) */
    for (t = 0; t < ANM_TRACKS; t++) o->flt[t] = vp_tres[t];
    o->flt[4] = (uint8_t)(vp_mflt ^ 64u); o->flt[5] = vp_mreso;
    lfo_unsway(o);
}
/* ---- the autosave: the music as it is, kept in flash (slot 0, apart from the 8 projects) once it changed and the
 * FM-1 is stopped and silent (a save erases flash: the sound would drop out); at power-on, it is where we start again */
#define AUTO_SLOT 0u
static struct { proj_t p; uint8_t cur, sel, rsv[2]; } auto_io;
static uint32_t auto_hash, auto_new, auto_t, auto_chk_t, auto_pending;
static uint32_t auto_sum(void)                  /* (the music now, as a hash) */
{
    const uint8_t *b = (const uint8_t *)&auto_io;
    uint32_t h = 2166136261u, n = sizeof auto_io;
    while (n--) h = (h ^ *b++) * 16777619u;
    return h;
}
static void auto_fill(void) { proj_fill(&auto_io.p); auto_io.cur = (uint8_t)proj_cur; auto_io.sel = (uint8_t)sel; }
static void proj_save(uint32_t i)
{
    proj_fill(&proj_io);
    if (blob_save(i, &proj_io, sizeof proj_io)) { proj_msg = "NOT SAVED: FLASH"; }
    else { proj_note(i); proj_cur = i; proj_msg = "SAVED"; }
    proj_msg_t = fm1_ms;
}
static void proj_load(uint32_t i)
{
    if (!(proj_used >> i & 1u)) { proj_msg = "EMPTY: HOLD TO SAVE"; proj_msg_t = fm1_ms; return; }
    if (proj_req) return;                       /* (the last one not taken yet) */
    if (proj_read(i)) { proj_msg = "CANNOT READ IT"; proj_msg_t = fm1_ms; return; }
    set.tempo = proj_io.tempo < 40u || proj_io.tempo > 240u ? 120u : proj_io.tempo; clk_tempo = set.tempo;
    set.root = proj_io.song.root % 12u; set.scale = proj_io.song.scale % ANM_NSCALE;
    proj_io.song.root = set.root; proj_io.song.scale = set.scale;
    dirty = 1; t_change = fm1_ms;
    proj_req = 1;                               /* the interrupt takes it at its next block */
    proj_cur = i; proj_msg = "LOADED"; proj_msg_t = fm1_ms;
}
/* ---- UNDO (SAVE page, OCT-): the music as it was before each of the last three edits. While nothing is touched, the
 * music now is kept aside every half second (ud_pre); the first touch freezes it; when the touching stops (1.2 s), if
 * the music changed, what was kept goes on the stack (three deep: the oldest falls off). An undo during the edit
 * takes the music back to before it; else the stack's top. Nothing of it in flash: gone at power-off */
#define UD_N 3u
static proj_t ud_st[UD_N] __attribute__((section(".pool"))), ud_pre __attribute__((section(".pool")));
static uint32_t ud_n, ud_pre_h, ud_burst, ud_touch, ud_have;
static uint32_t proj_hash(const proj_t *o)
{
    const uint8_t *b = (const uint8_t *)o;
    uint32_t h = 2166136261u, n = sizeof *o;
    while (n--) h = (h ^ *b++) * 16777619u;
    return h;
}
static void ud_check(const proj_t *now, uint32_t h)   /* (every half second, with the music now) */
{
    if (fm1_ms - ud_touch > 1200u) {
        if (ud_burst && ud_have && h != ud_pre_h) {   /* an edit over that changed something: before it, on the stack */
            uint32_t i;
            if (ud_n == UD_N) { for (i = 1; i < UD_N; i++) ud_st[i - 1u] = ud_st[i]; ud_n--; }
            ud_st[ud_n++] = ud_pre;
        }
        ud_burst = 0;
        ud_pre = *now; ud_pre_h = h; ud_have = 1;
    } else ud_burst = 1;
}
static void ud_undo(void)
{
    if (proj_req) return;
    if (ud_burst && ud_have) { proj_io = ud_pre; ud_burst = 0; }   /* (in the middle of an edit: before it) */
    else if (ud_n) proj_io = ud_st[--ud_n];
    else { proj_msg = "NOTHING TO UNDO"; proj_msg_t = fm1_ms; return; }
    set.tempo = proj_io.tempo < 40u || proj_io.tempo > 240u ? 120u : proj_io.tempo; clk_tempo = set.tempo;
    set.root = proj_io.song.root % 12u; set.scale = proj_io.song.scale % ANM_NSCALE;
    dirty = 1; t_change = fm1_ms;
    ud_pre = proj_io; ud_pre_h = proj_hash(&proj_io); ud_touch = 0;
    proj_req = 1;
    proj_msg = ud_n == 2u ? "UNDONE: 2 MORE" : ud_n == 1u ? "UNDONE: 1 MORE" : "UNDONE: NO MORE";
    proj_msg_t = fm1_ms;
}
static const char *const SCALE_SHORT[ANM_NSCALE] = {"MAJ", "MIN", "DOR", "PN-", "PN+", "CHR", "PHR", "LYD", "MIX", "LOC",
                                                    "HMI", "DHM", "BLU"};
/* SAVE, OCT+: a new project, from a template (the NEW PROJECT page asks which). The music goes in all of them: every
 * track's steps, its generator back to STEP, EVOLVE, ARP, the LFOs, the AUTOMATION, the mutes; the effects, the tempo
 * and the scale stay. NONE keeps the sounds too; the others set them:
 *   MELODIC  four melodic sounds, a register each (pluck, pad, keys, bass), all STEP, empty
 *   COMBO    a lead (STEP), the chords (CHORDS, playing), a bass (STEP), the drums (ATLAS, playing)
 *   ANSWERS  a chain: T1 answers the keys, T2 answers T1, T3 T2, T4 T3 (a held bass), each a bar later
 * Not saved till you hold a key */
static const char *const TPL_ABOUT[TPL_N] = {"EMPTY, THE SOUNDS KEPT", "PLUCK, PAD, KEYS, BASS", "LEAD, CHORDS, BASS, DRUMS",
                                             "KEYS > T1 > T2 > T3 > T4"};
static const anm_patch_t TPL_DRUMS = {ENG_DRUM, SUBW_SAW, CHIPW_1B, 40, 0, 0, FLT_LP, 127, 0, 0, 0, 30, 0, 20, 0, 40, 0, 30, 0};
static void tpl_sound(uint32_t t, const char *name, int32_t oct)   /* a preset by its name on track t of proj_io */
{
    uint32_t i;
    anm_track_t *k = &proj_io.song.trk[t];
    k->oct = (int8_t)oct;
    for (i = 0; i < ANM_NPRESET; i++) {          /* (by name, compared by hand: no libc here; the reads volatile, or
                                                 * the compiler makes it a strcmp call again) */
        const volatile char *x = ANM_PRESETS[i].name, *y = name;
        while (*x && *x == *y) { x++; y++; }
        if (!*x && !*y) break;
    }
    if (i >= ANM_NPRESET) return;
    proj_io.patch[t] = ANM_PRESETS[i].p; proj_io.pre_idx[t] = (uint8_t)i; proj_io.pre_mod[t] = 0;
    k->width = 0; k->drift = 0; k->vmode = ANM_VM_POLY; k->glide = 0;
    if (i >= ANM_PRESET_AMB) {
        const uint8_t *w = ANM_PRESET_TRK[i - ANM_PRESET_AMB];
        k->width = w[0]; k->drift = w[1];
        if (w[2] != 0xFFu) { k->vmode = w[2]; k->glide = w[3]; }
    }
}
static void proj_new(uint32_t tpl)
{
    uint32_t t, i;
    if (proj_req) return;
    proj_fill(&proj_io);
    for (t = 0; t < ANM_TRACKS; t++) {
        anm_track_t *k = &proj_io.song.trk[t];
        for (i = 0; i < ANM_STEPS; i++) { k->step[i].on = 0; k->sx[i][0] = k->sx[i][1] = ANM_SX_NONE; }
        k->mode = ANM_MODE_STEP; k->prevmode = ANM_MODE_STEP; k->eevery = 0; k->arp = 0; k->arplatch = 0;
        k->mute = 0; k->tkm = 0; k->ovl = 0; memset(k->c2, 0, sizeof k->c2);
    }
    proj_io.song.solo = 0;
    for (i = 0; i < NLANE; i++) proj_io.lane[i].used = 0;
    for (i = 0; i < NLFO; i++) proj_io.lfo[i].tgt = 0xFF;
    memset(proj_io.ins, 0, sizeof proj_io.ins); memset(proj_io.flt, 0, sizeof proj_io.flt);   /* (the INSERTs, the FILTERS
                                                 * off: a new project starts clean) */
    if (tpl == TPL_MELODIC) {
        tpl_sound(0, "FM PLUCK", 0); tpl_sound(1, "GLASS PAD", 0); tpl_sound(2, "RHODES", -1); tpl_sound(3, "DEEP SUB", -1);
    } else if (tpl == TPL_COMBO) {
        anm_track_t *c = &proj_io.song.trk[1], *d = &proj_io.song.trk[3];
        tpl_sound(0, "SOLO LEAD", 0); tpl_sound(1, "SOFT PAD", 0); tpl_sound(2, "SYNTH BASS", -1);
        c->mode = ANM_MODE_CHORD; c->prog = ANM_PROG_POP; c->bars = 1; c->hit = ANM_HIT_HOLD;
        proj_io.patch[3] = TPL_DRUMS; proj_io.pre_idx[3] = 0xFF; proj_io.pre_mod[3] = 0; d->oct = 0;
        d->mode = ANM_MODE_ATLAS; d->ax = 64; d->ay = 64; d->adens = 70; d->arand = 0;
    } else if (tpl == TPL_ANSWERS) {
        static const char *const S[4] = {"KALIMBA", "FM PLUCK", "RHODES", "DEEP SUB"};
        static const int8_t O[4] = {0, 1, 0, -1};
        for (t = 0; t < ANM_TRACKS; t++) {
            anm_track_t *k = &proj_io.song.trk[t];
            tpl_sound(t, S[t], O[t]);
            k->mode = ANM_MODE_ANSWER; k->alisten = (uint8_t)t;   /* (0: the keys; 1..3: the track before) */
            k->avary = 30; k->afade = 4; k->ahold = t == 3u ? 8u : 1u;
        }
    }
    proj_req = 1;
    proj_cur = 0xFFu; proj_msg = "NEW PROJECT"; proj_msg_t = fm1_ms;
}
static void vis_new(void)                       /* SAVE, OCT+: which template (KNOB 1 or SELECT; OCT+ or keys 1-4: go) */
{
    uint32_t i;
    vis_title("NEW PROJECT", 0, C_ACC);
    for (i = 0; i < TPL_N; i++) {
        int32_t y = 24 + (int32_t)i * 30;
        char s[4];
        if (i == tpl_sel) cv_rect(8, y - 3, 224, 28, C_SEL);
        s[0] = (char)('1' + i); s[1] = 0;
        tx(14, y, s, i == tpl_sel ? C_ACC : C_OFF);
        tx(30, y, TPL_NAME[i], i == tpl_sel ? C_TXT : C_OFF);
        tx(30, y + 12, TPL_ABOUT[i], C_OFF);
    }
    text_c(120, 148, "OCT+ OR A KEY 1-4: NEW   OCT-: BACK", C_OFF);
}
static void vis_projects(void)                  /* SAVE: the 8 projects as the white keys 1..8, two rows of four */
{
    uint32_t i;
    char s[24], *q;
    vis_title("PROJECTS", proj_cur < NPROJ ? (q = put(s, "P"), put_u(q, proj_cur + 1u), s) : 0, C_ACC);
    for (i = 0; i < NPROJ; i++) {
        int32_t x = 10 + (int32_t)(i % 4u) * 56, y = 24 + (int32_t)(i / 4u) * 58, used = proj_used >> i & 1u;
        uint16_t c = used ? TRACK_COL[i % 4u] : C_OFF;
        if (i == proj_cur) cv_rect(x - 2, y - 2, 52, 54, C_ACC);
        cv_rect(x, y, 48, 50, used ? C_SEL : C_GRID);
        q = put(s, "P"); put_u(q, i + 1u);
        text_c(x + 24, y + 4, s, c);
        if (used) {
            q = put_u(s, proj_tempo[i]); text_c(x + 24, y + 20, s, C_TXT);
            q = put(s, NOTE_NAME[proj_root[i] % 12u]); q = put(q, " "); put(q, SCALE_SHORT[proj_scale[i] % ANM_NSCALE]);
            text_c(x + 24, y + 34, s, C_OFF);   /* (A MIN, C# DOR: the cell is narrow) */
        } else text_c(x + 24, y + 24, "-", C_OFF);
        if (i == proj_key && !proj_key_done) {  /* held: the bar fills to the save */
            uint32_t w = (fm1_ms - proj_key_t) * 48u / 1000u;
            cv_rect(x, y + 47, (int32_t)(w > 48u ? 48u : w), 3, C_ACC);
        }
    }
    if (fm1_ms - proj_msg_t < 1500u && proj_msg) text_c(120, 142, proj_msg, C_ACC);
    else text_c(120, 142, "TAP A KEY 1-8: LOAD   HOLD: SAVE", C_OFF);
    text_c(120, 156, ud_n || ud_burst ? "OCT+: NEW PROJECT   OCT-: UNDO" : "OCT+: NEW PROJECT", C_OFF);
}

static uint32_t sig_str(uint32_t h, const char *s) { while (*s) h = (h ^ (uint8_t)*s++) * 16777619u; return h; }
static uint32_t sig_bytes(uint32_t h, const uint8_t *b, uint32_t n) { while (n--) h = (h ^ *b++) * 16777619u; return h; }

/* the main loop, one pass at a time: app_main on the FM-1 and the host (a browser can call app_step itself) */
static uint32_t prev, strip_drawn = 1, vis_drawn = 1, scene_shown;
static uint8_t held[27];

/* REC: key k played note: written into the selected track (it becomes a STEP track) */
static void rec_key(uint32_t k, uint32_t note)
{
    anm_track_t *tk = &anm.trk[sel];
    uint32_t len, div = tk->div ? tk->div : 6u, s;
    int32_t deg = anm_deg_of(sel, note);
    deg = deg < -64 ? -64 : deg > 63 ? 63 : deg;
    if (tk->mode == ANM_MODE_TURING) tk->mode = ANM_MODE_STEP;   /* (CHORDS keeps its mode: the steps are its rhythm) */
    anm_pl[sel].evo_dirty = 1;
    len = anm_len(sel);
    {                                           /* a key held still, its note on a step: this one joins it, a chord */
        uint32_t j;
        for (j = 0; j < 27u; j++)
            if (j != k && rec_kstep[j] && rec_kstep[j] - 1u < len && fm1_in.notes >> j & 1u
                && (rec_mode == REC_STEP || !clk_run || rec_kstep[j] - 1u == ((clk_tick ? clk_tick - 1u : 0u) + div / 2u) / div % len)) {
                anm_step_add(sel, rec_kstep[j] - 1u, deg);
                rec_kstep[k] = rec_kstep[j]; rec_ktick[k] = rec_ktick[j];
                return;
            }
    }
    if (rec_mode == REC_STEP) {                 /* at the cursor, then on (the keys pressed with it: its chord) */
        uint32_t g = div * (rec_gate + 1u) / 4u;
        if (rec_cur >= len) rec_cur = 0;
        anm_set_step(sel, rec_cur, deg, 100u, g ? g : 1u);
        rec_kstep[k] = (uint8_t)(rec_cur + 1u);
        rec_cur = (rec_cur + 1u) % len;
        return;
    }
    if (!clk_run) {                             /* LIVE, stopped: this key starts it all, on step 1 */
        clock_toggle();
        s = 0; rec_ktick[k] = 0;
    } else {                                    /* the nearest step of the track's grid */
        uint32_t now = clk_tick ? clk_tick - 1u : 0u;
        s = (now + div / 2u) / div % len;
        rec_ktick[k] = now;
    }
    anm_set_step(sel, s, deg, 100u, div / 2u ? div / 2u : 1u);
    anm_pl[sel].skip = (uint8_t)(s + 1u);       /* (heard now: the sequencer does not play it a second time) */
    rec_kstep[k] = (uint8_t)(s + 1u);
}

static void app_init(void)
{
    {
        uint32_t l;
        for (l = 0; l < NLFO; l++) { lfo[l].tgt = 0xFF; lfo[l].rate = 3; lfo_wrote[l] = -1; }
    }
    uint32_t fresh = 0;                         /* (never ran Anemoia: no settings of ours) */
    if (settings_load(&set, sizeof set) || set.ver != SET_VER) {
        if (settings_load(&set, 16u) || set.ver != SET_VER) {   /* (1.3 .. 2.2.1's: 16 bytes, no QUICK of their own) */
            if (settings_load(&set, 12u) || set.ver != SET_VER) { set.ver = SET_VER; fresh = 1; }   /* (1.2's: 12) */
            set.metro = 0; set.rsv[0] = set.rsv[1] = set.rsv[2] = 0;
        }
        memset(set.qk, 0xFF, sizeof set.qk);     /* (QUICK out of the box) */
    }
    set_check();
    theme_set(set.pal);
    anm_init();
    anm.root = set.root; anm.scale = set.scale;
    midi_ch = set.ch;
    clk_tempo = set.tempo;
    clock_set_sync(set.sync != 0u);
    mst_set();
    proj_scan();                                /* which of the 8 projects are saved */
    if (fresh && ANM_DEFAULT_N && ANM_DEFAULT_N <= sizeof proj_io && !(proj_used & 1u)) {   /* a new FM-1, slot 1 empty:
                                                 * the default project there, once (written from RAM) */
        memcpy(&proj_io, ANM_DEFAULT, ANM_DEFAULT_N);
        if (!blob_save(0, &proj_io, ANM_DEFAULT_N)) proj_scan();
        settings_save(&set, sizeof set);        /* (not new any more: never again) */
    }
    {                                           /* where we were (saved by this version or an older one) */
        int ok = !slot_load(AUTO_SLOT, &auto_io, sizeof auto_io) && auto_io.p.ver == PROJ_VER;
        if (!ok && !slot_load(AUTO_SLOT, &legacy.sj, sizeof legacy.sj) && legacy.sj.p.ver == 17u) {
            proj_up17(&legacy.sj.p, &auto_io.p); auto_io.cur = legacy.sj.cur; auto_io.sel = legacy.sj.sel; ok = 1;
        }
        if (!ok && !slot_load(AUTO_SLOT, &legacy.si, sizeof legacy.si) && legacy.si.p.ver == 16u) {
            proj_up16(&legacy.si.p, &auto_io.p); auto_io.cur = legacy.si.cur; auto_io.sel = legacy.si.sel; ok = 1;
        }
        if (!ok && !slot_load(AUTO_SLOT, &legacy.sh, sizeof legacy.sh) && legacy.sh.p.ver == 15u) {
            proj_up15(&legacy.sh.p, &auto_io.p); auto_io.cur = legacy.sh.cur; auto_io.sel = legacy.sh.sel; ok = 1;
        }
        if (!ok && !slot_load(AUTO_SLOT, &legacy.sg, sizeof legacy.sg) && legacy.sg.p.ver == 14u) {
            proj_up14(&legacy.sg.p, &auto_io.p); auto_io.cur = legacy.sg.cur; auto_io.sel = legacy.sg.sel; ok = 1;
        }
        if (!ok && !slot_load(AUTO_SLOT, &legacy.sf, sizeof legacy.sf) && legacy.sf.p.ver == 13u) {
            proj_up13(&legacy.sf.p, &auto_io.p); auto_io.cur = legacy.sf.cur; auto_io.sel = legacy.sf.sel; ok = 1;
        }
        if (!ok && !slot_load(AUTO_SLOT, &legacy.se, sizeof legacy.se) && (legacy.se.p.ver == 11u || legacy.se.p.ver == 12u)) {
            proj_up12(&legacy.se.p, &auto_io.p); auto_io.cur = legacy.se.cur; auto_io.sel = legacy.se.sel; ok = 1;
        }
        if (!ok && !slot_load(AUTO_SLOT, &legacy.sd, sizeof legacy.sd) && legacy.sd.p.ver == 10u) {
            proj_up10(&legacy.sd.p, &auto_io.p); auto_io.cur = legacy.sd.cur; auto_io.sel = legacy.sd.sel; ok = 1;
        }
        if (!ok && !slot_load(AUTO_SLOT, &legacy.sc, sizeof legacy.sc) && legacy.sc.p.ver == 9u) {
            proj_up9(&legacy.sc.p, &auto_io.p); auto_io.cur = legacy.sc.cur; auto_io.sel = legacy.sc.sel; ok = 1;
        }
        if (!ok && !slot_load(AUTO_SLOT, &legacy.sb, sizeof legacy.sb) && legacy.sb.p.ver == 8u) {
            proj_up8(&legacy.sb.p, &auto_io.p); auto_io.cur = legacy.sb.cur; auto_io.sel = legacy.sb.sel; ok = 1;
        }
        if (!ok && !slot_load(AUTO_SLOT, &legacy.sa, sizeof legacy.sa) && legacy.sa.p.ver == 7u) {
            proj_up7(&legacy.sa.p, &auto_io.p); auto_io.cur = legacy.sa.cur; auto_io.sel = legacy.sa.sel; ok = 1;
        }
        if (!ok) auto_io.p.ver = 0;
    }
    if (auto_io.p.ver == PROJ_VER) {            /* where we were */
        proj_io = auto_io.p;
        set.tempo = proj_io.tempo < 40u || proj_io.tempo > 240u ? 120u : proj_io.tempo; clk_tempo = set.tempo;
        set.root = proj_io.song.root % 12u; set.scale = proj_io.song.scale % ANM_NSCALE;
        proj_io.song.root = set.root; proj_io.song.scale = set.scale;
        proj_take();                            /* (the interrupt is not running yet) */
        proj_cur = auto_io.cur < NPROJ ? auto_io.cur : 0xFFu;
        sel = auto_io.sel < ANM_TRACKS ? auto_io.sel : 0u;
    }
    auto_fill(); auto_hash = auto_sum();        /* (as it is now: nothing to save yet) */
    lcd_fill(0, 0, 240, 240, C_BG);
}

static void app_step(void)
{
    uint32_t keys, down, up, rel, b, k, st;
    int32_t oct, e;
    uint32_t base;
    knob_t kn[4];
    if (mirror_poll()) strip_drawn = vis_drawn = 1;
    if (backup_poll()) { platform_poll(); return; }
    platform_poll();
    clock_poll();
    oct = (int8_t)set.oct;
    base = (uint32_t)((int32_t)KEY0 + 12 * oct);

    b = fm1_input_edges(&rel);                  /* (the buttons first: GLO held turns the keys into mutes and solos) */
    /* a held menu locked, as SLOOP's: FX (the PUNCH-IN), GLO (the mutes and solos) or SEL (QUICK) held, and HOME
     * pressed: it stays when you let go, its keys and knobs live; that button again, or HOME, lets it go */
    if (hold_lock) {
        uint32_t m = 1u << (hold_lock == 1u ? BTN_FX : hold_lock == 2u ? BTN_GLO : BTN_SEL);
        if (b & (m | 1u << BTN_HOME)) {         /* (let go: its own letting go then finds it up, and does nothing) */
            if (hold_lock == 1u) fx_down = 0;
            if (hold_lock == 2u) glo_down = 0;
            if (hold_lock == 3u) { sel_down = 0; if (page == PG_QUICK) page = quick_prev; }
            hold_lock = 0; b &= ~(m | 1u << BTN_HOME);
        } else rel &= ~m;                       /* (locked: the button let go changes nothing) */
    } else if (b & (1u << BTN_HOME) && qpick && !(fx_down || glo_down || sel_down)) {
        qpick = 0; b &= ~(1u << BTN_HOME); toast = "QUICK: LEFT AS IT WAS"; toast_t = fm1_ms;
    } else if (b & (1u << BTN_HOME) && (fx_down || glo_down || sel_down)) {
        hold_lock = fx_down ? 1u : glo_down ? 2u : 3u;
        fx_used = glo_used = 1;
        if (hold_lock == 3u && page != PG_QUICK) { quick_prev = page; page = PG_QUICK; edit = 0; }
        b &= ~(1u << BTN_HOME);
        rel &= ~(1u << (hold_lock == 1u ? BTN_FX : hold_lock == 2u ? BTN_GLO : BTN_SEL));
    }
    if (b & (1u << BTN_GLO)) { glo_down = 1; glo_used = 0; glo_t = fm1_ms; }
    if (b & (1u << BTN_FX)) { fx_down = 1; fx_used = 0; fx_t = fm1_ms; }   /* (FX: a tap its pages, held the PUNCH-IN) */
    pk_fpq = 26460000u / (clock_bpm10() ? clock_bpm10() : 1200u);

    /* the keys: mutes and solos while GLO is held, steps in EDIT, notes otherwise (a key ends the note it started) */
    keys = fm1_in.notes;
    down = keys & ~prev;
    up = prev & ~keys;
    prev = keys;
    if (b || down || keys) ud_touch = fm1_ms;   /* (UNDO: touched; the music before it kept) */
    for (k = 0; k < 27u; k++) {
        if (down >> k & 1u) {
            if (fx_down && white_index(k) < PK_N) {   /* FX held: white keys 1-8, the PUNCH-IN (held as long as the key) */
                pk_want = white_index(k); pk_key = k; fx_used = 1;
                held[k] = 0;
            } else if (glo_down) {              /* white keys 1-4: mute T1..T4, 5-8: solo them */
                uint32_t w = white_index(k);
                if (w < 4u) anm.trk[w].mute ^= 1u;
                else if (w < 8u) anm.solo ^= (uint8_t)(1u << (w - 4u));
                glo_used = 1;
                held[k] = 0;
            } else if (page == PG_NEW) {        /* the templates: a white key 1..4, that one at once */
                uint32_t w = white_index(k);
                if (w < TPL_N) { tpl_sel = w; proj_new(w); page = PG_SAVE; }
                held[k] = 0;
            } else if (page == PG_SAVE) {       /* the projects: a white key 1..8 (tap: load, held: save) */
                uint32_t w = white_index(k);
                if (w < NPROJ) { proj_key = w; proj_key_t = fm1_ms; proj_key_done = 0; }
                held[k] = 0;
            } else if (page == PG_LFO) {        /* the LFOs: a white key 1..4 picks one */
                uint32_t w = white_index(k);
                if (w < NLFO) lfo_sel = w;
                held[k] = 0;
            } else if (page == PG_AUTO) {       /* the lanes: a white key 1..8 mutes its lane (and picks it) */
                uint32_t w = white_index(k);
                if (w < NLANE) { lane_sel = w; if (lane[w].used) lane[w].mute ^= 1u; }
                held[k] = 0;
            } else if (page == PG_SEQ && anm.trk[sel].mode == ANM_MODE_CHORD2) {   /* CHORD2: the key is the step's
                                                 * root (the same again: no chord there, the one before rings on); it
                                                 * sounds too */
                uint8_t *c = anm.trk[sel].c2[c2_sel % ANM_C2_N];
                uint32_t semi = (uint32_t)(((int32_t)(base + k) - anm_troot(sel) + 1200) % 12) + 1u;
                c[0] = (uint8_t)(c[0] == semi ? 0u : semi);
                held[k] = (uint8_t)(base + k);
                key_note(1, held[k], 100);
            } else if (page == PG_SEQ2 && anm.trk[sel].mode == ANM_MODE_CHORD2) {
                held[k] = 0;
            } else if (page == PG_SEQ2) {
                uint32_t w = white_index(k), st = (seq_page < seq_pages() ? seq_page : 0u) * 16u + w;
                if (w < 16u && st < anm_len(sel)) {    /* (the page's 16 steps) */
                    anm_step_t *sp = &anm.trk[sel].step[st];
                    if (sp->on) sp->on = 0;
                    else anm_set_step(sel, st, sp->deg, sp->vel ? sp->vel : 100u, sp->gate ? sp->gate : 4u);
                    anm_pl[sel].evo_dirty = 1;
                }
                held[k] = 0;
            } else if (anm.trk[sel].arp) {      /* ARP: the key joins the arp (LATCH: a new chord once all were let go) */
                uint32_t nt = anm_patch[sel].engine == ENG_DRUM ? KEY0 + k : base + k, j, there = 0;
                if (anm.trk[sel].arplatch && !arp_held_any) arp_nk[sel] = 0;
                for (j = 0; j < arp_nk[sel]; j++) there |= arp_keys[sel][j] == nt;
                if (!there && arp_nk[sel] < 8u) { arp_keys[sel][arp_nk[sel]] = (uint8_t)nt; arp_nk[sel]++; }
                arp_held_any = 1;
                held[k] = 0;
            } else {
                held[k] = (uint8_t)(anm_patch[sel].engine == ENG_DRUM ? KEY0 + k : base + k);   /* (the drums: F3.. G5
                                                 * whatever the octave, SLOOP's layout) */
                key_note(1, held[k], 100);
                if (anm.trk[sel].mode == ANM_MODE_ANSWER && seed_b.n < ANM_ANS_MAX) {   /* ANSWER: a phrase being heard */
                    uint32_t ms = fm1_ms, tp = clk_tempo ? clk_tempo : 120u, ps;
                    if (!seed_b.n) seed_b.t0 = ms;
                    ps = (ms - seed_b.t0) * tp * 24u / 60000u;
                    ps = (ps + 3u) / 6u * 6u;      /* (to the 16th) */
                    seed_b.pos[seed_b.n] = (uint16_t)(ps > 4u * ANM_BAR - 1u ? 4u * ANM_BAR - 1u : ps);
                    seed_b.deg[seed_b.n] = (int8_t)anm_deg_of(sel, held[k]);
                    seed_b.n++; seed_b.last = ms;
                }
                if (page == PG_REC) rec_key(k, held[k]);
            }
        }
        if (up >> k & 1u && k == pk_key) { pk_want = PK_OFF; pk_key = 0xFFu; }   /* (its key let go: over) */
        if (up >> k & 1u && white_index(k) == proj_key) {   /* the project key let go: before the second, a load */
            if (!proj_key_done && page == PG_SAVE) proj_load(proj_key);
            proj_key = 0xFFu;
        }
        if (up >> k & 1u && rec_kstep[k]) {    /* LIVE: the note let go: its step lasts as long as it was held */
            anm_track_t *tk = &anm.trk[sel];
            uint32_t s = rec_kstep[k] - 1u, now = clk_tick ? clk_tick - 1u : 0u, g = now - rec_ktick[k];
            if (rec_mode != REC_STEP && clk_run && s < ANM_STEPS && tk->step[s].on && g > tk->step[s].gate)
                tk->step[s].gate = (uint8_t)(g < 1u ? 1u : g > 192u ? 192u : g);   /* (a chord: its longest note) */
            rec_kstep[k] = 0;
        }
        if (up >> k & 1u && anm.trk[sel].arp && !anm.trk[sel].arplatch && !glo_down && page != PG_SAVE && page != PG_SEQ2) {
            uint32_t nt = anm_patch[sel].engine == ENG_DRUM ? KEY0 + k : base + k, j, w = 0;
            for (j = 0; j < arp_nk[sel]; j++) if (arp_keys[sel][j] != nt) arp_keys[sel][w++] = arp_keys[sel][j];
            arp_nk[sel] = (uint8_t)w;
        }
        if (up >> k & 1u && held[k]) { key_note(0, held[k], 0); held[k] = 0; }
    }
    if (!keys) arp_held_any = 0;
    if (seed_b.n && fm1_ms - seed_b.last > 240000u / (clk_tempo ? clk_tempo : 120u)) {   /* a bar without a key: the
                                                 * phrase is whole, handed to the interrupt (answered at its next bar) */
        if (!anm_seed.ready) {
            uint32_t j, last = 0;
            for (j = 0; j < seed_b.n; j++) { anm_seed.pos[j] = seed_b.pos[j]; anm_seed.deg[j] = seed_b.deg[j]; anm_seed.vel[j] = 100; if (seed_b.pos[j] > last) last = seed_b.pos[j]; }
            anm_seed.n = (uint8_t)seed_b.n; anm_seed.t = (uint8_t)sel;
            anm_seed.len = (last / ANM_BAR + 1u) * ANM_BAR;
            anm_seed.ready = 1;
        }
        seed_b.n = 0;
    }
    if (proj_key < NPROJ && !proj_key_done && fm1_ms - proj_key_t >= 1000u) {   /* held a second: saved there */
        proj_key_done = 1;
        if (page == PG_SAVE) proj_save(proj_key);
    }

    /* the buttons: pages (tap again: the next one of the pair), the transport, the octave */
    if (b & (1u << BTN_PLAY)) clock_toggle();
    if (b & ~(1u << BTN_PLAY | 1u << BTN_OCT_DOWN | 1u << BTN_OCT_UP)) boot_title = 0;   /* (a page asked for: no more title) */
    if (b & (1u << BTN_HOME)) { home_down = 1; home_t = fm1_ms; home_held = 0; }   /* HOME: tapped (let go), or held */
    if (home_down && !home_held && fm1_ms - home_t >= 500u) { home_held = 1; page = PG_SETUP; edit = 0; }
    if (rel & (1u << BTN_HOME) && home_down) {
        if (!home_held) { page = page == PG_STEPS ? PG_SCENE : PG_STEPS; edit = 0; }   /* (SETUP, a scene: back home) */
        home_down = 0;
    }
    if (b & (1u << BTN_SEQ)) {                  /* SEQ: the track's SEQ page (mode, generator); again: edit its steps;
                                                 * again (TURING, MARKOV, TREE, EUCLID): OVERLAP */
        page = page == PG_SEQ ? PG_SEQ2 : page == PG_SEQ2 && anm_seq3_mode(anm.trk[sel].mode) ? PG_SEQ3 : PG_SEQ;
        edit = 0;
    }
    if (b & (1u << BTN_SEL)) { sel_down = 1; sel_t = fm1_ms; }   /* SEL: a tap on letting go; held, QUICK */
    if (sel_down && page != PG_QUICK && fm1_ms - sel_t >= 300u) { quick_prev = page; page = PG_QUICK; edit = 0; }
    if (rel & (1u << BTN_SEL) && sel_down) {    /* a tap: the scale; again: CHORD; again: the track's own KEY and MODE */
        if (page == PG_QUICK) page = quick_prev;
        else { page = page == PG_SCALE ? PG_SCALE2 : page == PG_SCALE2 ? PG_TKEY : PG_SCALE; edit = 0; }
        sel_down = 0;
    }
    if (b & (1u << BTN_REC)) { rec_down = 1; rec_t = fm1_ms; rec_cleared = 0; }
    if (rec_down && !rec_cleared && fm1_ms - rec_t >= 1900u) {   /* REC held through the warning: the track cleared
                                                 * (on LFO 2/2: the lane picked) */
        uint32_t i;
        if (page == PG_AUTO) lane_clear(lane_sel);
        else if (page == PG_LFO) lfo_clear(lfo_sel % NLFO);
        else {
            anm_track_t *tk = &anm.trk[sel];    /* all of it: its steps (and their chords), back to STEP (no generator, no
                                                 * ANSWER), EVOLVE and the ARP off */
            for (i = 0; i < ANM_STEPS; i++) { tk->step[i].on = 0; tk->sx[i][0] = tk->sx[i][1] = ANM_SX_NONE; }
            memset(tk->c2, 0, sizeof tk->c2);   /* (CHORD2's chords too) */
            tk->mode = ANM_MODE_STEP; tk->prevmode = ANM_MODE_STEP;
            tk->eevery = 0; tk->arp = 0; tk->arplatch = 0;
            anm_pl[sel].ans_n = 0; anm_pl[sel].ans_keys = 0; anm_pl[sel].cap_n = 0;
            anm_pl[sel].evo_dirty = 1;
            rec_cur = 0;
        }
        rec_cleared = 1; rec_clr_t = fm1_ms;
    }
    if (rel & (1u << BTN_REC) && rec_down) {    /* REC let go: a tap opens or closes the REC page; after the warning
                                                 * began, nothing */
        if (fm1_ms - rec_t < 400u) {            /* REC on: its page (STEP / LIVE), and every knob moved from then on
                                                 * is recorded while it plays, whatever the page; REC again: off */
            if (arec) { arec = 0; if (page == PG_REC) page = rec_back; }
            else { arec = 1; rec_back = page == PG_SCENE || page == PG_REC ? PG_STEPS : page; page = PG_REC; }
            edit = 0;
        }
        rec_down = 0;
    }
    if (b & (1u << BTN_ARP)) {                  /* ARP: the arpeggiator; again: EVOLVE; again: ANSWER; again: ANSWER 2 */
        page = page == PG_ARP ? PG_EVO : page == PG_EVO ? PG_ANS : page == PG_ANS ? PG_ANS2 : PG_ARP; edit = 0;
    }
    if (b & (1u << BTN_LFO)) { page = page == PG_LFO ? PG_AUTO : PG_LFO; edit = 0; }   /* LFO: the LFOs; again: the
                                                 * automation's lanes */
    if (b & (1u << BTN_SAVE)) {                 /* SAVE: the projects; again: back home */
        page = page == PG_SAVE ? PG_STEPS : PG_SAVE; edit = 0; proj_key = 0xFFu;
    }   /* SEL: the scale and the root */
    if (rel & (1u << BTN_FX) && fx_down) {      /* FX let go: a tap (no key used) its pages in turn */
        if (!fx_used && fm1_ms - fx_t < 400u) { page = page == PG_FX ? PG_FXR : page == PG_FXR ? PG_FXD : page == PG_FXD ? PG_FX2 : page == PG_FX2 ? PG_FXK : page == PG_FXK ? PG_FXI : PG_FX; edit = 0; }
        fx_down = 0;
    }
    if (b & (1u << BTN_EDIT)) { page = page == PG_OSC ? PG_MIX : page == PG_MIX ? PG_FILTER : page == PG_FILTER ? PG_VOICE : page == PG_VOICE ? PG_TUNE : PG_OSC; edit = 0; }   /* OSC, MIX, FILTER, VOICE, TUNE, OSC.. */
    if (b & (1u << BTN_ENV)) { page = page == PG_AMP ? PG_FENV : PG_AMP; edit = 0; }
    if (page == PG_REC && rec_mode == REC_STEP) {   /* step REC: OCT- back a step, OCT+ a rest (the step emptied) */
        uint32_t len = anm_len(sel);
        if (rec_cur >= len) rec_cur = 0;
        if (b & (1u << BTN_OCT_DOWN)) rec_cur = rec_cur ? rec_cur - 1u : 0u;
        if (b & (1u << BTN_OCT_UP)) { anm.trk[sel].step[rec_cur].on = 0; rec_cur = (rec_cur + 1u) % len; }
    } else if (page == PG_SAVE) {               /* the projects: OCT+, a new project (its page asks which template);
                                                 * OCT-: UNDO */
        if (b & (1u << BTN_OCT_UP)) { page = PG_NEW; edit = 0; }
        if (b & (1u << BTN_OCT_DOWN)) ud_undo();
    } else if (page == PG_NEW) {                /* OCT+: the template picked; OCT-: back to the projects */
        if (b & (1u << BTN_OCT_UP)) { proj_new(tpl_sel); page = PG_SAVE; }
        if (b & (1u << BTN_OCT_DOWN)) page = PG_SAVE;
    } else {
        if (b & (1u << BTN_OCT_DOWN) && oct > -2) { set.oct = (uint8_t)(oct - 1); dirty = 1; t_change = fm1_ms; }
        if (b & (1u << BTN_OCT_UP) && oct < 2) { set.oct = (uint8_t)(oct + 1); dirty = 1; t_change = fm1_ms; }
    }
    if ((e = fm1_enc_take(ENC_SELECT)) != 0) ud_touch = fm1_ms;
    if (e) {  /* SELECT: the tempo on the STEPS page; in a menu, its panels (1/2, 2/2:
                                                 * stops at the first and the last) */
        if (page == PG_STEPS) {
            int32_t c = (int32_t)set.tempo + e;
            set.tempo = (uint8_t)(c < 40 ? 40 : c > 240 ? 240 : c); clk_tempo = set.tempo; dirty = 1; t_change = fm1_ms;
            if (qpick) quick_put(4u);           /* (PICK: the tempo in the slot) */
        }
        else if (page == PG_OSC || page == PG_MIX || page == PG_FILTER || page == PG_VOICE || page == PG_TUNE) {
            int32_t w = page == PG_TUNE ? 4 : (int32_t)(page - PG_OSC);   /* (OSC, MIX, FILTER, VOICE in a row; TUNE after) */
            w = step_in(w, e, 5);
            page = w == 4 ? PG_TUNE : (uint32_t)(PG_OSC + w);
        }
        else if (page == PG_AMP || page == PG_FENV) page = e > 0 ? PG_FENV : PG_AMP;
        else if (page == PG_SEQ || page == PG_SEQ2 || page == PG_SEQ3) {
            int32_t n = anm_seq3_mode(anm.trk[sel].mode) ? 3 : 2, w = page == PG_SEQ ? 0 : page == PG_SEQ2 ? 1 : 2;
            w = step_in(w > n - 1 ? n - 1 : w, e, n);
            page = w == 0 ? PG_SEQ : w == 1 ? PG_SEQ2 : PG_SEQ3;
        }
        else if (page == PG_FX || page == PG_FXR || page == PG_FXD || page == PG_FX2 || page == PG_FXK || page == PG_FXI) {   /* (SENDS,
                                                 * REVERB, DELAY, COLOR, DUCKING, INSERT: in a row) */
            static const uint8_t ORD[6] = {PG_FX, PG_FXR, PG_FXD, PG_FX2, PG_FXK, PG_FXI};
            int32_t w = page == PG_FX ? 0 : page == PG_FXR ? 1 : page == PG_FXD ? 2 : page == PG_FX2 ? 3 : page == PG_FXK ? 4 : 5;
            page = ORD[step_in(w, e, 6)];
        }
        else if (page == PG_SCALE || page == PG_SCALE2 || page == PG_TKEY)
            page = (uint32_t)(PG_SCALE + step_in((int32_t)(page - PG_SCALE), e, 3));   /* (SCALE, CHORD, TRACK KEY) */
        else if (page == PG_LFO || page == PG_AUTO) page = e > 0 ? PG_AUTO : PG_LFO;
        else if (page == PG_MIXER || page == PG_FLT || page == PG_GLOBAL)   /* (MIXER, FILTERS, GLOBAL) */
            page = page == PG_MIXER ? (e > 0 ? PG_FLT : PG_MIXER) : page == PG_FLT ? (e > 0 ? PG_GLOBAL : PG_MIXER) : (e > 0 ? PG_GLOBAL : PG_FLT);
        else if (page == PG_NEW) tpl_sel = (uint32_t)step_in((int32_t)tpl_sel, e, TPL_N);
        else if (page == PG_SETUP || page == PG_SETUP2) page = e > 0 ? PG_SETUP2 : PG_SETUP;
        else if (page == PG_ARP || page == PG_EVO || page == PG_ANS || page == PG_ANS2) {
            int32_t w = page == PG_ANS2 ? 3 : (int32_t)(page - PG_ARP);   /* (ARP, EVOLVE, ANSWER in a row; ANSWER 2 after) */
            w = step_in(w, e, 4);
            page = w == 3 ? PG_ANS2 : (uint32_t)(PG_ARP + w);
        }
        else if (page == PG_SCENE && !boot_title) {   /* the scenes: SUNSET, CAMPFIRE, CAT */
            set.scene = (uint8_t)step_in(set.scene, e, SCENE_N); scene_label_t = fm1_ms; dirty = 1; t_change = fm1_ms;
        }
    }
    if ((e = fm1_enc_take(ENC_ALGORITHM)) != 0) ud_touch = fm1_ms;
    if (e) {
        if (page == PG_QUICK) {                 /* on QUICK: PICK, a slot (1..4, round) to put a knob in */
            qslot = qpick ? (qslot + (uint32_t)(e > 0 ? 1 : 3)) & 3u : 0u; qpick = 1;
        } else sel = (uint32_t)step_in((int32_t)sel, e, 4);   /* ALGO: the track */
    }
    if (qpick) {                                /* (PICK: said at the foot all along) */
        static char pm[32];
        char *w = put(pm, "QUICK "); w = put_u(w, qslot + 1u); put(w, ": TURN A KNOB ANYWHERE");
        toast = pm; toast_t = fm1_ms;
    }
    if ((e = fm1_enc_take(ENC_PRESETS)) != 0) ud_touch = fm1_ms;
    if (e && page == PG_MIXER) {   /* the MIXER: PRESETS is the MASTER */
        set.rsv[0] = (uint8_t)(127u - (uint32_t)clamp127((int32_t)MST_VOL() + 2 * e)); mst_set(); dirty = 1; t_change = fm1_ms;
        e = 0;
    }
    if (e && anm_patch[sel].engine == ENG_DRUM) {   /* a drum track: the kits */
        anm_patch[sel].kit = (uint8_t)step_in(anm_patch[sel].kit, e, DS_NKIT);
        boot_title = 0; page = PG_PRESET; edit = 0; e = 0;
    }
    if (e) {                                    /* PRESETS: the next sound of the bank on the selected track, at once
                                                 * (stops at the bank's ends) */
        int32_t i = pre_idx[sel] == 0xFFu ? (e > 0 ? e - 1 : -1) : step_in(pre_idx[sel], e, (int32_t)ANM_NPRESET);
        if (i >= (int32_t)ANM_NPRESET) i = (int32_t)ANM_NPRESET - 1;
        if (i >= 0) {
            pre_idx[sel] = (uint8_t)i; pre_mod[sel] = 0;
            anm_patch[sel] = ANM_PRESETS[i].p;  /* (bytes: the interrupt reads each once a chunk) */
            if ((uint32_t)i >= ANM_PRESET_AMB) {   /* (from AMBIENT on: its WIDTH, DRIFT, voice, GLIDE on the track too) */
                const uint8_t *w = ANM_PRESET_TRK[(uint32_t)i - ANM_PRESET_AMB];
                anm.trk[sel].width = w[0]; anm.trk[sel].drift = w[1];
                if (w[2] != 0xFFu) { anm.trk[sel].vmode = w[2]; anm.trk[sel].glide = w[3]; }
            }
        }
        boot_title = 0; page = PG_PRESET; edit = 0;
    }
    if (rel & (1u << BTN_GLO) && glo_down) {    /* GLO let go: a tap (short, no key used) opens or closes GLOBAL */
        if (!glo_used && fm1_ms - glo_t < 400u) { page = page == PG_MIXER ? PG_FLT : page == PG_FLT ? PG_GLOBAL : page == PG_GLOBAL ? PG_STEPS : PG_MIXER; edit = 0; }
        glo_down = 0;
    }
    for (k = 0; k < 4u; k++)
        if ((e = fm1_enc_take(ENC_KNOB1 + k)) != 0) {
            static uint32_t acc_t[4], acc_n[4];  /* the knobs speed up turned fast: a turn kept up quickly takes 2, 4,
                                                 * then 6 steps a detent (slowly: one, exactly) */
            static int8_t acc_d[4];
            uint32_t dt = fm1_ms - acc_t[k];
            int8_t dir = (int8_t)(e > 0 ? 1 : -1);
            acc_n[k] = dt < 45u && dir == acc_d[k] ? acc_n[k] + (uint32_t)(e > 0 ? e : -e) : 0u;
            acc_t[k] = fm1_ms; acc_d[k] = dir;
            e *= acc_n[k] < 4u ? 1 : acc_n[k] < 9u ? 2 : acc_n[k] < 16u ? 4 : 6;
            if (sel_down && page != PG_QUICK) { quick_prev = page; page = PG_QUICK; edit = 0; }   /* (SEL held: QUICK at once) */
            if (qpick && page != PG_QUICK) quick_put(k);   /* (PICK: this one in the slot) */
            knob_turn(k, e); auto_knob(k); hot_k = k; hot_t = fm1_ms; ud_touch = fm1_ms;
        }
    auto_run();
    lfo_run();
    met_on = set.metro == MT_ON || (set.metro == MT_REC && arec);
    cpu_sample();
    batt_poll();
    midi_ch = set.ch;
    midi_poll(0); clk_out();
    fx_tempo(clk_q ? clk_q : 2646000u / (clk_tempo ? clk_tempo : 120u));   /* (the delay follows the tempo) */

    /* LEDs: PLAY on the beat, the page's button lit; in step edit the white keys show the steps */
    {
        static uint32_t beat_seen, beat_t;
        if (clk_ui_beat != beat_seen) { beat_seen = clk_ui_beat; beat_t = fm1_ms; }
        led_btn(BTN_PLAY, clk_run && fm1_ms - beat_t > 90u);
    }
    led_btn(BTN_SEQ, page == PG_SEQ || page == PG_SEQ2 || page == PG_SEQ3);
    if (page == PG_SEQ3 && !anm_seq3_mode(anm.trk[sel].mode)) page = PG_SEQ2;   /* (another track, or mode: no OVERLAP) */
    led_btn(BTN_SEL, page == PG_SCALE || page == PG_SCALE2 || page == PG_TKEY || page == PG_QUICK);
    led_btn(BTN_FX, page == PG_FX || page == PG_FX2 || page == PG_FXR || page == PG_FXD || page == PG_FXK || page == PG_FXI);
    led_btn(BTN_EDIT, page == PG_OSC || page == PG_MIX || page == PG_FILTER || page == PG_VOICE || page == PG_TUNE);
    led_btn(BTN_ENV, page == PG_AMP || page == PG_FENV);
    led_btn(BTN_HOME, page == PG_STEPS || page == PG_SETUP || page == PG_SETUP2);
    led_btn(BTN_GLO, page == PG_GLOBAL || page == PG_MIXER || page == PG_FLT || glo_down);
    led_btn(BTN_SAVE, page == PG_SAVE || page == PG_NEW);
    led_btn(BTN_LFO, page == PG_LFO || page == PG_AUTO);
    led_btn(BTN_ARP, page == PG_ARP || page == PG_EVO || page == PG_ANS || page == PG_ANS2 || (anm.trk[sel].arp && arp_note[sel]));
    led_btn(BTN_REC, rec_down && fm1_ms - rec_t >= 400u ? fm1_ms / 100u & 1u   /* (the warning: fast) */
                         : arec && (rec_mode == REC_STEP || clk_run || fm1_ms / 400u & 1u));   /* (waiting: slow) */
    for (k = 0; k < 27u; k++) {
        uint32_t w = white_index(k), on = 0, glow = 0;
        if (fx_down || pk_key != 0xFFu) {       /* the PUNCH-IN: its keys glowing, the one held lit */
            if (w < PK_N) { on = pk_want == w; glow = 1; }
        } else if (glo_down) {                  /* the mutes (keys 1-4) and the solos (5-8): lit when on */
            if (w < 4u) { on = anm.trk[w].mute; glow = 1; }
            else if (w < 8u) { on = anm.solo >> (w - 4u) & 1u; glow = 1; }
        } else if (page == PG_LFO && w < NLFO) {   /* the LFOs: the one picked lit, the ones swaying glowing */
            on = w == lfo_sel; glow = lfo[w].tgt < AT_N && lfo[w].depth;
        } else if (page == PG_AUTO && w < NLANE) {   /* the lanes: playing lit, muted glowing */
            on = lane[w].used && !lane[w].mute; glow = lane[w].used;
        } else if (page == PG_SAVE && w < NPROJ) {   /* the projects: the saved ones glow, the current one lit */
            on = w == proj_cur || w == proj_key; glow = proj_used >> w & 1u;
        } else if (page == PG_SEQ2 && w < 16u && (seq_page < seq_pages() ? seq_page : 0u) * 16u + w < anm_len(sel)) {
            uint32_t st = (seq_page < seq_pages() ? seq_page : 0u) * 16u + w;
            on = clk_run && st == anm_pl[sel].pos;
            glow = anm.trk[sel].step[st].on;
        } else if (set.keyl == KL_OFF) on = 0;
        else {                                  /* playing: the keys pressed; SCALE: its notes glow; TRACK: and the
                                                 * selected track's notes lit as they sound */
            uint32_t nt = base + k, j;
            on = keys >> k & 1u;
            if (set.keyl == KL_SCALE || set.keyl == KL_TRACK) glow = key_in_scale(nt);
            if (set.keyl == KL_DARK) glow = 1;  /* (in the dark: every key there, faintly) */
            if ((set.keyl == KL_TRACK || set.keyl == KL_DARK) && !anm.trk[sel].drum)
                for (j = 0; j < anm_pl[sel].nheld; j++) on |= anm_pl[sel].held[j] == nt;
        }
        fm1_led_key(KEY_LED(k), on);
        if (!on) fm1_led_key_glow(KEY_LED(k), glow);
    }

    if (fm1_ms - auto_chk_t > 500u && !proj_req) {   /* the autosave: has the music changed? */
        uint32_t h;
        auto_chk_t = fm1_ms;
        auto_fill(); h = auto_sum();
        ud_check(&auto_io.p, proj_hash(&auto_io.p));   /* (UNDO: the music now) */
        if (h != auto_hash && h != auto_new) { auto_new = h; auto_t = fm1_ms; auto_pending = 1; }
    }
    if (auto_pending && !vp_active && !clk_run && !keys && fm1_ms - auto_t > 2000u && !proj_req) {   /* stopped and
                                                 * silent two seconds after the last change: kept */
        auto_fill();
        if (!slot_save(AUTO_SLOT, &auto_io, sizeof auto_io)) auto_hash = auto_sum();
        auto_pending = 0; auto_new = 0;
    }
    if (dirty && !vp_active && !clk_run && fm1_ms - t_change > 2000u) {   /* save when silent and stopped */
        set_check();
        settings_save(&set, sizeof set);
        dirty = 0;
    }
    if (boot_title && fm1_ms > 3600u) { boot_title = 0; if (page == PG_SCENE) page = PG_STEPS; }
    if (page == PG_SCENE && pk_cur == PK_OFF && !(fx_down && (fx_used || fm1_ms - fx_t >= 250u))) {   /* the sunset: 15
                                                 * frames a second, the whole screen (FX held: the PUNCH-IN over it) */
        static uint32_t frame_t;
        idle_ok = 1;
        if (fm1_ms - frame_t >= (boot_title ? 33u : 66u)) {
            frame_t = fm1_ms;
            if (boot_title) scene_boot(fm1_ms, APP_NAME, "by qb");   /* (power-on: the sun rises, the name) */
            else scene_frame(set.scene, clk_tempo, clk_run, clk_ui_beat, 0,
                             fm1_ms - scene_label_t < 1200u ? SCENE_NAME[set.scene % SCENE_N] : 0);
        }
        idle_ok = 0;
        strip_drawn = vis_drawn = 1;            /* (back from it: everything drawn again) */
        scene_shown = 1;
        return;
    }
    if (scene_shown) { scene_shown = 0; lcd_fill(0, 0, 240, 240, C_BG); }   /* (no sky left between the strips) */
    if (redraw_all) { redraw_all = 0; strip_drawn = vis_drawn = 1; lcd_fill(0, 0, 240, 240, C_BG); }

    /* the screen: only what changed (the strip by its words, the picture by what it shows) */
    idle_ok = 1;
    page_knobs(kn);
    st = sig_str(2166136261u ^ page ^ (hot_k << 4) ^ ((fm1_ms - hot_t < 1500u) << 8), "");
    for (k = 0; k < 4u; k++) { if (kn[k].label) st = sig_str(st, kn[k].label); st = sig_str(st, kn[k].value); st = (st ^ (uint32_t)kn[k].bar) * 16777619u; }
    if (st != strip_drawn) { strip_drawn = st; draw_strip(kn); }
    st = (2166136261u ^ page ^ sel << 3 ^ edit << 5 ^ (uint32_t)anm.solo << 8
          ^ (uint32_t)(anm.trk[0].mute | anm.trk[1].mute << 1 | anm.trk[2].mute << 2 | anm.trk[3].mute << 3) << 12
          ^ (uint32_t)(glo_down && (glo_used || fm1_ms - glo_t >= 300u)) << 16) * 16777619u;
    st = sig_bytes(st, (const uint8_t *)&anm_patch[sel], sizeof anm_patch[sel]);
    st = (st ^ anm.trk[sel].vmode ^ (uint32_t)anm.trk[sel].glide << 4 ^ (uint32_t)anm.trk[sel].width << 12 ^ (uint32_t)anm.trk[sel].drift << 20 ^ (uint32_t)(uint8_t)anm.trk[sel].dshift << 26 ^ (uint32_t)anm.trk[sel].mode << 9) * 16777619u;
    st = sig_bytes(st, pre_idx, ANM_TRACKS); st = sig_bytes(st, pre_mod, ANM_TRACKS);
    st = sig_bytes(st, vp_ins[sel], INS_N); st = (st ^ vp_tres[sel] ^ (uint32_t)vp_mflt << 8 ^ (uint32_t)vp_mreso << 16) * 16777619u;   /* (INSERT,
                                                 * the FILTERS) */
    st = (st ^ (rec_down && fm1_ms - rec_t >= 400u ? (fm1_ms - rec_t) / 40u + 1u : 0u) ^ (uint32_t)(fm1_ms - rec_clr_t < 1200u) << 20 ^ rec_cleared << 21) * 16777619u;
    if (page == PG_SEQ && anm.trk[sel].mode == ANM_MODE_BALLS)
        st = (st ^ (uint32_t)anm_pl[sel].bx[0] ^ (uint32_t)anm_pl[sel].by[1] << 7 ^ (uint32_t)anm_pl[sel].bx[2] << 13 ^ anm_pl[sel].b_hit << 28 ^ anm_pl[sel].pos << 3) * 16777619u;
    if (page == PG_ARP || page == PG_EVO || page == PG_ANS || (page == PG_SEQ && anm.trk[sel].mode == ANM_MODE_ANSWER)) {
        uint32_t j;
        st = (st ^ arp_note[sel] ^ arp_nk[sel] << 8 ^ seed_b.n << 12 ^ anm_pl[sel].ans_n << 17 ^ anm_pl[sel].ans_round << 22 ^ (uint32_t)anm_pl[sel].ans_keys << 26) * 16777619u;
        for (j = 0; j < arp_nk[sel]; j++) st = (st ^ arp_keys[sel][j]) * 16777619u;
        st = sig_bytes(st, (const uint8_t *)&anm.trk[sel], sizeof anm.trk[sel]);
        if (clk_run) st = (st ^ clk_tick / 6u) * 16777619u;
        st = sig_bytes(st, (const uint8_t *)anm_pl[sel].ans_pos, sizeof anm_pl[sel].ans_pos);
    }
    if (page == PG_REC) {
        st = (st ^ rec_mode ^ rec_cur << 2 ^ rec_gate << 8 ^ anm_pl[sel].pos << 12 ^ clk_run << 20 ^ (fm1_ms / 300u & 1u) << 21) * 16777619u;
        st = sig_bytes(st, (const uint8_t *)&anm.trk[sel], sizeof anm.trk[sel]);
    }
    if (page == PG_SAVE)
        st = (st ^ proj_used ^ proj_cur << 8 ^ (proj_key < NPROJ && !proj_key_done ? (fm1_ms - proj_key_t) / 40u + 1u : 0u) << 12
              ^ (uint32_t)(fm1_ms - proj_msg_t < 1500u) << 24) * 16777619u;
    if (page == PG_NEW) st = (st ^ tpl_sel ^ 0x5EEDu) * 16777619u;
    if (page == PG_QUICK) {                     /* (each slot's value, as its page writes it) */
        uint32_t q;
        for (q = 0; q < 4u; q++) {
            knob_t kq;
            kq.label = 0; kq.value[0] = 0; kq.bar = -1;
            quick_knob(q, &kq);
            st = sig_bytes(st, (const uint8_t *)kq.value, sizeof kq.value);
            st = (st ^ (uint32_t)kq.bar ^ qpick << 20 ^ qslot << 22) * 16777619u;
        }
    }
    st = (st ^ hold_lock << 3) * 16777619u;
    if (page == PG_TUNE) st = (st ^ vp_pitch[sel] << 4 ^ sel) * 16777619u;
    if (page == PG_MIXER || page == PG_QUICK) {
        st = sig_bytes(st, vp_level, sizeof vp_level);
        st = (st ^ set.rsv[0] ^ (uint32_t)set.tempo << 8 ^ (uint32_t)set.sync << 16 ^ anm.solo << 20 ^ (clk_ui_beat & 1u) << 28) * 16777619u;
        st = (st ^ anm.trk[0].mute ^ anm.trk[1].mute << 1 ^ anm.trk[2].mute << 2 ^ anm.trk[3].mute << 3 ^ anm.root << 4 ^ anm.scale << 8) * 16777619u;
    }
    if (page == PG_GLOBAL) { st = (st ^ set.ch ^ (uint32_t)set.metro << 6 ^ (uint32_t)set.sync << 5 ^ cpu_hi << 8 ^ show_voices << 16) * 16777619u; }
    if (page == PG_LFO) {
        st = sig_bytes(st, (const uint8_t *)lfo, sizeof lfo);
        st = (st ^ lfo_sel ^ (lfo_ph[lfo_sel % NLFO] >> 26) << 4) * 16777619u;
        for (k = 0; k < NLFO; k++) st = (st ^ (uint32_t)(lfo_out[k] >> 12)) * 16777619u;
    }
    if (page == PG_AUTO) {
        st = sig_bytes(st, (const uint8_t *)lane, sizeof lane);
        st = (st ^ lane_sel ^ clk_run << 4 ^ (uint32_t)(fm1_ms - lane_full_t < 1500u) << 5) * 16777619u;
        for (k = 0; k < ANM_TRACKS; k++) st = (st ^ anm_pl[k].pos) * 16777619u;
    }
    st = (st ^ arec << 30 ^ (toast && fm1_ms - toast_t < 2500u) << 29) * 16777619u;
    if (page == PG_ANS2 || page == PG_SEQ3) st = (st ^ anm.trk[sel].adrop << 3 ^ (uint32_t)(uint8_t)anm.trk[sel].aoff << 11 ^ (uint32_t)anm.trk[sel].adel << 19 ^ anm.trk[sel].mode << 27) * 16777619u;
    if (page == PG_SEQ3) st = (st ^ anm.trk[sel].ovl ^ (uint32_t)anm.trk[sel].ohold << 8 ^ (uint32_t)anm_pl[sel].ov_n << 16 ^ (uint32_t)anm.trk[sel].rootp << 24) * 16777619u;
    if (page == PG_SEQ3) st = (st ^ anm.trk[sel].reg) * 16777619u;   /* (SEED) */
    if (page == PG_SETUP2) st = (st ^ set.keyl ^ (uint32_t)set.btnl << 4 ^ (uint32_t)anm.scale << 8 ^ (uint32_t)anm.root << 12) * 16777619u;
    st = (st ^ fx_down ^ (fx_used || fm1_ms - fx_t >= 250u) << 1 ^ pk_cur << 2 ^ pk_want << 10 ^ (pk_prog >> 3) << 18) * 16777619u;
    if (page == PG_FX2 && (fxp.tape || fxp.age)) st = (st ^ fm1_ms / 64u) * 16777619u;   /* (the tape turning) */
    if (page == PG_FXI) st = (st ^ sel ^ (uint32_t)(vp_ins_gr[sel] >> 7) << 4) * 16777619u;   /* (COMP's squeeze, live) */
    if (page == PG_FXK) st = (st ^ (uint32_t)fxp.duck ^ (uint32_t)fxp.dsrc << 8 ^ (uint32_t)fxp.drel << 9 ^ (clk_run ? (clk_tick / 2u) : 0u) << 16) * 16777619u;
    if (page == PG_FX || page == PG_FX2 || page == PG_FXR || page == PG_FXD) { st = sig_bytes(st, &vp_send[0][0], sizeof vp_send); st = sig_bytes(st, (const uint8_t *)&fxp, sizeof fxp); }
    if (page == PG_SEQ || page == PG_SEQ2 || page == PG_SEQ3 || page == PG_SCALE || page == PG_SCALE2 || page == PG_TKEY) {
        st = (st ^ anm.trk[sel].chrdv << 8 ^ anm.trk[sel].voicv << 16 ^ anm_pl[sel].chord << 24 ^ sel << 28) * 16777619u;
        st = (st ^ anm_pl[sel].pos ^ clk_run << 5 ^ anm.root << 8 ^ anm.scale << 12) * 16777619u;
        st = sig_bytes(st, (const uint8_t *)&anm.trk[sel], sizeof anm.trk[sel]);
        st = sig_bytes(st, anm_pl[sel].gen_on, ANM_STEPS);
        st = sig_bytes(st, (const uint8_t *)anm_pl[sel].gen_deg, ANM_STEPS);
    }
    if (page == PG_STEPS) {
        st = sig_bytes(st, vp_level, ANM_TRACKS);
        for (k = 0; k < ANM_TRACKS; k++) { st = sig_bytes(st, anm_pl[k].gen_on, ANM_STEPS); st = sig_bytes(st, (const uint8_t *)anm_pl[k].gen_deg, ANM_STEPS); st = (st ^ anm.trk[k].mode) * 16777619u; }
        st = (st ^ (anm_pl[0].pos | anm_pl[1].pos << 4 | anm_pl[2].pos << 8 | anm_pl[3].pos << 12 | clk_run << 16)) * 16777619u;
        st = (st ^ (clock_bpm10() | anm.root << 12 | anm.scale << 16)) * 16777619u;
        for (k = 0; k < ANM_TRACKS; k++) { uint32_t i; for (i = 0; i < ANM_STEPS; i++) st = (st ^ anm.trk[k].step[i].on) * 16777619u; }
        st = (st ^ (clk_run ? (clk_tick ? clk_tick - 1u : 0u) / 24u : 0u)) * 16777619u;   /* (the bar and beat) */
        st = (st ^ (uint32_t)batt_pct << 8 ^ (batt_usb() ? fm1_ms / 500u % 3u + 1u : 0u) << 16
              ^ (batt_pct >= 0 && batt_pct < 15 ? fm1_ms / 500u & 1u : 0u) << 20) * 16777619u;
    }
    if (st != vis_drawn) { vis_drawn = st; draw_visual(); }
    idle_ok = 0;

}

static void app_main(void)
{
    app_init();
    for (;;)
        app_step();
}
