#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
# v2.3, the bells' voices (P_BVOICE, 66): in every piece, Piano (1) and Felt (2) alone are as loud as the bells (within
# 3 dB, integrated loudness), the felt darker than the piano (a lower spectral centroid), finite, without denormals;
# in the mix, no harsh peak
# in 2..6 kHz (ERA_BIBLE's rule) and the limiter clear. Bells (0, the default) is the null test's.
#   tests/host/piano_test.sh RENDER_BINARY [SECONDS]
set -eu
R="$1"
S="${2:-30}"
T="${TMPDIR:-/tmp}/hl_piano.$$"
mkdir -p "$T"
fail=0
for p in 0 1 2 3 4 5 6 7; do
    "$R" $p "$S" --solo bells --json "$T/b.json" > /dev/null
    for v in 1 2; do
        "$R" $p "$S" --solo bells --set 66=$v --json "$T/s$v.json" > /dev/null
        "$R" $p "$S" --set 66=$v --json "$T/m$v.json" > /dev/null
    done
    r=$(python3 - "$T" <<'PY'
import json, sys
t = sys.argv[1]
b = json.load(open(t + "/b.json"))
out = []
cen = {v: json.load(open(f"{t}/s{v}.json"))["centroid_hz"] for v in (1, 2)}
for v, name in ((1, "piano"), (2, "felt")):
    s, m = json.load(open(f"{t}/s{v}.json")), json.load(open(f"{t}/m{v}.json"))
    ok = (abs(s["lufs"] - b["lufs"]) <= 3.0 and cen[2] < cen[1] and not s["nonfinite"]
          and not s["denormal"] and not m["nonfinite"] and m["harsh_peaks"] == 0 and m["limiter_sat_frac"] < 0.001)
    out.append(f"{name} {s['lufs'] - b['lufs']:+.1f} dB, {s['centroid_hz']:.0f} Hz (bells {b['centroid_hz']:.0f}), "
               f"harsh {m['harsh_peaks']}{'' if ok else ' FAIL'}")
print("; ".join(out))
PY
)
    echo "  piece $p: $r"
    case "$r" in *FAIL*) fail=1 ;; esac
done
rm -rf "$T"
[ $fail -eq 0 ] && echo "piano: both voices as loud as the bells, the felt darker, safe" || echo "PIANO FAILED"
exit $fail
