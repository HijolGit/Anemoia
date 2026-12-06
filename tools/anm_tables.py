#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Anemoia: writes firmware/src/anm_tables.h (the chip has no float: these are computed here).
#   python3 tools/anm_tables.py
import math

FS, CHUNK = 44100.0, 16
out = ["/* SPDX-License-Identifier: GPL-3.0-only */",
       "/* Anemoia: constant tables, computed on a computer (tools/anm_tables.py) and written here as numbers: the chip has no",
       " * float. */",
       "#pragma once\n#include <stdint.h>\n"]

g = []
for i in range(256):                            # cutoff index 0..255: 20 Hz .. 20 kHz, 10 octaves, capped at 0.45 fs
    fc = min(20.0 * 2 ** (i * 10.0 / 255), 0.45 * FS)
    g.append(int(round(math.tan(math.pi * fc / FS) * 65536)))
out.append("/* the filter's cutoff: index 0..255 = 20 Hz .. 19.8 kHz (10 octaves, ~2.1 steps a semitone); g = tan(pi fc / fs), Q16 */")
out.append("static const uint32_t ANM_SVF_G[256] = {")
out += ["    " + ", ".join(f"{v}u" for v in g[i:i + 8]) + "," for i in range(0, 256, 8)]
out.append("};\n")

c = []
for i in range(128):                            # envelope time index 0..127: 1 ms .. 8 s, to ~1 % of the way
    tau = 0.001 * 8000 ** (i / 127.0) / 4.6
    c.append(max(1, int(round((1 - math.exp(-CHUNK / (tau * FS))) * 65536))))
out.append("/* envelope times: index 0..127 = 1 ms .. 8 s (to ~1 %); the step per 16-frame chunk, Q16 */")
out.append("static const uint32_t ANM_ENV_C[128] = {")
out += ["    " + ", ".join(f"{v}u" for v in c[i:i + 8]) + "," for i in range(0, 128, 8)]
out.append("};")

hz = [int(round(min(20.0 * 2 ** (2 * i * 10.0 / 255), 0.45 * FS))) for i in range(128)]
out.append("\n/* what the screen shows: the cutoff knob (0..127, index 2 x knob) in Hz; an envelope time index in ms */")
out.append("static const uint16_t ANM_CUT_HZ[128] = {")
out += ["    " + ", ".join(f"{v}" for v in hz[i:i + 16]) + "," for i in range(0, 128, 16)]
out.append("};")
ms = [int(round(1000 * 0.001 * 8000 ** (i / 127.0))) for i in range(128)]
out.append("static const uint16_t ANM_ENV_MS[128] = {")
out += ["    " + ", ".join(f"{v}" for v in ms[i:i + 16]) + "," for i in range(0, 128, 16)]
out.append("};")
pts = []
for j in range(49):                             # a dial: 270 degrees from down-left (225) clockwise to down-right (-45)
    a = math.radians(225 - 270 * j / 48)
    pts.append((int(round(math.cos(a) * 256)), int(round(-math.sin(a) * 256))))
out.append("\n/* a dial's arc: 49 points from down-left, clockwise, 270 degrees; x, y (screen: y down) times 256 */")
out.append("static const int16_t ANM_DIAL[49][2] = {")
out += ["    " + ", ".join(f"{{{x}, {y}}}" for x, y in pts[i:i + 7]) + "," for i in range(0, 49, 7)]
out.append("};")

open("firmware/src/anm_tables.h", "w").write("\n".join(out) + "\n")
print("firmware/src/anm_tables.h written")
