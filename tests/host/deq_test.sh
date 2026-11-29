#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
# The drum EQ (SEQ, layer C; v2.3; v2.4: +-15 dB, the peaks' Q 0.7, the drums' sends to the plate, the echo and the room
# through it too):
#   - heard: in every piece with drums, the drums alone (the era's cuts off: their repeats' lowered bits are the era's,
#     after the EQ), each band at +12 and at -12 dB moves the drums' spectrum by 9 dB or more at its centre (the low
#     shelf's at half its corner, the peaks' at theirs, the high shelf's at 1.6 times), wherever the drums have
#     something there (within 45 dB of their loudest third octave; else "none")
#   - safe: in the whole mix, all four at +15 dB (with Crush at 100; and with the general EQ's four at +15 too), at the
#     default master and at the master's top, stay finite, without denormals, and never hold the output's limiter
#     (under 0.1 % of the samples)
# Flat, the drums never go through it: the null test's drums (tools/null_test.sh), v2.2's sample for sample.
#   tests/host/deq_test.sh RENDER_BINARY [SECONDS]
set -eu
R="$1"
S="${2:-15}"
T="${TMPDIR:-/tmp}/hl_deq.$$"
H="$(dirname "$0")"
mkdir -p "$T"
fail=0
for p in 0 1 3 4 5 6 7; do                       # (Pale Piano has no drums)
    "$R" $p "$S" --solo pulse --cuts-off --json "$T/base.json" > /dev/null
    line=""
    for spec in 0:31 1:250 2:3500 3:16000; do
        b=${spec%%:*}; c=${spec#*:}
        for g in 24 -24; do
            "$R" $p "$S" --solo pulse --cuts-off --set $((58 + b))=$g --json "$T/e.json" > /dev/null
            set -- $(python3 "$H/eq_center.py" "$T/base.json" "$T/e.json" "$c")
            ok=$(python3 -c "print(2 if $2 > 45 else 1 if ($g > 0 and $1 >= 9.0) or ($g < 0 and $1 <= -9.0) else 0)")
            if [ "$ok" = 2 ]; then
                line="$line $b@$((g / 2)):none"
            else
                line="$line $b@$((g / 2)):$1"
                [ "$ok" = 1 ] || { line="$line FAIL"; fail=1; }
            fi
        done
    done
    sat=""
    for m in 1024 4096; do
        "$R" $p "$S" --master $m --set 58=30 --set 59=30 --set 60=30 --set 61=30 --set 51=100 --json "$T/all.json" > /dev/null
        "$R" $p "$S" --master $m --set 58=30 --set 59=30 --set 60=30 --set 61=30 --eq 0:30:80 --eq 1:30:350 \
            --eq 2:30:3000 --eq 3:30:10000 --json "$T/both.json" > /dev/null
        sat="$sat $(python3 - "$T" $m <<'PY'
import json, sys
out = []
for name in ("all", "both"):
    d = json.load(open(f"{sys.argv[1]}/{name}.json"))
    held = d["limiter_sat_frac"]
    ok = d["nonfinite"] == 0 and d["denormal"] == 0 and held < 0.001
    out.append(f"{name}@{sys.argv[2]} {100 * held:.3f}%{'' if ok else ' FAIL'}")
print(" ".join(out))
PY
)"
    done
    echo "  piece $p:$line; held$sat"
    case "$line$sat" in *FAIL*) fail=1 ;; esac
done
rm -rf "$T"
[ $fail -eq 0 ] && echo "drum eq: every band heard at its centre (9 dB or more of 12), the extremes safe" || echo "DRUM EQ FAILED"
exit $fail
