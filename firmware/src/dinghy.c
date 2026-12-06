/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia: a light generative firmware for the M-VAVE FM-1, built on Dinghy (zvenson), itself on Felucca (Leo
 * Kuroshita, Hügelton Instruments) and SLOOP (isod89). The platform below (platform.c, the kit_*.h) is Dinghy's,
 * unchanged; Anemoia is this file, anm_core.h (the brain) and anm_voice.h (the voices).
 *
 *   PLAY       starts / stops the four tracks (our tempo; a MIDI clock coming in leads)
 *   SELECT     turned: the track (T1..T4)
 *   SEQ        step edit on / off: the 16 white keys are the selected track's steps (tap = on / off)
 *   EDIT       the SOUND page of the selected track (again: back to the steps): ALGORITHM the sound (SUB SAW, SUB
 *              PULSE, CHIP SQUARE / PULSE / NOISE / TRI), KNOB 1 cutoff, 2 resonance, 3 envelope, 4 decay
 *   keys       otherwise play the selected track's sound (polyphonic), and go out over USB-MIDI
 *   OCT- OCT+  the keyboard's octave
 *   KNOB 1     tempo      KNOB 2  scale      KNOB 3  root      (on the steps page; turned: heard at once, nothing
 *              to confirm)
 *   MASTER     the volume
 *   MIDI in    notes play the selected track; a MIDI clock runs the transport
 *
 * The rules of the chip (docs/RULES.md): integers only, no float, no 64-bit division. */
#include <stdint.h>
static void app_idle(void);
static void clock_rt(uint32_t st);
#define LCD_IDLE app_idle                       /* while the screen's DMA runs: MIDI in (platform.c) */
#define MIDI_RT_HOOK(st) clock_rt(st)           /* clock and transport as they arrive: kit_clock.h */
#define LCD_MIRROR 1                            /* what is painted also goes to FM-1 Mirror: kit_mirror.h */
#define CV_MAX (240u * 160u)                    /* the step grid in one canvas */
#define APP_NAME "ANEMOIA"
#include "platform.c"

/* ---- the brain and the voices: the sequencer's notes go straight to the pool (both in the audio ISR) */
#define ANM_TRACKS 4u
static void vp_note_on_mono(uint32_t t, uint32_t note, uint32_t vel);
static void vp_note_off(uint32_t t, uint32_t note);
#define ANM_NOTE_ON(t, note, vel) vp_note_on_mono((t), (note), (vel))
#define ANM_NOTE_OFF(t, note) vp_note_off((t), (note))
#include "anm_core.h"
#include "anm_voice.h"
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
static void app_tick(uint32_t tick, uint32_t ofs)
{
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
#include "kit_backup.h"                         /* the backup page: settings, blobs, slots to a file and back */

static uint32_t was_running;
static volatile uint32_t audio_us;              /* the last block's render time, microseconds (the screen shows it) */

#ifdef DINGHY_HOST                              /* (the host has no tick counter: DINGHY_PERF=1 measures there) */
#define AUDIO_T0() 0u
#define AUDIO_US(t0) ((void)(t0), 0u)
#else
#define AUDIO_T0() fm1_ticks()
#define AUDIO_US(t0) ((fm1_ticks() - (t0)) / FM1_TICKS_PER_US)
#endif

static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t t0 = AUDIO_T0();
    int32_t vol;
    uint32_t i;
    uint32_t at = 0, q;
    vp_drain();                                 /* the keys and MIDI since the last block */
    tickq_n = 0;
    clock_audio(n);                             /* the transport: the ticks of this block, with their frames */
    if (was_running && !clk_run) anm_stop();    /* stopped: the held notes end */
    was_running = clk_run;
    for (q = 0; q < tickq_n; q++) {             /* render up to each tick, then let it play its steps */
        uint32_t ofs = tickq_ofs[q] < n ? tickq_ofs[q] : n;
        if (ofs > at) { vp_render(out + 2u * at, ofs - at); at = ofs; }
        anm_tick(tickq_t[q]);
    }
    if (at < n) vp_render(out + 2u * at, n - at);
    vol = midi_vol_q15();
    if (vol < 32767)
        for (i = 0; i < 2u * n; i++) out[i] = (out[i] * vol) >> 15;
    audio_us = AUDIO_US(t0);
}

/* ---- what survives a power-off (the song is not saved yet: next step) */
#define SET_VER 1u
static struct { uint8_t ver, oct, ch, tempo, root, scale, pad[2]; } set = {SET_VER, 0, 0, 120, 9, 1, {0, 0}};

static void set_check(void)
{
    if ((int8_t)set.oct < -2 || (int8_t)set.oct > 2) set.oct = 0;
    if (set.ch > 16u) set.ch = 0;
    if (set.tempo < 40u || set.tempo > 240u) set.tempo = 120;
    if (set.root > 11u) set.root = 9;
    if (set.scale >= ANM_NSCALE) set.scale = ANM_SCALE_MINOR;
}

/* ---- the screen: a header (tempo, scale, CPU), the four tracks' steps, a line saying what the keys do */
#define C_ACC RGB(180, 140, 255)                /* lilac */
#define C_EDIT RGB(60, 48, 90)
#define C_OFF RGB(90, 90, 90)
#define C_TXT RGB(200, 200, 200)
#define C_GRID RGB(40, 40, 40)
#define KEY0 53u                                /* key 0 = F3 */
static int black(uint32_t note) { return (0x54Au >> (note % 12u)) & 1u; }
static const char *const NOTE_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const uint32_t TRACK_COL[4] = {RGB(255, 150, 90), RGB(180, 140, 255), RGB(110, 210, 200), RGB(240, 210, 110)};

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

static void draw_header(void)
{
    char s[40], *p = s;
    p = put_u(p, clock_bpm10() / 10u);
    p = put(p, " BPM  ");
    p = put(p, NOTE_NAME[anm.root % 12u]);
    p = put(p, " ");
    put(p, ANM_SCALE_NAME[anm.scale % ANM_NSCALE]);
    draw_text_box(0, 4, 240, &FONT_S, s, clk_run ? C_TXT : C_OFF, 1);
}

static void draw_cpu(void)                      /* the audio budget: 5.8 ms a block */
{
    char s[40], *p = put(s, "VOICES ");
    p = put_u(p, vp_active);
    p = put(p, "/8  CPU ");
    p = put_u(p, audio_us * 100u / 5805u);
    put(p, "%");
    draw_text_box(0, 26, 240, &FONT_S, s, C_OFF, 1);
}

#define GRID_Y 50
static void draw_grid(uint32_t edit)
{
    uint32_t t, i;
    cv_begin(240, 160, C_BLACK);
    for (t = 0; t < ANM_TRACKS; t++) {
        const anm_track_t *k = &anm.trk[t];
        int32_t y = (int32_t)t * 40 + 8;
        uint32_t len = k->len ? k->len : 1u, pos = anm_pl[t].pos;
        char lab[3] = {'T', (char)('1' + t), 0};
        if (t == sel) cv_rect(0, y - 6, 240, 36, edit ? C_EDIT : RGB(28, 28, 28));
        cv_text(6, y + 2, &FONT_S, lab, t == sel ? C_WHITE : C_OFF);
        for (i = 0; i < ANM_STEPS; i++) {
            int32_t x = 30 + (int32_t)i * 13;
            uint32_t col;
            if (i >= len) continue;             /* past the loop: nothing */
            col = k->step[i].on ? TRACK_COL[t] : C_GRID;
            if (clk_run && i == pos) col = k->step[i].on ? C_WHITE : C_OFF;
            cv_rect(x, y + (i % 4u ? 4 : 0), 11, i % 4u ? 16 : 24, col);   /* (the beats taller) */
        }
    }
    cv_blit(0, GRID_Y);
}

static void draw_hint(uint32_t edit, int32_t oct)
{
    char s[40], *p;
    if (edit) { p = put(s, "EDIT T"); p = put_u(p, sel + 1u); put(p, ": WHITE KEYS = STEPS"); }
    else { p = put(s, "KEYS PLAY T"); p = put_u(p, sel + 1u); p = put(p, "  OCT "); *p++ = oct < 0 ? '-' : '+'; *p++ = (char)('0' + (oct < 0 ? -oct : oct)); *p = 0; }
    draw_text_box(0, 216, 240, &FONT_S, s, edit ? C_ACC : C_OFF, 1);
}

/* ---- the SOUND page: what ALGORITHM picks, and the four knobs as bars */
static const struct { uint8_t engine, wave; const char *name; } SOUND[] = {
    {ENG_SUB, SUBW_SAW, "SUB SAW"}, {ENG_SUB, SUBW_PULSE, "SUB PULSE"}, {ENG_CHIP, WAVE_PULSE50, "CHIP SQUARE"},
    {ENG_CHIP, WAVE_PULSE25, "CHIP PULSE"}, {ENG_CHIP, WAVE_NOISE, "CHIP NOISE"}, {ENG_CHIP, WAVE_TRI4, "CHIP TRI"}};
#define NSOUND (sizeof SOUND / sizeof SOUND[0])
static uint32_t sound_of(const anm_patch_t *p)
{
    uint32_t i;
    for (i = 0; i < NSOUND; i++) if (SOUND[i].engine == p->engine && SOUND[i].wave == p->wave) return i;
    return 0;
}
static uint32_t patch_sig(const anm_patch_t *p)  /* (a cheap fingerprint: redraw when it moves) */
{
    return p->engine | p->wave << 2 | (uint32_t)p->cutoff << 5 | (uint32_t)p->reso << 12 | (uint32_t)p->envamt << 19
         | ((uint32_t)p->fdecay << 26 ^ (uint32_t)p->fdecay >> 6);
}
static void draw_sound(void)
{
    static const char *const LAB[4] = {"CUTOFF", "RESO", "ENV", "DECAY"};
    const anm_patch_t *p = &anm_patch[sel];
    uint32_t v[4] = {p->cutoff, p->reso, p->envamt, p->fdecay}, i, sub = p->engine == ENG_SUB;
    char s[24], *q;
    cv_begin(240, 160, C_BLACK);
    q = put(s, "T"); q = put_u(q, sel + 1u); put(q, " SOUND");
    cv_text(8, 4, &FONT_S, s, TRACK_COL[sel]);
    cv_text(8, 26, &FONT_S, SOUND[sound_of(p)].name, C_WHITE);
    cv_text(150, 26, &FONT_S, "< ALGO >", C_OFF);
    for (i = 0; i < 4u; i++) {
        int32_t y = 56 + (int32_t)i * 26;
        uint32_t live = sub || i == 3u;         /* (CHIP has no filter: only DECAY acts) */
        cv_text(8, y, &FONT_S, LAB[i], live ? C_TXT : C_GRID);
        cv_rect(80, y + 3, 127, 10, C_GRID);
        if (live) cv_rect(80, y + 3, (int32_t)v[i], 10, TRACK_COL[sel]);
        put_u(s, v[i]);
        cv_text(212, y, &FONT_S, live ? s : "-", live ? C_TXT : C_GRID);
    }
    cv_blit(0, GRID_Y);
}

static int32_t knob(uint8_t *f, int32_t e)      /* a 0..127 field turned by e detents (2 a detent: 64 for the range) */
{
    int32_t c = (int32_t)*f + 2 * e;
    *f = (uint8_t)(c < 0 ? 0 : c > 127 ? 127 : c);
    return 1;
}

/* ---- MIDI in while the screen draws */
static uint32_t idle_ok;
static void app_idle(void)
{
    if (idle_ok) midi_poll(1);
}

static uint32_t white_index(uint32_t k)         /* key 0..26 -> white key 0..15, or 99 for a black key */
{
    uint32_t i, w = 0;
    if (black(KEY0 + k)) return 99u;
    for (i = 0; i < k; i++) if (!black(KEY0 + i)) w++;
    return w;
}

/* the main loop, one pass at a time: app_main on the FM-1 and the host, the browser calls app_step itself (web/) */
static uint32_t prev, dirty, t_change, edit, page, sound_drawn = ~0u;   /* page: 0 the steps, 1 SOUND */
static uint32_t grid_drawn = ~0u, head_drawn = ~0u, cpu_drawn = ~0u, hint_drawn = ~0u, cpu_t;
static uint8_t held[27];

static void app_init(void)
{
    if (settings_load(&set, sizeof set) || set.ver != SET_VER) set.ver = SET_VER;
    set_check();
    anm_init();
    anm.root = set.root; anm.scale = set.scale;
    midi_ch = set.ch;
    clk_tempo = set.tempo;
    lcd_fill(0, 0, 240, 240, C_BLACK);
}

static void app_step(void)
{
    uint32_t k;
    {
        uint32_t keys, down, up, rel, b, st, chg = 0;
        int32_t oct = (int8_t)set.oct, e;
        uint32_t base = (uint32_t)((int32_t)KEY0 + 12 * oct);
        if (mirror_poll()) grid_drawn = head_drawn = cpu_drawn = hint_drawn = ~0u;
        if (backup_poll()) { platform_poll(); return; }
        platform_poll();
        clock_poll();

        /* the keys: steps in EDIT, notes otherwise (a key always ends the note it started) */
        keys = fm1_in.notes;
        down = keys & ~prev;
        up = prev & ~keys;
        prev = keys;
        for (k = 0; k < 27u; k++) {
            if (down >> k & 1u) {
                if (edit) {
                    uint32_t w = white_index(k);
                    if (w < ANM_STEPS) {
                        anm_step_t *s = &anm.trk[sel].step[w];
                        if (s->on) s->on = 0;
                        else anm_set_step(sel, w, s->deg, s->vel ? s->vel : 100u, s->gate ? s->gate : 4u);
                    }
                    held[k] = 0;
                } else { held[k] = (uint8_t)(base + k); key_note(1, held[k], 100); }
            }
            if (up >> k & 1u && held[k]) { key_note(0, held[k], 0); held[k] = 0; }
        }

        b = fm1_input_edges(&rel);
        if (b & (1u << BTN_PLAY)) clock_toggle();
        if (b & (1u << BTN_SEQ)) { if (page) page = 0, edit = 1; else edit ^= 1u; grid_drawn = ~0u; }
        if (b & (1u << BTN_EDIT)) { page ^= 1u; edit = 0; grid_drawn = sound_drawn = ~0u; }
        if (b & (1u << BTN_OCT_DOWN) && oct > -2) { set.oct = (uint8_t)(oct - 1); chg = 1; }
        if (b & (1u << BTN_OCT_UP) && oct < 2) { set.oct = (uint8_t)(oct + 1); chg = 1; }
        if ((e = fm1_enc_take(ENC_SELECT)) != 0) sel = (sel + (uint32_t)(e % 4 + 4)) % 4u;
        if (page == 1u) {                       /* SOUND: the selected track's patch, heard at once */
            anm_patch_t *p = &anm_patch[sel];
            if ((e = fm1_enc_take(ENC_ALGORITHM)) != 0) {
                uint32_t i = (sound_of(p) + (uint32_t)(e % (int32_t)NSOUND + (int32_t)NSOUND)) % NSOUND;
                p->wave = SOUND[i].wave; p->engine = SOUND[i].engine;   /* (the wave first: the ISR reads both) */
            }
            if ((e = fm1_enc_take(ENC_KNOB1)) != 0) knob(&p->cutoff, e);
            if ((e = fm1_enc_take(ENC_KNOB2)) != 0) knob(&p->reso, e);
            if ((e = fm1_enc_take(ENC_KNOB3)) != 0) knob(&p->envamt, e);
            if ((e = fm1_enc_take(ENC_KNOB4)) != 0) { knob(&p->fdecay, e); p->decay = p->fdecay; }   /* (one DECAY: both) */
        } else {
            if ((e = fm1_enc_take(ENC_KNOB1)) != 0) {
                int32_t c = (int32_t)set.tempo + e;
                set.tempo = (uint8_t)(c < 40 ? 40 : c > 240 ? 240 : c); clk_tempo = set.tempo; chg = 1;
            }
            if ((e = fm1_enc_take(ENC_KNOB2)) != 0) {   /* the scale: heard on the next step */
                set.scale = (uint8_t)(((int32_t)set.scale + e % (int32_t)ANM_NSCALE + (int32_t)ANM_NSCALE) % (int32_t)ANM_NSCALE);
                anm.scale = set.scale; chg = 1;
            }
            if ((e = fm1_enc_take(ENC_KNOB3)) != 0) {
                set.root = (uint8_t)(((int32_t)set.root + e % 12 + 12) % 12); anm.root = set.root; chg = 1;
            }
        }
        if (chg) { dirty = 1; t_change = fm1_ms; }
        midi_ch = set.ch;
        midi_poll(0);

        /* LEDs: PLAY on the beat, SEQ in EDIT; in EDIT the white keys show the steps (the playhead bright) */
        {
            static uint32_t beat_seen, beat_t;
            if (clk_ui_beat != beat_seen) { beat_seen = clk_ui_beat; beat_t = fm1_ms; }
            fm1_led_key(BTN_PLAY, clk_run && fm1_ms - beat_t > 90u);
        }
        fm1_led_key(BTN_SEQ, edit);
        for (k = 0; k < 27u; k++) {
            uint32_t w = white_index(k), on = 0, glow = 0;
            if (edit && w < ANM_STEPS && w < anm.trk[sel].len) {
                on = clk_run && w == anm_pl[sel].pos;
                glow = anm.trk[sel].step[w].on;
            } else if (!edit) on = keys >> k & 1u;
            fm1_led_key(KEY_LED(k), on);
            if (!on) fm1_led_key_glow(KEY_LED(k), glow);
        }

        /* the screen: only what changed */
        idle_ok = 1;
        st = anm_pl[0].pos | anm_pl[1].pos << 4 | anm_pl[2].pos << 8 | anm_pl[3].pos << 12 | sel << 16 | edit << 18
           | clk_run << 19;
        for (k = 0; k < ANM_TRACKS; k++) {      /* (the steps themselves: a cheap sum of what is on) */
            uint32_t i;
            for (i = 0; i < ANM_STEPS; i++) st += (uint32_t)anm.trk[k].step[i].on << ((i + 5u * k) % 12u + 20u);
        }
        if (page == 1u) {
            if ((st = patch_sig(&anm_patch[sel]) ^ sel << 30) != sound_drawn) { sound_drawn = st; draw_sound(); }
        } else if (st != grid_drawn) { grid_drawn = st; draw_grid(edit); }
        if ((st = clock_bpm10() | anm.root << 12 | anm.scale << 16 | clk_run << 20) != head_drawn) { head_drawn = st; draw_header(); }
        if (fm1_ms - cpu_t > 250u && (st = vp_active | audio_us << 4) != cpu_drawn) { cpu_t = fm1_ms; cpu_drawn = st; draw_cpu(); }
        if ((st = edit | sel << 1 | (uint32_t)(oct + 2) << 3 | page << 6) != hint_drawn) { hint_drawn = st; draw_hint(edit, oct); }
        idle_ok = 0;

        if (dirty && !vp_active && !clk_run && fm1_ms - t_change > 2000u) {   /* save when silent and stopped */
            set_check();
            settings_save(&set, sizeof set);
            dirty = 0;
        }
    }
}

static void app_main(void)
{
    app_init();
    for (;;)
        app_step();
}
