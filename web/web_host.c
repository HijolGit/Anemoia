/* SPDX-License-Identifier: GPL-3.0-only */
/* Anemoia in a browser: a fake FM-1 for WebAssembly. platform.c includes this file instead of the hardware when
 * DINGHY_WEB is set (DINGHY_HOST too: the kits take their host paths). The app (firmware/src/dinghy.c) runs
 * unchanged on it: the page calls app_init once, then web_run(ms), which runs the main loop one pass a millisecond
 * (platform_poll counts the time and renders the audio as the ISR would, in blocks of 256 frames).
 *
 * Freestanding: no libc (libc.c brings memset, memcpy, memcmp). What the page reads and writes:
 *   web_fb()            the screen, 240 x 240 RGB565          web_leds(), web_glow()  the LEDs (bit id: 0..13
 *   web_audio()         the sound, a ring of int16 stereo                               buttons, 14..40 keys)
 *   web_audio_w()       frames written so far (the page reads behind it)
 *   web_keys(mask)      the keys held (bit k: key k, 0 = F3)  web_btn(id, down)       a button pressed / let go
 *   web_enc(id, n)      an encoder turned n detents           web_master(v)           the volume, 0..1023
 *   web_midi(st, d1, d2) a MIDI message in (USB) */
#include <stdint.h>

#ifndef APP_NAME
#define APP_NAME "DINGHY"
#endif
#ifndef APP_VER
#define APP_VER "web"
#endif
#define FS 44100u
#define HALF_FRAMES 256u
#define EXPORT(name) __attribute__((export_name(#name)))

#include "libc.c"

static volatile uint32_t fm1_ms;
#define HOST_NENC 7
static struct { uint32_t notes, buttons; } fm1_in;
static uint32_t host_edges, host_rel;
static uint32_t fm1_input_edges(uint32_t *released)
{
    uint32_t b = host_edges;
    host_edges = 0;
    *released = host_rel;
    host_rel = 0;
    return b;
}
static uint32_t fm1_input_note_edges(void) { return 0; }
static int32_t host_enc[HOST_NENC];
static int32_t fm1_enc_take(uint32_t e) { int32_t v = host_enc[e % HOST_NENC]; host_enc[e % HOST_NENC] = 0; return v; }
static uint64_t host_leds, host_glow;
static void fm1_irq_off(void) {}
static void fm1_irq_on(void) {}
static void fm1_led_key(uint32_t id, int on) { if (on) host_leds |= (uint64_t)1 << id; else host_leds &= ~((uint64_t)1 << id); }
static void fm1_led_key_glow(uint32_t id, int on) { if (on) host_glow |= (uint64_t)1 << id; else host_glow &= ~((uint64_t)1 << id); }

/* the screen: 240 x 240 RGB565 (gfx.c sends the bytes swapped, as the ST7789 wants them) */
static uint16_t fb[240 * 240];
static void lcd_sync(void) {}
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    for (j = y; j < y + h && j < 240u; j++)
        for (i = x; i < x + w && i < 240u; i++)
            fb[j * 240u + i] = c;
}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    uint32_t i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            if (x + i < 240u && y + j < 240u) {
                uint16_t c = px[j * w + i];
                fb[(y + j) * 240u + x + i] = (uint16_t)(c >> 8 | c << 8);
            }
}
#ifndef CV_MAX
#define CV_MAX (240u * 64u)
#endif
#include "gfx.c"

/* storage in memory; the page keeps the settings and the blobs (the projects) in the browser's localStorage:
 * web_store() / web_store_len() are them, one block; web_store_gen() counts the saves (the page copies after one) */
#include "store.h"
static struct { uint8_t set[SECTOR_MAX + 4], blob[NBLOB][SECTOR_MAX + 4], slot0[SECTOR_MAX + 4]; } host_st;   /* (slot 0: the
                                                 * autosave, a sector's worth kept) */
#define host_set host_st.set
#define host_blob host_st.blob
static uint8_t host_slot[NSLOT][SLOT_MAX + 4];
static uint32_t host_gen;
static int host_load(uint8_t *a, uint32_t max, void *p, uint32_t n)
{
    if (!a[0] || n > max || (uint32_t)(a[1] | a[2] << 8 | a[3] << 16) != n) return -1;
    memcpy(p, a + 4, n);
    return 0;
}
static int host_save(uint8_t *a, uint32_t max, const void *p, uint32_t n)
{
    if (n > max) return -1;
    a[0] = 1; a[1] = (uint8_t)n; a[2] = (uint8_t)(n >> 8); a[3] = (uint8_t)(n >> 16);
    memcpy(a + 4, p, n);
    host_gen++;
    return 0;
}
static int settings_load(void *p, uint32_t n) { return host_load(host_set, SECTOR_MAX, p, n); }
static int settings_save(const void *p, uint32_t n) { return host_save(host_set, SECTOR_MAX, p, n); }
static int blob_load(uint32_t i, void *p, uint32_t n) { return i < NBLOB ? host_load(host_blob[i], SECTOR_MAX, p, n) : -1; }
static int blob_save(uint32_t i, const void *p, uint32_t n) { return i < NBLOB ? host_save(host_blob[i], SECTOR_MAX, p, n) : -1; }
static int slot_load(uint32_t i, void *p, uint32_t n) { return !i ? host_load(host_st.slot0, SECTOR_MAX, p, n) : i < NSLOT ? host_load(host_slot[i], SLOT_MAX, p, n) : -1; }
static int slot_save(uint32_t i, const void *p, uint32_t n) { return !i ? host_save(host_st.slot0, SECTOR_MAX, p, n) : i < NSLOT ? host_save(host_slot[i], SLOT_MAX, p, n) : -1; }

static uint8_t mq[64][3];
static uint32_t mq_w, mq_r;
static int midi_get(uint8_t *st, uint8_t *d1, uint8_t *d2)
{
    if (mq_r == mq_w) return 0;
    *st = mq[mq_r % 64u][0]; *d1 = mq[mq_r % 64u][1]; *d2 = mq[mq_r % 64u][2];
    mq_r++;
    return 1;
}
static void midi_send(uint32_t st, uint32_t d1, uint32_t d2) { (void)st; (void)d1; (void)d2; }

static void app_audio(int32_t *out, uint32_t n);
static void app_main(void);
static void app_init(void);
static void app_step(void);

/* the sound: a ring the page reads behind (8 blocks: ~46 ms) */
#define RING_FRAMES 8192u
static int16_t ring[RING_FRAMES * 2u];
static uint32_t ring_w, master = 1023;

static void platform_poll(void)                 /* one call = one millisecond */
{
    static uint32_t owed;
    static int32_t blk[2u * HALF_FRAMES];
    fm1_ms++;
    owed += FS;
    while (owed >= 1000u * HALF_FRAMES) {
        uint32_t i;
        owed -= 1000u * HALF_FRAMES;
        memset(blk, 0, sizeof blk);
        app_audio(blk, HALF_FRAMES);
        for (i = 0; i < HALF_FRAMES; i++) {
            int32_t l = (blk[2u * i] * (int32_t)master) >> 10, r = (blk[2u * i + 1u] * (int32_t)master) >> 10;
            uint32_t w = (ring_w + i) % RING_FRAMES;
            ring[2u * w] = (int16_t)(l > 32767 ? 32767 : l < -32767 ? -32767 : l);
            ring[2u * w + 1u] = (int16_t)(r > 32767 ? 32767 : r < -32767 ? -32767 : r);
        }
        ring_w += HALF_FRAMES;
    }
}

/* ---- what the page calls */
EXPORT(web_init) void web_init(void) { app_init(); }
EXPORT(web_store) uint8_t *web_store(void) { return (uint8_t *)&host_st; }
EXPORT(web_store_len) uint32_t web_store_len(void) { return sizeof host_st; }
EXPORT(web_store_gen) uint32_t web_store_gen(void) { return host_gen; }
static uint32_t web_held, web_tap;              /* keys held; keys pressed since the app last looked (a quick tap
                                                 * between two passes still counts: down for one pass) */
EXPORT(web_run) void web_run(uint32_t ms)
{
    while (ms--) {
        app_step();
        if (web_tap) { web_tap = 0; fm1_in.notes = web_held; }
    }
}
EXPORT(web_fb) uint16_t *web_fb(void) { return fb; }
EXPORT(web_audio) int16_t *web_audio(void) { return ring; }
EXPORT(web_audio_frames) uint32_t web_audio_frames(void) { return RING_FRAMES; }
EXPORT(web_audio_w) uint32_t web_audio_w(void) { return ring_w; }
EXPORT(web_leds) uint32_t web_leds(void) { return (uint32_t)host_leds; }
EXPORT(web_leds_hi) uint32_t web_leds_hi(void) { return (uint32_t)(host_leds >> 32); }
EXPORT(web_glow) uint32_t web_glow(void) { return (uint32_t)host_glow; }
EXPORT(web_glow_hi) uint32_t web_glow_hi(void) { return (uint32_t)(host_glow >> 32); }
EXPORT(web_ms) uint32_t web_ms(void) { return fm1_ms; }
EXPORT(web_keys) void web_keys(uint32_t mask) { web_tap |= mask & ~web_held; web_held = mask; fm1_in.notes = web_held | web_tap; }
EXPORT(web_btn) void web_btn(uint32_t id, uint32_t down)
{
    if (id > 13u) return;
    if (down) { host_edges |= 1u << id; fm1_in.buttons |= 1u << id; }
    else { host_rel |= 1u << id; fm1_in.buttons &= ~(1u << id); }
}
EXPORT(web_enc) void web_enc(uint32_t id, int32_t n) { if (id < (uint32_t)HOST_NENC) host_enc[id] += n; }
EXPORT(web_master) void web_master(uint32_t v) { master = v > 1023u ? 1023u : v; }
EXPORT(web_midi) void web_midi(uint32_t st, uint32_t d1, uint32_t d2)
{
#ifdef MIDI_RT_HOOK
    if (st >= 0xF8u) { MIDI_RT_HOOK(st); return; }
#endif
    mq[mq_w % 64u][0] = (uint8_t)st; mq[mq_w % 64u][1] = (uint8_t)d1; mq[mq_w % 64u][2] = (uint8_t)d2;
    mq_w++;
}
