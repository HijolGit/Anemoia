/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia: the bank of sounds, PRESETS. A preset is a whole patch (anm_voice.h): turned to, it replaces the selected
 * track's sound at once (heard at the next note). Every field 0..127 unless said:
 *   engine, SUB wave, CHIP wave, pulse width, sub, noise, filter type, cutoff, reso, filter env amount,
 *   amp A D S R, filter A D S R
 * FM: the algorithm, ops 2..4's ratios, the index, its decay, the feedback come last (after DRUM's kit).
 * The times are indices (anm_tables.h): 0 = 1 ms, 32 = 10 ms, 56 = 50 ms, 64 = 90 ms, 72 = 160 ms, 80 = 290 ms,
 * 88 = 0.5 s, 96 = 0.9 s, 104 = 1.6 s, 112 = 2.8 s. The cutoffs: 40 = 180 Hz, 56 = 420 Hz, 64 = 650 Hz,
 * 72 = 1 kHz, 88 = 2.4 kHz, 104 = 5.7 kHz. */
#pragma once

typedef struct { const char *name; anm_patch_t p; } anm_preset_t;

static const anm_preset_t ANM_PRESETS[] = {
    /*                    eng      wave        chip      pw  sub noi  flt     cut res env   A   D    S    R    fA  fD   fS  fR */
    {"INIT",          {ENG_SUB, SUBW_SAW,    CHIPW_4B, 64,  0,  0, FLT_LP, 127,  0,  0,  0, 64, 127,  56,  0, 64,   0, 56}},
    {"DEEP SUB",      {ENG_SUB, SUBW_SINE,   CHIPW_4B, 64, 90,  0, FLT_LP,  60,  0,  0,  8, 80, 110,  62,  0, 64,   0, 60}},
    {"ACID",          {ENG_SUB, SUBW_SAW,    CHIPW_4B, 64,  0,  0, FLT_LP,  34,105, 95,  0, 72,  90,  48,  0, 70,   0, 48}},
    {"PLUCK BASS",    {ENG_SUB, SUBW_SQUARE, CHIPW_4B, 64, 50,  0, FLT_LP,  40, 30, 80,  0, 82,  40,  60,  0, 66,   0, 60}},
    {"RUBBER BASS",   {ENG_SUB, SUBW_PULSE,  CHIPW_4B, 30,  0,  0, FLT_LP,  50, 70, 70,  4, 76,  70,  56,  0, 60,  10, 56}},
    {"DRONE",         {ENG_SUB, SUBW_SAW,    CHIPW_4B, 64, 80,  0, FLT_LP,  50, 60,  0,100,100, 127, 110,  0, 64,   0, 64}},
    {"SOFT PAD",      {ENG_SUB, SUBW_SAW,    CHIPW_4B, 64, 30,  0, FLT_LP,  64, 20, 30, 96,100, 100, 104,100,100,  60,104}},
    {"GLASS PAD",     {ENG_SUB, SUBW_TRI,    CHIPW_4B, 64,  0,  0, FLT_LP, 110,  0,  0, 88, 96, 110, 106,  0, 64,   0, 64}},
    {"WARM KEYS",     {ENG_SUB, SUBW_SQUARE, CHIPW_4B, 64,  0,  0, FLT_LP,  70, 15, 40,  2, 92,  50,  80,  0, 88,  20, 80}},
    {"BELL",          {ENG_SUB, SUBW_SINE,   CHIPW_4B, 64,  0,  0, FLT_LP, 127,  0,  0,  0,100,   0, 100,  0, 64,   0, 64}},
    {"WOODY",         {ENG_SUB, SUBW_TRI,    CHIPW_4B, 64, 30,  0, FLT_LP,  46, 55, 70,  0, 78,   0,  66,  0, 66,   0, 64}},
    {"PULSE LEAD",    {ENG_SUB, SUBW_PULSE,  CHIPW_4B, 40,  0,  0, FLT_LP,  80, 30, 30,  6, 80, 100,  70,  0, 80,  50, 70}},
    {"BREATH",        {ENG_SUB, SUBW_SINE,   CHIPW_4B, 64,  0, 70, FLT_LP,  78, 40, 20, 90, 90,  90,  96, 90, 90,  90, 96}},
    {"HAT",           {ENG_SUB, SUBW_SINE,   CHIPW_4B, 64,  0,127, FLT_HP, 110, 20,  0,  0, 48,   0,  44,  0, 48,   0, 44}},
    /* FM (Felucca's DIGITAL presets, its four operators: ALG, R2..R4 as FM_RATIO indices, INDEX, MODDEC, FEEDBACK) */
    {"RHODES",        {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,   0,  85,  35,  55, 0, 64, 0, 64, 0, 4, 1, 1, 14, 26, 35, 0}},
    {"DX RHODES",     {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,   0,  82,  40,  55, 0, 64, 0, 64, 0, 4, 1, 1, 14, 85, 45, 0}},
    {"WURLI",         {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,   0,  75,  30,  45, 0, 64, 0, 64, 0, 4, 1, 2, 3, 62, 35, 8}},
    {"CLAV",          {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,   0,  58,  34,  18, 0, 64, 0, 64, 0, 3, 1, 3, 5, 90, 25, 20}},
    {"FM PIANO",      {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,   0,  86,  30,  48, 0, 64, 0, 64, 0, 4, 1, 2, 13, 74, 30, 12}},
    {"MUSIC BOX",     {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,   0,  90,   0,  75, 0, 64, 0, 64, 0, 4, 4, 3, 9, 45, 75, 0}},
    {"MARIMBA",       {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,   0,  80,   0,  60, 0, 64, 0, 64, 0, 4, 4, 1, 1, 60, 30, 0}},
    {"KALIMBA",       {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,   0,  78,   0,  58, 0, 64, 0, 64, 0, 4, 4, 1, 6, 52, 24, 0}},
    {"FM GLASS",      {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,  62,  92, 112,  92, 0, 64, 0, 64, 0, 4, 2, 1, 5, 34, 100, 0}},
    {"FM BASS",       {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,   0,  60,  70,  25, 0, 64, 0, 64, 0, 0, 1, 1, 1, 34, 40, 8}},
    {"STEEL DRUM",    {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,   0,  88,   0,  66, 0, 64, 0, 64, 0, 4, 2, 2, 2, 45, 45, 0}},
    {"TUBE BELL",     {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,   0, 100,   0,  90, 0, 64, 0, 64, 0, 4, 6, 1, 13, 50, 90, 0}},
    {"FM PLUCK",      {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,   0,  78,   0,  54, 0, 64, 0, 64, 0, 4, 2, 1, 3, 70, 15, 0}},
    /* AMBIENT: slow, wide, wandering (each sets its track's WIDTH and DRIFT too: ANM_PRESET_AMB below) */
    /*                    eng      wave        chip      pw  sub noi  flt     cut res env   A   D    S    R    fA  fD   fS  fR */
    {"DUSK PAD",      {ENG_SUB, SUBW_SAW,    CHIPW_4B, 64, 20,  6, FLT_LP,  60, 20, 30,104,100, 110, 108,108,110,  80,108}},
    {"SNOW PAD",      {ENG_SUB, SUBW_TRI,    CHIPW_4B, 64,  0, 18, FLT_LP,  88, 10, 10,100,100, 120, 112,  0, 64,   0, 64}},
    {"TAPE STRINGS",  {ENG_SUB, SUBW_PULSE,  CHIPW_4B, 40,  0,  0, FLT_LP,  70, 15, 25, 96, 96, 110, 104,100,104,  90,104}},
    {"HAZE",          {ENG_SUB, SUBW_SAW,    CHIPW_4B, 64,  0, 40, FLT_LP,  52, 40, 40,108,110, 100, 112,112,112,  60,112}},
    {"DEEP DRONE",    {ENG_SUB, SUBW_SQUARE, CHIPW_4B, 64,100,  0, FLT_LP,  44, 30, 20,110,110, 127, 112,110,110, 100,112}},
    {"CHIP DREAM",    {ENG_CHIP,SUBW_SAW,    CHIPW_8B, 64,  0,  0, FLT_LP,  78, 10, 20, 98, 96, 110, 106,  0, 64,   0, 64}},
    {"GLASS SWELL",   {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0, 100, 100, 110, 108, 0, 64, 0, 64, 0, 4, 2, 1, 5, 30, 110, 0}},
    /* 2.1: the eighties and more dusk, with the voice's ways too (MONO, LEGATO, GLIDE: ANM_PRESET_TRK below) and the
     * filter's envelope */
    /*                    eng      wave        chip      pw  sub noi  flt     cut res env   A   D    S    R    fA  fD   fS  fR */
    {"POLY STRINGS",  {ENG_SUB, SUBW_PULSE,  CHIPW_4B, 44,  0,  0, FLT_LP,  66, 10, 30, 92, 96, 110, 100, 96,100,  90,100}},
    {"BRASS STAB",    {ENG_SUB, SUBW_SAW,    CHIPW_4B, 64, 20,  0, FLT_LP,  46, 20, 85, 40, 80, 100,  82, 70, 86,  50, 82}},
    {"SOLO LEAD",     {ENG_SUB, SUBW_SAW,    CHIPW_4B, 64, 30,  0, FLT_LP,  74, 45, 40,  8, 80, 110,  76,  0, 80,  60, 76}},
    {"SQUARE LEAD",   {ENG_SUB, SUBW_PULSE,  CHIPW_4B, 52,  0,  0, FLT_LP,  84, 20, 20,  4, 80, 100,  72,  0, 76,  70, 72}},
    {"SYNTH BASS",    {ENG_SUB, SUBW_SAW,    CHIPW_4B, 64, 70,  0, FLT_LP,  38, 50, 80,  0, 74,  70,  60,  0, 70,  20, 60}},
    {"SWEEP PAD",     {ENG_SUB, SUBW_SAW,    CHIPW_4B, 64, 20, 10, FLT_LP,  40, 50, 90,100,100, 116, 108,112,112,  90,108}},
    {"FM HALO",       {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,  96, 100, 110, 106, 0, 64, 0, 64, 0, 4, 1, 2, 5, 40, 110, 6}},
    {"SLOW GLIDE",    {ENG_SUB, SUBW_TRI,    CHIPW_4B, 64, 20,  0, FLT_LP,  70, 20, 25, 90,100, 116, 104, 90,100,  90,104}},
    {"NIGHT BASS",    {ENG_SUB, SUBW_SINE,   CHIPW_4B, 64, 60,  0, FLT_LP,  50,  0, 10, 40, 90, 116,  90, 40, 90, 100, 90}},
    {"TIDE",          {ENG_SUB, SUBW_SAW,    CHIPW_4B, 64, 40, 40, FLT_BP,  60, 70, 70,108,110, 100, 112,112,112,  40,112}},
    /* 2.4, DREAMCORE: worn, wobbly, half remembered (their DRIFT past 100: the pitch wobbles, as an old tape) */
    /*                    eng      wave        chip      pw  sub noi  flt     cut res env   A   D    S    R    fA  fD   fS  fR */
    {"VHS PAD",       {ENG_SUB, SUBW_SAW,    CHIPW_4B, 64, 20, 14, FLT_LP,  54, 15, 25,100,100, 112, 108,100,104,  80,108}},
    {"WOBBLE KEYS",   {ENG_SUB, SUBW_TRI,    CHIPW_4B, 64, 30,  6, FLT_LP,  66, 10, 30,  4, 90,  70,  96,  0, 84,  40, 92}},
    {"MEMORY BOX",    {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,   0,  92,   0,  96, 0, 64, 0, 64, 0, 4, 4, 3, 9, 40, 80, 0}},
    {"WARPED TAPE",   {ENG_SUB, SUBW_PULSE,  CHIPW_4B, 38,  0, 10, FLT_LP,  62, 10, 20, 92, 96, 110, 104, 90,100,  90,104}},
    {"LULLABY",       {ENG_SUB, SUBW_SINE,   CHIPW_4B, 64, 50,  0, FLT_LP,  90,  0,  0, 40, 92, 100, 100,  0, 64,   0, 64}},
    {"FADED ORGAN",   {ENG_SUB, SUBW_SQUARE, CHIPW_4B, 64, 40,  8, FLT_LP,  70, 10, 10, 30, 80, 120,  96,  0, 64,   0, 64}},
    {"DREAM BELL",    {ENG_FM, SUBW_SINE, CHIPW_4B, 64, 0, 0, FLT_LP, 127, 0, 0,  20,  96,  20, 104, 0, 64, 0, 64, 0, 4, 2, 1, 13, 36, 96, 0}},
    {"SLOW MOTION",   {ENG_SUB, SUBW_SAW,    CHIPW_4B, 64, 30,  0, FLT_LP,  60, 30, 30, 70, 96, 116, 100, 80, 96,  90,100}},
    {"LIMINAL",       {ENG_CHIP,SUBW_SAW,    CHIPW_4B, 64,  0, 20, FLT_LP,  64, 20, 30, 96, 96, 110, 108, 96,100,  80,108}},
};
/* From AMBIENT on, a preset sets its track too: WIDTH, DRIFT, the voice (POLY, MONO, LEGATO; 0xFF: left as it is) and
 * GLIDE */
#define ANM_PRESET_AMB 27u
static const uint8_t ANM_PRESET_TRK[][4] = {
    {90, 50, 0xFF, 0}, {70, 40, 0xFF, 0}, {110, 70, 0xFF, 0}, {80, 90, 0xFF, 0}, {60, 30, 0xFF, 0}, {90, 60, 0xFF, 0},
    {50, 30, 0xFF, 0},                          /* (AMBIENT, 2.0) */
    {100, 30, 0, 0}, {60, 20, 0, 0}, {20, 15, 2, 45}, {30, 10, 1, 25}, {0, 0, 1, 12}, {110, 50, 0, 0}, {90, 30, 0, 0},
    {80, 70, 2, 95}, {0, 20, 2, 40}, {100, 90, 0, 0},
    {100, 112, 0, 0}, {60, 118, 0, 0}, {30, 116, 0, 0}, {90, 124, 0, 0}, {40, 108, 1, 30}, {90, 106, 0, 0},
    {70, 112, 0, 0}, {20, 120, 2, 70}, {80, 114, 0, 0},   /* (DREAMCORE, 2.4) */
};
_Static_assert(sizeof ANM_PRESETS / sizeof ANM_PRESETS[0] == ANM_PRESET_AMB + sizeof ANM_PRESET_TRK / 4u,
               "every preset from AMBIENT on has its track's settings");
#define ANM_NPRESET (sizeof ANM_PRESETS / sizeof ANM_PRESETS[0])
