#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
# The general EQ (v2.2; v2.4: +-15 dB, the peaks' Q 0.7, no compensation in level, a protection near the limiter):
#   - heard: in every piece each band at +12 and at -12 dB moves the output's spectrum by 9 dB or more at its centre
#     (the third octave there: the low shelf's at half its corner, the peaks' at theirs, the high shelf's at 1.6 times)
#   - safe: all four at +15 dB, at the default master and at the master's top, stay finite, without denormals, and never
#     hold the output's limiter (samples deep in its knee: under 0.1 %); and a mix of extremes the same
# The flat EQ is the null test's (tools/null_test.sh).
#   tests/host/eq_test.sh RENDER_BINARY [SECONDS]
set -eu
R="$1"
S="${2:-15}"
T="${TMPDIR:-/tmp}/hl_eq.$$"
H="$(dirname "$0")"
mkdir -p "$T"
fail=0
for p in 0 1 2 3 4 5 6 7; do
    "$R" $p "$S" --json "$T/base.json" > /dev/null
    line=""
    for spec in 0:80:40 1:350:350 2:3000:3000 3:10000:16000; do
        b=${spec%%:*}; r=${spec#*:}; f=${r%%:*}; c=${r#*:}
        for g in 24 -24; do
            "$R" $p "$S" --eq "$b:$g:$f" --json "$T/e.json" > /dev/null
            d=$(python3 "$H/eq_center.py" "$T/base.json" "$T/e.json" "$c" | cut -d' ' -f1)
            ok=$(python3 -c "print(1 if ($g > 0 and $d >= 9.0) or ($g < 0 and $d <= -9.0) else 0)")
            line="$line $b@$((g / 2)):$d"
            [ "$ok" = 1 ] || { line="$line FAIL"; fail=1; }
        done
    done
    sat=""
    for m in 1024 4096; do
        "$R" $p "$S" --master $m --eq 0:30:80 --eq 1:30:350 --eq 2:30:3000 --eq 3:30:10000 --json "$T/all.json" > /dev/null
        "$R" $p "$S" --master $m --eq 0:30:40 --eq 1:-30:1000 --eq 2:30:1000 --eq 3:-30:16000 --json "$T/mix.json" > /dev/null
        sat="$sat $(python3 - "$T" $m <<'PY'
import json, sys
out = []
for name in ("all", "mix"):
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
[ $fail -eq 0 ] && echo "eq: every band heard at its centre (9 dB or more of 12), the extremes safe" || echo "EQ FAILED"
exit $fail
