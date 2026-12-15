/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia's voices on their own (firmware/src/anm_voice.h): the SUB engine stays bounded at every cutoff and
 * resonance, its filter really filters, a release ends, the pool steals the oldest. And the worst case's cost:
 *   cc -O2 -Wall -Ifirmware/src -o build/host/voice_test tests/voice_test.c && build/host/voice_test
 *   valgrind --tool=callgrind --toggle-collect=bench build/host/voice_test bench   (instructions: see below) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define ANM_NOTE_ON(t, note, vel) ((void)(t), (void)(note), (void)(vel))
#define ANM_NOTE_OFF(t, note) ((void)(t), (void)(note))
#include "anm_core.h"                           /* (the drums' notes) */
#include "anm_voice.h"
#include "anm_fx.h"
#include "anm_presets.h"
static void unused(void) { (void)vp_poly; (void)unused; }

static uint32_t errors;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL " __VA_ARGS__); printf("\n"); errors++; } } while (0)
static int32_t buf[2 * 256];

static void render(uint32_t blocks, int32_t *peak, double *rms)
{
    uint32_t b, i;
    double sum = 0;
    *peak = 0;
    for (b = 0; b < blocks; b++) {
        memset(buf, 0, sizeof buf);
        vp_render(buf, 256);
        for (i = 0; i < 512; i += 2) {
            int32_t v = buf[i] < 0 ? -buf[i] : buf[i];
            if (v > *peak) *peak = v;
            sum += (double)buf[i] * buf[i];
        }
    }
    *rms = blocks ? __builtin_sqrt(sum / (blocks * 256.0)) : 0;
}

/* the dearest case: 8 SUB voices, pulse + sub + noise, resonant, held */
__attribute__((noinline)) void bench(uint32_t blocks)
{
    uint32_t b;
    for (b = 0; b < blocks; b++) { memset(buf, 0, sizeof buf); vp_render(buf, 256); fx_tape(buf, 256); }
}

int main(int argc, char **argv)
{
    int32_t peak;
    double rms, lo, hi;
    uint32_t c, r, v;
    anm_patch_t *p = &anm_patch[0];

    if (getenv("WIDE")) {                       /* (WIDTH, DRIFT on every track; the delay WIDE; TAPE, AGE) */
        for (v = 0; v < 4; v++) { anm.trk[v].width = 127; anm.trk[v].drift = 127; }
        fxp.dwide = 127; fxp.tape = 127; fxp.age = 127;
    } else { fxp.tape = 0; fxp.age = 0; fxp.dwide = 0; }
    if (argc > 1 && !strcmp(argv[1], "benchfm")) {   /* every voice FM, held, all four effects at work */
        for (v = 0; v < 4; v++) { anm_patch[v] = ANM_PRESETS[14].p; anm_patch[v].fmidx = 127; anm_patch[v].fmfb = 127; anm_patch[v].fmalg = 0; anm_patch[v].s = 127;
            vp_send[v][0] = vp_send[v][1] = vp_send[v][2] = vp_send[v][3] = 60; }
        for (v = 0; v < ANM_NV; v++) vp_note_on(v % 4u, 36u + 7u * v, 120, 1);
        bench(1000);
        printf("benchfm: %u FM voices, 256000 frames\n", ANM_NV);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "benchdrum")) {   /* 8 drum hits sounding at once, again and again (808 and
                                                   ACOUSTIC), all four effects at work */
        uint32_t b, l;
        for (v = 0; v < 4; v++) { anm_patch[v].engine = ENG_DRUM; vp_drum_open(&anm_patch[v]); anm_patch[v].kit = (uint8_t)(v == 3 ? 2 : v & 1); vp_send[v][0] = vp_send[v][1] = vp_send[v][2] = vp_send[v][3] = 60; }
        for (b = 0; b < 1000; b++) {
            if (b % 12u == 0u) for (l = 0; l < ANM_NV; l++) vp_note_on(l % 4u, ANM_DRUM_NOTE[(l * 5u + b / 12u) % 16u], 120, 1);
            bench(1);
        }
        printf("benchdrum: 8 drum voices, 256000 frames\n");
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "bench")) {
        for (v = 0; v < 4; v++) { anm_patch[v] = anm_patch[0]; anm_patch[v].engine = ENG_SUB; anm_patch[v].swave = SUBW_PULSE; anm_patch[v].sub = 100; anm_patch[v].noise = 30; anm_patch[v].s = 127; anm_patch[v].fs = 127; }
        for (v = 0; v < 4; v++) { vp_send[v][0] = vp_send[v][1] = vp_send[v][2] = vp_send[v][3] = 60; }   /* (all four effects at work) */
        for (v = 0; v < ANM_NV; v++) vp_note_on(v % 4u, 36u + 7u * v, 120, 1);
        bench(1000);                            /* 256 000 frames */
        printf("bench: 8 SUB voices, 4 tracks into all 4 effects, 256000 frames rendered\n");
        return 0;
    }

    /* every cutoff and resonance, low and high notes: bounded, and never stuck at the rail */
    p->engine = ENG_SUB; p->s = 127; p->envamt = 127;
    for (c = 0; c <= 127; c += 127)
        for (r = 0; r <= 127; r += 127)
            for (v = 0; v < SUBW_N + CHIPW_N; v++) {
                p->cutoff = (uint8_t)c; p->reso = (uint8_t)r; p->sub = 127; p->noise = 127;
                p->engine = v < SUBW_N ? ENG_SUB : ENG_CHIP; p->swave = (uint8_t)(v % SUBW_N); p->cwave = (uint8_t)((v - SUBW_N) % CHIPW_N);
                vp_all_off(); render(400, &peak, &rms);
                vp_note_on(0, v & 1u ? 96 : 24, 127, 0);
                render(100, &peak, &rms);
                CHECK(peak <= 32767, "cutoff %u reso %u: peak %d", c, r, peak);
                CHECK(rms < 20000, "cutoff %u reso %u wave %u: rms %.0f (stuck?)", c, r, v, rms);
            }

    /* the low-pass filters: a saw at A2, the filter closed vs open */
    *p = anm_patch[1]; p->engine = ENG_SUB; p->swave = SUBW_SAW; p->sub = 0; p->noise = 0; p->reso = 0; p->envamt = 0; p->s = 127; p->fmode = FLT_LP;
    p->cutoff = 10; vp_all_off(); render(400, &peak, &rms); vp_note_on(0, 45, 100, 0); render(50, &peak, &lo);
    p->cutoff = 127; vp_all_off(); render(400, &peak, &rms); vp_note_on(0, 45, 100, 0); render(50, &peak, &hi);
    CHECK(lo < hi / 4, "the filter closed %.0f, open %.0f: not filtering", lo, hi);

    /* a release ends the voice */
    p->r = 20; vp_note_off(0, 45); render(200, &peak, &rms); render(10, &peak, &rms);
    CHECK(!vp_active && rms < 1, "after the release: %u voices, rms %.1f", vp_active, rms);

    /* the pool: one held note more than voices, the first one is taken */
    vp_all_off(); render(400, &peak, &rms);
    for (v = 0; v < ANM_NV + 1u; v++) vp_note_on(1, 60 + v, 100, 1);
    for (v = 0, c = 0; v < ANM_NV; v++) c += vp[v].gate && vp[v].note == 60;
    CHECK(c == 0, "the oldest note was not the one taken");

    {                                           /* the effects, all the way: every send, the biggest reverb, the longest
                                                   feedback, the most drive: loud, bounded, and silent again after */
        uint32_t f, tt;
        for (tt = 0; tt < 4; tt++) for (f = 0; f < FX_N; f++) vp_send[tt][f] = 127;
        fxp.drive = 127; fxp.size = 127; fxp.dfb = 127; fxp.dtime = 3;
        fx_dly_frames = 22050;
        *p = anm_patch[0]; p->engine = ENG_SUB; p->swave = SUBW_SAW; p->s = 127; p->r = 10;
        vp_all_off(); render(800, &peak, &rms);
        for (v = 0; v < 4; v++) vp_note_on(v, 40 + 7 * v, 127, 1);
        render(170, &peak, &rms);
        CHECK(rms > 2000, "the effects all the way: too quiet (rms %.0f)", rms);
        vp_all_off();
        render(4000, &peak, &rms);              /* ~23 s: the longest feedback takes its time */
        render(100, &peak, &rms);
        CHECK(rms < 8, "the effects ring on after 23 s: rms %.1f (voices %u, ds %d dly %d rv %d %d)", rms, vp_active, ds_lp, dly_lp, rv_fl, rv_fr);
        for (tt = 0; tt < 4; tt++) for (f = 0; f < FX_N; f++) vp_send[tt][f] = 0;
    }
    {                                           /* the reverb, each type: a burst in, its tail measured; at the most
                                                   (DECAY, TONE, MOD all the way) bounded, and silent again after */
        uint32_t ty, f2, b, tt;
        for (tt = 0; tt < 4; tt++) for (f2 = 0; f2 < FX_N; f2++) vp_send[tt][f2] = 0;
        for (ty = 0; ty < RV_NTYPE; ty++) for (f2 = 0; f2 < 2; f2++) {
            int32_t pk2, first = 0;
            double r2, start = 0;
            uint32_t t60 = 0;
            fxp.rtype = (uint8_t)ty; fxp.size = f2 ? 127 : 70; fxp.rtone = f2 ? 127 : 70; fxp.rmod = f2 ? 127 : 50;
            vp_send[0][FX_REVERB] = 127;
            *p = anm_patch[0]; p->engine = ENG_SUB; p->swave = SUBW_SAW; p->s = 127; p->r = 0; p->cutoff = 127; p->reso = 0;
            vp_all_off(); for (v = 0; v < ANM_NV; v++) vp[v].amp = 0;
            render(2000, &peak, &rms);
            vp_note_on(0, 57, 127, 0); render(10, &peak, &rms); vp_note_off(0, 57);
            for (b = 0; b < 4000u; b++) {
                render(4, &pk2, &r2);
                if (!first) { first = 1; start = r2; }
                if (!t60 && r2 < start / 1000.0) t60 = b * 4u;
                CHECK(pk2 <= 32767, "reverb %s: peak %d", RV_NAME[ty], pk2);
            }
            if (getenv("REVERB")) printf("  %-7s %s: start rms %6.0f, -60 dB after %5u ms\n", RV_NAME[ty], f2 ? "max " : "mid ", start, t60 * 256u * 1000u / 44100u);
            CHECK(r2 < 8, "reverb %s: still ringing after 23 s (rms %.1f)", RV_NAME[ty], r2);
        }
        vp_send[0][FX_REVERB] = 0; fxp.rtype = 1; fxp.size = 80; fxp.rtone = 70; fxp.rmod = 50;
    }
    {                                           /* the bank: every preset sounds, low and high, without clipping */
        uint32_t i, n;
        int32_t pk;
        for (i = 0; i < ANM_NPRESET; i++)
            for (n = 36; n <= 84; n += 24) {
                anm_patch[0] = ANM_PRESETS[i].p;
                vp_all_off(); render(600, &peak, &rms);
                vp_note_on(0, n, 100, 0);
                render(400, &pk, &rms);            /* 2.3 s held */
                if (getenv("PRESETS")) printf("  %-12s note %2u: peak %5d rms %5.0f\n", ANM_PRESETS[i].name, n, pk, rms);
                CHECK(pk <= 32767 && pk > 2500, "preset %s note %u: peak %d rms %.0f", ANM_PRESETS[i].name, n, pk, rms);
            }
    }
    {                                           /* the drums: every sound of every kit sounds, stays bounded, ends */
        uint32_t k, l, blocks;
        int32_t pk;
        anm_patch[0].engine = ENG_DRUM; vp_drum_open(&anm_patch[0]);   /* (as the OSC page does) */
        for (k = 0; k < DS_NKIT; k++) {
            int32_t kmax = 0;
            for (l = 0; l < 16u; l++) {
                anm_patch[0].kit = (uint8_t)k;
                vp_all_off(); for (v = 0; v < ANM_NV; v++) vp[v].amp = 0;
                render(10, &peak, &rms);
                vp_note_on(0, ANM_DRUM_NOTE[l], 127, 1);
                render(40, &pk, &rms);          /* (0.23 s) */
                for (blocks = 0; vp_active && blocks < 2000u; blocks++) render(1, &peak, &rms);
                if (getenv("DRUMS")) printf("  %-8s %-8s peak %5d rms(0.23 s) %5.0f, %4u ms\n", DS_KIT_NAME[k], DS_LANE_NAME[l], pk, rms, (40u + blocks) * 256u * 1000u / 44100u);
                CHECK(pk <= 32767 && pk > 1000, "kit %s %s: peak %d", DS_KIT_NAME[k], DS_LANE_NAME[l], pk);
                CHECK(!vp_active, "kit %s %s: still sounding after 12 s", DS_KIT_NAME[k], DS_LANE_NAME[l]);
                if (pk > kmax) kmax = pk;
            }
            if (getenv("DRUMS")) printf("  %s: the loudest %d\n", DS_KIT_NAME[k], kmax);
        }
        anm_patch[0].engine = ENG_SUB;
    }
    {                                           /* MONO, LEGATO, GLIDE: one voice; the key under sounds again; a slide */
        uint32_t n1;
        vp_all_off(); render(800, &peak, &rms);
        anm_patch[0] = ANM_PRESETS[0].p;       /* (INIT: a quick attack) */
        anm.trk[0].vmode = ANM_VM_MONO; anm.trk[0].glide = 0;
        vp_note_on(0, 48, 100, 1); vp_note_on(0, 55, 100, 1); render(10, &peak, &rms);
        for (v = 0, c = 0; v < ANM_NV; v++) c += vp[v].gate && vp[v].track == 0;
        CHECK(c == 1, "MONO: %u voices held on the track", c);
        vp_note_off(0, 55); render(10, &peak, &rms);
        for (v = 0, n1 = 0; v < ANM_NV; v++) if (vp[v].gate && vp[v].track == 0) n1 = vp[v].note;
        CHECK(n1 == 48, "MONO: the key under did not sound again (%u)", n1);
        vp_note_off(0, 48); render(400, &peak, &rms);
        anm.trk[0].vmode = ANM_VM_LEGATO; anm.trk[0].glide = 60;
        vp_note_on(0, 48, 100, 0); render(50, &peak, &rms);
        vp_note_on(0, 60, 100, 0); render(2, &peak, &rms);
        for (v = 0, c = 0; v < ANM_NV; v++) if (vp[v].gate && vp[v].track == 0) c = vp[v].inc < vp[v].tinc && vp[v].stage != 0;
        CHECK(c, "LEGATO + GLIDE: not sliding, or the envelope started again");
        render(3000, &peak, &rms);
        for (v = 0, c = 0; v < ANM_NV; v++) if (vp[v].gate && vp[v].track == 0) c = vp[v].inc == vp[v].tinc;
        CHECK(c, "GLIDE: never got there");
        vp_all_off(); render(400, &peak, &rms);
        anm.trk[0].vmode = ANM_VM_POLY; anm.trk[0].glide = 0;
    }
    {                                           /* DUCKING: a held note down at the hit, back up after RELEASE */
        double base, dip, back;
        anm_patch[0] = ANM_PRESETS[0].p;
        vp_note_on(0, 57, 100, 0); render(100, &peak, &base);
        vp_duck_amt = 127u * 258u; vp_duck_rel = 4410u; vp_duck_hit();
        render(2, &peak, &dip); render(20, &peak, &back); render(10, &peak, &back);
        CHECK(dip < base * 0.25 && back > base * 0.8, "DUCKING: rms %.0f, ducked %.0f, back %.0f", base, dip, back);
        vp_duck_amt = 0; vp_note_off(0, 57); render(400, &peak, &rms);
    }
    printf("voices: every wave of SUB and CHIP bounded at every cutoff and resonance, filter closed/open rms %.0f/%.0f, release, stealing, the effects die away, the %u presets sound, the 5 drum kits, MONO, LEGATO, GLIDE, DUCKING%s\n",
           lo, hi, (unsigned)ANM_NPRESET, errors ? "" : "  ok");
    return errors ? 1 : 0;
}
