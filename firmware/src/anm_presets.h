/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia: the bank of sounds, PRESETS. A preset is a whole patch (anm_voice.h): turned to, it replaces the selected
 * track's sound at once (heard at the next note). Every field 0..127 unless said:
 *   engine, SUB wave, CHIP wave, pulse width, sub, noise, filter type, cutoff, reso, filter env amount,
 *   amp A D S R, filter A D S R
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
};
#define ANM_NPRESET (sizeof ANM_PRESETS / sizeof ANM_PRESETS[0])
