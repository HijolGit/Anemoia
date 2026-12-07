/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia: the sunset. A pixel-art dusk after a photo of a cliff in winter: a sky dithered from violet to the peach
 * of the horizon, a far ridge, a bare wood, the cliff, and on its top a lone pine; bare branches up on the left;
 * birds going home, motes in the last light. The wind follows the tempo: the trees sway one cycle every two beats,
 * and while the transport runs each beat sends a gust through them (the bar's first a stronger one).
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
static uint32_t scene_ready, scene_ph, scene_ms, scene_beat_seen;
static int32_t scene_gust;                      /* Q15, decays */

/* the background's colours by index (0..7: the sky), then the far ridges, the wood, the cliff, its rim */
enum { SCI_FAR = 8, SCI_FAR2, SCI_MID, SCI_CLIFF, SCI_RIM };
static const uint16_t SC_PAL[16] = {RGB(91, 74, 120), RGB(117, 92, 140), RGB(147, 112, 160), RGB(176, 136, 170),
                                    RGB(204, 159, 176), RGB(227, 182, 182), RGB(242, 203, 187), RGB(251, 224, 198),
                                    RGB(112, 80, 112), RGB(86, 60, 92), RGB(58, 38, 64), RGB(36, 22, 42),
                                    RGB(122, 74, 92), 0, 0, 0};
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

static void scene_build(void)                   /* the still picture, once */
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
            if (b < 7 && (q & 255) > BAYER4[y & 3][x & 3] * 16 + 8) b++;
            bg_pset(x, y, (uint32_t)b);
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
    scene_ready = 1;
}

/* the lone pine: tiers of needles that lean with the wind, more at the top (sway: Q15, + = to the right) */
static void scene_pine(int32_t sway)
{
    const int32_t bx = 120, by = 150, h = 76;
    int32_t r;
    cv_rect(bx - 1, by - 10, 3, 11, SC_FG);     /* the trunk */
    for (r = 0; r < h - 6; r++) {               /* r: rows from the top */
        int32_t up = h - 6 - r, tier = r / 10, k = r % 10;   /* 7 tiers of 10 rows, each wider than the last */
        int32_t half = (5 + tier * 3) * (k + 3) / 13 + (int32_t)(sc_hash((uint32_t)r * 7u + 1u) & 1u);
        int32_t lean = sway * (up * up / 70) / 70 * 12 / 32768;   /* (the top moves 12 px at a full gust) */
        int32_t cx = bx + lean;
        if (r < 3) half = r / 2;                /* (the tip) */
        cv_rect(cx - half, by - 10 - (h - 6) + r, 2 * half + 1, 1, SC_FG);
        if (half > 2 && (sc_hash((uint32_t)r + 50u) & 3u) == 0u)   /* (needles: a pixel out on the side) */
            cv_pset(cx + ((r & 1) ? half + 1 : -half - 1), by - 10 - (h - 6) + r, SC_FG);
    }
}

static void scene_frame(uint32_t bpm, uint32_t running, uint32_t beat, const char *title)
{
    uint32_t dt = fm1_ms - scene_ms, i;
    int32_t sway;
    if (!scene_ready) scene_build();
    if (dt > 200u) dt = 200u;
    scene_ms = fm1_ms;
    scene_ph += dt * (bpm ? bpm : 120u) * 35791u;   /* one sway every two beats (2^32 / 120000 a ms per BPM) */
    if (running && beat != scene_beat_seen) scene_gust = beat % 4u == 0u ? 32767 : 20000;   /* (a gust on each beat) */
    scene_beat_seen = beat;
    scene_gust -= (int32_t)(((int64_t)scene_gust * (int32_t)dt) >> 9);   /* (it dies down in about half a second) */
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
    for (i = 0; i < 3u; i++) {                  /* birds going home, right to left, wings up and down */
        uint32_t t = fm1_ms / 40u + i * 97u;
        int32_t x = 260 - (int32_t)((t + i * 61u) % 320u), y = 34 + (int32_t)i * 14 + (int32_t)(sc_sin(t * 0x00800000u) * 3 / 32768);
        int32_t up = (fm1_ms / 180u + i) & 1u;
        cv_pset(x, y, SC_BIRD); cv_pset(x - 1, y - up, SC_BIRD); cv_pset(x + 1, y - up, SC_BIRD);
        cv_pset(x - 2, y - 1 + up, SC_BIRD); cv_pset(x + 2, y - 1 + up, SC_BIRD);
    }
    for (i = 0; i < 7u; i++) {                  /* motes in the last light, carried by the wind */
        uint32_t s = sc_hash(i + 900u), t = fm1_ms / 30u;
        int32_t x = (int32_t)((s % 240u + t * (2u + s % 3u) / 3u + (uint32_t)(sway > 0 ? sway : 0) / 2000u) % 260u) - 10;
        int32_t y = 90 + (int32_t)(s >> 8 & 63u) + (int32_t)(sc_sin(t * 0x01800000u + s) * 4 / 32768);
        if ((t + s) % 9u < 6u) cv_pset(x, y, SC_MOTE);   /* (they twinkle) */
    }
    scene_pine(sway);
    sc_branch(20, 140, 0x06000000u, 46, 7, 12345u, sway, SC_FG, 0);   /* the bare tree on the hill, its branches over the sky */
    sc_branch(20, 140, 0xF0000000u, 34, 6, 777u, sway, SC_FG, 0);
    if (title) {                                /* (at power-on: the name, low in the dark) */
        int32_t w = text_w(&FONT_L, title), x = 120 - w / 2;
        cv_text(x + 2, 196, &FONT_L, title, RGB(10, 5, 12));
        cv_text(x, 194, &FONT_L, title, SC_PAL[7]);
    }
    cv_blit(0, 0);
}
