# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
"""The emulator gate's worst case (tools/emulator_check.sh, 5): fm1-live's scripted keys (FM1_BENCH_KEYS) for one
piece played for MS ms with everything new at its costliest:

  the master: high-pass and low-pass both on, resonance 100, drive 100
  the textures: the pad's Air, the bass's Drive, Cutoff and Grain, the drums' Crush, all full (the bells' Stutter
  is the eras' Glitch, not new: it stays at the recipe's)
  the era's cuts at 100 (Colour's third knob)
  LIVE: wash 100, the DJ filter swept the whole time, and in turn: a 1/16 repeat, a 1/4 repeat (the tape borrowed),
  the tape stop to standstill and back

and the Setup page for its last seconds (its foot shows the audio load and the frame rate).
Knob steps are sent one at a time, 160 ms apart, so the panel's acceleration never multiplies them.

    python3 tools/emu_worst.py PIECE MS > keys.txt
"""
import sys

piece, ms = int(sys.argv[1]), int(sys.argv[2])
ev = []
t = 2500


def at(dt, s):
    global t
    t += dt
    ev.append("%d:%s" % (t, s))


def tap(b):
    at(250, b)
    at(170, b + "^")


def steps(enc, n, gap=40):
    """n single detents (n < 0: down), gap ms apart: exact for small runs, then the panel accelerates, which only
    reaches the end sooner (every value here is clamped)"""
    for _ in range(abs(n)):
        at(gap, "%s:%+d" % (enc, 1 if n > 0 else -1))


for _ in range(piece):
    at(300, "e6:+1")
t += 600
# the master (FX twice): HP a little, LP down, resonance and drive full
tap("FX"); tap("FX")
steps("e2", 6, 160)
steps("e3", -40, 160)
at(300, "e4:+100"); at(300, "e5:+100")
# the textures: pad (ENV twice) Air; bass (LFO twice) Drive, Cutoff down, Grain; drums
# (SEQ twice) Crush
tap("ENV"); tap("ENV"); at(300, "e4:+100")
# (the bells' Stutter is not new: it is the Glitch the eras already had, moved to this page. It stays at the recipe's)
tap("LFO"); tap("LFO"); at(300, "e2:+100"); steps("e3", -30, 160); at(300, "e5:+100")
tap("SEQ"); tap("SEQ"); at(300, "e5:+100")
# the era's cuts (SEL: Colour, the third knob)
tap("SEL"); at(300, "e4:+100")
# LIVE (FX three times): wash full; then until the end, the DJ filter swept, and repeat / stop in turn
tap("FX"); tap("FX"); tap("FX")
at(300, "e4:+100")
end = 2500 + ms - 6000
cycle = 0
while t < end:
    k = cycle % 4
    if k == 0:
        steps("e2", 3, 160)          # repeat 1/16 (the cut buffer)
    elif k == 1:
        steps("e2", -2, 160)         # repeat 1/4 (the tape)
    elif k == 2:
        steps("e2", -1, 160)         # off; the tape stop to standstill
        at(200, "e3:+100")
    else:
        at(200, "e3:-100")           # running again
    for i in range(60):              # ~10 s: the DJ filter swept, a step at a time
        if t >= end:
            break
        steps("e5", -1 if (i // 15) % 2 == 0 else 1, 160)
    cycle += 1
if t < end + 2000:
    t = end + 2000
tap("GLO")
print(",".join(ev))
