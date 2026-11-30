# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
"""The emulator gate's worst case (tools/emulator_check.sh, 5): fm1-live's scripted keys (FM1_BENCH_KEYS) for one
piece played for MS ms with everything new at its costliest:

  the master: high-pass and low-pass both on, resonance 100, drive 100
  the textures: the pad's Air, the bass's Drive, Cutoff and Grain, the drums' Crush, all full (the bells' Stutter
  is the eras' Glitch, not new: it stays at the recipe's)
  the era's cuts at 100 (Colour's third knob)
  LIVE: wash 100, the DJ filter swept the whole time, and its keys held in turn (v2.1): every repeat, the stops, every
  variation, a few seconds each

  (v2.2) the general EQ: all four bands at their top (+12 dB; v2.4: +15, the protection on)
  (v2.3) the bells' Piano voice (its strings cost more than the bells), the drum EQ's four bands at their top (v2.4:
  +15, the drums' sends through it too), and on
  LIVE's keys Slow held over each other key in turn (its own tape and its cubic reading, over a repeat)

and the Setup page for its last seconds (its foot shows the audio load and the frame rate).
With "vis": instead of LIVE's keys, the Master's Repeat held at 1/8 from its knob and the Visuals page (GLO twice)
for the rest of the run, at its costliest (Speed, Complexity, Zoom and Reactivity at 100): the screen's worst with the
audio's. (v2.3) ALGORITHM turned every 8 s there: every scene in turn, the 3D ones with them.
Knob steps are sent one at a time, 160 ms apart, so the panel's acceleration never multiplies them.

    python3 tools/emu_worst.py PIECE MS [vis] > keys.txt
"""
import sys

piece, ms = int(sys.argv[1]), int(sys.argv[2])
vis = len(sys.argv) > 3 and sys.argv[3] == "vis"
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
# the master (FX twice; v2.2's knobs: Stop, Repeat, Res, Drive): Stop a little (until v2.4.2 the tape slowed the whole
# run; v2.4.3: the garden itself slowed, its clock and pitch, and the tape is the Slow keys' below), Repeat at 0,
# resonance and drive full (the high-pass and low-pass: the DJ filter's, below)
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
# (v2.3) the drum EQ (SEQ a third time): every band at its top (v2.4: +15 dB, on the sends too); the bells' Piano (ARP, its fourth knob, one step)
tap("SEQ")
for e in ("e2", "e3", "e4", "e5"):
    at(300, e + ":+100")
tap("ARP"); at(300, "e5:+1")
# the era's cuts (SEL: Colour, the third knob)
tap("SEL"); at(300, "e4:+100")
# (v2.2) the EQ (HOME three times): every band at its top (v2.4: +15 dB)
tap("HOME"); tap("HOME"); tap("HOME")
for e in ("e2", "e3", "e4", "e5"):
    at(300, e + ":+100")
# LIVE (FX three times): wash full; then until the end, the DJ filter swept, and repeat / stop in turn
tap("FX"); tap("FX"); tap("FX")
at(300, "e4:+100")
end = 2500 + ms - 6000
if vis:
    # the Master's Repeat at 1/8, held from the knob; then Visuals at its costliest until the end
    tap("FX"); tap("FX"); at(300, "e3:+2")
    tap("GLO"); tap("GLO")
    for e in ("e2", "e3", "e4", "e5"):
        at(300, e + ":+100")
    while t < end:                       # (v2.3) every scene in turn: ALGORITHM, every 8 s
        at(8000, "e1:+1")
    print(",".join(ev))
    sys.exit(0)
# (v2.1) LIVE is played on the keys, held: each in turn for a few seconds, the DJ filter swept meanwhile
KEYS = ["F3", "A3", "D4", "A#3", "G3", "C4", "F#3", "C#4", "E4", "D#4", "B3", "G#3"]
cycle = 0
while t < end:
    k = KEYS[cycle % len(KEYS)]
    slow = k not in ("D4", "E4") and cycle % 2 == 0   # (v2.3) every other key, Slow held over it for its last 2 s
    at(150, f"{k}@100")
    for i in range(24):              # ~4 s held: the DJ filter swept, a step at a time
        if t >= end:
            break
        if slow and i == 12:
            at(10, "D4@100")
        steps("e5", -1 if (i // 12) % 2 == 0 else 1, 160)
    if slow:
        at(50, "D4^")
    at(100, f"{k}^")
    cycle += 1
if t < end + 2000:
    t = end + 2000
tap("GLO")
print(",".join(ev))
