# Changelog

Every Anemoia release. The packages and their build attestations are on the
[releases page](https://github.com/HijolGit/Anemoia/releases); how to install: the
[download page](https://hijolgit.github.io/Anemoia/). Identity: FM-1_2636642 from 2.0.2 (before: FM-1_94Y for release X.Y).
(Dinghy's own history, the platform underneath: [docs/DINGHY-CHANGELOG.md](docs/DINGHY-CHANGELOG.md).)

## 2.4.1 – unreleased

- **INSERT** (FX 6/6), on each track, drums too: **BITS** (15 down to 4), **RATE** (22 kHz down to 1.4 kHz), **COMP**
  (squeezed, then brought up; the page shows how much). All three can be recorded and swayed by an LFO
- **FILTERS** (GLO 2/3, as on SLOOP): a DJ filter on each track and a **MAIN** one on the whole mix, each with its
  resonance (low-pass to the left, high-pass to the right, off in the middle); recordable, LFO-able
- **Hold FX, turn KNOB 3 or 4**: the MAIN FILTER or the track's, by hand (from the scenes too); the other knobs do
  nothing meanwhile
- **A DRUM track's FILTER works**: EDIT 3/5 (TYPE, CUTOFF, RESO, ENV) on the whole kit, its envelope (ENV 2/2) started
  again at each hit. It was never applied before; older projects load with it open, so they sound as they did
- (Projects are now version 18: older ones load with the inserts and the filters off)
- **RAM** on GLO 3/3, under the CPU: the firmware's memory and the POOL's (the effects' buffers)
- **CHORDS' page** no longer draws the steps over its chords
- **No more stuck notes**: a chord could keep ringing after a track left CHORD2 for another generator, through STOP and
  preset changes. Changing a track's generator now lets go of all it had playing, and STOP silences every note still
  sounding

## 2.4 – 2026-12-14

- **Three new scenes**, the same evening on the cat's lake: **CITY** (across the water: a factory, its stacks smoking,
  a crane, the windows coming on one by one, red lights on the beat, a boat far off), **DOOR** (a field, a door standing
  open onto the stars, power lines, a swing that moves by itself, the lake and its sun far off), **DOCK** (a wooden dock
  winding out to the sun, lamp posts along it and in the water, a rowboat, big sunset clouds)
- **CHORD2**, a generator for your own chords: SEQ 1/2, KNOB 2 a step, a key its root (the same key again: none, the
  chord before rings on), its KIND (15: MAJ to AUG, ADD9, MIN9, M7B5..) and VOICE (CLOSE .. +OCT, BASS); SEQ 2/2 its ROLL
  (strummed, up to an 8th apart), the DIV and STEPS (1 to 16). Each chord holds till the next. The roots follow the
  key. A **BLINE** can follow it: the root of the chord sounding, WANDER to its own 3rd or 5th. (Projects are now
  version 16: older ones load as they were)
- **UNDO**: SAVE, then OCT-. Back to before your last edit, three edits deep (until power-off)
- **SEED** (SEQ 3/3, knob 4: TURING, MARKOV, TREE): a new pattern at once, each click; back the other way, the ones
  before again
- **Knobs speed up** when turned fast (2, 4, 6 steps a click): 0 to 100 % in one sweep; slowly, still one step
- **Nine DREAMCORE presets**: VHS PAD, WOBBLE KEYS, MEMORY BOX, WARPED TAPE, LULLABY, FADED ORGAN, DREAM BELL,
  SLOW MOTION, LIMINAL
- **DRIFT past 80 % wobbles** (shown WOBBLE): wider and quicker, as a worn tape. A track's DRIFT already past 80 % will
  now sound so

## 2.3.2 – 2026-12-11

- **TESS**, a fifth reverb type, named after Tessera, whose reverb it is (Rastapopolix's, ported): eight delay lines
  feeding one another, at an eighth of the rate. Deep, dark and smooth; DECAY sets its time, 0.3 to 6 s. It costs less
  than the other four
- **HALL no longer crackles**: its tank was 1,808 samples longer than the memory the reverbs share, and its end was
  written over another effect's memory (and that effect over it)

## 2.3.1 – 2026-12-11

- **ANSWER: DROP, OFFSET, DELAY** (ARP 4/4, and SEQ 3/3 of an ANSWER track): leave out some of its notes each round;
  move it by scale degrees, to answer in harmony (a third, a fifth, an octave, up or down); start it some steps after
  the bar
- **BLINE**, a new generator: a bass under another track. FOLLOW a track: each DIV, BLINE takes the first note it
  plays in that DIV (a CHORDS track: the root of its chord) and holds it till the next, in its own low octave. At 1 BAR,
  a pedal that moves with the tune; at 1/4, a walking bass. WANDER: now and then its 3rd or its 5th instead;
  each note placed nearest the last one, for a steady line
- **MARKOV fixes**: DENS 100 % now plays every step (one step in 128 could stay silent for good, often the first);
  EVOLVE can now walk anew from the first step too (it always started at the second, so a silent step 1 stayed so)
- **ROOT** (SEQ 3/3, TURING, MARKOV, TREE): how often a note is pulled to the key's root, the nearest, so the key
  centre is heard. On the beats as often as ROOT says, between them half as often; OFF, as before. The generator's own
  line is kept: only the notes heard move. Saved in the project (older ones: OFF); a 2.3.1 project does not open in 2.3

## 2.3 – 2026-12-10

- **PITCH** (EDIT 5/5, TUNE): each track up to a semitone down or up, in cents; an LFO and AUTOMATION target, for
  tape wow, vibrato, an old synth's wobble
- **PUNCH-IN loops keep their length at any tempo**: below 110 BPM a LOOP 1/4 did not fit the delay's line and was
  halved, so it sounded as LOOP 1/8 (and under 55 BPM, 1/8 as 1/16). A long slice is now kept at a lower rate (two to
  four frames into one, read back smoothly): every loop is its own length
- **LFOs on time**: their phase is read from where the music is (exact to the audio block, a MIDI clock's too), and
  they move every millisecond: fast ones (1/8, 1/16) no longer step, drift or come in late
- **CHORDS per track**: each CHORDS track has its own chord kind and voicing (SEL 2/3, for the selected track). Both
  can be **automated** and swayed by an **LFO** (targets CHORD, VOICING): a new kind waits for the next chord, and a
  turn recorded keeps only where the knob stopped, not the kinds it went past. Older projects keep their chords
- **QUICK, your own four** (hold SEL): on QUICK, turn ALGO to pick a slot, then turn any knob on any page (SEQ DIV,
  MIDI CH, an LFO's RATE, a sound's CUTOFF..): it goes there, with its track. It works there as on its page, and
  records AUTOMATION where its page's would. Kept by the FM-1, the same in every project; out of the box tempo, key,
  scale and sync
- **Lock a held page** as in SLOOP: SEL (QUICK), FX (PUNCH-IN) or GLO (mutes, solos) held, then HOME: it stays open,
  its knobs and keys live; that button again, or HOME, closes it

## 2.2.1 – 2026-12-10

- **13 scales** (were 6): all the modes of the major scale (PHRYGIAN, LYDIAN, MIXOLYDIAN, LOCRIAN are new),
  **HARMONIC MINOR**, **DOUBLE HARMONIC** major and **BLUES**, for the song (SEL) and for each track (SEL 3/3); the
  knobs go through them in order, the modes first
- **Suspended chords** for the CHORDS tracks (SEL 2/3, CHRD): **DSUS2** and **DSUS4**, made of the scale's own notes
  (the 2nd or the 4th in place of the third, in the key on every degree), and a fixed **SUS2** beside SUS4; CHRD goes
  through the scale's kinds first, then the fixed ones
- The **CAT** scene: a longer tail, lower on its back and hanging straight down, that swings with the music every 3 or 4 bars (in turn): out for
  a beat, back, a little past the other way with its momentum, then still; the stray lit pixels by the cat cleaned
- **NEW PROJECT** (SAVE, then OCT+): start from a template. NONE (empty, the sounds kept), ALL MELODIC (pluck, pad,
  keys, bass), COMBO (a lead, chords and drums already playing, a bass) or ALL ANSWERS (T1 answers the keys, T2 answers
  T1, T3 T2, T4 T3)
- **Hold REC clears all of the track**: its steps, and it goes back to STEP, with ANSWER, EVOLVE and the ARP off
- **The opening**: at power-on the sun rises over the water, and ANEMOIA, by qb, comes up out of the light
- The red line under the knobs while REC is on is gone (the REC button's light shows it)
- A track's **KEY** (SEL 3/3) is now any of the twelve keys, played at the nearest octave (a key set in 2.2 may need
  setting again)

## 2.2 – 2026-12-10

For playing live with other gear, from the first feedback on the video:
- **SYNC MASTER** (GLO 2/2): Anemoia sends its own MIDI clock on USB, 24 a quarter while it plays, START and STOP with
  PLAY, so the rest of the setup follows it
- **QUICK** (hold SEL): the tempo, the key, the scale and SYNC on one page; let go and you are back
- **MIXER** (GLO, tapped once; GLOBAL is now GLO 2/2): a fader for each track, and a **MASTER** on PRESETS for the
  whole mix, kept with the settings
- **A track's own KEY and MODE** (SEL 3/3): transpose a track -11 to +11 semitones and give it its own scale; its
  generator plays in its own key, the keys' lights and REC follow it. Saved in the project; old projects play as before
- **ANSWER can answer an ANSWER**: a chain of answers (T2 answers T1, T3 answers T2...) plays as a canon, each a bar
  later and straying a little more; before, an answer listening to another answer stayed silent

## 2.1.1 – 2026-12-09

- The bar count on the home page goes round the **longest loop** of the four tracks (its steps times its division),
  instead of counting on forever
- **SETUP** (HOME held) shows the version and the identity, FM-1_2636642 (unchanged)

## 2.1 – 2026-12-09

- **10 new presets** (44 in all), the eighties and the dusk: POLY STRINGS, BRASS STAB, SOLO LEAD, SQUARE LEAD, SYNTH
  BASS, SWEEP PAD, FM HALO, SLOW GLIDE, NIGHT BASS, TIDE. With the filter's envelope, and they set the track's voice
  too: LEGATO and GLIDE (SOLO LEAD, SLOW GLIDE, NIGHT BASS), MONO (SQUARE LEAD, SYNTH BASS), WIDTH and DRIFT
- **LFO**: a new shape, **SMOOTH** (a random line with no corners, softer than DRIFT); **REC held** on LFO 1/2 clears
  the selected LFO, after the warning, as it does a track or a lane
- **PUNCH-IN locked to the beat**: each effect begins on the next 16th, so the loops are taken from the grid and repeat
  in time (at once when the music is stopped)
- **SHIFT** for drum tracks (EDIT, OSC, knob 3, -15 to +15): the sounds a generator plays moved along the kit's
  16, so ATLAS, EUCLID and the others can play toms, rides, congas instead of kick, snare and hat; the cells it now
  plays are lit
- **SWING** reads 0 to 100 % (it read 50 to 75 %, the share of the pair; the swing itself is as it was)

## 2.0.2 – 2026-12-08

- Anemoia's own identity on the FM-1: **FM-1_2636642**, the same for every version (until 2.0.1: FM-1_94Y, and
  FM-1_940 was sloopDX's too). Installers and the Firmware Hub now tell Anemoia apart; projects and settings are kept

## 2.0.1 – 2026-12-08

- **A project for new FM-1s**: on an FM-1 that has never run Anemoia, slot 1 holds a project at the first start
  (SAVE, white key 1): 70 BPM, D# minor. Only once, only in an empty slot; nothing changes for those who already use
  Anemoia
- **DUCKING** (FX 5/5): the tracks that are not drums turned down on each beat (or each kick of a drum track) and
  brought back up over RELEASE (50 to 600 ms), the pump; DUCK 0 to 100 %, AUTOMATION and the LFOs reach it
- **ANSWER HOLD** (SEQ 2/2, K4): the answer's notes held 1 to 16 steps (each ends when the next comes): long answer
  basses
- **BACKUP / RESTORE** of the projects, the autosave and the settings to a file, on the
  [download page](https://hijolgit.github.io/Anemoia/#backup) (Chrome or Edge, over USB)

## 2.0 – 2026-12-08

For the ambient box: less flat, wider, warmer. With a [guide](https://github.com/HijolGit/Anemoia/blob/main/docs/GUIDE.md).

- **WIDTH** and **DRIFT** (EDIT 4/4), per track: a second oscillator a little out of tune, and the notes spread left
  and right; each voice wandering slowly in pitch and brightness, as old analogue ones
- **DELAY** (FX 3/5): TONE (the repeats darker, or as bright as they come) and **WIDE** (the right side's repeats
  later: stereo); its repeats waver a little with TAPE
- **COLOR** (FX 4/5): DRIVE, the chorus's rate, **TAPE** (on the whole mix: a soft saturation, wow and flutter) and
  **AGE** (the highs dulled, a hiss)
- Long divisions: **1/2, 1 BAR, 2 BARS** (SEQ 2/2); a long step's note held most of it, the generators' too (no swing
  there)
- Seven **AMBIENT** presets at the end of the bank: DUSK PAD, SNOW PAD, TAPE STRINGS, HAZE, DEEP DRONE, CHIP DREAM,
  GLASS SWELL (each sets its track's WIDTH and DRIFT)
- AUTOMATION and the LFOs reach the new knobs (the delay's TONE and WIDE, TAPE, AGE, a track's WIDTH and DRIFT)
- A third scene, **CAT** (HOME again, SELECT): a seal-point cat seen from behind, sitting on a dark hill above a lake,
  watching the sunset; backlit, its fur rimmed with light, its ears glowing; the sun's halo breathing, its road of light
  shimmering on the water, ripples, the birds going home
- **Chords recorded on the steps**: on the REC page (STEP or LIVE), keys pressed together go on the same step, up to
  three notes; a STEP track with chords plays them with its voices together
- **METRONOME** (GLOBAL, KNOB 3): OFF, REC (while REC is on) or ON; a click each beat, higher on the bar's first. The
  home screen counts the bars and beats (top right: 12.3)
- **DUCKING** (FX 5/5): the tracks that are not drums turned down on each beat (or each kick of a drum track) and
  brought back up over RELEASE (50 to 600 ms): the pump. DUCK 0 to 100 %; AUTOMATION and the LFOs reach DUCK and
  RELEASE
- **ANSWER HOLD** (SEQ 2/2, K4): the answer's notes held 1 to 16 steps (each ends when the next comes): long answer
  basses
- **OVERLAP** (SEQ 3/3, for TURING, MARKOV, TREE, EUCLID): some notes held long, sounding on under the next ones
  (deep pads); HOLD: 2 to 8 steps; three long notes a track at most (the oldest ends first). Turning it on says it may
  cause CPU spikes
- **12 voices** (were 10)
- Projects version 13 (the steps' chords); those of 1.2 open as they were, sounding as they did (no TAPE, no AGE, the delay in the middle)

## 1.2 – 2026-12-07

- **LFOs** (LFO 1/2): four, each on any knob that sweeps (on the selected track, or the effects): SINE, TRIANGLE, SAW,
  SQUARE, S&H, DRIFT; 8 bars to a 16th on the tempo, starting again with PLAY; DEPTH up and down round the knob's
  value (a knob, AUTOMATION or a preset moving it: it sways round the new value)
- **PUNCH-IN**: FX held + a white key, on the whole mix: LOOP 1/4, 1/8, 1/16, 1/32, 1/8T, STUTTER (an 8th halved each
  beat), LP SWEEP, HP SWEEP (two beats). The loops borrow the delay's memory (no echoes meanwhile). FX tapped: its
  pages, as before
- Two generators: **EUCLID** (HITS spread evenly over the steps, ROTATE, the NOTE or the drum) and **TREE** (a row of
  cells living by a RULE, a generation each time round; DENS, SPAN), drawn as a tree that grows: a generation a level
  of branches, a live cell a branch, the one playing lit; sown anew, a sapling again
- **MARKOV DROP** (SEQ 2/2): notes of the walk left out, anew each time round
- **LIGHTS** (SETUP 2/2): the keys PLAYED, SCALE (its notes glow), TRACK (and the track's notes light up) or OFF; the
  buttons ON, DIM or OFF; to play in the dark, KEYS DARK (every key glows, the notes played lit bright) and
  BUTTONS GLOW (all glow, the page's bright)
- **VOICE** (EDIT 4/4), per track: POLY, **MONO** (one voice, the last key held; let go, the key under sounds again)
  or **LEGATO** (and tied notes slide on without attacking again); **GLIDE** from the last note, OFF to ~1 s (POLY
  too: each new note slides from the track's last)
- Octaves **-2..+2** (OCT- OCT+, and each track's)
- The home screen: T2 and T4 named on the right, the four squares in the middle; no more marks beside them
- Projects version 11 (room kept in each track for what comes); those of 1.0 and 1.1 open as they were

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
