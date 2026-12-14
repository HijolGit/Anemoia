/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia: the lake's other scenes (2.4), the same evening as CAT's, on the same lake:
 *   CITY  across the water: a factory and its stacks, towers, a crane; the windows coming on, smoke, red lights on the
 *         beat, a boat far off, the embankment you stand on and its lamp
 *   DOOR  a field at sunset, the lake far off with its striped sun; a door standing open onto the stars, power lines,
 *         a swing that moves by itself
 *   DOCK  a wooden dock winding out over the lake, lamp posts along it and in the water, a rowboat, big clouds
 * Each still picture is its base (sky, sun, lake, the field: worked out here) and what is drawn on it (the runs of
 * anm_scene_lake_data.h, made from the drawings by tools/scenes/gen_lake_scenes.py, whose bases are these, integer for
 * integer). What moves is drawn each frame. (Included by anm_scene.h, before scene_frame) */
#pragma once
#include "anm_scene_lake_data.h"

#define LK_RGB9(r, g, b) RGB(((r) * 9 + 255) / 10, ((g) * 9 + 200) / 10, ((b) * 9 + 170) / 10)   /* (DOOR: a dream's haze) */
static const uint16_t LK_DOOR_PAL[16] = {
    LK_RGB9(108, 92, 150), LK_RGB9(160, 110, 160), LK_RGB9(214, 132, 150), LK_RGB9(246, 166, 138), LK_RGB9(255, 206, 150),
    LK_RGB9(255, 214, 190), LK_RGB9(196, 140, 170), LK_RGB9(150, 150, 92), LK_RGB9(116, 120, 78), LK_RGB9(86, 92, 70),
    LK_RGB9(60, 64, 62), LK_RGB9(236, 206, 214), LK_RGB9(196, 160, 176), LK_RGB9(34, 30, 70), LK_RGB9(42, 28, 54),
    LK_RGB9(255, 236, 170)};
#define LK_RED RGB(255, 70, 70)
#define LK_RAD 683565276u                       /* (a radian, as a phase: 2^32 a turn) */

static void lk_runs(const uint8_t *r)           /* what is drawn on the base: its runs, row by row */
{
    int32_t y, x;
    for (y = 0; y < SC_H; y++) {
        x = 0;
        while (*r != 0xFFu) {
            uint32_t c, n;
            x += *r++;
            c = *r & 15u; n = (*r >> 4) + 1u; r++;
            if (n == 16u) n = *r++;
            while (n--) bg_pset(x++, y, c);
        }
        r++;
    }
}
static void lk_base_ct(int32_t hor, int32_t sr, int32_t lakediv, int road)   /* CAT's sky, sun and lake */
{
    int32_t x, y, o1 = (sr - 6) * (sr - 6), o2 = sr > 60 ? (sr - 22) * (sr - 22) : (sr - 20) * (sr - 20);
    for (y = 0; y < SC_H; y++)
        for (x = 0; x < SC_W; x++) {
            uint32_t c;
            if (y < hor) {
                int32_t dx = x - 120, dy = y - hor, v = y * 255 / hor, d2 = dx * dx / 3 + dy * dy, q;
                if (d2 < 16000) v += (16000 - d2) * 50 / 16000;
                v = v < 0 ? 0 : v > 255 ? 255 : v; q = v * 6; c = (uint32_t)(q >> 8);
                if (c < 6u && (q & 255) > BAYER4[(y >> 1) & 3][(x >> 1) & 3] * 16 + 8) c++;
            } else {
                int32_t v = (y - hor) * 255 / lakediv;
                c = v + BAYER4[(y >> 1) & 3][(x >> 1) & 3] * 8 < 160 ? 11u : 10u;
                if ((sc_hash((uint32_t)(y * 9 + x / 13)) & 15u) == 0u && (y - hor) % 3 == 1) c = 4;
            }
            bg_pset(x, y, c);
        }
    for (y = -sr; y < 0; y++)
        for (x = -sr; x <= sr; x++) {
            int32_t d2 = x * x + y * y, band = y > -22 && ((-y) % 9) < (22 + y) / 6;
            if (d2 > sr * sr || band) continue;
            bg_pset(120 + x, hor + y, d2 > o1 ? 9u : d2 > o2 || y > -12 ? 8u : 7u);
        }
    if (road)
        for (y = hor + 1; y < SC_H; y += 2) {
            int32_t w = sr * 90 - (y - hor) * 25 >= 0 ? (sr * 90 - (y - hor) * 25) / 100 : -1;
            for (x = 120 - w; x < 120 + w; x++)
                if (sc_hash((uint32_t)(x / 3 + y * 57)) % 4u == 0u) bg_pset(x, y, y < hor + 30 ? 9u : 4u);
        }
}
#define LKD_HOR 150
#define LKD_LAKEY 136
static void lk_base_door(void)                  /* DOOR's: the sky, the far lake and its sun, the field */
{
    int32_t x, y, k, i;
    for (y = 0; y < LKD_HOR; y++)
        for (x = 0; x < SC_W; x++) {
            int32_t dx = x - 90, d2 = dx * dx / 3 + (y - LKD_HOR) * (y - LKD_HOR), q;
            int32_t v = (LKD_HOR - y) * 256 * 115 / (LKD_HOR * 100);
            uint32_t c;
            if (v > 256) v = 256;
            v -= (d2 < 5000 ? 5000 - d2 : 0) * 256 * 35 / 500000;
            q = (v > 0 ? v : 0) * 4; c = (uint32_t)(q >> 8);
            if (c < 4u && (q & 255) * 16 > BAYER4[(y >> 1) & 3][(x >> 1) & 3] * 256 + 128) c++;
            bg_pset(x, y, 4u - c);
        }
    for (y = -30; y < 0; y++)
        for (x = -30; x <= 30; x++) {
            int32_t d2 = x * x + y * y, band = y > -11 && ((-y) % 5) < (11 + y) / 3;
            if (d2 > 900 || band) continue;
            bg_pset(90 + x, LKD_LAKEY + y, d2 < 484 && y < -6 ? 15u : d2 < 729 ? 5u : 4u);
        }
    for (y = LKD_LAKEY; y < LKD_HOR + 8; y++)
        for (x = 0; x < SC_W; x++) {
            uint32_t c = BAYER4[(y >> 1) & 3][(x >> 1) & 3] * 8 + (y - LKD_LAKEY) * 14 < 120 ? 1u : 0u;
            if ((sc_hash((uint32_t)(y * 9 + x / 11)) & 7u) == 0u && (y - LKD_LAKEY) % 2 == 1) c = 3;
            bg_pset(x, y, c);
        }
    for (y = LKD_LAKEY + 1; y < LKD_HOR + 8; y += 2) {
        int32_t w = (260 - (y - LKD_LAKEY) * 8) / 10;
        for (x = 90 - w; x < 90 + w; x++)
            if (sc_hash((uint32_t)(x / 3 + y * 57)) % 3u == 0u) bg_pset(x, y, y - LKD_LAKEY < 6 ? 4u : 3u);
    }
    for (y = LKD_HOR; y < SC_H; y++) for (x = 0; x < SC_W; x++) bg_pset(x, y, 10);
    for (x = 0; x < SC_W; x++)
        for (y = LKD_HOR + LK_DOOR_TOP[x]; y < SC_H; y++) {
            int32_t v = 13 + (y - LKD_HOR) * 256 / 80, q;
            uint32_t c;
            if (y >= LKD_HOR && v > 256) v = 256;
            q = (v > 0 ? v : 0) * 3; c = (uint32_t)(q >> 8);
            if (c < 3u && (q & 255) * 16 > BAYER4[(y >> 1) & 3][(x >> 1) & 3] * 256 + 128) c++;
            bg_pset(x, y, 7u + c);
        }
    for (k = 0; k < 260; k++) {                 /* tufts of grass, near */
        uint32_t r = sc_hash((uint32_t)(k * 97 + 3));
        int32_t tx = (int32_t)(r % SC_W), ty = LKD_HOR + 12 + (int32_t)((r >> 8) % (uint32_t)(SC_H - LKD_HOR - 12));
        int32_t hgt = 2 + (ty - LKD_HOR) / 18;
        for (i = 0; i < hgt; i++) bg_pset(tx + (int32_t)((r >> 20) & 1u) * (i / 2), ty - i, (r >> 22) & 1u ? 7u : 8u);
    }
}
static void scene_build_lake(uint32_t kind)
{
    uint32_t i;
    if (kind == SCENE_DOOR) { lk_base_door(); lk_runs(LK_DOOR_RUNS); }
    else if (kind == SCENE_CITY) { lk_base_ct(150, 58, 60, 0); lk_runs(LK_CITY_RUNS); }
    else { lk_base_ct(128, 62, 70, 1); lk_runs(LK_DOCK_RUNS); }
    for (i = 0; i < 16u; i++) scene_pal_sw[i] = swap16(kind == SCENE_DOOR ? LK_DOOR_PAL[i] : CT_PAL[i]);
    scene_ready = kind + 1u;
}

/* ---- what moves */
static int32_t lk_sin(uint32_t rad_q8) { return sc_sin(rad_q8 * (LK_RAD >> 8)); }   /* (sine of a radian count, Q8) */
static void lk_put(int32_t x, int32_t y, uint16_t c) { if ((uint32_t)x < SC_W && (uint32_t)y < SC_H) cv_pset(x, y, c); }
/* long sunset clouds, lit from below, frayed at their edges by the dither (no outline), drifting at their own speeds
 * (on the sky only: the sun too, not what stands on it). A cloud: its bottom's y, where it starts, its length, its
 * thickness, its speed (x 10) */
static uint16_t lk_sqrt[257];                   /* (the square roots of 0 .. 1, Q8: once) */
static void lk_streaks(const int16_t (*cl)[5], uint32_t n, int32_t hor, const uint16_t *pal, uint32_t t)
{
    uint32_t k;
    if (!lk_sqrt[256]) { int32_t p, q = 0; for (p = 0; p <= 256; p++) { while ((q + 1) * (q + 1) <= p * 256) q++; lk_sqrt[p] = (uint16_t)q; } }
    for (k = 0; k < n; k++) {
        int32_t cy = cl[k][0], ln = cl[k][2], th = cl[k][3], i;
        int32_t cx = (int32_t)(((uint32_t)cl[k][1] + t * (uint32_t)cl[k][4] * 15u / 100000u) % (SC_W + 200u)) - 100;
        for (i = -ln / 2; i < ln / 2; i++) {
            int32_t x = cx + i, p8 = 256 - 4 * i * i * 256 / (ln * ln), sq, tt8, bot, j;
            if ((uint32_t)x >= SC_W || p8 <= 0) continue;
            sq = lk_sqrt[p8];                   /* (the profile's square root, Q8) */
            tt8 = th * (sq * 6 + p8 * 4) / 10   /* (th x profile^0.7, nearly) */
                + (sc_sin((uint32_t)i * 143548708u + k * LK_RAD) * 384 >> 15)
                + (sc_sin((uint32_t)i * 47849569u + k * 2u * LK_RAD) * 640 >> 15);
            bot = cy + sc_sin((uint32_t)i * 34178264u + k * LK_RAD) * 3 / 2 / 32768;
            for (j = 0; j * 256 < tt8 + 768; j++) {
                int32_t y = bot - j, bb = BAYER4[(y >> 1) & 3][(x >> 1) & 3] * 16, edge, up;
                uint32_t b, c;
                if ((uint32_t)y >= SC_H || y >= hor - 2) continue;
                b = bg_get(x, y);
                if (b > 9u) continue;
                edge = (j * 256 - tt8) / 3 + 128;
                if (edge > 0 && bb < edge) continue;
                if (p8 < 64 && bb < (64 - p8) * 4) continue;
                up = tt8 > 256 ? j * 65536 / tt8 : j * 256;
                c = up < 38 ? 7u : up < 90 ? (bb < 154 ? 6u : 7u) : up < 154 ? (bb < 154 ? 5u : 6u) : (bb < 128 ? 4u : 5u);
                if (cy > 100 && up < 90) c = 8;
                cv_pset(x, y, pal[c]);
            }
        }
    }
}
static int lk_lake(int32_t x, int32_t y)        /* (the water, as the base has it: the lake, its glints, the sun's road) */
{
    uint32_t b = bg_get(x, y);
    return b == 10u || b == 11u || b == 4u || b == 9u;
}
static void lk_ripples(int32_t hor, uint32_t n, int32_t near, uint32_t t)   /* lines of light drifting on the water */
{
    uint32_t k;
    for (k = 0; k < n; k++) {
        uint32_t r = sc_hash(k * 131u + 3u);
        int32_t y = hor + 3 + (int32_t)(r % (uint32_t)(SC_H - hor - 3)), len = 4 + (int32_t)((r >> 16) % 14u), x;
        int32_t x0 = (int32_t)(((r >> 8) % SC_W + t * (3u + k % 3u) / 1000u) % SC_W);
        for (x = x0; x < x0 + len && x < SC_W; x++) if (lk_lake(x, y)) cv_pset(x, y, CT_PAL[y - hor < near ? 4 : 3]);
    }
}
static void lk_glow(int32_t x, int32_t y, int32_t rad, uint16_t c)   /* a lamp's light, dithered */
{
    int32_t dx, dy;
    for (dy = -rad; dy <= rad; dy++)
        for (dx = -rad; dx <= rad + 1; dx++)
            if (dx * dx + dy * dy <= rad * rad && BAYER4[((y + dy) >> 1) & 3][((x + dx) >> 1) & 3] < 9) lk_put(x + dx, y + dy, c);
}

static const int16_t LK_CITY_CL[5][5] = {{40, 30, 170, 14, 10}, {68, 170, 130, 10, 7}, {90, 20, 100, 7, 13}, {112, 190, 90, 5, 9},
                                         {20, 140, 120, 9, 5}};
static void lk_frame_city(uint32_t t, uint32_t bph)
{
    static const uint8_t ST[2][3] = {{24, 104, 3}, {40, 112, 2}};   /* (the stacks: x, top, half width) */
    uint32_t i, k, n = (t % 8000u) * (sizeof LK_CITY_WIN / 2u) / 8000u;
    int32_t y, x;
    lk_streaks(LK_CITY_CL, 5, 150, CT_PAL, t);
    lk_ripples(150, 40, 30, t);
    for (y = 151; y < 212; y += 2) {            /* the sun's road, glinting */
        int32_t w = (464 - 4 * (y - 150)) / 10;
        for (x = 120 - w; x < 120 + w; x++)
            if (lk_lake(x, y) && sc_hash((uint32_t)(x / 3 + y * 57) + t * 3u / 1000u * 7u) % 4u == 0u) cv_pset(x, y, CT_PAL[y < 170 ? 9 : 4]);
    }
    for (i = 0; i < sizeof LK_CITY_WIN / 2u; i++)   /* the windows come on one by one (the evening, every 8 s), and
                                                 * shine on the water */
        if (sc_hash(i * 7u) % (sizeof LK_CITY_WIN / 2u) < n) {
            int32_t wx = LK_CITY_WIN[i][0], wy = LK_CITY_WIN[i][1];
            lk_put(wx, wy, CT_PAL[15]);
            if (i % 3u == 0u)
                for (k = 0; k < 3u; k++) {
                    int32_t ry = 152 + wy % 5 + (int32_t)k * 3, rx = wx + lk_sin(t * 512u / 1000u + (k + i) * 256u) / 32768;
                    if (lk_lake(rx, ry)) cv_pset(rx, ry, CT_PAL[9]);
                }
        }
    for (i = 0; i < 2u; i++)                    /* smoke, lilac, off the stacks */
        for (k = 0; k < 16u; k++) {
            uint32_t age = (t * 256u / 4000u + k * 16u + i * 102u) & 255u;   /* (Q8, 0 .. 1) */
            int32_t px = ST[i][0] + (int32_t)(age * age * 60u >> 16) + lk_sin(age * 7u + k * 256u) * 3 / 2 / 32768;
            int32_t py = ST[i][1] - 2 - (int32_t)(age * 34u >> 8), rad = 2 + (int32_t)(age * 7u >> 8), dx, dy;
            for (dy = -rad; dy <= rad; dy++)
                for (dx = -rad; dx <= rad; dx++)
                    if (dx * dx + dy * dy <= rad * rad && BAYER4[((py + dy) >> 1) & 3][((px + dx) >> 1) & 3] * 256 < (282 - (int32_t)age) * 12)
                        lk_put(px + dx, py + dy, CT_PAL[age < 128u ? 3 : 2]);
        }
    if (bph < 0x40000000u) {                    /* red lights on the beat */
        lk_put(24, 103, LK_RED); lk_put(25, 103, LK_RED); lk_put(40, 111, LK_RED); lk_put(41, 111, LK_RED);
        lk_put(197, 93, LK_RED); lk_put(198, 93, LK_RED); lk_put(106, 109, LK_RED); lk_put(107, 109, LK_RED);
    }
    lk_glow(200, 168, 4 * (26214 + (lk_sin(t * 333u / 1000u) * 6553 >> 15)) / 32768 + 1, CT_PAL[15]);   /* the near lamp */
    lk_put(200, 168, CT_PAL[7]); lk_put(201, 168, CT_PAL[7]);
    x = (int32_t)(t * 6u / 1000u % (SC_W + 40u)) - 20;   /* a boat, far off */
    for (i = 0; i < 11u; i++) lk_put(x - 5 + (int32_t)i, 156, CT_PAL[14]);
    lk_put(x + 2, 155, CT_PAL[15]);
}

static void lk_frame_door(uint32_t t)
{
    static const int16_t CL[4][4] = {{20, 40, 34, 12}, {140, 22, 28, 8}, {220, 70, 24, 10}, {90, 96, 18, 6}};
    static const uint8_t LAMP[3][2] = {{150, 9}, {168, 6}, {40, 7}};
    uint32_t k, j;
    int32_t ang, sa, ca, i;
    for (k = 0; k < 4u; k++) {                  /* clouds: soft heaps, flat underneath, drifting (behind the door) */
        int32_t s = CL[k][2], cx = (int32_t)(((uint32_t)CL[k][0] + t * (uint32_t)CL[k][3] * 2u / 10000u) % (SC_W + 80u)) - 40;
        int32_t cy = CL[k][1];
        for (j = 0; j < 7u; j++) {
            uint32_t r = sc_hash(k * 31u + j);
            int32_t ox = ((int32_t)j - 3) * s * 55 / 100 + (int32_t)(r % 7u) - 3;
            int32_t oy = ((int32_t)j > 3 ? (int32_t)j - 3 : 3 - (int32_t)j) * s * 12 / 100 - (int32_t)((r >> 8) % (uint32_t)(s * 4 / 10 + 1));
            int32_t rad = s * (42 + (int32_t)((r >> 12) % 10u) * 10 / 4) / 100, x, y;
            for (y = cy + oy - rad; y <= cy; y++)
                for (x = cx + ox - rad; x <= cx + ox + rad; x++) {
                    if ((uint32_t)x >= SC_W || (uint32_t)y >= SC_H || bg_get(x, y) > 4u) continue;
                    if ((x - cx - ox) * (x - cx - ox) + (y - cy - oy) * (y - cy - oy) > rad * rad) continue;
                    cv_pset(x, y, LK_DOOR_PAL[y * 100 > (cy * 100 - rad * 35) && BAYER4[(y >> 1) & 3][(x >> 1) & 3] < 10 ? 6 : 5]);
                }
        }
    }
    for (k = 0; k < 30u; k++)                   /* the stars beyond the door twinkle */
        if ((k * 3u + t * 3u / 1000u) % 7u == 0u) {
            uint32_t r = sc_hash(k * 71u + 11u);
            lk_put(167 + (int32_t)(r % 20u), 107 + (int32_t)((r >> 8) % 44u), LK_DOOR_PAL[13]);
        }
    for (k = 0; k < 3u; k++) {                  /* DOCK's lamps, far off on the water */
        int32_t lx = LAMP[k][0], hh = LAMP[k][1];
        if ((t * 2u / 1000u + k) % 5u) lk_put(lx, LKD_LAKEY + 3 - hh, LK_DOOR_PAL[15]);
        for (j = 0; j < 3u; j++) {
            int32_t y = LKD_LAKEY + 5 + (int32_t)j * 2, x = lx + lk_sin(t * 512u / 1000u + (j + k) * 256u) / 32768;
            uint32_t b = bg_get(x, y);
            if (b == 0u || b == 1u || b == 3u || b == 4u) cv_pset(x, y, LK_DOOR_PAL[j < 2u ? 15 : 4]);
        }
    }
    for (k = 0; k < 18u; k++) {                 /* light drifting on the lake */
        uint32_t r = sc_hash(k * 53u + 1u), d;
        int32_t y = LKD_LAKEY + 2 + (int32_t)(r % 12u), x = (int32_t)(((r >> 8) % SC_W + t * 2u * (1u + k % 2u) / 1000u) % SC_W);
        for (d = 0; d < 3u + (r >> 20) % 5u; d++) {
            uint32_t b = bg_get(x + (int32_t)d, y);
            if (x + (int32_t)d < SC_W && (b == 0u || b == 1u)) cv_pset(x + (int32_t)d, y, LK_DOOR_PAL[2]);
        }
    }
    ang = lk_sin(t * 410u / 1000u) * 90 / 32768;   /* the swing, by itself: 0.35 rad at most (Q8) */
    sa = sc_sin((uint32_t)ang * (LK_RAD >> 8)); ca = sc_sin((uint32_t)ang * (LK_RAD >> 8) + 0x40000000u);
    for (i = 0; i < 30; i++) { lk_put(58 + i * sa / 32768, 152 + i * ca / 32768, LK_DOOR_PAL[14]); lk_put(72 + i * sa / 32768, 152 + i * ca / 32768, LK_DOOR_PAL[14]); }
    for (i = -1; i < 15; i++) { lk_put(58 + 30 * sa / 32768 + i, 152 + 30 * ca / 32768, LK_DOOR_PAL[12]); lk_put(58 + 30 * sa / 32768 + i, 153 + 30 * ca / 32768, LK_DOOR_PAL[12]); }
    for (k = 0; k < 14u; k++) {                 /* pollen, floating up */
        uint32_t r = sc_hash(k * 19u + 5u);
        int32_t x = (int32_t)((r % SC_W + t * 6u * (1u + k % 3u) / 1000u) % SC_W);
        int32_t y = SC_H - 1 - (int32_t)(((r >> 8) % SC_H + t * 8u * (1u + k % 2u) / 1000u) % SC_H);
        lk_put(x, y, LK_DOOR_PAL[5]);
    }
}

static const int16_t LK_DOCK_CL[6][5] = {{44, 30, 170, 14, 10}, {70, 170, 130, 10, 7}, {92, 20, 100, 7, 13}, {108, 190, 90, 5, 9},
                                         {22, 140, 120, 9, 5}, {116, 80, 60, 4, 11}};
static void lk_frame_dock(uint32_t t)
{
    uint32_t i, k;
    int32_t bob, bx, by, x;
    lk_streaks(LK_DOCK_CL, 6, 128, CT_PAL, t);
    lk_ripples(128, 45, 40, t);
    for (i = 0; i < sizeof LK_DOCK_LAMP / 6u; i++) {   /* the lamps: lit, each breathing at its own pace; their light on
                                                 * the water */
        const uint8_t *L = LK_DOCK_LAMP[i];
        int32_t g = 24576 + (lk_sin(t * 307u / 1000u + i * 435u) * 8192 >> 15), n = L[4], w = L[5];
        lk_glow(L[0], L[1], (L[3] * g >> 15) + 1, CT_PAL[15]);
        lk_put(L[0], L[1], CT_PAL[7]); lk_put(L[0] + 1, L[1], CT_PAL[7]);
        for (k = 0; k < (uint32_t)n; k++) {
            int32_t y = L[2] + (int32_t)k * 2 + lk_sin(t * 512u / 1000u + (k + i) * 256u) / 32768;
            int32_t xx = L[0] + lk_sin(t * 435u / 1000u + k * 333u + i * 256u) * 3 / 2 / 32768, d;
            for (d = 0; d < w; d++) if (lk_lake(xx + d, y)) cv_pset(xx + d, y, CT_PAL[(int32_t)k * 10 < n * 6 ? 15 : 9]);
        }
    }
    bob = lk_sin(t * 358u / 1000u) * 6 / 5 / 32768;   /* the rowboat, bobbing at its rope */
    bx = LK_BOAT_X; by = LK_BOAT_Y + bob;
    for (x = -16; x <= 16; x++) {
        int32_t d = 5 * (256 - x * x) / 256, j;
        for (j = 0; j < d; j++) lk_put(bx + x, by - j + 2, CT_PAL[j < d - 1 ? 12 : 13]);
        lk_put(bx + x, by - d + 2, CT_PAL[x < 0 ? 15 : 13]);
    }
    for (x = -14; x <= 14; x += 2) {
        int32_t y = by + 4 + lk_sin(t * 512u / 1000u + (uint32_t)(x + 14) * 77u) / 32768;
        if (lk_lake(bx + x, y)) cv_pset(bx + x, y, CT_PAL[4]);
    }
    for (i = 0; i <= 20u; i++)
        lk_put(LK_ROPE_X + (bx - 10 - LK_ROPE_X) * (int32_t)i / 20,
               LK_ROPE_Y + (by - 2 - LK_ROPE_Y) * (int32_t)i / 20 + 3 * sc_sin(i * 0x06666666u) / 32768, CT_PAL[14]);
    for (k = 0; k < 12u; k++) {                 /* specks of light, rising over the water */
        uint32_t r = sc_hash(k * 29u + 1u);
        int32_t px = (int32_t)((r % SC_W + 240u + (uint32_t)(lk_sin(t * 102u / 1000u + k * 256u) * 6 / 32768)) % SC_W);
        int32_t py = 168 - (int32_t)(((r >> 8) % 90u + t * 5u / 1000u) % 110u);
        lk_put(px, py, CT_PAL[7]);
    }
}
