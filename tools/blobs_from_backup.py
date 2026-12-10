#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The 8 projects of a backup (*.anemoia) as the host simulator's ANM_BLOBS file: python3 tools/blobs_from_backup.py in out"""
import base64, json, struct, sys, zlib
j = json.load(open(sys.argv[1]))
reg = next(r for r in j["regions"] if r["sectors"] == 8)
data = base64.b64decode(reg["data"])
out = b""
for i in range(8):
    sec = data[i * 4096:(i + 1) * 4096]
    magic, n, crc = struct.unpack_from("<III", sec)
    ok = magic == 0x414E4D41 and n <= 4084 and zlib.crc32(sec[12:12 + n]) & 0xFFFFFFFF == crc
    out += struct.pack("<I", n if ok else 0) + (sec[12:12 + n] if ok else b"")
    print(i + 1, n if ok else "empty")
open(sys.argv[2], "wb").write(out)
