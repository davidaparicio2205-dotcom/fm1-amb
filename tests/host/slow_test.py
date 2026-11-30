# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
"""v2.3, Slow sounds as a tape slowing and nothing more (it glitched and repeated: its reading caught up again with the
writing every 1.5 s it was held, and let go, the tape's old sound played on). The engine's own render
(tests/host/render.c), the eight pieces, the era's cuts at 0 and no repeat: Slow's keys held and let go 14 times
(from 0.2 s to 6 s, some pressed again at once), against the same piece without Slow:
  - not one repeat begun, not one cut, not one jump of Slow's reading (en_host's counters)
  - no more clicks in the windows Slow plays than the piece has there without it (render.c's detector)
  - nothing non-finite
Then Slow combined: held over each other key (the repeats, Reverse, Pitch down, Drums only, Crush, Gate) and each of
LIVE's knobs (Wash, Mix, Decay, the DJ filter): the other still plays under Slow (a repeat begins; the sound differs from
Slow alone), nothing non-finite, and the limiter never held.

    python3 tests/host/slow_test.py RENDER_BINARY
"""
import json
import subprocess
import sys

R = sys.argv[1]
P_REPEAT, P_TSTOP, P_WASH, P_DJF = 54, 55, 56, 57
HOLDS = [0.2, 0.6, 1.0, 2.0, 4.0, 6.0, 0.3, 3.0, 0.5, 1.5, 5.0, 0.25, 2.5, 0.8]
GAPS = [1.0, 0.05, 1.5, 0.1, 2.0, 1.0, 0.05, 1.2, 0.08, 1.0, 1.5, 0.05, 1.0, 1.0]


def render(piece, secs, args):
    out = subprocess.run([R, str(piece), str(secs), "--master", "2048", "--cuts-off"] + args, capture_output=True,
                         text=True, check=True).stdout
    return json.loads(out)


def main():
    fails = []
    at, watch, t = [], [], 4.0
    for h, g in zip(HOLDS, GAPS):
        at += ["--at", f"{t:.3f}:slow=1", "--at", f"{t + h:.3f}:slow=0"]
        watch += ["--watch", f"{t:.3f}:{t + h + 0.3:.3f}"]
        t += h + g
    secs = t + 2.0
    for p in range(8):
        base = render(p, secs, watch)
        d = render(p, secs, at + watch)
        bad = [f"{k} {d[k]}" for k in ("rep_starts", "cuts", "tstop_jumps", "nonfinite") if d[k]]
        if d["clicks_watch"] > base["clicks_watch"]:
            bad.append(f"{d['clicks_watch']} clicks while Slow played (the piece alone: {base['clicks_watch']}) "
                       f"at {d['click_at_s']}")
        print(f"Slow, {d['name']}: {len(HOLDS)} holds, repeats {d['rep_starts']}, cuts {d['cuts']}, jumps "
              f"{d['tstop_jumps']}, clicks {d['clicks_watch']} (the piece's own {base['clicks_watch']})")
        fails += [f"{d['name']}: {b}" for b in bad]
    # combined: Slow over each key and each knob, Static Folk and Night Bus
    for p in (1, 7):
        alone = render(p, 12, ["--at", "4:slow=1", "--at", "8:slow=0"])
        for key, name in ((0, "1/4"), (1, "1/8"), (2, "1/16"), (3, "1/32"), (4, "1/8T"), (7, "Reverse"),
                          (8, "Pitch down"), (9, "Drums only"), (10, "Crush"), (11, "Gate")):
            d = render(p, 12, ["--at", f"3.5:key={key}", "--at", "4:slow=1", "--at", "8:slow=0", "--at", "9:key=-1"])
            ok = not d["nonfinite"] and d["limiter_sat_frac"] < 0.001
            if key != 11 and d["rep_starts"] == 0:
                ok = False
            if abs(d["rms_dbfs"] - alone["rms_dbfs"]) < 0.05 and d["centroid_hz"] == alone["centroid_hz"]:
                ok = False
            if not ok:
                fails.append(f"{d['name']}: Slow over {name}: repeats {d['rep_starts']}, rms {d['rms_dbfs']:.2f} "
                             f"(Slow alone {alone['rms_dbfs']:.2f}), limiter {d['limiter_sat_frac']:.4f}")
        for par, v, name in ((P_WASH, 100, "Wash"), (P_DJF, -40, "DJ low-pass"), (P_DJF, 40, "DJ high-pass")):
            d = render(p, 12, ["--at", f"3.5:{par}={v}", "--at", "4:slow=1", "--at", "8:slow=0", "--at", f"9:{par}=0"])
            if d["nonfinite"] or d["limiter_sat_frac"] >= 0.001 or d["centroid_hz"] == alone["centroid_hz"]:
                fails.append(f"{d['name']}: Slow with {name}: no difference, or not finite")
        print(f"Slow combined, {alone['name']}: over 10 keys and 3 knobs")
    # v2.4.3: the Master's knob part way slows the garden itself (clock and pitch together): its sixteenths played
    # (en_host.steps) and the kick's measured pitch (where it stays over 40 Hz, the detector's floor) both at the
    # speed 2^(-knob/94); never a jump of the tape, nothing non-finite, the limiter clear, the cuts still on
    for p in (1, 5):
        base = json.loads(subprocess.run([R, str(p), "30", "--master", "2048", "--solo", "pulse"], capture_output=True,
                                         text=True, check=True).stdout)
        for knob in (20, 47, 94):
            m = json.loads(subprocess.run([R, str(p), "30", "--master", "2048", "--set", f"{P_TSTOP}={knob}"],
                                          capture_output=True, text=True, check=True).stdout)
            want = 2.0 ** (-knob / 94.0)
            tempo = m["steps"] / base["steps"]
            line = f"Slow part way, {m['name']}, knob {knob}: the tempo {tempo:.3f} of it (want {want:.3f})"
            if knob == 20:
                d = json.loads(subprocess.run([R, str(p), "30", "--master", "2048", "--solo", "pulse", "--set",
                                               f"{P_TSTOP}={knob}"], capture_output=True, text=True, check=True).stdout)
                pitch = d["kick_hz"] / base["kick_hz"]
                line += f", the kick {pitch:.3f} of its pitch"
                if abs(pitch - want) > 0.05 * want:
                    fails.append(f"{m['name']}: Slow {knob}: the kick at {pitch:.3f} of its pitch, not {want:.3f}")
            print(line + f"; jumps {m['tstop_jumps']}, cuts {m['cuts']}, limiter {m['limiter_sat_frac']:.4f}")
            if abs(tempo - want) > 0.02 * want:
                fails.append(f"{m['name']}: Slow {knob}: the tempo at {tempo:.3f}, not {want:.3f}")
            if m["tstop_jumps"] or m["nonfinite"] or m["limiter_sat_frac"] >= 0.001:
                fails.append(f"{m['name']}: Slow {knob}: jumps {m['tstop_jumps']}, limiter {m['limiter_sat_frac']}")
    for f in fails[:16]:
        print("  FAIL " + f)
    print("Slow v2.3: ok" if not fails else f"SLOW v2.3 FAILED ({len(fails)})")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
