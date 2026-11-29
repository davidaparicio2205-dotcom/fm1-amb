# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
"""v2.3, the transitions without a pop: the engine's own render (tests/host/render.c), the eight pieces.
  - PLAY to rest, and the fade after it (6 s): no more clicks (render.c's detector) than the piece has in the same 6 s
    played on (the tails, the echo's last repeats, ring on: their own strikes are not pops), and the largest step
    between two samples never above the piece's own there
  - PLAY again from rest, FREEZE on and off: no click in the 30 ms around them (v2.4.2: at PLAY again, the first
    kick lands on silence, and the detector takes any drum's blow there for a click; one the drums alone make at the
    same moment, within 2 ms, is the kick's, not a pop of the restart)
  - a change of piece (to each of the others, as the firmware's set_piece, behind its duck): no click in the 30 ms
    around it (before v2.3, every change had one: all the settings landed at once)
The pop heard on the FM-1 itself as the music rested was the autosave (a flash erase stalls the audio) cutting the
tails: that is the UI's (ui.c, autosave) and is checked on the device.

    python3 tests/host/transitions_test.py RENDER_BINARY
"""
import json
import subprocess
import sys

R = sys.argv[1]


def render(piece, secs, args):
    out = subprocess.run([R, str(piece), str(secs), "--master", "2048"] + args, capture_output=True, text=True,
                         check=True).stdout
    return json.loads(out)


def near(d, t, a=0.01, b=0.02):
    return [c for c in d["click_at_s"] if t - a <= c <= t + b]


def main():
    fails = []
    for p in range(8):
        before = render(p, 16, ["--watch", "10:16"])
        d = render(p, 16, ["--at", "10:play=0", "--watch", "10:16"])
        if d["clicks_watch"] > before["clicks_watch"]:
            fails.append(f"{d['name']}: {d['clicks_watch']} clicks in the fade after PLAY (played on: "
                         f"{before['clicks_watch']}) at {d['click_at_s']}")
        if d["watch_step_max"] > before["watch_step_max"] + 1e-4:
            fails.append(f"{d['name']}: a step of {d['watch_step_max']:.4f} in the fade (the piece's own "
                         f"{before['watch_step_max']:.4f})")
        args = ["--at", "6:play=0", "--at", "10:play=1", "--at", "12:freeze=1", "--at", "14:freeze=0"]
        e = render(p, 16, args)
        for t, what in ((10.0, "PLAY again"), (12.0, "FREEZE on"), (14.0, "FREEZE off")):
            c = near(e, t)
            if c and what == "PLAY again":
                drums = near(render(p, 16, args + ["--solo", "pulse"]), t)
                c = [x for x in c if not any(abs(x - y) <= 0.002 for y in drums)]
            if c:
                fails.append(f"{d['name']}: a click at {what} ({c})")
        worst = 0
        for q in range(8):
            if q == p:
                continue
            c = render(p, 8.2, ["--at", f"8:piece={q}"])
            if near(c, 8.0):
                fails.append(f"{d['name']} to piece {q}: a click at the change ({near(c, 8.0)})")
                worst += 1
        print(f"transitions, {d['name']}: the fade {d['clicks_watch']} clicks (played on {before['clicks_watch']}), "
              f"its largest step "
              f"{d['watch_step_max']:.4f} (the piece's {before['watch_step_max']:.4f}); PLAY, FREEZE, 7 changes of "
              f"piece: {worst} clicks")
    for f in fails[:16]:
        print("  FAIL " + f)
    print("transitions: ok" if not fails else f"TRANSITIONS FAILED ({len(fails)})")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
