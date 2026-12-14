/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia: the scenes (HOME on the home screen; SELECT picks one). SUNSET: a pixel-art dusk after a photo of a cliff in winter: a sky dithered from violet to the peach
 * of the horizon, a far ridge, a bare wood, the cliff, and on its top a lone pine; bare branches up on the left;
 * birds going home, motes in the last light. CAMPFIRE: almost night by a lake, stars and a thin moon, the far shore
 * dark, a fire on the near one, its sparks and its reflection on the water, reeds and a pine in the wind. CAT: after a
 * photo, a seal-point cat seen from behind, sitting on a hill above a lake, looking at the same sunset: a big sun on the
 * water, half the sky; the cat against it, backlit (its cream and its dark points still told apart, a rim of light
 * round its fur, its ears glowing), the hill under it almost black; the sun's halo breathing, its road of light on the
 * lake shimmering, the birds going home.
 * The wind follows the tempo, unhurried: the trees sway one cycle a bar (four beats), and while the transport runs every
 * half note sends a gust through them (the bar's first a stronger one).
 *
 * The still parts are drawn once into scene_bg, 4 bits a pixel (an index into SC_PAL: 28.8 KB, a quarter of a full
 * colour screen); each frame expands it into the canvas and draws what moves over it. Needs CV_MAX = 240 x 240 (the
 * canvas: a whole screen) and vp_sine() (anm_voice.h). Integers only. */
#pragma once
#include <stdint.h>

#define SC_W 240
#define SC_H 240
static uint8_t scene_bg[SC_W * SC_H / 2] __attribute__((section(".pool")));   /* two pixels a byte: SC_PAL indices */
static uint16_t scene_pal_sw[16];               /* SC_PAL as the canvas stores it (byte-swapped) */
static uint32_t scene_ready, scene_ph, scene_ms, scene_beat_seen;   /* scene_ready: the kind built, + 1 */
static int32_t scene_gust;                      /* Q15, decays */

/* the background's colours by index (0..7: the sky), then the far ridges, the wood, the cliff, its rim */
enum { SCI_FAR = 8, SCI_FAR2, SCI_MID, SCI_CLIFF, SCI_RIM, SCI_SUN, SCI_SUN2, SCI_SUN3 };
enum { SCENE_SUNSET, SCENE_CAMPFIRE, SCENE_CAT, SCENE_CITY, SCENE_DOOR, SCENE_DOCK, SCENE_N };
static const char *const SCENE_NAME[SCENE_N] = {"SUNSET", "CAMPFIRE", "CAT", "CITY", "DOOR", "DOCK"};
/* CAMPFIRE's background colours: the sky (0..6, night down to the last glow), the far shore, the water (dark, mid,
 * a shimmer), the ground, the fire's glow on it (two), a star, the fire's light on the water */
enum { CFI_SHORE = 7, CFI_WATER, CFI_WATER2, CFI_SHIMMER, CFI_GROUND, CFI_GLOW, CFI_GLOW2, CFI_STAR, CFI_EMBER };
static const uint16_t CF_PAL[16] = {RGB(18, 16, 40), RGB(26, 21, 52), RGB(38, 27, 63), RGB(54, 33, 72), RGB(76, 41, 80),
                                    RGB(102, 51, 86), RGB(134, 66, 88), RGB(22, 15, 32), RGB(22, 19, 44), RGB(34, 27, 58),
                                    RGB(74, 52, 96), RGB(15, 10, 19), RGB(52, 24, 26), RGB(92, 40, 30), RGB(232, 222, 240),
                                    RGB(206, 104, 52)};
static const uint16_t SC_PAL[16] = {RGB(91, 74, 120), RGB(117, 92, 140), RGB(147, 112, 160), RGB(176, 136, 170),
                                    RGB(204, 159, 176), RGB(227, 182, 182), RGB(242, 203, 187), RGB(251, 224, 198),
                                    RGB(112, 80, 112), RGB(86, 60, 92), RGB(58, 38, 64), RGB(36, 22, 42),
                                    RGB(122, 74, 92), RGB(255, 222, 176), RGB(255, 186, 150), RGB(236, 150, 150)};   /* (13..15: the sun) */
#define SC_FG RGB(22, 12, 26)
#define SC_BIRD RGB(70, 50, 82)
#define SC_MOTE RGB(255, 214, 170)

static const uint8_t BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

static uint32_t sc_hash(uint32_t a)             /* a fixed scatter: the same each frame (nothing flickers) */
{
    a ^= a >> 16; a *= 0x7FEB352Du; a ^= a >> 15; a *= 0x846CA68Bu; a ^= a >> 16;
    return a;
}
static int32_t sc_sin(uint32_t ph) { return vp_sine(ph); }          /* Q15 */
static int32_t sc_cos(uint32_t ph) { return vp_sine(ph + 0x40000000u); }

static inline void bg_pset(int32_t x, int32_t y, uint32_t c)   /* c: an SC_PAL index */
{
    if ((uint32_t)x < SC_W && (uint32_t)y < SC_H) {
        uint8_t *b = &scene_bg[(y * SC_W + x) >> 1];
        *b = x & 1 ? (uint8_t)((*b & 0x0Fu) | c << 4) : (uint8_t)((*b & 0xF0u) | c);
    }
}
static void bg_vline(int32_t x, int32_t y0, int32_t y1, uint32_t c) { for (; y0 < y1; y0++) bg_pset(x, y0, c); }
static void bg_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t c)
{
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0, sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int32_t err = dx + dy;
    for (;;) {
        int32_t e2;
        bg_pset(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

/* a bare tree: a branch, then two (or three) thinner ones; the wind bends each by more the further out it is.
 * ang: 0 = up, 2^32 = a turn, clockwise. plot: the background or the canvas */
static void sc_branch(int32_t x, int32_t y, uint32_t ang, int32_t len, int32_t depth, uint32_t seed, int32_t sway,
                      uint16_t c, int to_bg)
{
    int32_t x1, y1, i, n;
    uint32_t h = sc_hash(seed);
    ang += (uint32_t)(sway * (8 - depth) * 300);   /* (the wind, at each fork: the twigs move most) */
    x1 = x + sc_sin(ang) * len / 32768;
    y1 = y - sc_cos(ang) * len / 32768;
    for (i = 0; i <= (depth > 4 ? 1 : 0); i++) {   /* (the big limbs: two pixels thick) */
        if (to_bg) bg_line(x + i, y, x1 + i, y1, c);
        else cv_line(x + i, y, x1 + i, y1, c);
    }
    if (depth <= 0 || len < 3) return;
    n = depth > 2 && (h & 3u) == 0u ? 3 : 2;
    for (i = 0; i < n; i++) {
        uint32_t spread = 0x0A000000u + (h >> (8 + i * 5) & 0x07u) * 0x01000000u;   /* 14..24 degrees */
        uint32_t a = i == 0 ? ang - spread : i == 1 ? ang + spread : ang + (h >> 20 & 1u ? 1u : 0u - 1u) * (1u << 25);
        int32_t l = len * (62 + (int32_t)(h >> (12 + i * 4) & 15u)) / 100;
        sc_branch(x1, y1, a, l, depth - 1, seed * 31u + (uint32_t)i + 7u, sway, c, to_bg);
    }
}

/* the cliff's top: the hill on the left, the plateau the pine stands on, the face down on the right */
static int32_t cliff_top(int32_t x)
{
    if (x < 70) return 120 + x * 30 / 70 + (int32_t)(sc_hash((uint32_t)x / 3u + 11u) & 1u);
    if (x <= 160) return 150 - (x > 100 && x < 140 ? 1 : 0) + (int32_t)(sc_hash((uint32_t)x / 4u + 99u) % 2u);
    if (x <= 176) return 150 + (x - 160) * (x - 160) / 3;
    return SC_H;
}

static void scene_build_sunset(void)            /* the still picture, once */
{
    int32_t x, y, i;
    for (y = 0; y < SC_H; y++)
        for (x = 0; x < SC_W; x++) {
            /* the sky: violet at the top, peach at the horizon (y 165), brighter behind the pine; 8 colours, dithered */
            int32_t dx = x - 120, dy = y - 150, v = y * 255 / 160, q, b;
            int32_t d2 = (dx * dx) / 4 + dy * dy * 2;  /* (the glow: wide and flat) */
            if (d2 < 19600) v += (19600 - d2) * 60 / 19600;
            v = v < 0 ? 0 : v > 255 ? 255 : v;
            q = v * 7;                          /* Q8: the colour and how far to the next */
            b = q >> 8;
            if (b < 7 && (q & 255) > BAYER4[(y >> 1) & 3][(x >> 1) & 3] * 16 + 8) b++;
            bg_pset(x, y, (uint32_t)b);
        }
    for (y = -34; y <= 34; y++)                 /* a low sun, big, cut by bands towards its foot (as the old sunsets were
                                                 * drawn), behind the ridge and the wood */
        for (x = -34; x <= 34; x++) {
            int32_t d2 = x * x + y * y, band = y > 2 && (y % 8) < (y + 6) / 8;
            if (d2 > 34 * 34 || band) continue;
            bg_pset(196 + x, 116 + y, d2 > 30 * 30 ? SCI_SUN3 : y > 12 || d2 > 22 * 22 ? SCI_SUN2 : SCI_SUN);
        }
    for (x = 0; x < SC_W; x++) {                /* the far ridge: low, rolling, blue-mauve */
        int32_t top = 168 - (int32_t)((sc_sin((uint32_t)x * 0x01400000u) * 6) >> 15) - (int32_t)(sc_hash((uint32_t)x / 2u) % 3u);
        bg_vline(x, top, SC_H, SCI_FAR);
        top += 10 + (int32_t)((sc_sin((uint32_t)x * 0x02200000u + 0x30000000u) * 4) >> 15);
        bg_vline(x, top, SC_H, SCI_FAR2);
    }
    for (i = 0; i < 10; i++) {                  /* the bare wood on the right, behind the cliff: a trunk, then its crown */
        int32_t bx = 156 + i * 9 + (int32_t)(sc_hash((uint32_t)i + 40u) % 7u), ty = 196 - (int32_t)(sc_hash((uint32_t)i + 8u) % 14u);
        bg_vline(bx, ty, SC_H, SCI_MID); bg_vline(bx + 1, ty, SC_H, SCI_MID);
        sc_branch(bx, ty, 0u - 0x00800000u + (sc_hash((uint32_t)i) & 0x00FFFFFFu), 22 + (int32_t)(sc_hash((uint32_t)i + 5u) % 12u),
                  6, (uint32_t)i * 977u + 3u, 0, SCI_MID, 1);
    }
    for (x = 150; x < SC_W; x++)                /* (the wood's floor: dark) */
        bg_vline(x, 206 + (int32_t)(sc_hash((uint32_t)x) % 4u), SC_H, SCI_MID);
    for (x = 0; x < SC_W; x++) {                /* the cliff, a lit rim along its top (the glow is behind it) */
        int32_t t = cliff_top(x);
        if (t >= SC_H) continue;
        bg_vline(x, t, SC_H, SCI_CLIFF);
        if (x > 60 && x < 158) bg_pset(x, t, SCI_RIM);
    }
    for (x = 0; x < 64; x += 5) {               /* the pines along the hill, small with distance */
        int32_t t = cliff_top(x), h = 8 + (int32_t)(sc_hash((uint32_t)x + 300u) % 8u), r;
        for (r = 0; r < h; r++) {
            int32_t w = (r + 1) * 3 / 5 + (r % 3 == 2 ? 1 : 0);
            int32_t xx;
            for (xx = -w / 2; xx <= w / 2; xx++) bg_pset(x + 2 + xx, t - h + r, SCI_CLIFF);
        }
    }
    for (i = 0; i < 16; i++) scene_pal_sw[i] = swap16(SC_PAL[i]);
    scene_ready = SCENE_SUNSET + 1u;
}

/* CAMPFIRE, still: the night sky (stars, a thin moon, the last glow low on the left), the far shore, the lake (the sky
 * in it, darker; a few lines of shimmer), the near shore, the fire's glow on it, the stones and the logs */
#define CF_SHORE 124                            /* the far shore's water line */
#define CF_NEAR 186                             /* the near shore */
#define CF_FX 120                               /* the fire */
#define CF_FY 206
static int32_t cf_sky(int32_t x, int32_t y)     /* the sky's colour index at (x, y): night up high, a glow low left */
{
    int32_t dx = x - 50, dy = y - CF_SHORE, v = y * 255 / CF_SHORE, d2 = dx * dx / 6 + dy * dy * 3, q, b;
    if (d2 < 12000) v += (12000 - d2) * 40 / 12000;
    v = v < 0 ? 0 : v > 255 ? 255 : v;
    q = v * 6;
    b = q >> 8;
    if (b < 6 && (q & 255) > BAYER4[(y >> 1) & 3][(x >> 1) & 3] * 16 + 8) b++;
    return b;
}
static void scene_build_camp(void)
{
    int32_t x, y, i;
    for (y = 0; y < SC_H; y++)
        for (x = 0; x < SC_W; x++) {
            uint32_t c;
            if (y < CF_SHORE) c = (uint32_t)cf_sky(x, y);
            else if (y < CF_NEAR) {             /* the water: the sky upside down, darker; still shimmer lines */
                int32_t m = cf_sky(x, CF_SHORE - (y - CF_SHORE) * 2), sh = (sc_hash((uint32_t)(y * 7 + x / 11)) & 15u) == 0u;
                c = sh && (y - CF_SHORE) % 3 == 0 ? CFI_SHIMMER : m >= 4 ? CFI_WATER2 : CFI_WATER;
            } else {                            /* the near shore, warmed by the fire: a glow fading out, dithered */
                int32_t dx = x - CF_FX, dy = y - CF_FY, d2 = dx * dx / 3 + dy * dy * 3, v, q, g;
                v = d2 >= 4200 ? 0 : (4200 - d2) * 255 / 4200;   /* 255 at the fire, 0 at the glow's edge */
                q = v * 2;
                g = q >> 8;
                if (g < 2 && (q & 255) > BAYER4[(y >> 1) & 3][(x >> 1) & 3] * 16 + 8) g++;
                c = g == 2 ? CFI_GLOW2 : g == 1 ? CFI_GLOW : CFI_GROUND;
            }
            bg_pset(x, y, c);
        }
    for (i = 0; i < 46; i++) {                  /* the stars */
        uint32_t h = sc_hash((uint32_t)i + 5000u);
        int32_t sx = (int32_t)(h % 240u), sy = (int32_t)(h >> 8 & 127u) * 80 / 127;
        bg_pset(sx, sy, CFI_STAR);
        if ((h >> 20 & 7u) == 0u) { bg_pset(sx - 1, sy, CFI_SHIMMER); bg_pset(sx + 1, sy, CFI_SHIMMER); bg_pset(sx, sy - 1, CFI_SHIMMER); bg_pset(sx, sy + 1, CFI_SHIMMER); }
    }
    for (y = -9; y <= 9; y++)                   /* a thin moon */
        for (x = -9; x <= 9; x++)
            if (x * x + y * y <= 81 && (x + 4) * (x + 4) + (y + 2) * (y + 2) > 64) bg_pset(196 + x, 30 + y, CFI_STAR);
    for (x = 0; x < SC_W; x++) {                /* the far shore: low hills, a fringe of pines */
        int32_t top = CF_SHORE - 6 - (int32_t)((sc_sin((uint32_t)x * 0x01000000u + 0x50000000u) * 5) >> 15) - (int32_t)(sc_hash((uint32_t)x / 3u + 70u) % 2u);
        if ((sc_hash((uint32_t)x / 4u + 300u) & 3u) == 0u) top -= 4 - (x & 3) % 3;   /* (a pine's tip) */
        bg_vline(x, top, CF_SHORE, CFI_SHORE);
    }
    for (x = 0; x < SC_W; x++)                  /* the near shore's edge, uneven */
        bg_vline(x, CF_NEAR - (int32_t)(sc_hash((uint32_t)x / 5u + 900u) % 3u), CF_NEAR, CFI_GROUND);
    for (i = 0; i < 9; i++) {                   /* the stones round the fire */
        int32_t a = i * 40, sx = CF_FX + (int32_t)(sc_cos((uint32_t)a * 11930464u) * 15 / 32768);
        int32_t sy = CF_FY + 4 + (int32_t)(sc_sin((uint32_t)a * 11930464u) * 4 / 32768);
        bg_vline(sx - 2, sy - 1, sy + 2, CFI_SHORE); bg_vline(sx - 1, sy - 2, sy + 2, CFI_SHORE);
        bg_vline(sx, sy - 2, sy + 2, CFI_SHORE); bg_vline(sx + 1, sy - 1, sy + 2, CFI_SHORE);
    }
    for (i = -10; i <= 10; i++) {               /* two logs, crossed */
        bg_pset(CF_FX + i, CF_FY + 1 + i / 4, CFI_SHORE); bg_pset(CF_FX + i, CF_FY + 2 + i / 4, CFI_SHORE);
        bg_pset(CF_FX + i, CF_FY + 1 - i / 4, CFI_SHORE); bg_pset(CF_FX + i, CF_FY + 2 - i / 4, CFI_SHORE);
        if ((i & 3) == 0) bg_pset(CF_FX + i, CF_FY + 1 + i / 4, CFI_GLOW2);
    }
    for (y = 0; y < 40; y++) {                  /* a tent on the left, its side to the fire lit */
        int32_t half = y * 32 / 40;
        for (x = -half; x <= half; x++) {
            uint32_t c = x > half - 3 ? CFI_EMBER : x > 0 ? CFI_GLOW2 : x > -half / 2 ? CFI_GLOW : CFI_SHORE;
            if (x > -4 && x < 5 && y > 18) c = y > 33 ? CFI_EMBER : y > 26 ? CFI_GLOW2 : CFI_GROUND;   /* (its door, a lamp inside) */
            bg_pset(78 + x, 170 + y, c);
        }
    }
    bg_line(78, 164, 78, 171, CFI_SHORE); bg_line(79, 164, 79, 171, CFI_SHORE);   /* (the pole's tip) */
    for (x = 150; x < 184; x++) {               /* a log to sit on, right of the fire, its top lit */
        bg_vline(x, 214, 220, CFI_SHORE);
        bg_pset(x, 213, (x & 3) ? CFI_GLOW2 : CFI_GLOW);
    }
    for (y = -10; y <= 10; y++)                 /* a guitar leaning on the log: two bouts and a neck, a rim of firelight */
        for (x = -10; x <= 10; x++) {
            int32_t d1 = x * x + y * y, d2 = (x + 5) * (x + 5) + (y + 13) * (y + 13);
            if (d1 <= 100) bg_pset(176 + x, 202 + y, d1 > 72 && x < 2 ? CFI_EMBER : d1 < 9 ? CFI_GROUND : x < 3 ? CFI_GLOW2 : CFI_GLOW);
            if (d2 <= 49) bg_pset(176 + x, 202 + y, d2 > 30 && x < -4 ? CFI_EMBER : d2 < 4 ? CFI_GROUND : x < -3 ? CFI_GLOW2 : CFI_GLOW);
        }
    for (i = 0; i < 34; i++) { bg_pset(166 - i * 12 / 34, 186 - i, CFI_SHORE); bg_pset(167 - i * 12 / 34, 186 - i, CFI_SHORE); bg_pset(165 - i * 12 / 34, 186 - i, CFI_GLOW); }
    bg_vline(153, 146, 154, CFI_SHORE); bg_vline(154, 146, 154, CFI_SHORE); bg_vline(155, 147, 153, CFI_GROUND);   /* (its head) */
    for (i = 0; i < 9; i++) {                   /* the moon on the water: broken lines under it */
        int32_t w = 10 - (int32_t)i + (int32_t)(sc_hash((uint32_t)i + 61u) % 3u), y0 = CF_SHORE + 3 + (int32_t)i * 6;
        bg_line(196 - w / 2, y0, 196 + w / 2, y0, i < 3 ? CFI_STAR : CFI_SHIMMER);
    }
    for (i = 0; i < 16; i++) scene_pal_sw[i] = swap16(CF_PAL[i]);
    scene_ready = SCENE_CAMPFIRE + 1u;
}


/* CAT, still: the sky (the sunset's colours), the sun on the horizon (half the sky high), the lake (its road of light),
 * the hill, the cat on it */
#define CT_HOR 128                              /* the horizon: the far shore of the lake */
#define CT_SUNR 62                              /* the sun's radius (its centre on the horizon) */
#define CT_CX 120                               /* the cat: its middle, its foot */
#define CT_CY 204
enum { CTI_SUN = 7, CTI_SUN2, CTI_SUN3, CTI_LAKE, CTI_LAKE2, CTI_HILL, CTI_CREAM, CTI_DARK, CTI_RIM };
static const uint16_t CT_PAL[16] = {RGB(91, 74, 120), RGB(117, 92, 140), RGB(147, 112, 160), RGB(176, 136, 170),
                                    RGB(204, 159, 176), RGB(227, 182, 182), RGB(242, 203, 187), RGB(255, 238, 204),
                                    RGB(255, 198, 152), RGB(238, 142, 140), RGB(62, 46, 84), RGB(108, 80, 122),
                                    RGB(18, 10, 20), RGB(98, 76, 92), RGB(40, 24, 28), RGB(255, 202, 140)};
static inline uint32_t bg_get(int32_t x, int32_t y)
{
    if ((uint32_t)x >= SC_W || (uint32_t)y >= SC_H) return 0;
    return (uint32_t)(scene_bg[(y * SC_W + x) >> 1] >> (x & 1 ? 4 : 0)) & 15u;
}
static int32_t ct_hill(int32_t x)               /* the hill's top: a crest under the cat, falling away both sides */
{
    int32_t d = x - CT_CX;
    return 192 + d * d / 420 + (int32_t)(sc_hash((uint32_t)x / 2u + 4000u) % 3u);
}
/* the cat, from behind, sitting: 0 none, 1 its cream fur, 2 its dark points (the ears, the tail, a shade round the
 * ears and low on its back). dx, dy from its foot (dy < 0: up). The edge's fur is ragged (a fixed scatter) */
/* the tail: thick, out on the right, then hanging down the hill; points along it, and their thickness */
#define CT_NTP 10
static const int8_t CT_TP0[CT_NTP][3] = {{13, -4, 8}, {18, 2, 8}, {21, 9, 7}, {23, 16, 7}, {24, 23, 6}, {24, 30, 6},
                                         {24, 37, 5}, {25, 44, 5}, {27, 50, 4}, {30, 55, 4}};   /* (low on its back, hanging
                                                 * straight down the hill, out of the picture: its end shows as it swings) */
static int8_t CT_TP[CT_NTP][3];                 /* (as it is now: CT_TP0 swung; all 0 while the background is built) */
static uint32_t ct_tail_in(int32_t dx, int32_t dy, int32_t fz, const int8_t tp[CT_NTP][3])
{
    int32_t i, k;
    if (!tp[0][2]) return 0;
    for (i = 0; i < CT_NTP - 1; i++)            /* (a run of discs along the curve) */
        for (k = 0; k < 4; k++) {
            int32_t px = tp[i][0] + (tp[i + 1][0] - tp[i][0]) * k / 4, py = tp[i][1] + (tp[i + 1][1] - tp[i][1]) * k / 4;
            int32_t r = tp[i][2] + 1 + fz / 3;
            if ((dx - px) * (dx - px) + (dy - py) * (dy - py) <= r * r) return 1;
        }
    return 0;
}
static uint32_t ct_cat(int32_t dx, int32_t dy)
{
    int32_t fz = (int32_t)(sc_hash((uint32_t)(dx + 100) * 131u + (uint32_t)(dy + 200) * 7u) % 9u) - 4;   /* (fur: +-4 %) */
    int32_t in = 0, t;
    /* the body, a pear: the haunches low and wide, the shoulders above */
#define CT_ELL(cx, cy, rx, ry) ((dx - (cx)) * (dx - (cx)) * 10000 / ((rx) * (rx)) + (dy - (cy)) * (dy - (cy)) * 10000 / ((ry) * (ry)) < 10000 + fz * 220)
    if (CT_ELL(0, -27, 29, 30) || CT_ELL(0, -50, 21, 20) || CT_ELL(0, -71, 9, 6)) in = 1;
    if (CT_ELL(0, -91, 18, 15)) in = 3;         /* the head, round, wider than the neck under it */
    /* the ears: two triangles leaning out, their tips up */
    for (t = -1; t <= 1; t += 2) {
        int32_t ex = dx * t, ey = dy;           /* (mirrored: the right ear as the left) */
        int32_t ax = 4, ay = -103, bx = 18, by = -95, cx = 16, cy = -122;   /* (base inner, base outer, tip) */
        int32_t d1 = (ex - bx) * (ay - by) - (ax - bx) * (ey - by), d2 = (ex - cx) * (by - cy) - (bx - cx) * (ey - cy);
        int32_t d3 = (ex - ax) * (cy - ay) - (cx - ax) * (ey - ay);
        if ((d1 <= 0 && d2 <= 0 && d3 <= 0) || (d1 >= 0 && d2 >= 0 && d3 >= 0)) return 2;
    }
    if (ct_tail_in(dx, dy, fz, CT_TP)) return 2;   /* the tail (the background is built without it: it is drawn on
                                                 * each frame, as it swings) */
    if (!in) return 0;
    if (in == 3 && dy < -97 && (dx < -8 || dx > 8)) return 2;   /* (the ears' dark at the back of the head) */
    if (in == 3 && dy < -104) return 2;
    if (dy > -14 && dx > 12) return 2;          /* (low on its back, by the tail: the seal) */
    return 1;
}
static void scene_build_cat(void)
{
    int32_t x, y, i;
    memset(CT_TP, 0, sizeof CT_TP);             /* (the background without the tail: it swings, drawn each frame) */
    for (y = 0; y < SC_H; y++)
        for (x = 0; x < SC_W; x++) {
            uint32_t c;
            if (y < CT_HOR) {                   /* the sky: violet up high to peach at the horizon, brighter round the sun */
                int32_t dx = x - CT_CX, dy = y - CT_HOR, v = y * 255 / CT_HOR, d2 = dx * dx / 3 + dy * dy, q, b;
                if (d2 < 16000) v += (16000 - d2) * 50 / 16000;
                v = v < 0 ? 0 : v > 255 ? 255 : v;
                q = v * 6; b = q >> 8;
                if (b < 6 && (q & 255) > BAYER4[(y >> 1) & 3][(x >> 1) & 3] * 16 + 8) b++;
                c = (uint32_t)b;
            } else {                            /* the lake: the sky in it, darker, darker still near */
                int32_t v = (y - CT_HOR) * 255 / 70;
                c = v + BAYER4[(y >> 1) & 3][(x >> 1) & 3] * 8 < 160 ? CTI_LAKE2 : CTI_LAKE;
                if ((sc_hash((uint32_t)(y * 9 + x / 13)) & 15u) == 0u && (y - CT_HOR) % 3 == 1) c = 4;   /* (a line of sky) */
            }
            bg_pset(x, y, c);
        }
    for (y = -CT_SUNR; y < 0; y++)              /* the sun: half of it over the horizon, bands towards its foot */
        for (x = -CT_SUNR; x <= CT_SUNR; x++) {
            int32_t d2 = x * x + y * y, band = y > -22 && ((-y) % 9) < (22 + y) / 6;
            if (d2 > CT_SUNR * CT_SUNR || band) continue;
            bg_pset(CT_CX + x, CT_HOR + y, d2 > 56 * 56 ? CTI_SUN3 : d2 > 40 * 40 || y > -12 ? CTI_SUN2 : CTI_SUN);
        }
    for (x = 0; x < SC_W; x++)                  /* the far shore: a thin dark line, low hills */
        bg_vline(x, CT_HOR - 1 - (int32_t)((sc_sin((uint32_t)x * 0x01800000u) * 2 + 32768) >> 15) - ((x < 50 || x > 190) ? (int32_t)(sc_hash((uint32_t)x / 3u) % 3u) : 0), CT_HOR + 1, CTI_LAKE);
    for (i = 0; i < 26; i++) {                  /* the sun's road on the water: strokes under it, narrower further down */
        int32_t y0 = CT_HOR + 3 + i * 2 + i * i / 12, w = (CT_SUNR * 2 - i * 3) * (int32_t)(40 + sc_hash((uint32_t)i + 77u) % 50u) / 100;
        int32_t off = (int32_t)(sc_hash((uint32_t)i + 99u) % 9u) - 4;
        if (y0 >= 196 || w < 4) break;
        for (x = -w / 2; x <= w / 2; x++)
            if ((sc_hash((uint32_t)(x + 300) * 17u + (uint32_t)i) & 7u) != 0u)
                bg_pset(CT_CX + off + x, y0, i < 5 ? CTI_SUN : (x > -w / 4 && x < w / 4) ? CTI_SUN2 : CTI_SUN3);
    }
    for (x = 0; x < SC_W; x++) {                /* the hill, backlit: black, its crest's grass lit here and there */
        int32_t t = ct_hill(x), g = (sc_hash((uint32_t)x + 5150u) % 5u == 0u) ? (int32_t)(sc_hash((uint32_t)x + 77u) % 6u) + 1 : 0;
        bg_vline(x, t - g, SC_H, CTI_HILL);
        if (x > CT_CX - 34 && x < CT_CX + 28) continue;   /* (no lit grass right by the cat: stray dots there) */
        if (g && (sc_hash((uint32_t)x + 888u) & 1u)) bg_pset(x, t - g, CTI_RIM);
        else if ((sc_hash((uint32_t)x + 999u) % 3u) == 0u) bg_pset(x, t, CTI_RIM);
    }
    for (y = -128; y <= 40; y++)                 /* the cat */
        for (x = -40; x <= 72; x++) {
            uint32_t k = ct_cat(x, y);
            if (!k) continue;
            if (k == 1u && y > -30 && BAYER4[(y >> 1) & 3][(x >> 1) & 3] < (uint32_t)((y + 30) * 16 / 34)) k = 2u;   /* (its
                                                 * foot in its own shadow) */
            bg_pset(CT_CX + x, CT_CY + y, k == 1u ? CTI_CREAM : CTI_DARK);
        }
    for (y = -128; y <= 40; y++)                 /* the light behind it: a rim where the fur meets the sky, the lake or the
                                                 * sun (above it, or beside); the ears lit through, pink */
        for (x = -40; x <= 72; x++) {
            uint32_t k = ct_cat(x, y), up, l, r;
            if (!k) continue;
            up = ct_cat(x, y - 1); l = ct_cat(x - 1, y); r = ct_cat(x + 1, y);
            if (y > 0) {                        /* (the tail down the hill: its edges told from the dark by a dim line) */
                if (!l || !r) bg_pset(CT_CX + x, CT_CY + y, CTI_LAKE);
                continue;
            }
            if (bg_get(CT_CX + x, CT_CY + y - 1) == CTI_HILL) continue;
            if (!up || (!l && y < -24) || (!r && y < -24) || (!ct_cat(x, y - 2) && y < -70 && ((x + y) & 1)))
                bg_pset(CT_CX + x, CT_CY + y, k == 2u && y < -84 && (x < -5 || x > 5) ? CTI_SUN3 : CTI_RIM);
            else if (k == 1u && y < -24 && (!ct_cat(x, y - 4) || !ct_cat(x - 4, y) || !ct_cat(x + 4, y))
                     && BAYER4[(y >> 1) & 3][(x >> 1) & 3] < 9u)   /* (the fur's glow, a little way in: light through it) */
                bg_pset(CT_CX + x, CT_CY + y, CTI_SUN3);
        }
    for (i = 0; i < 16; i++) scene_pal_sw[i] = swap16(CT_PAL[i]);
    scene_ready = SCENE_CAT + 1u;
}

/* the fire: tongues of 2-pixel blocks, white-yellow at the heart to dark red at the tips, leaning with the wind */
static void cf_fire(int32_t sway, uint32_t t)
{
    static const uint16_t FC[4] = {RGB(255, 232, 150), RGB(255, 156, 60), RGB(222, 82, 50), RGB(150, 40, 42)};
    int32_t c;
    for (c = -5; c <= 5; c++) {
        uint32_t n = sc_hash(t * 31u + (uint32_t)(c + 8) * 977u);
        int32_t hmax = 30 - c * c, h = hmax * (64 + (int32_t)(n % 48u)) / 100, y;
        for (y = 0; y < h; y += 2) {
            int32_t f = y * 100 / (h ? h : 1), lean = sway * y / 32768 * 8 / 30;
            uint32_t k = f < 35 ? 0u : f < 62 ? 1u : f < 86 ? 2u : 3u;
            if (k == 0u && (c < -3 || c > 3)) k = 1u;   /* (the heart is narrow) */
            cv_rect(CF_FX + c * 2 + lean - 1, CF_FY - 2 - y, 2, 2, FC[k]);
        }
    }
}

/* the lone pine: tiers of needles that lean with the wind, more at the top (sway: Q15, + = to the right) */
static void scene_pine_at(int32_t bx, int32_t by, int32_t h, int32_t sway)
{
    int32_t r;
    cv_rect(bx - 1, by - 10, 3, 11, SC_FG);     /* the trunk */
    for (r = 0; r < h - 6; r++) {               /* r: rows from the top */
        int32_t up = h - 6 - r, tier = r / 10, k = r % 10;   /* 7 tiers of 10 rows, each wider than the last */
        int32_t half = (5 + tier * 3) * (k + 3) / 13 + (int32_t)(sc_hash((uint32_t)r * 7u + 1u) & 1u);
        int32_t lean = sway * (up * up / (h - 6)) / (h - 6) * 12 / 32768;   /* (the top moves 12 px at a full gust) */
        int32_t cx = bx + lean;
        if (r < 3) half = r / 2;                /* (the tip) */
        cv_rect(cx - half, by - 10 - (h - 6) + r, 2 * half + 1, 1, SC_FG);
        if (half > 2 && (sc_hash((uint32_t)r + 50u) & 3u) == 0u)   /* (needles: a pixel out on the side) */
            cv_pset(cx + ((r & 1) ? half + 1 : -half - 1), by - 10 - (h - 6) + r, SC_FG);
    }
}

/* the cat's tail, with the music: every 3 or 4 bars (they take turns) it swings out and comes back, and its momentum
 * carries it a little past, the other way, before it settles: a spring with some damping, pulled out for a beat, then
 * let go. Each point turns a little more than the one before, so it curls as a tail does. Drawn over the background
 * each frame: the dark points' brown, edged with a dim line */
static uint32_t ct_beat_seen, ct_beats, ct_gap = 3u, ct_pull_t0, ct_pull_ms, ct_sw_n, ct_last_ms;
static int64_t ct_x, ct_v;
static int ct_past;                             /* the overshoot passed: settling */                      /* the swing: where (Q24, 1 = at its widest), how fast (Q24 a ms) */
static void ct_tail_frame(uint32_t running, uint32_t beat, uint32_t bpm)
{
    static const int32_t AMAX = 0x20000000;     /* the swing at its widest: 45 degrees at the tip (2^32 a turn) */
    static const int64_t K = 116000, C = 17900000, C_END = 46000000;   /* (Q32 a ms: about 1.2 s a sway, damped so the
                                                 * swing back overshoots by about a quarter; past that, damped fully: it
                                                 * comes to rest without a wobble) */
    int32_t a, i, x, y, x0 = 999, x1 = -999, y0 = 999, y1 = -999;
    uint32_t dt = fm1_ms - ct_last_ms;
    ct_last_ms = fm1_ms;
    if (dt > 100u) dt = 100u;
    if (running && beat != ct_beat_seen) {      /* a beat: a bar more, every four */
        ct_beat_seen = beat;
        if (++ct_beats >= ct_gap * 4u) {
            uint32_t q = 60000u / (bpm ? bpm : 120u);
            ct_beats = 0; ct_sw_n++;
            ct_gap = ct_sw_n & 1u ? 4u : 3u;    /* (3, then 4, then 3..) */
            ct_pull_t0 = fm1_ms; ct_pull_ms = q < 450u ? 450u : q > 900u ? 900u : q;   /* (pulled out for a beat) */
        }
    }
    if (!running) ct_beats = 0;
    while (dt--) {                              /* the spring, a ms at a time */
        int pulled = fm1_ms - dt - ct_pull_t0 < ct_pull_ms;
        int64_t tgt = pulled ? ((int64_t)1 << 24) : 0, acc;
        if (pulled) ct_past = 0;
        else if (ct_x < 0 && ct_v >= 0) ct_past = 1;   /* (the overshoot's turn: from here, no more swinging) */
        acc = ((K * (tgt - ct_x)) >> 32) - (((ct_past ? C_END : C) * ct_v) >> 32);
        ct_v += acc; ct_x += ct_v;
    }
    if (ct_past && ct_x > -(1 << 14) && ct_x < (1 << 14) && ct_v > -(1 << 6) && ct_v < (1 << 6)) ct_x = ct_v = 0;   /* (at rest) */
    a = (int32_t)(((int64_t)AMAX * ct_x) >> 24);
    for (i = 0; i < CT_NTP; i++) {              /* each point turned round the root, the further the more */
        int32_t dx = CT_TP0[i][0] - CT_TP0[0][0], dy = CT_TP0[i][1] - CT_TP0[0][1];
        uint32_t ph = (uint32_t)(-(int32_t)((int64_t)a * i / (CT_NTP - 1)));   /* (minus: out to the right, and up) */
        int32_t sn = sc_sin(ph), cs = sc_sin(ph + 0x40000000u);
        CT_TP[i][0] = (int8_t)(CT_TP0[0][0] + ((dx * cs - dy * sn + 16384) >> 15));   /* (rounded: at rest it is the
                                                 * rest shape exactly, not a pixel off, so it does not twitch there) */
        CT_TP[i][1] = (int8_t)(CT_TP0[0][1] + ((dx * sn + dy * cs + 16384) >> 15));
        CT_TP[i][2] = CT_TP0[i][2];
        if (CT_TP[i][0] - 10 < x0) x0 = CT_TP[i][0] - 10;
        if (CT_TP[i][0] + 10 > x1) x1 = CT_TP[i][0] + 10;
        if (CT_TP[i][1] - 10 < y0) y0 = CT_TP[i][1] - 10;
        if (CT_TP[i][1] + 10 > y1) y1 = CT_TP[i][1] + 10;
    }
    if (y1 > SC_H - 1 - CT_CY) y1 = SC_H - 1 - CT_CY;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            const int32_t fz = 0;               /* (no fur scatter on the tail: a clean edge, no stray pixels) */
            uint32_t b, edge = 0;
            int32_t k;
            static const int8_t N4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            if (!ct_tail_in(x, y, fz, CT_TP)) continue;
            for (k = 0; k < 4 && !edge; k++) {   /* its edge: a neighbour off the tail, and not the cat's body */
                int32_t nx = x + N4[k][0], ny = y + N4[k][1];
                if (ct_tail_in(nx, ny, 0, CT_TP)) continue;
                b = bg_get(CT_CX + nx, CT_CY + ny);
                if (b != CTI_CREAM && b != CTI_DARK) edge = 1;
            }
            cv_pset(CT_CX + x, CT_CY + y, edge ? CT_PAL[CTI_LAKE] : CT_PAL[CTI_DARK]);
        }
}

/* ---- the opening: the sun rises over the water, the sky warming with it; ANEMOIA, and by qb, come up out of the light.
 * t: ms since power-on. Drawn whole each frame (nothing kept), in about 3.4 s */
#define BT_HOR 150                              /* the horizon */
static uint16_t bt_mix(const uint8_t *a, const uint8_t *b, int32_t k)   /* a towards b, k / 256 */
{
    k = k < 0 ? 0 : k > 256 ? 256 : k;
    return RGB((a[0] * (256 - k) + b[0] * k) >> 8, (a[1] * (256 - k) + b[1] * k) >> 8, (a[2] * (256 - k) + b[2] * k) >> 8);
}
static void bt_unpack(uint16_t c, uint32_t *r, uint32_t *g, uint32_t *b) { *r = (c >> 11) << 3; *g = ((c >> 5) & 63u) << 2; *b = (c & 31u) << 3; }
/* text over the picture, its edges blended into what is under it; a: 0..256, how much of it shows */
static void bt_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c, int32_t a)
{
    uint32_t cr, cg, cb;
    if (a <= 0) return;
    if (a > 256) a = 256;
    bt_unpack(c, &cr, &cg, &cb);
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), gx, gy, w = f->bw[gi], bpr = (w + 1u) / 2u;
        const uint8_t *gd = f->data + f->off[gi];
        for (gy = 0; gy < f->h; gy++)
            for (gx = 0; gx < w; gx++) {
                uint32_t v = gd[gy * bpr + gx / 2u], r, g, b, k;
                int32_t px = x - f->pad + (int32_t)gx, py = y + (int32_t)gy;
                uint16_t *d;
                v = (gx & 1u) ? (v & 15u) : (v >> 4);
                if (!v || (uint32_t)px >= cv_w || (uint32_t)py >= cv_h) continue;
                d = &cv_px[(uint32_t)py * cv_w + (uint32_t)px];
                bt_unpack(swap16(*d), &r, &g, &b);
                k = v * (uint32_t)a / 15u;      /* (0..256) */
                *d = swap16(RGB((r * (256u - k) + cr * k) >> 8, (g * (256u - k) + cg * k) >> 8, (b * (256u - k) + cb * k) >> 8));
            }
        x += f->adv[gi];
    }
}
static void scene_boot(uint32_t t, const char *name, const char *by)
{
    static const uint8_t TOP0[3] = {18, 12, 32}, TOP1[3] = {96, 76, 126}, HOR0[3] = {70, 34, 64}, HOR1[3] = {252, 206, 178};
    static const uint8_t SEA0[3] = {14, 10, 24}, SEA1[3] = {60, 40, 70}, SUN0[3] = {255, 238, 204}, SUN1[3] = {255, 170, 140};
    static const uint8_t GLOW[3] = {255, 214, 176}, CREAM[3] = {255, 242, 228};
    int32_t up, warm, y, cy, r = 34, i;
    {                                           /* the rise: eased, over 2.2 s (sin from 0 to a quarter turn) */
        uint32_t p = t >= 2200u ? 0x40000000u : (uint32_t)((uint64_t)t * 0x40000000u / 2200u);
        up = sc_sin(p) >> 7;                    /* (0..256) */
    }
    warm = up;
    cy = BT_HOR + r + 4 - (up * (r + 30) >> 8);   /* (from under the water to two thirds over it) */
    lcd_sync();
    cv_w = SC_W; cv_h = SC_H;
    for (y = 0; y < SC_H; y++) {                /* the sky, warming from the horizon up; the sea, darker, under it */
        uint16_t c;
        if (y < BT_HOR) {
            uint8_t a[3], b[3];
            int32_t k;
            for (i = 0; i < 3; i++) { a[i] = (uint8_t)(TOP0[i] + ((TOP1[i] - TOP0[i]) * warm >> 8)); b[i] = (uint8_t)(HOR0[i] + ((HOR1[i] - HOR0[i]) * warm >> 8)); }
            k = y * 256 / BT_HOR; k = k * k >> 8;   /* (the warm low down) */
            c = bt_mix(a, b, k);
        } else {                                /* (the sea: the sky's light in it near, dark further down) */
            uint8_t a2[3];
            for (i = 0; i < 3; i++) a2[i] = (uint8_t)(SEA0[i] + ((SEA1[i] - SEA0[i]) * warm >> 8));
            c = bt_mix(a2, SEA0, (y - BT_HOR) * 200 / (SC_H - BT_HOR));
        }
        cv_rect(0, y, SC_W, 1, c);
    }
    for (y = cy - r - 26; y < BT_HOR; y++) {    /* the glow round the sun: a wide disc, dithered thinner outward */
        int32_t dy = y - cy, x;
        if (y < 0) continue;
        for (x = 120 - r - 40; x <= 120 + r + 40; x++) {
            int32_t dx = x - 120, d2 = dx * dx + dy * dy, r0 = r * r, r1 = (r + 26) * (r + 26);
            if (d2 <= r0 || d2 >= r1) continue;
            if ((r1 - d2) * up / (r1 - r0) > (int32_t)BAYER4[y & 3][x & 3] * 16 + 24) cv_pset(x, y, bt_mix(HOR1, GLOW, 128));
        }
    }
    for (y = cy - r; y <= cy + r && y < BT_HOR; y++) {   /* the sun, a span a row; bands cut into its foot */
        int32_t dy = y - cy, w, band = dy > 4 && (dy % 7) < (dy + 8) / 8;
        if (y < 0 || band) continue;
        w = 0; while ((w + 1) * (w + 1) + dy * dy <= r * r) w++;
        cv_rect(120 - w, y, 2 * w + 1, 1, bt_mix(SUN0, SUN1, (dy + r) * 256 / (2 * r)));
    }
    if (up > 30)                                /* its road on the water: strokes, narrower and broken further down */
        for (i = 0; i < 22; i++) {
            int32_t yy = BT_HOR + 2 + i * 2 + i * i / 10, w = (r * 2 - i * 3) * (int32_t)(45 + sc_hash((uint32_t)i + 77u + t / 180u) % 45u) / 100;
            int32_t off = (int32_t)(sc_hash((uint32_t)i * 3u + t / 240u) % 7u) - 3;
            if (yy >= SC_H || w < 3) break;
            cv_rect(120 + off - w / 2, yy, w, 1, bt_mix(SEA1, i < 6 ? SUN0 : SUN1, up - 20));
        }
    cv_rect(0, BT_HOR, SC_W, 1, bt_mix(SEA0, HOR1, warm / 2));   /* (the horizon, a thin line of light) */
    {                                           /* the name, then who made it: coming up out of the light */
        int32_t a1 = ((int32_t)t - 900) * 256 / 900, a2 = ((int32_t)t - 1500) * 256 / 800;
        int32_t w1 = text_w(&FONT_L, name), w2 = text_w(&FONT_S, by), lift = a1 < 256 ? (256 - (a1 < 0 ? 0 : a1)) * 8 >> 8 : 0;
        bt_text(120 - w1 / 2 + 2, 44 + lift + 2, &FONT_L, name, RGB(30, 18, 40), a1 / 2);
        bt_text(120 - w1 / 2, 44 + lift, &FONT_L, name, RGB(CREAM[0], CREAM[1], CREAM[2]), a1);
        bt_text(120 - w2 / 2 + 1, 213, &FONT_S, by, RGB(8, 5, 14), a2);   /* (low on the dark water) */
        bt_text(120 - w2 / 2, 212, &FONT_S, by, RGB(255, 214, 180), a2);
    }
    cv_blit(0, 0);
}

#include "anm_scene_lake.h"                     /* (CITY, DOOR, DOCK) */
static void scene_frame(uint32_t kind, uint32_t bpm, uint32_t running, uint32_t beat, const char *title,
                        const char *label)
{
    uint32_t dt = fm1_ms - scene_ms, i;
    int32_t sway;
    if (kind >= SCENE_N) kind = 0;
    if (scene_ready != kind + 1u) {
        if (kind == SCENE_CAMPFIRE) scene_build_camp(); else if (kind == SCENE_CAT) scene_build_cat();
        else if (kind >= SCENE_CITY) scene_build_lake(kind); else scene_build_sunset();
    }
    if (dt > 200u) dt = 200u;
    scene_ms = fm1_ms;
    scene_ph += dt * (bpm ? bpm : 120u) * 17895u;   /* one sway a bar, four beats (2^32 / 240000 a ms per BPM) */
    if (running && beat != scene_beat_seen && beat % 2u == 0u)   /* (a gust every half note, the bar's first stronger) */
        scene_gust = beat % 4u == 0u ? 32767 : 20000;
    scene_beat_seen = beat;
    scene_gust -= (int32_t)(((int64_t)scene_gust * (int32_t)dt) >> 10);   /* (it dies down in about a second) */
    if (scene_gust < 0) scene_gust = 0;
    sway = (sc_sin(scene_ph) * (11000 + (scene_gust >> 1))) >> 15;   /* Q15: a breeze, more in a gust */
    sway += scene_gust >> 3;                    /* (the gust pushes them one way: the wind comes from the left) */

    lcd_sync();
    cv_w = SC_W; cv_h = SC_H;
    for (i = 0; i < SC_W * SC_H / 2u; i++) {    /* the background, expanded: two pixels a byte */
        uint32_t b = scene_bg[i];
        cv_px[2u * i] = scene_pal_sw[b & 15u];
        cv_px[2u * i + 1u] = scene_pal_sw[b >> 4];
    }
    if (kind == SCENE_CITY) lk_frame_city(fm1_ms, scene_ph << 2);
    else if (kind == SCENE_DOOR) lk_frame_door(fm1_ms);
    else if (kind == SCENE_DOCK) lk_frame_dock(fm1_ms);
    else if (kind == SCENE_CAT) {
        int32_t br = 22000 + (sc_sin((uint32_t)fm1_ms * 0x00080000u) * 10000 >> 15), x, y;   /* (the halo breathes: ~8 s) */
        for (y = CT_HOR - CT_SUNR - 22; y < CT_HOR; y++)   /* the halo: a glow round the sun, on the sky only (not over the
                                                 * cat), dithered thinner further out */
            for (x = CT_CX - CT_SUNR - 22; x <= CT_CX + CT_SUNR + 22; x++) {
                int32_t dx = x - CT_CX, dy = y - CT_HOR, d2 = dx * dx + dy * dy, r0 = CT_SUNR * CT_SUNR, r1 = (CT_SUNR + 22) * (CT_SUNR + 22);
                uint32_t b;
                if (d2 <= r0 || d2 >= r1) continue;
                b = bg_get(x, y);
                if (b > 6u) continue;
                if ((int32_t)(r1 - d2) * br / (r1 - r0) > (int32_t)BAYER4[y & 3][x & 3] * 2048 + 1024)
                    cv_pset(x, y, (r1 - d2) * 3 > (r1 - r0) * 2 ? CT_PAL[8] : CT_PAL[6]);
            }
        for (i = 0; i < 30u; i++) {             /* the road of light shimmering: short strokes coming and going on it */
            uint32_t h = sc_hash(i * 37u + fm1_ms / 140u * 7919u + i);
            int32_t row = (int32_t)(h % 30u), yy = CT_HOR + 3 + row * 2, w = 2 + (int32_t)(h >> 8 & 7u);
            int32_t span = CT_SUNR * 2 - row * 4, xx = CT_CX - span / 2 + (int32_t)((h >> 12) % (uint32_t)(span > 8 ? span : 8)), k;
            if (span < 6 || yy >= 194) continue;
            for (k = 0; k < w; k++) {
                uint32_t b = bg_get(xx + k, yy);
                if (b == CTI_LAKE || b == CTI_LAKE2 || b == CTI_SUN2 || b == CTI_SUN3 || b == 4u) cv_pset(xx + k, yy, row < 8 ? CT_PAL[7] : CT_PAL[8]);
            }
        }
        for (i = 0; i < 8u; i++) {              /* ripples drifting across the lake, darker */
            uint32_t h = sc_hash(i + 3300u);
            int32_t yy = CT_HOR + 4 + (int32_t)((h >> 8) % 58u), w = 5 + (int32_t)(h >> 16 & 7u), k;
            int32_t xx = (int32_t)((h % 240u + fm1_ms / (110u + (h >> 4) % 70u)) % 260u) - 10;
            for (k = 0; k < w; k++) { uint32_t b = bg_get(xx + k, yy); if (b == CTI_LAKE2 || b == 4u) cv_pset(xx + k, yy, CT_PAL[10]); }
        }
        for (i = 0; i < 3u; i++) {              /* birds going home, right to left, wings up and down (the sunset's) */
            uint32_t t = fm1_ms / 80u + i * 97u;
            int32_t bx = 260 - (int32_t)((t + i * 61u) % 320u), by = 22 + (int32_t)i * 13 + (int32_t)(sc_sin(t * 0x00800000u) * 3 / 32768);
            int32_t up = (fm1_ms / 360u + i) & 1u;
            cv_pset(bx, by, SC_BIRD); cv_pset(bx - 1, by - up, SC_BIRD); cv_pset(bx + 1, by - up, SC_BIRD);
            cv_pset(bx - 2, by - 1 + up, SC_BIRD); cv_pset(bx + 2, by - 1 + up, SC_BIRD);
        }
        ct_tail_frame(running, beat, bpm);
        (void)sway;
    } else if (kind == SCENE_CAMPFIRE) {
        uint32_t t = fm1_ms / 130u;             /* (the flames change about 8 times a second) */
        for (i = 0; i < 5u; i++) {              /* stars that twinkle */
            uint32_t h = sc_hash(i * 13u + 5000u * 0u + 77u), ph = (fm1_ms / 400u + i * 3u) % 7u;
            int32_t sx = (int32_t)(h % 240u), sy = (int32_t)(h >> 8 & 127u) * 70 / 127;
            if (ph < 2u) { cv_pset(sx, sy, CF_PAL[14]); cv_pset(sx - 1, sy, CF_PAL[10]); cv_pset(sx + 1, sy, CF_PAL[10]); cv_pset(sx, sy - 1, CF_PAL[10]); cv_pset(sx, sy + 1, CF_PAL[10]); }
        }
        for (i = 0; i < 14u; i++) {             /* ripples drifting slowly on the lake */
            uint32_t h = sc_hash(i + 3000u), y = CF_SHORE + 4u + (h >> 8) % (uint32_t)(CF_NEAR - CF_SHORE - 8);
            int32_t x = (int32_t)((h % 240u + fm1_ms / (90u + (h >> 4) % 60u)) % 260u) - 10, w = 4 + (int32_t)(h >> 16 & 7u);
            cv_rect(x, (int32_t)y, w, 1, CF_PAL[10]);
        }
        for (i = 0; i < 12u; i++) {             /* the fire on the water: broken lines under it, flickering */
            uint32_t h = sc_hash(i * 7u + t * 131u);
            int32_t y = CF_NEAR - 3 - (int32_t)i * 5, w = 2 + (int32_t)(h % 7u) - (int32_t)i / 3;
            if (w > 0 && (h >> 8 & 3u)) cv_rect(CF_FX - w / 2 + (int32_t)(h >> 12 & 3u) - 1, y, w, 1, i < 4u ? CF_PAL[15] : RGB(140, 70, 50));
        }
        for (i = 0; i < 9u; i++) {              /* reeds at the water's edge, bending with the wind */
            int32_t x = 6 + (int32_t)i * 5 + (int32_t)(sc_hash(i + 40u) % 3u), len = 16 + (int32_t)(sc_hash(i + 60u) % 12u);
            cv_line(x, CF_NEAR + 2, x + sway * len / 32768 * 6 / 20 + 2, CF_NEAR + 2 - len, RGB(8, 5, 12));
        }
        scene_pine_at(204, 214, 132, sway);     /* a tall pine on the near shore, its top against the sky */
        cf_fire(sway, t);
        for (i = 0; i < 8u; i++) {              /* smoke: puffs rising slowly, leaning with the wind, thinning out */
            uint32_t s0 = sc_hash(i * 5u + 70u), p = (fm1_ms / 70u + s0) % 120u;
            int32_t y = CF_FY - 40 - (int32_t)p, x = CF_FX + (int32_t)(sc_sin((p << 25) + s0) * 4 / 32768) + sway * (int32_t)p / 32768 * 14 / 30;
            int32_t r = 2 + (int32_t)p / 30, dx, dy;
            for (dy = -r; dy <= r; dy++) for (dx = -r; dx <= r; dx++)
                if (dx * dx + dy * dy <= r * r && ((dx + dy + (int32_t)p) & 3) == 0 && p < 100u) cv_pset(x + dx, y + dy, CF_PAL[5]);
        }
        for (i = 0; i < 7u; i++) {              /* fireflies over the reeds and the meadow, slow, blinking */
            uint32_t s0 = sc_hash(i + 420u), t2 = fm1_ms / 50u;
            int32_t x = 8 + (int32_t)(s0 % 90u) + (int32_t)(sc_sin(t2 * 0x00900000u + s0) * 9 / 32768);
            int32_t y = 150 + (int32_t)(s0 >> 9 & 31u) + (int32_t)(sc_cos(t2 * 0x00700000u + s0 * 3u) * 6 / 32768);
            if ((t2 / 8u + s0) % 5u < 3u) { cv_pset(x, y, RGB(220, 255, 150)); cv_pset(x + 1, y, RGB(120, 160, 90)); }
        }
        for (i = 0; i < 10u; i++) {             /* sparks: up from the fire, carried by the wind, going out */
            uint32_t s0 = sc_hash(i + 700u), p = (fm1_ms / 45u + s0) % 90u;
            int32_t y = CF_FY - 16 - (int32_t)p, x = CF_FX - 4 + (int32_t)(s0 % 9u) + sway * (int32_t)p / 32768 * 10 / 30
                      + (int32_t)(sc_sin(p * 0x04000000u + s0) * 2 / 32768);
            if (p < 70u) cv_pset(x, y, p < 30u ? RGB(255, 214, 120) : p < 55u ? RGB(255, 150, 70) : RGB(170, 70, 50));
        }
    } else {
        for (i = 0; i < 4u; i++) {              /* long thin clouds drifting by, across the sun too */
            uint32_t s0 = sc_hash(i + 1300u);
            int32_t w = 30 + (int32_t)(s0 % 50u), y = 70 + (int32_t)i * 19 + (int32_t)(s0 >> 8 & 7u);
            int32_t x = (int32_t)((s0 % 300u + fm1_ms / (140u + i * 40u)) % (300u + (uint32_t)w)) - w;
            cv_rect(x, y, w, 2, SC_PAL[i < 2u ? 5 : 6]);
            cv_rect(x + 6, y - 1, w / 2, 1, SC_PAL[i < 2u ? 6 : 7]);
        }
        for (i = 0; i < 3u; i++) {              /* birds going home, right to left, wings up and down */
            uint32_t t = fm1_ms / 80u + i * 97u;
            int32_t x = 260 - (int32_t)((t + i * 61u) % 320u), y = 34 + (int32_t)i * 14 + (int32_t)(sc_sin(t * 0x00800000u) * 3 / 32768);
            int32_t up = (fm1_ms / 360u + i) & 1u;
            cv_pset(x, y, SC_BIRD); cv_pset(x - 1, y - up, SC_BIRD); cv_pset(x + 1, y - up, SC_BIRD);
            cv_pset(x - 2, y - 1 + up, SC_BIRD); cv_pset(x + 2, y - 1 + up, SC_BIRD);
        }
        for (i = 0; i < 7u; i++) {              /* motes in the last light, carried by the wind */
            uint32_t s0 = sc_hash(i + 900u), t = fm1_ms / 60u;
            int32_t x = (int32_t)((s0 % 240u + t * (2u + s0 % 3u) / 3u + (uint32_t)(sway > 0 ? sway : 0) / 2000u) % 260u) - 10;
            int32_t y = 90 + (int32_t)(s0 >> 8 & 63u) + (int32_t)(sc_sin(t * 0x01800000u + s0) * 4 / 32768);
            if ((t + s0) % 9u < 6u) cv_pset(x, y, SC_MOTE);   /* (they twinkle) */
        }
        scene_pine_at(120, 150, 76, sway);
        sc_branch(20, 140, 0x06000000u, 46, 7, 12345u, sway, SC_FG, 0);   /* the bare tree on the hill */
        sc_branch(20, 140, 0xF0000000u, 34, 6, 777u, sway, SC_FG, 0);
    }
    for (i = 0; i < SC_H; i += 2u) {            /* chunky: every 2 x 2 takes its top left pixel (a pixel art's grain, as
                                                 * Tessera's screens; the text stays fine) */
        uint16_t *r0 = cv_px + i * SC_W, *r1 = r0 + SC_W;
        uint32_t x;
        for (x = 0; x < SC_W; x += 2u) {        /* (of the four, the one furthest from their mean: a thin branch on the sky,
                                                 * a star in the night stay) */
            uint16_t q[4] = {r0[x], r0[x + 1u], r1[x], r1[x + 1u]}, c;
            int32_t l[4], m = 0, best = -1, j, bj = 0;
            for (j = 0; j < 4; j++) { uint32_t v = swap16(q[j]); l[j] = (int32_t)((v >> 11) * 2u + (v >> 5 & 63u) + (v & 31u)); m += l[j]; }
            for (j = 0; j < 4; j++) { int32_t d = l[j] * 4 - m; d = d < 0 ? -d : d; if (d > best) { best = d; bj = j; } }
            c = q[bj]; r0[x] = c; r0[x + 1u] = c; r1[x] = c; r1[x + 1u] = c;
        }
    }
    if (title) {                                /* (at power-on: the name, low in the dark) */
        int32_t w = text_w(&FONT_L, title), x = 120 - w / 2;
        cv_text(x + 2, 196, &FONT_L, title, RGB(10, 5, 12));
        cv_text(x, 194, &FONT_L, title, SC_PAL[7]);
    } else if (label) {                         /* (SELECT turned: the scene's name, a moment) */
        int32_t w = text_w(&FONT_S, label), x = 120 - w / 2;
        cv_text(x + 1, 221, &FONT_S, label, RGB(10, 5, 12));
        cv_text(x, 220, &FONT_S, label, SC_PAL[7]);
    }
    cv_blit(0, 0);
}
