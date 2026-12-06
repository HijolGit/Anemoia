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

#define ANM_EVENTS 218u                         /* 4 bars + 1 bar of the demo */
#define ANM_HASH 0x2b233ec3u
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
    CHECK(anm_note(0, 0) == 45, "track 0 (octave -2) degree 0 = %u, want 45", anm_note(0, 0));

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
    printf("core: %u events over %u bars, hash %08x%s\n", ev_n, bars, ev_hash, errors ? "" : "  ok");
    return errors ? 1 : 0;
}
