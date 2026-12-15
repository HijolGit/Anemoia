# Anemoia guide

<p align="center"><img src="media/cat.gif" width="300" alt="CAT: a cat seen from behind on a hill, watching the sun set over a lake"></p>

This guide starts with a first song, then goes through each part of the FM-1 in the order you'll probably reach it,
and ends with a few recipes. The [README](../README.md#controls) has a one-table summary of the controls. Everything
here also works in the [browser simulator](https://hijolgit.github.io/Anemoia/sim/), so you can try it before you
flash.

- [The idea](#the-idea)
- [Your first minute](#your-first-minute)
- [The buttons](#the-buttons)
- [Tracks and the home page](#tracks-and-the-home-page)
- [Generators (SEQ)](#generators-seq)
- [Recording](#recording)
- [Sound (PRESETS, EDIT, ENV)](#sound-presets-edit-env)
- [Effects (FX)](#effects-fx)
- [Movement: ARP, EVOLVE, ANSWER](#movement-arp-evolve-answer)
- [LFOs and AUTOMATION](#lfos-and-automation)
- [Projects](#projects)
- [Setup, lights, scenes](#setup-lights-scenes)
- [Recipes](#recipes)
- [CPU and voices](#cpu-and-voices)

## The idea

Anemoia has **four tracks** that share **one scale** and **twelve voices**. Each track either plays its own steps
(STEP) or hands the job to a **generator** that writes the notes for you and keeps changing them. You shape the
music more than you write it: pick a generator, turn its knobs, and let it play.

Every page works the same way. The **four knobs** on top change the four values shown at the top of the screen,
and the picture below shows what they do. A button **tapped** opens its page; tapped again, it moves to the page's
next panel (1/2, 2/2…). **SELECT** also moves between panels. A button **held** does something else (written
below). Nothing asks for confirmation, and every list stops at its ends. Turned **fast**, a knob speeds up (2, 4, then
6 steps a click), so 0 to 100 % is one sweep; turned slowly it moves one step at a time. Made a mistake? **SAVE, then
OCT-** undoes it (three times back; see [Projects](#projects)).

## Your first minute

1. Press **PLAY**. The demo project plays on its four tracks.
2. Turn **ALGO** to pick a track (T1 to T4). Its square lights on the home page.
3. Turn **PRESETS**: the track's sound changes right away.
4. Press **SEQ** and turn **KNOB 1** (MODE) to give the track another generator: TURING, MARKOV, TREE…
5. Press **SEL**, then use KNOB 1 to change the **scale** and KNOB 2 to change the **root**. All four tracks follow.
   The scales: the seven modes of the major scale (MAJOR, DORIAN, PHRYGIAN, LYDIAN, MIXOLYDIAN, MINOR, LOCRIAN),
   HARMONIC MINOR, DOUBLE HARMONIC, the two PENTATONICS, BLUES and CHROMATIC.
6. Press **HOME** to come back, and **HOME** again to see a scene.

## The buttons

| Button | Tapped | Held |
| --- | --- | --- |
| PLAY | start / stop | |
| HOME | the four tracks; again: a scene | SETUP (palette, text, scene, LIGHTS) |
| SEL | the scale and root; 2/3: the track's chords; 3/3: the track's own KEY and MODE | QUICK: your four knobs |
| SEQ | the generator; 2/2: division, steps; 3/3: OVERLAP, SEED | |
| EDIT | the sound: OSC, MIX/OPS, FILTER, VOICE, TUNE | |
| ENV | the amp envelope; 2/2: the filter's | |
| FX | sends, REVERB, DELAY, COLOR, DUCKING, INSERT | + a white key: PUNCH-IN; + KNOB 3: the MAIN FILTER, KNOB 4: the track's |
| ARP | the arpeggiator; EVOLVE; ANSWER; ANSWER's DROP, OFFSET, DELAY | |
| REC | REC on / off | clear the track, all of it (on LFO 2/2: the lane) |
| LFO | the 4 LFOs; 2/2: AUTOMATION | |
| SAVE | the 8 projects; OCT+: a NEW PROJECT; OCT-: UNDO | |
| GLO | the MIXER; 2/3: the FILTERS (the track's, the MAIN); 3/3: MIDI, sync, METRONOME, CPU, RAM | + white keys 1-4 mute, 5-8 solo |
| OCT- / OCT+ | the keys' octave, -2 to +2 | |

The encoders: **SELECT** sets the tempo on the home page and moves between panels elsewhere; **ALGO** picks the
track; **PRESETS** goes through the sound bank (on a DRUM track: the kits).

## Tracks and the home page

<p align="center"><img src="media/home2.png" width="240" alt="Home: the four tracks, the sun behind them"></p>

The home page shows the four tracks as squares (T1 and T3 on the left, T2 and T4 on the right), with the tempo and
scale at the top and the bar and beat counting on the right while it plays. The count goes round the longest loop of the four tracks
(its steps times its division): with an 8-bar track it runs 1.1 to 8.4, then starts again. The battery is at the bottom right.
The knobs here are the selected track's **VOLUME**, **OCTAVE** (-2 to +2), **SWING** (0 %: straight, 100 %: every second 16th as late as it goes) and **PAN**.

Hold **GLO** and press white keys 1-4 to **mute** tracks, or 5-8 to **solo** them.

Tap **GLO** for the **MIXER**: a fader for each track on KNOBS 1-4, and the **MASTER** on PRESETS (the whole mix,
before the FM-1's own volume knob; kept with the settings). Muted tracks are dim, soloed ones marked S.

## Playing live: QUICK

**Hold SEL**: the QUICK page puts four knobs of your choice under your hand, whatever page you were on. Out of the
box they are the **TEMPO**, the **KEY**, the **SCALE** and **SYNC**. Let go of SEL and you are back where you were.

**Your own four**: on QUICK, turn **ALGO**: PICK starts, for slot 1 (turn ALGO again for 2, 3, 4), and a message
stays at the foot. Let go of SEL, go to any page and turn the knob you want: it goes in that slot, with its track
(T2's CUTOFF stays T2's; an LFO page's knob, that LFO's). HOME leaves the slot as it was. A slot is only ever
replaced, never emptied. The four are the FM-1's, the same in every project. **Any knob of any page** can go there
(SEQ's DIV, a generator's settings, the ARP, an LFO's RATE, MIDI CH..), and the tempo (SELECT on the home page); not
REC's, SAVE's or a scene's. On QUICK it works as on its page: a list steps the same, and a knob that AUTOMATION
records is recorded from QUICK too. A slot is that knob on that page: if the page changes with the generator (SEQ),
the slot follows it.

**Locking a held page**, as in SLOOP: while holding **SEL** (QUICK), **FX** (PUNCH-IN) or **GLO** (mutes and solos),
press **HOME**: the page stays when you let go, its knobs and keys live. That button again, or HOME, closes it.

## A track's own key and mode (SEL 3/3)

Tap **SEL** three times (or turn SELECT on the SEL pages): **KEY** gives the selected track its own key, any of the
twelve (SONG: as the song), played at the nearest octave, up to 6 semitones up or 5 down, and **MODE** gives it its own scale (SONG: the song's). Its generator plays the same
degrees, in its own key and mode: T2 in F DORIAN over a song in D# MINOR, or a TURING line a fifth up. The keyboard
lights and the notes you record follow the selected track's key. ALGO picks the track; drum tracks have no key.

## Generators (SEQ)

<p align="center">
<img src="media/atlas.png" width="200" alt="ATLAS">
<img src="media/tree.png" width="200" alt="TREE">
<img src="media/balls.png" width="200" alt="BALLS">
</p>

SEQ 1/3 holds the **MODE** (KNOB 1) and that generator's three knobs:

| Mode | What it does | Knobs 2-4 |
| --- | --- | --- |
| STEP | plays the steps you wrote | |
| TURING | a looping shift register: locked it repeats, open it drifts | CHANGE, RANGE, DENSITY |
| CHORDS | progressions from the scale | PROG, BARS, HIT |

What a CHORDS track's chords are is set on **SEL 2/3**, for the selected track (each has its own): **CHRD** DIA3 and DIA7 (the scale's triads and sevenths), DSUS2 and
DSUS4 (the scale's 2nd or 4th instead of the third: suspended, and still in the key on every degree), then the fixed
kinds MAJ, MIN, DOM7, MAJ7, MIN7, SUS2, SUS4, POW; **VOIC** spreads them (CLOSE, OPEN, INV1, INV2, +OCT).
Both can be **automated** (turn them with REC on while it plays) and swayed by an **LFO** (target CHORD or VOICING:
S&H gives a new colour each cycle). A new kind waits for the next chord, it never changes one already sounding; and
a turn recorded keeps only the kind where the knob stopped, not the ones it went past.
| ATLAS | a map of nine drum patterns | X, Y, DENS |
| MARKOV | a walk over the scale, small steps or leaps | LEAP, DENS, SPAN |
| BALLS | balls bouncing in a box; a wall hit is a note | SPEED, ANGLE, BALLS |
| ANSWER | replays the keys, or another track, a bar later | LISTEN, VARY, FADE |
| EUCLID | hits spread evenly over the steps | HITS, ROTATE, NOTE |
| TREE | cells living by a rule, drawn as a growing tree | RULE, DENS, SPAN |
| BLINE | a bass line under another track: its note each DIV, held till the next | FOLLOW, WANDER |
| CHORD2 | your own chords, one a step, each held till the next | STEP, KIND, VOICE |

**CHORD2** is a chord progression you write. On SEQ 1/2, **KNOB 2** picks a **STEP** (the grid shows them, their chords
named), and a **key** gives that step its **root** (the same key again empties the step: the chord before rings on
through it). **KIND** (KNOB 3: MAJ, MIN, 7, MAJ7, MIN7, SUS2, SUS4, 6, MIN6, ADD9, MIN9, DIM, M7B5, AUG, 5) and **VOICE**
(KNOB 4: CLOSE, OPEN, INV1, INV2, +OCT, BASS: the root an octave down too) belong to the step. Each chord lasts **till
the next one**. **SEQ 2/2**: the step's **ROLL** (KNOB 1: the notes one after another, lowest first, up to an 8th
apart: strummed), the **DIV** (how long a step is; 1 BAR to start) and **STEPS** (1 to 16). The roots follow the key:
change it (SEL), and the progression moves with it. A **BLINE** following a CHORD2 track plays the root of the chord
sounding (each DIV of its own), and its WANDER goes to that chord's own 3rd or 5th.

**SEQ 2/2** sets the **DIV** (2 BARS down to 1/32, triplets too) and the number of **STEPS** (4 to 64). On longer
tracks, PAGE picks which 16 steps the white keys show. KNOB 4 depends on the mode: **RANDOM** (ATLAS), **DROP**
(MARKOV: notes left out, differently each time round) or **HOLD** (ANSWER: how long each answer note lasts, up to 16
steps). On a STEP track, the white keys switch the steps on and off.

**SEQ 3/3** appears for TURING, MARKOV, TREE and EUCLID: **OVERLAP** holds some notes long, so they keep sounding
under the next ones, and **HOLD** sets how long (2 to 8 steps). This is good for ambient pads. It uses more voices,
so a warning appears when you turn it on. **SEED** (knob 4; TURING, MARKOV, TREE) starts the generator from another
pattern at once: each click a new one, and turning back finds the ones before again. EVOLVE then changes that one.

**BLINE** is a bass under another track. **FOLLOW** (knob 2) says which one; each DIV (SEQ 2/2) BLINE takes that
track's note and holds it till the next DIV, in its own low octave. Following a melody at 1/4, it takes the first
note the melody plays in each quarter; at 1 BAR, the first note of each bar: a pedal that moves with the tune.
Following a CHORDS track, it plays the root of the chord, in time with its changes. **WANDER** (knob 3) moves the
bass now and then to the 3rd or the 5th of that note (in the scale: of the chord, under a CHORDS track), so the line
walks instead of sitting on the roots. Each note is placed where it is nearest the last one (in the bass's octave or
the one below): a steady line, steps and small leaps, never a jump across the keyboard.

**ROOT** (SEQ 3/3, knob 3; TURING, MARKOV, TREE) pulls notes to the key's root, the nearest one, so the key centre is
heard: on the beats as often as ROOT says, between them half as often. OFF is the generator as it is; 50 % anchors it;
100 % lands on the root on most beats. The line itself is kept (MARKOV's walk, TURING's loop): only the notes heard
move. It follows the track's own key (SEL 3/3).

<p align="center"><img src="media/overlap.png" width="240" alt="OVERLAP: long notes under the walk"></p>

## Recording

Tap **REC** to turn recording on. On the REC page:

- **STEP**: each key you press goes on the current step, and the cursor moves on. Keys pressed together go on the
  same step as a **chord** (up to three notes). KNOB 2 moves the cursor, KNOB 3 sets the gate.
- **LIVE**: play along while it runs, and the notes land on the grid (KNOB 2 sets the track's division, the grid they land on).

With REC on and the music playing, any knob you turn that sweeps is also recorded as **AUTOMATION** (see below). The REC
button stays lit while REC is on.

**Hold REC** to clear the track; a warning comes first. It clears all of it: the steps, and the track goes back to
STEP, with its generator, ANSWER, EVOLVE and the ARP off. The **METRONOME** (GLO, KNOB 3) clicks during REC, always,
or never.

## Sound (PRESETS, EDIT, ENV)

Turn **PRESETS** to go through the 53 sounds. Seven are **AMBIENT** pads (slow, wide, drifting); ten, from POLY STRINGS on, lean on the eighties and the dusk, and set the track's voice too (SOLO LEAD and SLOW GLIDE play LEGATO with a GLIDE, SYNTH BASS MONO). The last nine are **DREAMCORE**: worn, wobbly, half remembered (VHS PAD, WOBBLE KEYS, MEMORY BOX, WARPED TAPE, LULLABY, FADED ORGAN, DREAM BELL, SLOW MOTION, LIMINAL). On a DRUM
track it picks between the five kits (808, 909, LOFI, GAMEBOY, ACOUSTIC), each with 16 sounds on the white keys.

**EDIT** goes deeper:

1. **OSC**: the ENGINE (SUB, CHIP, FM, DRUM) and its wave, kit or algorithm. On a DRUM track, knob 3 is **SHIFT** (-15 to +15): it
   moves the sounds a generator plays along the kit's 16, so ATLAS or EUCLID can play toms, rides or congas instead of
   kick, snare and hat. The cells they now play are lit. STEP tracks and the keys are not moved.
2. **MIX** (SUB: sub-octave, noise, pulse width) or **OPS** (FM: the operators' ratios, the modulation decay).
3. **FILTER**: TYPE, CUTOFF, RESO, how much the filter envelope moves it. On a DRUM track the filter is on the whole
   kit, and its envelope (ENV 2/2) starts again at each hit: a low cutoff with some ENV gives a snap to every hit.
4. **VOICE**: POLY, MONO or LEGATO; **GLIDE** between notes; **WIDTH** (a second, slightly detuned oscillator, the
   notes spread left and right); **DRIFT** (the pitch and tone wander slowly, like an old analogue synth; past 80 % it becomes **WOBBLE**: wider and quicker, a worn tape's).
5. **TUNE**: the track's **PITCH**, up to a semitone down or up (in cents). Put an **LFO** on PITCH for the analogue
   wobbles: a slow SINE or SMOOTH at a small depth is tape wow, a fast SINE a vibrato, S&H a broken old synth. It can be
   automated too.

**ENV** has the amp's ADSR, then the filter's (on a DRUM track, the filter's alone: each sound of the kit keeps its own
shape).

## Effects (FX)

Tap **FX** to cycle through its six pages:

1. **SENDS**: how much of the selected track goes to DIST, CHORUS, REVERB and DELAY.
2. **REVERB**: TYPE (ROOM, HALL, PLATE, SPRING, TESS), DECAY, TONE, MOD. **TESS** is named
   after [Tessera](https://github.com/Rastapopolix/tessera), whose reverb it is: deep, dark and smooth, a cloud
   more than a room. Its DECAY is a time, 0.3 s to 6 s; TONE how much of its highs it keeps; MOD a slow drift of its
   lines.
3. **DELAY**: TIME (on the tempo), FEEDBACK, TONE (darker repeats), WIDE (a later right side, for stereo).
4. **COLOR**: DRIVE, the chorus's rate, **TAPE** (saturation, wow and flutter on the whole mix), **AGE** (dull highs,
   a little hiss).
5. **DUCKING**: **DUCK** (0 to 100 %), **SOURCE** (on each BEAT, or on each KICK of a drum track), **RELEASE** (50
   to 600 ms). Every track that is not a drum track ducks, along with its sends, and comes back up: the pump.
6. **INSERT**: the selected track's own effects, on everything it plays (drums too), before its sends: **BITS**
   (OFF, then 15 down to 4 bits: grit), **RATE** (OFF, then each sample held longer, 22 kHz down to 1.4 kHz: aliasing,
   an old sampler's), **COMP** (squeezes the loud parts, then brings the whole up: denser; the bar shows how much it
   squeezes now). All three can be recorded and swayed by an LFO. The track's filter is on GLO 2/3.

<p align="center">
<img src="media/ducking.png" width="240" alt="DUCKING: the pump over a bar">
</p>

### PUNCH-IN

**Hold FX** and press a white key to play an effect on the whole mix for as long as you hold it:

| Key | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Effect | LOOP 1/4 | LOOP 1/8 | LOOP 1/16 | LOOP 1/32 | LOOP 1/8T | STUTTER | LP SWEEP | HP SWEEP |

**Hold FX and turn KNOB 3 or 4**: the MAIN FILTER, on the whole mix, or the selected track's FILTER (both on GLO
2/3), for a sweep by hand: the other knobs do nothing while FX is held, and letting go of FX leaves the page as it
was. It works from the scenes too.

Each effect is locked to the beat: it begins on the next 16th while the music plays (at once when it is stopped), so
the loops repeat in time. The loops borrow the delay's memory, so the delay is silent while one plays.

## Movement: ARP, EVOLVE, ANSWER

<p align="center"><img src="media/answer.png" width="240" alt="ANSWER"></p>

- **ARP 1/4, the arpeggiator**: UP, DOWN, UP-DN, RANDOM, PLAYED; RATE, OCTAVES, LATCH.
- **ARP 2/4, EVOLVE**: EVERY 1 to 16 bars, **AMOUNT** of the track changes a little; **GRAVITY** pulls it back
  toward what you wrote.
- **ARP 3/4, ANSWER**: turns the track into an answer. **LISTEN** sets what it answers (the keys, or another track),
  **VARY** how far it strays, and **FADE** how many times it repeats a phrase from the keys, each time softer. With
  **HOLD** (SEQ 2/2) the answer's notes run long and joined: an answer bass under a lead. An answer can listen to
  another answer: T2 answers T1, T3 answers T2, T4 answers T3, each a bar later and each straying a little more, a
  canon. Two answers listening to each other pass a phrase back and forth, changing it each time.
- **ARP 4/4** (also SEQ 3/3 of an ANSWER track): **DROP** leaves out some of the answer's notes, anew each round;
  **OFFSET** moves the answer by scale degrees (+2 a third, +4 a fifth, +7 an octave; down too): answers in harmony;
  **DELAY** starts it so many steps after the bar, so it lands off the downbeat.

## LFOs and AUTOMATION

<p align="center"><img src="media/automation.png" width="240" alt="AUTOMATION: a lane"></p>

**LFO 1/2** has four LFOs. White keys 1-4 pick one; then KNOB 1 sets the **TARGET** (any knob that sweeps, on a track
or in the effects), KNOB 2 the **SHAPE** (SINE, TRIANGLE, SAW, SQUARE, S&H, DRIFT, SMOOTH: a random line with no corners), KNOB 3 the **RATE** (8 bars to a
16th, on the tempo) and KNOB 4 the **DEPTH**. **Hold REC** here to clear the selected LFO (a warning comes first).

**LFO 2/2** lists the **AUTOMATION** lanes (up to 8) that you recorded with REC on. KNOB 1 picks a lane and KNOB 2
mutes it; white keys 1-8 also mute lanes. Hold REC on this page to clear the selected lane.

## Projects

Press **SAVE** to see the 8 projects. **Tap** a white key to load one; **hold** it for one second to save there.

**OCT+** on the SAVE page opens **NEW PROJECT**: pick a template with KNOB 1 (or SELECT) and press OCT+, or press white
key 1-4 for one directly (OCT- goes back). Every template empties the music (steps, generators, LFOs, automation);
the effects, the tempo and the scale stay.

**OCT-** on the SAVE page is **UNDO**: the music goes back to before your last edit (a knob turned, a step, a recording,
a clear, a project loaded, a template). It remembers the last **three** edits; the message says how many are left. An edit
is everything you do until you stop for a second. UNDO is kept until you power off, not saved.
- **NONE**: empty, and the sounds you had stay.
- **ALL MELODIC**: four melodic sounds, each in its register (FM PLUCK, GLASS PAD, RHODES, DEEP SUB), all STEP.
- **COMBO**: a lead (SOLO LEAD, STEP), chords already playing (SOFT PAD, CHORDS), a bass (SYNTH BASS, STEP) and drums
  already playing (ATLAS).
- **ALL ANSWERS**: a chain. T1 answers what you play on the keys, T2 answers T1, T3 answers T2, T4 (a held bass)
  answers T3, each a bar later and a little different.

The new project is not saved until you hold a key to save it.
Anemoia also saves on its own: at power-on, the music is where you left it. Projects from earlier versions open as
they were.

To keep them on your computer, use **BACKUP TO A FILE** on the
[download page](https://hijolgit.github.io/Anemoia/#backup) (Chrome or Edge, the FM-1 connected by USB): you get a
`.anemoia` file with your 8 projects, the autosave and your settings. **RESTORE FROM A FILE** puts them back, for
example after trying another firmware.

## Setup, lights, scenes

<p align="center">
<img src="media/sunset.gif" width="200" alt="SUNSET">
<img src="media/campfire.gif" width="200" alt="CAMPFIRE">
<img src="media/cat.gif" width="200" alt="CAT">
</p>

**Hold HOME** for SETUP (it also shows the version, and the identity FM-1_2636642 that installers see): the **PALETTE** (7 pastel inks on dark, one on warm paper), the **TEXT** face and the
**SCENE** (SUNSET, CAMPFIRE, CAT, CITY, DOOR, DOCK). Tap HOME twice to watch the scene; SELECT turns to the next one.
Its wind follows the tempo, and the cat watches the sunset. CITY, DOOR and DOCK are the same evening on the cat's lake:
the city across the water (its windows coming on, red lights blinking on the beat), a door standing open onto the stars
in a field, a wooden dock winding out to the sun among lamp posts.

SETUP 2/2 is **LIGHTS**: the keys show what's PLAYED, the SCALE, the TRACK, or nothing; the buttons are ON, DIM or
OFF. To play in the dark, set **KEYS DARK** (every key glows, played notes brighter) and **BUTTONS GLOW**.

**GLO 2/3, FILTERS**, as on SLOOP: two DJ filters, the selected track's (knobs 1, 2: FILTER, RESO) and the MAIN one
on the whole mix (knobs 3, 4). Each is off in the middle; turned left, a low-pass closing (down to about 150 Hz);
right, a high-pass opening. RESO adds a peak at the cutoff. All four can be recorded and swayed by an LFO.

**GLO 3/3** has the MIDI channel, **SYNC**, the METRONOME, the **CPU** (its average and its peaks), and the **RAM**
(the firmware's variables, of 96 KB) and the **POOL** (the effects' and the screen's big buffers), both fixed by the
build (in the simulator: shown on the FM-1 only). SYNC:
**AUTO** follows a MIDI clock when one comes (USB or the TRS jack), **INT** ignores it, **MASTER** sends Anemoia's
own clock out on USB MIDI (24 a quarter while it plays, START and STOP with PLAY) for the rest of your gear.

## Recipes

**An ambient bed.** T1: an AMBIENT preset (DUSK PAD), MARKOV at a slow DIV (1/2 or 1 BAR), OVERLAP 40 %, HOLD 6.
FX: send it to a HALL reverb with a long DECAY and some DELAY with WIDE up. COLOR: TAPE 40, AGE 30. On the sound
itself, EDIT 4/4: WIDTH and DRIFT up.

**The pump.** A drum track with a kick (ATLAS, or EUCLID on the kick note), a pad on another track. FX 5/6: DUCK 60
%, SOURCE KICK, RELEASE around 300 ms. Without drums, SOURCE BEAT does the same.

**An answer bass.** T1 plays a lead (TURING or MARKOV). T4: a bass preset, ARP 3/4 ANSWER ON, LISTEN T1, VARY low.
SEQ 2/2: HOLD 8. T4 now answers T1's bar with long, joined bass notes, an octave or two down (HOME, OCTAVE).

**A slowly changing song.** STEP tracks with your own phrases, EVOLVE every 4 bars with AMOUNT low and GRAVITY
medium: the phrases change and keep coming back. Record a filter sweep with REC on, and add an LFO on the reverb's
MOD.

## CPU and voices

Twelve voices are shared by the four tracks. Long reverbs, OVERLAP, WIDTH and many held notes all add up. Watch
**CPU** on the GLO page: if the peaks get close to 100 %, lower OVERLAP, use fewer wide voices, or shorten the
releases. A crackle means a peak went over 100 %.
