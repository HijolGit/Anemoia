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
if worst > 1: sys.exit(1)

# the swing at its most (KNOB 2 on the home screen, all the way): every second 16th half a step late, on its sample
script2 = "build/host/timing_swing.txt"
open(script2, "w").write("100 btn 8\n150 enc 3 64\n200 btn 12\n6200 btn 12\n6500 end\n")
out = subprocess.run([exe, "build/host/timing_swing", script2], env=dict(os.environ, ANM_TRACE="1"),
                     capture_output=True, text=True, check=True).stdout
fr2 = [int(l.split()[2]) for l in out.splitlines() if l.startswith("NOTE")]
f0 = fr2[0]
fracs = sorted({round(((f - f0) / step) % 1, 3) for f in fr2})
bad = [x for x in fracs if min(abs(x), abs(x - 0.5), abs(x - 1)) * step > 1]
odd = sum(1 for f in fr2 if abs(((f - f0) / step) % 1 - 0.5) * step <= 1)
print(f"swing: {len(fr2)} notes, {odd} half a step late, the rest on the grid", "ok" if not bad and odd else "FAIL")
sys.exit(0 if not bad and odd else 1)
