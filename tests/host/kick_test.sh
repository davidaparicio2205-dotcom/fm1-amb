#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
# v2.4.2, the kick heard (the player, on headphones: "the kick barely sounds in any pattern"): against v2.2's (this
# engine built with HL_V22=1), the drums alone, the era's cuts off, in every piece with drums:
#   - its body 3 dB up (the third octaves at 50 and 63 Hz: +2.5 .. +3.5 dB)
#   - what carries it more (100 .. 160 Hz: +3 dB or more)
#   - its click: Monochrome's drums (no hats up there) gain 10 dB or more at 4 kHz
#   - the kit's balance: the snare alone 4 dB up, the hats alone 8 dB up (each within 0.5 dB, as loudness; the others
#     muted: render.c --mute-drum)
# and in the whole mix the limiter never held (under 0.1 % of the samples), at the default master and at its top.
#   tests/host/kick_test.sh [SECONDS]
set -eu
cd "$(dirname "$0")/../.."
S="${1:-20}"
CC="${CC:-cc}"
T="${TMPDIR:-/tmp}/hl_kick.$$"
mkdir -p "$T"
FL="-O2 -ffp-contract=off -std=c99 -DEN_HOST -Ibase/include -Iapp/dsp"
$CC $FL -o "$T/r" tests/host/render.c app/dsp/amb.c -lm
$CC $FL -DHL_V22=1 -o "$T/r22" tests/host/render.c app/dsp/amb.c -lm
fail=0
for p in 0 1 3 4 5 6 7; do                       # (Pale Piano has no drums)
    "$T/r22" $p "$S" --solo pulse --cuts-off --json "$T/a.json" > /dev/null
    "$T/r" $p "$S" --solo pulse --cuts-off --json "$T/b.json" > /dev/null
    for k in 3 5; do
        "$T/r22" $p "$S" --solo pulse --cuts-off --mute-drum $k --json "$T/v22_$k.json" > /dev/null
        "$T/r" $p "$S" --solo pulse --cuts-off --mute-drum $k --json "$T/v_$k.json" > /dev/null
    done
    "$T/r" $p "$S" --json "$T/m1.json" > /dev/null
    "$T/r" $p "$S" --master 4096 --json "$T/m4.json" > /dev/null
    r=$(python3 - "$T" $p <<'PY'
import json, sys
t, p = sys.argv[1], int(sys.argv[2])
a, b = (json.load(open(f"{t}/{n}.json"))["third_oct_db"] for n in "ab")
d = lambda i: b[i] - a[i]
body = [d(2), d(3)]                     # 50, 63 Hz
carry = min(d(i) for i in (5, 6, 7))    # 100, 125, 160 Hz
ok = all(2.5 <= x <= 3.5 for x in body) and carry >= 3.0
out = f"body {body[0]:+.1f}/{body[1]:+.1f} dB, 100-160 Hz {carry:+.1f} dB"
if p == 0:
    ok = ok and d(21) >= 10.0
    out += f", click (4 kHz) {d(21):+.1f} dB"
else:
    for k, name, want in ((3, "snare", 4.0), (5, "hats", 8.0)):
        r22 = json.load(open(f"{t}/v22_{k}.json"))["lufs"]
        if r22 < -90.0:                 # (no such hits in this piece's patterns)
            out += f", {name} none"
            continue
        x = json.load(open(f"{t}/v_{k}.json"))["lufs"] - r22
        ok = ok and abs(x - want) <= 0.5
        out += f", {name} {x:+.1f} dB"
for m in ("m1", "m4"):
    h = json.load(open(f"{t}/{m}.json"))["limiter_sat_frac"]
    ok = ok and h < 0.001
    out += f", held {100 * h:.3f}%"
print(out + ("" if ok else " FAIL"))
PY
)
    echo "  piece $p: $r"
    case "$r" in *FAIL*) fail=1 ;; esac
done
rm -rf "$T"
[ $fail -eq 0 ] && echo "kick: 3 dB up, more of what carries it, its click; the snare +4 dB, the hats +8 dB; the limiter clear" || echo "KICK FAILED"
exit $fail
