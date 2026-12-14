# SPDX-License-Identifier: GPL-3.0-only
"""Anemoia: the three lake scenes (CITY, DOOR, DOCK) for the FM-1, from their drawings (dock.py, city_lake.py,
door_lake.py, the concept art approved in chat).

A scene's still picture is two parts on the FM-1:
  the base   sky, sun, lake, the sun's road, the field: worked out by the firmware itself, pixel for pixel as here
             (integers only: these functions are what anm_scene_lake.h does)
  the rest   everything drawn on it (the dock, the city, the door, the poles...): kept as runs, row by row, of the
             pixels where the drawing differs from the base (anm_scene_lake_data.h)
The moving things (clouds, lamps, windows, smoke, the swing...) are drawn each frame by the firmware; their places come
from here too.

    python3 tools/scenes/gen_lake_scenes.py   -> firmware/src/anm_scene_lake_data.h (and previews in /tmp)
"""
import os, sys, math
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from common import W, H, B4, h32, BG, dith   # noqa: E402

OUT = os.path.join(HERE, '..', '..', 'firmware', 'src', 'anm_scene_lake_data.h')


# ---- the bases (the firmware's own, integer for integer)
def base_ct(hor, sr, lakediv, road):
    """CAT's sky and lake (its palette), its striped sun on the horizon; road: the sun's road drawn still (DOCK)"""
    b = np.zeros((H, W), np.uint8)
    cx = 120
    for y in range(H):
        for x in range(W):
            if y < hor:
                dx = x - cx; dy = y - hor; v = y * 255 // hor; d2 = dx * dx // 3 + dy * dy
                if d2 < 16000: v += (16000 - d2) * 50 // 16000
                v = max(0, min(255, v)); q = v * 6; c = q >> 8
                if c < 6 and (q & 255) > B4[(y >> 1) & 3][(x >> 1) & 3] * 16 + 8: c += 1
            else:
                v = (y - hor) * 255 // lakediv
                c = 11 if v + B4[(y >> 1) & 3][(x >> 1) & 3] * 8 < 160 else 10
                if (h32(y * 9 + x // 13) & 15) == 0 and (y - hor) % 3 == 1: c = 4
            b[y, x] = c
    o1, o2 = (sr - 6) ** 2, (sr - 22 if sr > 60 else sr - 20) ** 2
    for y in range(-sr, 0):
        for x in range(-sr, sr + 1):
            d2 = x * x + y * y; band = y > -22 and ((-y) % 9) < (22 + y) // 6
            if d2 > sr * sr or band: continue
            if 0 <= cx + x < W: b[hor + y, cx + x] = 9 if d2 > o1 else (8 if d2 > o2 or y > -12 else 7)
    if road:
        for y in range(hor + 1, H, 2):
            w = (sr * 90 - (y - hor) * 25) // 100 if sr * 90 - (y - hor) * 25 >= 0 else -1
            for x in range(cx - w, cx + w):
                if 0 <= x < W and h32(x // 3 + y * 57) % 4 == 0: b[y, x] = 9 if y < hor + 30 else 4
    return b


DOOR_HOR, DOOR_LAKEY = 150, 136
def door_top(x):
    return DOOR_HOR - int(4 * math.sin(x * 0.02 + 1) + 3 * math.sin(x * 0.05))
DOOR_TOP = [door_top(x) for x in range(W)]


def base_door():
    b = np.zeros((H, W), np.uint8)
    hor, ly = DOOR_HOR, DOOR_LAKEY
    for y in range(hor):
        for x in range(W):
            dx = x - 90; d2 = dx * dx // 3 + (y - hor) ** 2
            v = min(256, (hor - y) * 256 * 115 // (hor * 100)) - max(0, 5000 - d2) * 256 * 35 // 500000
            q = max(0, v) * 4; c = q >> 8
            if c < 4 and (q & 255) * 16 > B4[(y >> 1) & 3][(x >> 1) & 3] * 256 + 128: c += 1
            b[y, x] = 4 - c
    for y in range(-30, 0):                    # the same sun, on the far water
        for x in range(-30, 31):
            d2 = x * x + y * y; band = y > -11 and ((-y) % 5) < (11 + y) // 3
            if d2 > 30 * 30 or band: continue
            b[ly + y, 90 + x] = 15 if d2 < 22 * 22 and y < -6 else (5 if d2 < 27 * 27 else 4)
    for y in range(ly, hor + 8):
        for x in range(W):
            c = 1 if B4[(y >> 1) & 3][(x >> 1) & 3] * 8 + (y - ly) * 14 < 120 else 0
            if (h32(y * 9 + x // 11) & 7) == 0 and (y - ly) % 2 == 1: c = 3
            b[y, x] = c
    for y in range(ly + 1, hor + 8, 2):
        w = (260 - (y - ly) * 8) // 10
        for x in range(90 - w, 90 + w):
            if h32(x // 3 + y * 57) % 3 == 0: b[y, x] = 4 if (y - ly) < 6 else 3
    b[hor:, :] = 10
    for x in range(W):
        for y in range(DOOR_TOP[x], H):
            v = min(256, 13 + (y - hor) * 256 // 80) if y >= hor else 13 + (y - hor) * 256 // 80
            q = max(0, v) * 3; c = q >> 8
            if c < 3 and (q & 255) * 16 > B4[(y >> 1) & 3][(x >> 1) & 3] * 256 + 128: c += 1
            b[y, x] = 7 + c
    for (x, y, c) in tufts(): b[y, x] = c
    return b


def tufts():
    """tufts of grass, near: (x, y, colour)"""
    hor = DOOR_HOR
    for k in range(260):
        r = h32(k * 97 + 3); x = r % W; y = hor + 12 + (r >> 8) % (H - hor - 12)
        hgt = 2 + (y - hor) // 18
        for i in range(hgt):
            xx = x + ((r >> 20) & 1) * (i // 2)
            if 0 <= xx < W and 0 <= y - i < H: yield (xx, y - i, 7 if (r >> 22) & 1 else 8)


# ---- the drawings, on their bases
def part(path, start, end):
    src = open(os.path.join(HERE, path)).read()
    a = src.index(start); b = src.index(end, a)
    return src[a:b]


def build(name):
    g = {'W': W, 'H': H, 'B4': B4, 'h32': h32, 'BG': BG, 'dith': dith, 'math': math, 'np': np}
    if name == 'DOCK':
        base = base_ct(128, 62, 70, 1)
        g.update(dict(HOR=128, CX=120, SR=62, SUN=7, SUN2=8, SUN3=9, LAKE=10, LAKE2=11, DARK=12, WOOD=13, DARK2=14, RIM=15))
        bg = BG(); bg.b = base.copy(); g['bg'] = bg
        exec("for x in range(W): bg.v(x,HOR-1-int(1+math.sin(x*0.09)),HOR+1,LAKE)", g)   # the far shore
        exec(part('dock.py', '# the dock: a boardwalk', 'static=bg.b.copy()'), g)
    elif name == 'CITY':
        base = base_ct(150, 58, 60, 0)
        g.update(dict(HOR=150, CX=120, SR=58, SUN=7, SUN2=8, SUN3=9, LAKE=10, LAKE2=11, DARK=12, MAUVE=13, DARK2=14, RIM=15))
        bg = BG(); bg.b = base.copy(); g['bg'] = bg
        exec(part('city_lake.py', '# the far shore: the city', 'static=bg.b.copy()'), g)
    else:
        base = base_door()
        g.update(dict(HOR=DOOR_HOR, LAKEY=DOOR_LAKEY))
        bg = BG(); bg.b = base.copy(); g['bg'] = bg
        exec("for x in range(W): bg.p(x,LAKEY,0)\n" + part('door_lake.py', 'for k,(lx,hh) in enumerate(', '# clouds: big soft'), g)
        exec("for x in range(W):\n    top=HOR-int(4*math.sin(x*0.02+1)+3*math.sin(x*0.05))\n"
             "    if abs(x-90)<70 and h32(x)%3: bg.p(x,top,4)", g)   # the crest's rim, lit
        for (x, y, c) in tufts(): bg.b[y, x] = c   # (the tufts over the rim, as drawn)
        exec(part('door_lake.py', '# power line', 'static=bg.b.copy()'), g)
    return base, bg.b.copy(), g


def runs(base, img):
    """the rows' runs: per row, (skip, colour | (len-1) << 4) pairs, len 16+ as (skip, colour | 0xF0, len); 0xFF ends a
    row"""
    out = []
    for y in range(H):
        x = 0; cur = 0
        while x < W:
            if img[y, x] == base[y, x]: x += 1; continue
            c = img[y, x]; n = 1
            while x + n < W and img[y, x + n] == c and img[y, x + n] != base[y, x + n] and n < 255: n += 1
            out += [x - cur]
            if n <= 15: out += [c | (n - 1) << 4]
            else: out += [c | 0xF0, n]
            x += n; cur = x
        out += [0xFF]
    return out


def emit():
    lines = ['/* SPDX-License-Identifier: GPL-3.0-only */',
             '/* Anemoia: the lake scenes\' still pictures, what is drawn on their bases (made by',
             ' * tools/scenes/gen_lake_scenes.py from the drawings: do not edit). Per row: (skip, colour | (len - 1) << 4)',
             ' * pairs, len 16 and more as (skip, colour | 0xF0, len); 0xFF ends the row */',
             '#pragma once', '']
    info = {}
    for name in ('CITY', 'DOOR', 'DOCK'):
        base, img, g = build(name)
        r = runs(base, img)
        assert max(r) <= 255
        lines.append('static const uint8_t LK_%s_RUNS[%d] = {' % (name, len(r)))
        for i in range(0, len(r), 24): lines.append('    ' + ', '.join(str(v) for v in r[i:i + 24]) + ',')
        lines.append('};')
        info[name] = (len(r), g, img)
        print(name, len(r), 'bytes')
        from PIL import Image
        pal = {'CITY': CT_PAL, 'DOCK': CT_PAL, 'DOOR': DOOR_PAL}[name]
        Image.fromarray(np.array(pal, np.uint8)[img]).resize((480, 480), Image.NEAREST).save('/tmp/lk_%s.png' % name)
    g = info['DOOR'][1]
    lines.append('static const int8_t LK_DOOR_TOP[%d] = {' % W)
    for i in range(0, W, 30): lines.append('    ' + ', '.join(str(DOOR_TOP[x] - DOOR_HOR) for x in range(i, i + 30)) + ',')
    lines.append('};')
    g = info['DOCK'][1]
    L = g['LSCR']
    lines.append('/* DOCK\'s lamps, far ones first: x, the light\'s y, where it meets the water, its glow\'s radius, its line on'
                 ' the water\'s length, width */')
    lines.append('static const uint8_t LK_DOCK_LAMP[%d][6] = {' % len(L))
    F, E = g['F'], g['E']
    for (x, yt, yb, zz, base) in L:
        ywat = int(g['HOR'] + E * F / zz) + 1
        lines.append('    {%d, %d, %d, %d, %d, %d},' % (x, yt, min(239, ywat), int(0.22 * F / zz) + 1, int(16 * min(1, 2 / zz)) + 4,
                                                    max(1, int(0.06 * F / zz)) + 1))
    lines.append('};')
    xc = g['xc']; sx = g['sx']
    bx = int(sx(1.7, xc(1.7) + g['WD'] + 0.42)); by = int(g['HOR'] + E * F / 1.7)
    rx0 = int(sx(1.62, xc(1.62) + g['WD'])); ry0 = int(g['HOR'] + (E - g['DH'] - g['RAIL']) * F / 1.62)
    lines.append('#define LK_BOAT_X %d\n#define LK_BOAT_Y %d\n#define LK_ROPE_X %d\n#define LK_ROPE_Y %d' % (bx, by, rx0, ry0))
    g = info['CITY'][1]
    WIN = g['WIN']
    lines.append('static const uint8_t LK_CITY_WIN[%d][2] = {' % len(WIN))
    for i in range(0, len(WIN), 12): lines.append('    ' + ', '.join('{%d, %d}' % w for w in WIN[i:i + 12]) + ',')
    lines.append('};')
    open(OUT, 'w').write('\n'.join(lines) + '\n')
    print('->', os.path.normpath(OUT), sum(v[0] for v in info.values()), 'bytes of runs')


CT_PAL = [(91, 74, 120), (117, 92, 140), (147, 112, 160), (176, 136, 170), (204, 159, 176), (227, 182, 182), (242, 203, 187),
          (255, 238, 204), (255, 198, 152), (238, 142, 140), (62, 46, 84), (108, 80, 122), (18, 10, 20), (98, 76, 92), (40, 24, 28),
          (255, 202, 140)]
DOOR_PAL = [(108, 92, 150), (160, 110, 160), (214, 132, 150), (246, 166, 138), (255, 206, 150), (255, 214, 190), (196, 140, 170),
            (150, 150, 92), (116, 120, 78), (86, 92, 70), (60, 64, 62), (236, 206, 214), (196, 160, 176), (34, 30, 70), (42, 28, 54),
            (255, 236, 170)]

if __name__ == '__main__':
    emit()
