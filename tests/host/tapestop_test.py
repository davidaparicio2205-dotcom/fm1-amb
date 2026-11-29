# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
"""v2.1, Slow (the tape stop) never hangs (it fell silent and stayed so): the engine's own render (tests/host/render.c),
Static Folk, Slow at 100 for 8 s (far past its tape: v2.3) and let go, 100 times in a row; and once, after running out
of tape, eased to a slower but audible speed (30) instead of let go. And the Slow keys (Live's D4 and E4) play the same
Slow as the knob. Each time the live sound must be back within 300 ms (v2.3: the piece as it plays then, rendered without
any Slow: 10 ms windows within 3 dB of it; before, its level before the stop, which held only while the tape's old sound
played on after the release), nothing non-finite, no click (the largest sample-to-sample step at most twice the piece's
own without any stop), and never a silence that stays.

    python3 tests/host/tapestop_test.py RENDER_BINARY
"""
import array
import json
import math
import os
import subprocess
import sys
import tempfile
import wave

R = sys.argv[1]
P_TSTOP = 55
SR = 44100
PIECE = 7
CYCLES = 100
HOLD, BACK, LEAD = 8.0, 1.5, 4.0


def render(args, wav):
    out = subprocess.run([R, str(PIECE)] + args + ["--master", "2048", "--wav", wav], capture_output=True, text=True,
                         check=True).stdout
    return json.loads(out)


def windows(wav):
    """per 10 ms: RMS (mono), and the largest step between samples over the file"""
    w = wave.open(wav)
    n = w.getnframes()
    rms, step, prev = [], 0, None
    blk = SR // 100
    while True:
        raw = w.readframes(blk * 50)
        if not raw:
            break
        a = array.array("h")
        a.frombytes(raw)
        m = [(a[i] + a[i + 1]) * 0.5 for i in range(0, len(a), 2)]
        for k in range(0, len(m) - blk + 1, blk):
            seg = m[k:k + blk]
            rms.append(math.sqrt(sum(x * x for x in seg) / blk) / 32768.0)
        for x in m:
            if prev is not None and abs(x - prev) > step:
                step = abs(x - prev)
            prev = x
    return rms, step / 32768.0, n


def mono(wav):
    w = wave.open(wav)
    a = array.array("h")
    a.frombytes(w.readframes(w.getnframes()))
    return [(a[i] + a[i + 1]) * 0.5 / 32768.0 for i in range(0, len(a), 2)]


def rms_diff(a, b, t0, t1):
    k0, k1 = int(t0 * SR), int(t1 * SR)
    return math.sqrt(sum((a[k] - b[k]) ** 2 for k in range(k0, k1)) / (k1 - k0))


def db(x):
    return 20.0 * math.log10(max(x, 1e-9))


def main():
    tmp = tempfile.mkdtemp()
    fails = []
    # the piece without any stop, as long: its own largest step, and the live sound each release comes back to
    total = LEAD + CYCLES * (HOLD + BACK) + 2.0
    base = os.path.join(tmp, "base.wav")
    render([f"{total:.1f}"], base)
    rb, step0, _ = windows(base)
    os.remove(base)
    # 100 stops held, let go
    at, t = [], LEAD
    for _ in range(CYCLES):
        at += ["--at", f"{t:.3f}:{P_TSTOP}=100", "--at", f"{t + HOLD:.3f}:{P_TSTOP}=0"]
        t += HOLD + BACK
    wav = os.path.join(tmp, "stops.wav")
    d = render([f"{total:.1f}"] + at, wav)
    if d["nonfinite"]:
        fails.append(f"{d['nonfinite']} non-finite samples")
    if d.get("tstop_jumps", 0):
        fails.append(f"Slow in full jumped {d['tstop_jumps']} times (it never may)")
    rms, step, _ = windows(wav)
    os.remove(wav)
    if step > 2.0 * step0:
        fails.append(f"a click: the largest step {step:.3f}, the piece's own {step0:.3f}")
    worst = 0.0
    t = LEAD
    for c in range(CYCLES):
        rel = t + HOLD
        k0, back_at = int(rel * 100), None
        for k in range(k0, min(k0 + int(BACK * 100), len(rms))):
            if abs(db(rms[k]) - db(rb[k])) <= 3.0:
                back_at = (k - k0) * 0.01
                break
        if back_at is None or back_at > 0.30:
            fails.append(f"stop {c + 1}: not back within 300 ms ({'never' if back_at is None else f'{back_at:.2f} s'})")
        else:
            worst = max(worst, back_at)
        tail = range(k0 + 40, k0 + int(BACK * 100) - 5)
        if any(db(rms[k]) < db(rb[k]) - 20.0 and db(rb[k]) > -60.0 for k in tail):
            fails.append(f"stop {c + 1}: a silence after it came back")
        t += HOLD + BACK
    # run out of tape, then eased to 30 (slower, still sounding), not let go
    wav = os.path.join(tmp, "ease.wav")
    render(["40", "--at", f"{LEAD}:{P_TSTOP}=100", "--at", f"{LEAD + 25.0}:{P_TSTOP}=30"], wav)
    rms, _, _ = windows(wav)
    os.remove(wav)
    before = sum(rms[int((LEAD - 1.0) * 100):int(LEAD * 100)]) / 100.0
    k0 = int((LEAD + 25.0) * 100)
    seg = rms[k0 + 30:k0 + 500]
    if not seg or max(db(x) for x in seg) < db(before) - 30.0:
        fails.append("eased from a full stop to 30: still silent after 5 s")
    # the Stop keys: held, the same stop as the knob at 100 (EN_LK_STOP 5, EN_LK_STOPF 6)
    seg = []
    for name, args in (("base", []), ("knob", ["--at", f"{LEAD}:{P_TSTOP}=100", "--at", f"{LEAD + 3.0}:{P_TSTOP}=0"]),
                       ("key", ["--at", f"{LEAD}:key=5", "--at", f"{LEAD + 3.0}:key=-1"]),
                       ("fast", ["--at", f"{LEAD}:key=6", "--at", f"{LEAD + 3.0}:key=-1"])):
        wav = os.path.join(tmp, name + ".wav")
        render([f"{LEAD + 5.0}"] + args, wav)
        seg.append(mono(wav))
        os.remove(wav)
    base, knob, key, fast = seg
    stopped = rms_diff(base, knob, LEAD + 0.5, LEAD + 3.0)
    for name, x, same in (("Slow (D4)", key, True), ("Slow fast (E4)", fast, False)):   # (the fast one: its own curve)
        heard = rms_diff(base, x, LEAD + 0.5, LEAD + 3.0)
        off = rms_diff(knob, x, LEAD + 0.5, LEAD + 3.0)
        print(f"Slow: the key {name}: {db(heard):.1f} dB from the piece, {db(off):.1f} dB from the knob's stop "
              f"(the knob {db(stopped):.1f} dB from the piece)")
        if heard < 0.5 * stopped or (same and off > 0.1 * stopped):
            fails.append(f"the key {name} held does not play Slow")
    print(f"Slow: {CYCLES} stops of {HOLD:.0f} s, back within {worst * 1000:.0f} ms at worst; the largest step "
          f"{step:.3f} (the piece's own {step0:.3f})")
    for f in fails[:12]:
        print("  FAIL " + f)
    print("Slow: ok" if not fails else f"SLOW FAILED ({len(fails)})")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
