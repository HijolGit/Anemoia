<p align="center"><img src="assets/logo.png" width="128" alt="Anemoia"></p>

<h1 align="center">Anemoia</h1>

<p align="center"><b>A light generative firmware for the M-VAVE FM-1</b><br>
four tracks, one shared scale, generators that play and evolve on their own,<br>
light engines on a fixed voice budget, and a pixel-art dusk to look at while it plays.</p>

<p align="center">
<a href="https://hijolgit.github.io/Anemoia/"><b>Download and install</b></a> ·
<a href="https://hijolgit.github.io/Anemoia/sim/"><b>Try it in your browser</b></a> ·
<a href="docs/GUIDE.md"><b>Guide</b></a> ·
<a href="https://youtu.be/wHFmz5s5Jcc"><b>Video</b></a> ·
<a href="https://github.com/HijolGit/Anemoia/releases/latest">Latest release</a>
</p>

<p align="center">
<img src="docs/media/sunset.gif" width="300" alt="SUNSET: a pine on a cliff, a banded sun, the wind on the tempo">
<img src="docs/media/campfire.gif" width="300" alt="CAMPFIRE: a fire by a lake at night, a tent, a guitar, smoke and fireflies">
<img src="docs/media/cat.gif" width="300" alt="CAT: a cat seen from behind on a hill, watching the sun set over a lake">
</p>

*Anemoia: nostalgia for a time you have never known.*

## What it is

Inspired by [Tessera](https://github.com/Rastapopolix/tessera) (Rastapopolix): each of the four tracks plays its own
steps or a generator, all in one scale; EVOLVE changes them a little as they go and ANSWER lets one track reply to
another. Twelve voices are shared by the tracks. New here? The [guide](docs/GUIDE.md) walks you through it, from
the first minute to a few recipes. The interface keeps SLOOP's way: four knobs on top, a picture below, a
tap or a hold on a button, nothing to confirm, every list stopping at its ends.

<p align="center">
<img src="docs/media/home.png" width="240" alt="Home: four tracks, Tessera's squares">
<img src="docs/media/atlas.png" width="240" alt="ATLAS: a map of drum patterns">
<img src="docs/media/chords.png" width="240" alt="CHORDS: a progression">
</p>
<p align="center">
<img src="docs/media/balls.png" width="240" alt="BALLS: balls in a box">
<img src="docs/media/answer.png" width="240" alt="ANSWER: one track answers another">
<img src="docs/media/fm.png" width="240" alt="FM: four operators">
</p>
<p align="center">
<img src="docs/media/kit.png" width="240" alt="DRUM: 16 sounds on the white keys">
<img src="docs/media/setup.png" width="240" alt="SETUP: pastel palettes">
<img src="docs/media/paper.png" width="240" alt="The PAPER palette">
</p>

## Inside

- **Generators** (SEQ → MODE), after Tessera's: **STEP**; **TURING** (a looping shift register that locks or drifts);
  **CHORDS** (progressions from the scale: POP, 50S, 2-5-1, CIRCLE, TWO, DRONE, WALK; struck HOLD, BEAT, STEP or
  OFFBEAT); **ATLAS** (a map of nine drum patterns, X / Y / DENS, toms on the near misses, RANDOM); **MARKOV** (a walk
  over the scale); **BALLS** (balls in a box, a note where one hits a wall); **ANSWER** (a call and response);
  **EUCLID** (hits spread evenly, turned); **TREE** (cells living by a rule, drawn as a tree growing a level of branches each time round); **BLINE** (a bass line under another track: its first note each DIV, or a CHORDS track's root, held till the next; WANDER to the 3rd or 5th); **CHORD2** (your own progression: a key for each step's root, its kind, voicing and ROLL, each chord held till the next)
- **ROOT** (TURING, MARKOV, TREE): how often a note lands on the key's root, so the key centre is heard
- **OVERLAP** (TURING, MARKOV, TREE, EUCLID): some notes held long under the next ones, for ambient pads; **MARKOV
  DROP**; **ANSWER HOLD** for long answer basses
- **ARP** on every track (UP, DOWN, UP-DN, RANDOM, PLAYED; rate, octaves, latch), **EVOLVE** (every 1..16 bars, an
  amount of the track changes; gravity brings it back), **ANSWER** (listens to the keys or to another track, even another answer: a canon)
- **4 to 64 steps** a track, divisions from 2 bars to 1/32; step and live **recording**, chords on a step; a
  **metronome** and a bar count; the **swing**; mute and solo
- **AUTOMATION**: REC on, the music playing, every knob that sweeps (sound, mixer, sends, effects) is recorded step
  by step; up to 8 lanes, listed on LFO 2/2, each muted on its key
- **4 LFOs** (LFO 1/2): any knob that sweeps, SINE, TRIANGLE, SAW, SQUARE, S&H, DRIFT, SMOOTH, 8 bars to a 16th on the tempo
- **PUNCH-IN** (FX held + a white key), on the whole mix: LOOP 1/4, 1/8, 1/16, 1/32, 1/8T, STUTTER, LP SWEEP, HP SWEEP, locked to the beat (each begins on the next 16th)
- **Engines**: **SUB** (sine, triangle, square, saw, pulse; a sub-octave, noise), **CHIP** (a triangle at 1, 2, 4, 8
  bits), **FM** (Felucca's four operators, eight algorithms), each through a resonant filter and two envelopes;
  **DRUM**: five kits of 16 sounds on the white keys, SLOOP's layout: 808, 909, LOFI, GAMEBOY (synthesised) and
  ACOUSTIC (sampled)
- **53 sound presets** (SUB, CHIP, FM; seven AMBIENT ones: slow, wide, wandering; ten more, eighties and dusk, with MONO, LEGATO and GLIDE; nine DREAMCORE ones, wobbly as an old tape), **4 send effects** (DIST, CHORUS, a
  stereo DELAY on the tempo, and a REVERB of five kinds: ROOM, HALL, PLATE, SPRING, TESS); **TAPE** and **AGE** on the
  whole mix, a cassette's colour; **DUCKING**, the pump of the tracks on the beat or the kick; on each track, drums
  too, an **INSERT**: BITS, RATE, COMP; two DJ **FILTERS** with resonance, each track's and the MAIN one (GLO 2/3, or
  FX held: knobs 3 and 4); a DRUM track's own FILTER and FILTER ENV, on the whole kit
- Each track's notes **wide** (a second oscillator a little out of tune, the notes spread left and right) and
  **drifting** like an old analogue synth
- **8 projects**, and an **autosave**: you find the music where you left it at power-on; a **backup** of them to a file on the
  [download page](https://hijolgit.github.io/Anemoia/#backup), and back
- **Voices**: POLY, MONO or LEGATO, with GLIDE
- **Drum SHIFT**: a generator on a drum track can play other sounds of the kit (toms, rides, congas..)
- **Looks**: 8 palettes (7 pastel inks on the dark, one on warm paper), a 5 x 7 pixel face, six scenes (SUNSET,
  CAMPFIRE, CAT, CITY, DOOR, DOCK) whose wind follows the tempo; key and button **lights** to play in the dark

## Install

On the [download page](https://hijolgit.github.io/Anemoia/): the firmware, `anemoia.fwsc`, and how to install it
(with m-bootloader and M-Flasher, or over USB with `tools/fm1_install.py`), how to come back if something goes
wrong, and to the official firmware. Installing any firmware is at your own risk.

## Controls

All of it, explained with pictures: the [guide](docs/GUIDE.md).

| | |
| --- | --- |
| PLAY | start / stop |
| SELECT | on the home page: the tempo; in a menu: its panels (1/2, 2/2 ..) |
| ALGO | the track (T1..T4) |
| PRESETS | the sound bank for the selected track, heard at once (a DRUM track: its kit) |
| HOME | home: the four tracks (KNOB 1 volume, 2 octave -2..+2, 3 swing, 4 pan), the battery; again: a scene. **Held: SETUP** (palette, text, scene; SELECT: LIGHTS, the keys' and the buttons', DARK and GLOW to play in the dark) |
| SEL | 1: the scale and the root; 2: the selected track's chord kind and voicing (CHORDS; both automatable); 3: the track's own KEY and MODE. **Held: QUICK**, any four knobs of any pages, your choice (on QUICK, ALGO: put another knob there). Held + HOME: locked open (FX and GLO too) |
| SEQ | 1: the track's MODE and its generator's knobs; 2: the division (2 bars to 1/32), the number of steps, the page (ATLAS: RANDOM, MARKOV: DROP, ANSWER: HOLD); the white keys are the steps; 3 (TURING, MARKOV, TREE, EUCLID): OVERLAP, HOLD |
| EDIT | 1: OSC (engine; wave, kit or algorithm); 2: MIX (SUB) or OPS (FM); 3: FILTER; 4: VOICE (POLY, MONO, LEGATO; GLIDE, WIDTH, DRIFT); 5: TUNE (PITCH, +-1 semitone: an LFO on it for wow and vibrato) |
| ENV | 1: the amp's ADSR; 2: the filter's |
| FX | 1: the track's sends; 2: the REVERB (TYPE, DECAY, TONE, MOD); 3: the DELAY (TIME, FEEDBACK, TONE, WIDE); 4: COLOR (DRIVE, the chorus's rate, TAPE, AGE); 5: DUCKING (DUCK, SOURCE beat or kick, RELEASE); 6: the track's INSERT (BITS, RATE, COMP). **Held + a white key: PUNCH-IN; held + KNOB 3: the MAIN FILTER, KNOB 4: the track's** |
| ARP | 1: the arpeggiator; 2: EVOLVE; 3: ANSWER (whom it LISTENs to, VARY, FADE); 4: ANSWER's DROP, OFFSET (degrees: in harmony), DELAY (steps) |
| REC | tapped: REC on (STEP or LIVE for the keys, chords too: the keys pressed together on one step; the knobs moved on any page are recorded while it plays, the REC light shows it), again: off; held: clear the track, all of it (its steps, back to STEP: no generator, ANSWER, EVOLVE or ARP; on LFO 2/2: the lane), after a warning |
| LFO | 1: the LFOs (white keys 1-4 one; KNOB 1 TARGET, 2 SHAPE, 3 RATE, 4 DEPTH); 2: AUTOMATION, the lanes (KNOB 1 one, 2 its MUTE; white keys 1-8 mute them) |
| SAVE | 8 projects: a white key tapped loads, held one second saves; OCT+: a NEW PROJECT from a template (NONE, ALL MELODIC, COMBO, ALL ANSWERS) |
| GLO | tapped: the MIXER (the tracks' volumes, PRESETS the MASTER); again: the FILTERS (the track's FILTER, RESO; the MAIN's); again: MIDI channel, SYNC (AUTO, INT, MASTER: our clock out on USB), the METRONOME (OFF, REC, ON), the CPU (its mean and its peaks), the RAM; held: white keys 1-4 mute, 5-8 solo |
| keys | play the selected track; OCT- OCT+ their octave, -2..+2 |

## Build, test

The firmware builds on GitHub (Actions → *release*); a tag `vX.Y` publishes a release. Locally (Linux): the host
simulator `sh tests/run_host.sh tests/scripts/anemoia_pages.txt` → `build/host/` (the sound as WAV, the screen as
pictures), the tests `sh tests/run_tests.sh`, the web simulator `sh web/build.sh`. The rules of the chip and of
the platform: [docs/DINGHY.md](docs/DINGHY.md), [docs/RULES.md](docs/RULES.md).

## Credits

Anemoia is built on [Dinghy](https://github.com/zvenson/dinghy) (zvenson), itself on Felucca (Leo Kuroshita,
Hügelton Instruments) and SLOOP (isod89): the platform (updates, USB, MIDI, screen, storage) is theirs. Its
generators follow [Tessera](https://github.com/Rastapopolix/tessera)'s (Rastapopolix); ATLAS after Tessera's, itself
after Mutable Instruments' Grids (Emilie Gillet), with Anemoia's own patterns; the TESS reverb is Tessera's REVERB, ported. The FM engine is Felucca's DIGITAL;
the DRUM engine and its synthesised kits are SLOOP's (`tools/sloop/`); the ACOUSTIC kit's samples are VCSL's
(Versilian Studios, CC0), as SLOOP ships them ([assets/drums-cc0/ATTRIBUTION.txt](assets/drums-cc0/ATTRIBUTION.txt)).
Made with Claude. GPL-3.0-only.
