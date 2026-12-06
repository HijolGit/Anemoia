#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Anemoia: every step starts on its own sample. The app runs on the host with ANM_TRACE=1 at 120 BPM: each note's
# frame, from the first one, must sit on the clock's 16th-note grid (~5512 frames at 44.1 kHz) within 1 frame. Before the
# block was rendered in pieces, steps landed at the block's start: up to 255 frames (5.8 ms) early.
import os, subprocess, sys
exe = sys.argv[1] if len(sys.argv) > 1 else "build/host/dinghy"
script = "build/host/timing.txt"
open(script, "w").write("100 btn 12\n6100 btn 12\n6500 end\n")
out = subprocess.run([exe, "build/host/timing", script], env=dict(os.environ, ANM_TRACE="1"),
                     capture_output=True, text=True, check=True).stdout
frames = [int(l.split()[2]) for l in out.splitlines() if l.startswith("NOTE")]
if len(frames) < 20:
    print("FAIL: only", len(frames), "notes"); sys.exit(1)
nominal = 44100 * 60 / 120 / 4
span = frames[-1] - frames[0]
step = span / round(span / nominal)             # the clock's own 16th (its quarter is a whole number of 16-frame
                                                # control steps: 22032 frames at "120", i.e. 120.1 BPM)
worst = max(abs((f - frames[0]) - round((f - frames[0]) / step) * step) for f in frames)
print(f"timing: {len(frames)} notes over 6 s, 16th = {step:.2f} frames, worst {worst:.1f} frames off the 16th grid", "ok" if worst <= 1 else "FAIL")
sys.exit(0 if worst <= 1 else 1)
