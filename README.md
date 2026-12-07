<p align="center"><img src="assets/logo.png" width="128" alt="Anemoia"></p>

# Anemoia

A light generative firmware for the **M-VAVE FM-1**: four tracks, one shared scale, light sound engines (SUB
subtractive, CHIP), and an interface meant never to be daunting. In the spirit of Tessera, lighter: a fixed voice
budget, so it never crackles.

**Status: in development, not yet tried on an FM-1.** Play it in the browser: `sh web/build.sh` →
`build/web/index.html` (the firmware itself, compiled to WebAssembly).

## What it does today

- 4 tracks of 4 to 64 steps, one scale and root for all; each plays its steps, TURING, CHORDS (progressions), ATLAS (a map of drum patterns), MARKOV (a walk over the scale), ANSWER (a call and response) or BALLS (balls in a box, a note where one hits a wall), after Tessera's; an arpeggiator and EVOLVE on every track
- **TURING** on any track: a looping shift register that locks or drifts (CHANGE, RANGE, DENSITY)
- steps land on their own sample, the swing's late ones too; one pool of 10 voices shared by the tracks, stolen oldest first
- **SUB**: sine, triangle, square, saw, pulse (polyBLEP), a sub-octave, noise; **CHIP**: a triangle at 1, 2, 4 or
  8 bits; for both: a 2-pole LP / BP / HP filter and two ADSRs (amp, filter)
- **FM**: Felucca's four-operator DIGITAL (8 algorithms, ratios, an index with its own decay, feedback), with presets
  (RHODES, WURLI, CLAV, MARIMBA, KALIMBA, TUBE BELL, FM BASS..)
- **DRUM**: five kits of 16 sounds on the white keys F3..G5, SLOOP's layout (KICK, KICK 2, SNARE, CLAP, HAT, OPEN HAT,
  PEDAL, RIM, SNARE 2, LOW TOM, HI TOM, CRASH, RIDE, SHAKER, CONGA, COWBELL; a black key: the white on its left):
  808, 909, LOFI and GAMEBOY synthesised (SLOOP's drum engine and kits), ACOUSTIC sampled (VCSL, CC0)
- four effects on sends, computed once for all tracks: DIST, CHORUS, REVERB, DELAY (synced to the tempo)
- a home screen as Tessera's: each track a 4 x 4 square of steps with its volume under it; mute and solo from the keys
- every list (scale, root, engine, wave, filter type, track) stops at its ends
- SLOOP's screen layout: the four knobs on top, the page's picture below; a dusk palette;
  HOME twice: a pixel-art scene (a sunset, or a campfire by a lake at night) whose wind follows the tempo

## Controls

| | |
| --- | --- |
| PLAY | start / stop |
| SELECT | on the steps page: the tempo; in a menu (EDIT, ENV, SEQ): its panels, 1/2 and 2/2 |
| ALGO | the track (T1..T4) |
| PRESETS | on a DRUM track: the kit (808, 909, ACOUSTIC, LOFI, GAMEBOY); otherwise the sound bank: turned, the next of 14 SUB sounds on the selected track, heard at once; its page lists them (KNOB 1..4: WAVE, CUTOFF, ATTACK, RELEASE; a * once bent) |
| HOME | home: the four tracks (KNOB 1 the selected track's volume, 2 its octave (-1 .. +1), 3 the swing, 4 its pan; SELECT the tempo); again: a scene, SELECT picks SUNSET or CAMPFIRE |
| SEL | 1: the scale and the root (its notes and intervals shown on a keyboard); 2: CHORD, for the CHORDS tracks: CHRD the kind (DIA3, DIA7: the scale's triads or sevenths; MAJ, MIN, DOM7, MAJ7, MIN7, SUS4, POW) and VOIC the voicing (CLOSE, OPEN, INV1, INV2, +OCT) |
| SEQ | 1: the track's mode, STEP, TURING (CHANGE, RANGE, DENSITY) or CHORDS, after Tessera's (PROG: POP, 50S, 2-5-1, CIRCLE, TWO, DRONE, WALK; BARS a chord: 1/2, 1, 2, 4; HIT: HOLD, BEAT, STEP on the track's steps, OFFBEAT) MARKOV (LEAP, DENS, SPAN), BALLS (SPEED, ANGLE, BALLS 1-4), ANSWER (as ARP 3) or ATLAS (X, Y on a map of nine drum patterns, DENS: kick, snare, hat, and toms on the near misses; 2: RANDOM bends the map anew each step); 2: STEPS, KNOB 1 the division (1/4 .. 1/32, triplets), KNOB 2 the number of STEPS of a STEP track (4, 8, 16, 32, 64: longer, the loop is copied into the new empty steps), KNOB 3 the PAGE of 16, the 16 white keys are the page's steps; TURING loops over at most 16 |
| EDIT | 1: OSC (KNOB 1 engine SUB / CHIP / DRUM, KNOB 2 wave, or the kit); 2: MIX, SUB only (SUB octave, NOISE, PW for PULSE); 3: FILTER (type, cutoff, resonance, envelope) |
| ENV | 1: the amp's ADSR; 2: the filter's |
| FX | 1: the selected track's sends (DIST, CHORUS, REVERB, DELAY); 2: the effects (DRIVE, SIZE, the delay's TIME and FEEDBACK) |
| REC | tapped: the REC page (tap again: out). MODE STEP: each key is written at the cursor, which moves on (OCT− back, OCT+ a rest; KNOB 2 the cursor, 3 the gate). MODE LIVE: what you play goes in on the track's SEQ DIV, as long as you hold it; stopped, the first key starts PLAY and the recording. Held: clears the track, after a warning |
| ARP | 1: the arpeggiator of the selected track over the keys held (OFF, UP, DOWN, UP-DN, RANDOM, PLAYED; RATE; OCTAVES 1-3; LATCH); 2: EVOLVE (EVERY OFF/1/2/4/8/16 bars, AMOUNT that changes then, GRAVITY back to what you set); 3: ANSWER (ON/OFF, LISTEN: the KEYS or T1-T4, VARY, FADE). Listening to a track, ANSWER plays its last bar a bar later, strayed by VARY; a phrase played on its keys (a bar of silence ends it) is answered FADE times, softer each time |
| HOME held | SETUP: the PALETTE (DUSK, EMBER, SAKURA, LILAC, MINT, SEA, LEMON, PAPER), the TEXT (PIXEL 5 x 7 or SMOOTH), the SCENE, the CPU meter |
| (always) | the music as it is is kept by itself (once stopped and silent, 2 s after a change) and comes back at power-on |
| SAVE | the 8 projects, as SLOOP's: a white key 1-8 tapped loads it (the music goes on in time), held a second saves into it (the sound drops out ~50 ms while the flash sector is erased); SAVE again: home |
| GLO tapped | GLOBAL: the MIDI channel, SYNC AUTO / INTERNAL |
| GLO held | mute / solo, as SLOOP: white keys 1-4 mute T1..T4, keys 5-8 solo them |
| keys | play the selected track (chords too) |

## Build, test

The firmware builds on GitHub (Actions → *release* → *Run workflow*): the `.fwsc` is in the artifacts.
Locally (Linux): the host simulator `sh tests/run_host.sh tests/scripts/anemoia_pages.txt` → `build/host/` (the
sound as WAV, the screen as PNG); the tests `sh tests/run_tests.sh`; the web simulator `sh web/build.sh`.

## Credits

Anemoia is built on [Dinghy](https://github.com/zvenson/dinghy) (zvenson), itself on Felucca (Leo Kuroshita,
Hügelton Instruments) and SLOOP (isod89): the platform (updates, USB, MIDI, screen, storage) is theirs
([docs/DINGHY.md](docs/DINGHY.md)). The screen follows SLOOP's layout; the generators to come draw on
[Tessera](https://github.com/Rastapopolix/tessera) (Rastapopolix); ATLAS after Tessera's, itself after Mutable Instruments' Grids
(Emilie Gillet), with Anemoia's own patterns. The DRUM engine and its synthesised kits are SLOOP's (`drum_synth.c`,
`tools/sloop/gen_drumkits.py`); the ACOUSTIC kit's samples are VCSL's (Versilian Studios, CC0), as SLOOP ships them
([assets/drums-cc0/ATTRIBUTION.txt](assets/drums-cc0/ATTRIBUTION.txt)). GPL-3.0-only.
