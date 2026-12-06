#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Anemoia's logo, pixel art (32 x 32): the dusk dithered behind a cliff and its lone pine. Writes assets/logo.svg and
# assets/logo.png (256 x 256).  python3 tools/make_logo.py
from PIL import Image
SKY = [(91, 74, 120), (117, 92, 140), (147, 112, 160), (176, 136, 170), (204, 159, 176), (227, 182, 182), (242, 203, 187), (251, 224, 198)]
CLIFF, FG, RIM, FAR = (36, 22, 42), (22, 12, 26), (122, 74, 92), (112, 80, 112)
B = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
N = 32
px = [[None] * N for _ in range(N)]
for y in range(N):
    for x in range(N):
        v = y * 255 / 22 + max(0, 40 - ((x - 16) ** 2 / 4 + (y - 21) ** 2 * 2)) * 1.2
        q = min(255, int(v)) * 7
        b = q >> 8
        if b < 7 and (q & 255) > B[y & 3][x & 3] * 16 + 8: b += 1
        px[y][x] = SKY[b]
for x in range(N):                              # the far ridge, the cliff with its rim, the face on the right
    for y in range(23 + (x % 5 == 0), N): px[y][x] = FAR
    top = 21 if 6 <= x <= 22 else (17 + x * 4 // 6 if x < 6 else 21 + (x - 22) ** 2 if x <= 26 else N)
    for y in range(top, N): px[y][x] = CLIFF
    if 7 <= x <= 21: px[top][x] = RIM
for r, w in enumerate([0, 1, 1, 2, 1, 2, 3, 2, 3, 4, 3, 4, 5]):   # the pine, rows from its tip
    for x in range(16 - w, 17 + w): px[7 + r][x] = FG
px[20][16] = FG
img = Image.new("RGB", (N, N))
for y in range(N):
    for x in range(N): img.putpixel((x, y), px[y][x])
img.resize((256, 256), Image.NEAREST).save("assets/logo.png")
rects = "".join(f'<rect x="{x}" y="{y}" width="1" height="1" fill="#{px[y][x][0]:02x}{px[y][x][1]:02x}{px[y][x][2]:02x}"/>' for y in range(N) for x in range(N))
open("assets/logo.svg", "w").write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {N} {N}" shape-rendering="crispEdges">{rects}</svg>\n')
print("assets/logo.svg, assets/logo.png")
