# Changelog

Every Anemoia release. The packages and their build attestations are on the
[releases page](https://github.com/HijolGit/Anemoia/releases); how to install: the
[download page](https://hijolgit.github.io/Anemoia/). Identity: FM-1_94Y for release X.Y.
(Dinghy's own history, the platform underneath: [docs/DINGHY-CHANGELOG.md](docs/DINGHY-CHANGELOG.md).)

## 1.1 – 2026-12-07

- **AUTOMATION**: REC on (a red line over every page), the music playing: every knob that sweeps is recorded step by
  step on its track's steps (the sound's, the mixer's, the sends, the effects'; not the generators' nor the lists).
  Up to 8 lanes, on LFO 2/2 (LFO 1/2 is kept for the LFOs to come): KNOB 1 picks a lane, 2 mutes it, the white keys
  1-8 mute them, REC held clears the one picked. A knob turned by hand holds its lane a moment
- **Battery** at the foot of the home screen (USB: it charges)
- **CPU** on GLOBAL: its mean and its peaks (the longest block of each quarter second), the last 12 seconds drawn
  (no longer on the home screen nor in SETUP)
- The home screen: a faint pixel sun behind the tracks
- Projects and the autosave of 1.0 open as they were (the new parts at their defaults)
- **REVERB**, its own page (FX 2/3): four kinds, **ROOM**, **HALL** (a long pre-delay and a swirl), **PLATE**,
  **SPRING** (the chirp), on one plate-style tank (Dattorro); DECAY, TONE (dark to bright), MOD (the tail's
  movement). The four share one memory, the size of the largest: switching costs nothing in RAM
- No more crackle under a long reverb: the reverb turns a loud input down before its tank (a clipped tail
  crackled), and a master limiter keeps the mix under the output's hard clip
- FX 3/3: DRIVE, the chorus's RATE, the delay's TIME and FEEDBACK. Projects keep all of it (older ones open with HALL)

## 1.0 – 2026-12-07

The first release: tried on an FM-1 (with m-bootloader, installed with M-Flasher), 40 % of the CPU at its busiest.

- **Four tracks** of 4 to 64 steps in one scale, each playing its steps or a generator: **TURING**, **CHORDS**
  (progressions, the chords' kind and voicing on SEL 2/2), **ATLAS** (a map of drum patterns, RANDOM), **MARKOV**,
  **BALLS**, **ANSWER** (a call and response: to the keys, or to another track)
- **ARP**, **EVOLVE** (every 1..16 bars, AMOUNT, GRAVITY) on every track; step and live **recording**, the swing,
  mute and solo
- **Engines**: SUB, CHIP, FM (Felucca's four operators), DRUM (five kits on SLOOP's layout: 808, 909, ACOUSTIC,
  LOFI, GAMEBOY); 10 voices; a resonant filter and two envelopes; **27 presets**; DIST, CHORUS, REVERB, DELAY on sends
- **8 projects** and an **autosave**: back where you were at power-on
- **SETUP** (HOME held): 8 palettes, a 5 x 7 pixel face or a smooth one, the scene (SUNSET, CAMPFIRE), the CPU meter
- **Install**: `anemoia.fwsc` (the FM-1). Projects saved by the development builds before 1.0 are not read.
