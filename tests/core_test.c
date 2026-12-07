/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia's brain on its own (firmware/src/anm_core.h): the events it sends for a few bars, checked.
 *   cc -O2 -Wall -Ifirmware/src -o build/core_test tests/core_test.c && build/core_test [-v]
 * Same inputs, same notes: the hash at the end changes only when the music does (then update ANM_HASH). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static uint32_t ev_n, ev_hash = 2166136261u, now_tick, held[4][128], verbose, errors;
static void ev(uint32_t on, uint32_t t, uint32_t note, uint32_t vel)
{
    uint32_t w = now_tick << 16 | on << 15 | t << 8 | note, i;
    for (i = 0; i < 4; i++) { ev_hash ^= (w >> (8 * i)) & 0xFFu; ev_hash *= 16777619u; }
    ev_hash ^= vel; ev_hash *= 16777619u;
    ev_n++;
    if (on) { if (held[t][note]) { printf("FAIL tick %u: track %u note %u on twice\n", now_tick, t, note); errors++; } held[t][note] = 1; }
    else { if (!held[t][note]) { printf("FAIL tick %u: track %u note %u off, never on\n", now_tick, t, note); errors++; } held[t][note] = 0; }
    if (verbose) printf("tick %4u  track %u  %s %3u  vel %u\n", now_tick, t, on ? "ON " : "off", note, vel);
}
#define ANM_NOTE_ON(t, note, vel) ev(1, (t), (note), (vel))
#define ANM_NOTE_OFF(t, note) ev(0, (t), (note), 0)
#include "anm_core.h"

#define ANM_EVENTS 340u                         /* 4 bars + 1 bar of the demo */
#define ANM_HASH 0x3ce62085u
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL " __VA_ARGS__); printf("\n"); errors++; } } while (0)

int main(int argc, char **argv)
{
    uint32_t t, n, on_count = 0, bars = 4;
    (void)on_count;
    verbose = argc > 1 && !strcmp(argv[1], "-v");
    anm_init();

    /* scales: A minor, degree 0 on track 1 (octave 0) = A4 (69); degree 7 = A5; degree -1 = G4 */
    CHECK(anm_note(1, 0) == 69, "A minor degree 0 = %u, want 69", anm_note(1, 0));
    CHECK(anm_note(1, 7) == 81, "degree 7 = %u, want 81", anm_note(1, 7));
    CHECK(anm_note(1, -1) == 67, "degree -1 = %u, want 67", anm_note(1, -1));
    CHECK(anm_note(0, 0) == 57, "track 0 (octave -1) degree 0 = %u, want 57", anm_note(0, 0));

    for (now_tick = 0; now_tick < bars * 96u; now_tick++)
        anm_tick(now_tick);
    anm_stop();
    for (t = 0; t < 4; t++)
        for (n = 0; n < 128; n++)
            CHECK(!held[t][n], "track %u note %u still held after stop", t, n);

    /* the demo's first bar again, from a fresh start: the same notes as the first time (a start is always in time) */
    for (now_tick = 0; now_tick < 96u; now_tick++) { uint32_t before = ev_n; anm_tick(now_tick); on_count += ev_n - before; }
    anm_stop();
    CHECK(ev_n == ANM_EVENTS, "%u events, want %u", ev_n, ANM_EVENTS);
    CHECK(ev_hash == ANM_HASH, "hash %08x, want %08x: the music changed (if on purpose, update ANM_HASH)", ev_hash, ANM_HASH);
    {                                           /* TURING: locked, the loop repeats; CHANGE all the way, it does not */
        uint8_t a[64], d[64];
        uint32_t i, same = 1, differ = 0, played = 0;
        anm_init();
        anm.trk[0].mode = ANM_MODE_TURING; anm.trk[0].len = 8; anm.trk[0].change = 0; anm.trk[0].density = 127;
        for (i = 1; i < 4; i++) anm.trk[i].mute = 1;
        for (now_tick = 0; now_tick < 64u * 6u; now_tick++) {
            anm_tick(now_tick);
            if (now_tick % 6u == 0u) { uint32_t s0 = now_tick / 6u; a[s0] = anm_pl[0].gen_on[s0 % 8u]; d[s0] = (uint8_t)anm_pl[0].gen_deg[s0 % 8u]; played += a[s0]; }
        }
        for (i = 8; i < 64; i++) if (a[i] != a[i - 8] || d[i] != d[i - 8]) same = 0;
        CHECK(same, "TURING locked (CHANGE 0): the 8-step loop does not repeat");
        CHECK(played == 64, "TURING, DENSITY 127: %u of 64 steps played", played);
        anm.trk[0].change = 127;
        for (; now_tick < 128u * 6u; now_tick++) {
            anm_tick(now_tick);
            if (now_tick % 6u == 0u) { uint32_t s0 = now_tick / 6u - 64u; a[s0] = (uint8_t)anm_pl[0].gen_deg[(s0 + 64u) % 8u]; }
        }
        for (i = 8; i < 64; i++) if (a[i] != a[i - 8]) differ++;
        CHECK(differ > 8, "TURING, CHANGE 127: the loop hardly moves (%u changes)", differ);
        anm.trk[0].density = 0;
        for (played = 0; now_tick < 160u * 6u; now_tick++) { anm_tick(now_tick); if (now_tick % 6u == 0u) played += anm_pl[0].gen_on[now_tick / 6u % 8u]; }
        CHECK(played < 8, "TURING, DENSITY 0: %u of 32 steps still play", played);
        anm_stop();
        for (t = 0; t < 4; t++) for (n = 0; n < 128; n++) CHECK(!held[t][n], "TURING: track %u note %u still held", t, n);
    }
    {                                           /* CHORD: POP in A minor, a bar each, held: Am, Em, F, Dm (degrees 1 5 6 4), as triads */
        static const uint8_t WANT[4][3] = {{69, 72, 76}, {76, 79, 83}, {77, 81, 84}, {74, 77, 81}};
        uint32_t c, v, kinds;
        anm_init();
        anm.trk[1].mode = ANM_MODE_CHORD; anm.trk[1].prog = ANM_PROG_POP; anm.trk[1].bars = 1; anm.trk[1].hit = ANM_HIT_HOLD;
        anm.trk[0].mute = anm.trk[2].mute = anm.trk[3].mute = 1;
        for (now_tick = 0; now_tick < 4u * 96u; now_tick++) {
            anm_tick(now_tick);
            if (now_tick % 96u == 1u) {
                c = now_tick / 96u;
                CHECK(anm_pl[1].nheld == 3, "CHORD bar %u: %u notes, want 3", c, anm_pl[1].nheld);
                for (v = 0; v < 3; v++) CHECK(anm_pl[1].held[v] == WANT[c][v], "CHORD bar %u note %u = %u, want %u", c, v, anm_pl[1].held[v], WANT[c][v]);
            }
        }
        anm_stop();
        for (kinds = 0; kinds < ANM_NCHRD; kinds++)   /* every kind and voicing: bounded, no note twice, ends */
            for (v = 0; v < ANM_NVOIC; v++) {
                anm.chrd = (uint8_t)kinds; anm.voic = (uint8_t)v;
                for (c = 0; c < ANM_NHIT; c++) {
                    anm.trk[1].hit = (uint8_t)c;
                    for (now_tick = 0; now_tick < 2u * 96u; now_tick++) anm_tick(now_tick);
                    anm_stop();
                }
            }
        for (t = 0; t < 4; t++) for (n = 0; n < 128; n++) CHECK(!held[t][n], "CHORD: track %u note %u still held", t, n);
    }
    {                                           /* ATLAS: on HOUSE (x 0, y the middle) the kick on every beat, the snare
                                                   on 2 and 4; DENS 0: nothing; every point and density ends its notes */
        uint32_t kicks = 0, snares = 0, x, y, d, total = 0;
        anm_init();
        for (t = 0; t < 4; t++) anm.trk[t].mute = t != 2;
        anm.trk[2].ax = 0; anm.trk[2].ay = 64; anm.trk[2].adens = 100;
        for (now_tick = 0; now_tick < 96u; now_tick++) {
            uint32_t before = ev_n;
            anm_tick(now_tick);
            if (ev_n != before && now_tick % 6u == 0u) {
                uint32_t v;
                for (v = 0; v < anm_pl[2].nheld; v++) {
                    kicks += anm_pl[2].held[v] == ANM_DRUM_NOTE[ANM_DR_KICK];
                    snares += anm_pl[2].held[v] == ANM_DRUM_NOTE[ANM_DR_SNARE];
                }
            }
        }
        anm_stop();
        CHECK(kicks == 4 && snares == 2, "ATLAS HOUSE: %u kicks, %u snares a bar, want 4 and 2", kicks, snares);
        anm.trk[2].adens = 0;
        for (now_tick = 0, total = ev_n; now_tick < 96u; now_tick++) anm_tick(now_tick);
        anm_stop();
        CHECK(ev_n == total, "ATLAS DENS 0: %u events", ev_n - total);
        for (x = 0; x <= 127; x += 21) for (y = 0; y <= 127; y += 21) for (d = 0; d <= 127; d += 42) {
            anm.trk[2].ax = (uint8_t)x; anm.trk[2].ay = (uint8_t)y; anm.trk[2].adens = (uint8_t)d;
            for (now_tick = 0; now_tick < 96u; now_tick++) anm_tick(now_tick);
            anm_stop();
        }
        {                                       /* RANDOM 0: the same bar twice; RANDOM all the way: not */
            uint8_t bar[2][16];
            uint32_t r, b, i, same;
            for (r = 0; r < 2; r++) {
                anm.trk[2].ax = 64; anm.trk[2].ay = 64; anm.trk[2].adens = 70; anm.trk[2].arand = r ? 127 : 0;
                for (now_tick = 0; now_tick < 2u * 96u; now_tick++) {
                    anm_tick(now_tick);
                    if (now_tick % 6u == 0u) bar[now_tick / 96u][now_tick / 6u % 16u] = anm_pl[2].gen_on[now_tick / 6u % 16u];
                }
                anm_stop();
                for (i = 0, same = 1; i < 16; i++) same &= bar[0][i] == bar[1][i];
                b = same;
                CHECK(r ? !b : b, "ATLAS RANDOM %u: the two bars %s", r ? 127u : 0u, b ? "the same" : "differ");
            }
            anm.trk[2].arand = 0;
        }
        for (t = 0; t < 4; t++) for (n = 0; n < 128; n++) CHECK(!held[t][n], "ATLAS: track %u note %u still held", t, n);
        CHECK(anm_drum_lane(53) == 0 && anm_drum_lane(54) == 0 && anm_drum_lane(79) == 15 && anm_drum_lane(60) == 4 && anm_drum_lane(36) == 0 && anm_drum_lane(38) == 2,
              "the drum keys: F3 %u, F#3 %u, G5 %u, C4 %u, GM 36 %u, 38 %u", anm_drum_lane(53), anm_drum_lane(54), anm_drum_lane(79), anm_drum_lane(60), anm_drum_lane(36), anm_drum_lane(38));
    }
    printf("core: %u events over %u bars, hash %08x; TURING locks, drifts, thins; CHORD's progressions; ATLAS's map%s\n", ANM_EVENTS, bars, ANM_HASH, errors ? "" : "  ok");
    return errors ? 1 : 0;
}
