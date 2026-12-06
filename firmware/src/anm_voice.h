/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia: the voice pool, and a first engine (CHIP) to hear the brain with.
 *
 * One pool of ANM_NV voices, allocated once, shared by the four tracks. A track takes as many as it plays; a mono
 * track (the default) always reuses its own. When the pool is full the oldest voice is taken (its note ends there):
 * never a crackle, never more work than ANM_NV voices. The worst case is known: ANM_NV voices of the dearest engine.
 *
 * Everything here runs in the audio interrupt (the sequencer ticks there too). The main loop (the keys) does not
 * touch the voices: it posts events with vp_post(), and the interrupt takes them at the start of its next block.
 *
 * CHIP: a pulse (50 %, 25 %), a noise (LFSR) or a 4-bit triangle, the wave per track for now (the SOUND page comes
 * later). Envelope: a short attack, a decay to the sustain while the gate is held, a release. Integers only. */
#pragma once
#include <stdint.h>

#define ANM_NV 8u                               /* the pool: voices for all tracks together */
#define VP_CHUNK 16u                            /* envelopes move once per 16 frames */

enum { WAVE_PULSE50, WAVE_PULSE25, WAVE_NOISE, WAVE_TRI4 };

typedef struct {
    uint32_t ph, inc, lfsr, age;
    int32_t amp, peak, sus;                     /* Q15 levels */
    uint8_t track, note, gate, wave;
} anm_voice_t;

static anm_voice_t vp[ANM_NV];
static uint32_t vp_ages;
static uint8_t vp_poly[ANM_TRACKS];             /* the sequencer: 1 the track plays chords (CHORD), 0 mono; the keyboard
                                                 * always plays chords */
static uint8_t vp_wave[ANM_TRACKS] = {WAVE_PULSE50, WAVE_PULSE25, WAVE_NOISE, WAVE_TRI4};
static volatile uint32_t vp_active;
static uint32_t vp_frames;                      /* frames rendered since power-on (the tests time the notes by it) */             /* voices sounding after the last block (the screen shows it) */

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
    vp[pick].track = (uint8_t)t;
    vp[pick].note = (uint8_t)note;
    vp[pick].wave = vp_wave[t % ANM_TRACKS];
    vp[pick].inc = VP_INC_C9[note % 12u] >> (10u - note / 12u);
    vp[pick].peak = (int32_t)vel * 40;          /* 127 -> 5080: eight loud voices still fit under full scale */
    vp[pick].sus = vp[pick].peak / 2;
    vp[pick].age = ++vp_ages;
    if (!vp[pick].lfsr) vp[pick].lfsr = 0xACE1u + pick;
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

static int32_t vp_wave_at(anm_voice_t *v)
{
    uint32_t ph = v->ph, before = ph;
    v->ph = ph += v->inc;
    switch (v->wave) {
    case WAVE_PULSE25: return ph < 0x40000000u ? 32767 : -32767;
    case WAVE_NOISE:
        if (ph < before)                        /* a wrap: one LFSR step (the note sets how often) */
            v->lfsr = (v->lfsr >> 1) ^ (-(v->lfsr & 1u) & 0xB400u);
        return v->lfsr & 1u ? 32767 : -32767;
    case WAVE_TRI4: {
        uint32_t s = ph >> 27;                  /* 0..31 */
        s = s < 16u ? s : 31u - s;              /* 0..15..0: 16 steps, the NES's grain */
        return (int32_t)s * 4369 - 32767;
    }
    default: return ph < 0x80000000u ? 32767 : -32767;
    }
}

static void vp_render(int32_t *out, uint32_t n)
{
    uint32_t v, i, c, active = 0;
    for (v = 0; v < ANM_NV; v++) {
        anm_voice_t *x = &vp[v];
        if (!x->gate && !x->amp)
            continue;                           /* silent: costs nothing */
        active++;
        for (i = 0; i < n; i += VP_CHUNK) {
            int32_t a;
            if (x->gate) {                      /* attack ~1.5 ms, then decay towards the sustain */
                if (x->peak) { x->amp += x->peak >> 2; if (x->amp >= x->peak) { x->amp = x->peak; x->peak = 0; } }
                else x->amp += (x->sus - x->amp) >> 5;
            } else {                            /* release ~25 ms */
                x->amp -= (x->amp >> 6) + 1;
                if (x->amp < 16) { x->amp = 0; break; }
            }
            a = x->amp;
            for (c = 0; c < VP_CHUNK && i + c < n; c++) {
                int32_t s = (vp_wave_at(x) * a) >> 15;
                out[2u * (i + c)] += s;
                out[2u * (i + c) + 1u] += s;
            }
        }
    }
    vp_active = active;
    vp_frames += n;
}
