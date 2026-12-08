#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A project from a backup (the download page's BACKUP TO A FILE, *.anemoia) as the one a new FM-1 finds in slot 1.

    python3 tools/default_project.py backup-2026-12-08.anemoia [N]    # N: the project, 1..8 (1)
    python3 tools/default_project.py --none                          # no project for new users

Writes firmware/src/anm_default.h: the project's bytes as the store keeps them (after its header). At power-on, an
FM-1 that has never run Anemoia (no settings of ours) with slot 1 empty gets it saved there, once."""
import base64, json, struct, sys, zlib
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "firmware/src/anm_default.h"
MAGIC = 0x414E4D41          # STORE_MAGIC, "ANMA" (store.h)
BLOBS_AT = {0: 0x9E000, 1: 0xF4000}   # by board: FM-1, SMK-37 (store.h)


def write(data, note):
    body = ",".join(str(b) for b in data)
    OUT.write_text("/* SPDX-License-Identifier: GPL-3.0-only */\n"
                   "/* The project a new FM-1 finds in slot 1 (tools/default_project.py: " + note + "). */\n"
                   f"#define ANM_DEFAULT_N {len(data)}u\n"
                   f"static const uint8_t ANM_DEFAULT[{max(len(data), 1)}] = {{{body or '0'}}};\n")
    print(f"{OUT.name}: {len(data)} bytes ({note})")


def main():
    if sys.argv[1:] == ["--none"]:
        return write(b"", "none")
    path, n = sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 1
    if not 1 <= n <= 8:
        sys.exit("the project: 1 to 8")
    j = json.loads(Path(path).read_text())
    if j.get("format") != "anemoia-backup":
        sys.exit(f"{path}: not an Anemoia backup")
    at = BLOBS_AT[j.get("board", 0)]
    reg = next((r for r in j["regions"] if r["at"] == at), None)
    if not reg:
        sys.exit(f"{path}: no projects in it")
    sec = base64.b64decode(reg["data"])[(n - 1) * 4096:n * 4096]
    magic, size, crc = struct.unpack_from("<III", sec)
    if magic != MAGIC or size > 4096 - 12:
        sys.exit(f"{path}: project {n} is empty")
    data = sec[12:12 + size]
    if zlib.crc32(data) & 0xFFFFFFFF != crc:
        sys.exit(f"{path}: project {n} is damaged (its CRC)")
    write(data, f"project {n} of {Path(path).name}, version {data[0]}")


main()
