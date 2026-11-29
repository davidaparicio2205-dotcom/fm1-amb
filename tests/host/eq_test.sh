#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
# v2.2, the general EQ: in every piece each band at +12 and at -12 dB moves its own part of the spectrum (its level
# against a far band the EQ leaves alone, up or down by 3 dB or more: the level's compensation aside), and all four at their extremes
# stay finite, without denormals, and never hold the output's limiter (samples deep in its knee: under 0.1 %).
# The flat EQ is the null test's (tools/null_test.sh).
#   tests/host/eq_test.sh RENDER_BINARY [SECONDS]
set -eu
R="$1"
S="${2:-15}"
T="${TMPDIR:-/tmp}/hl_eq.$$"
mkdir -p "$T"
fail=0
for p in 0 1 2 3 4 5 6 7; do
    "$R" $p "$S" --json "$T/base.json" > /dev/null
    # band: its default frequency, and the render's band that holds it
    for b in 0 1 2 3; do
        f=$(echo "160 500 3000 10000" | cut -d' ' -f$((b + 1)))   # (the low shelf at 160 Hz: under it, most of the band measured)
        "$R" $p "$S" --eq "$b:24:$f" --json "$T/up$b.json" > /dev/null
        "$R" $p "$S" --eq "$b:-24:$f" --json "$T/dn$b.json" > /dev/null
    done
    "$R" $p "$S" --eq 0:24:80 --eq 1:24:350 --eq 2:24:3000 --eq 3:24:10000 --json "$T/all.json" > /dev/null
    "$R" $p "$S" --eq 0:24:40 --eq 1:-24:1000 --eq 2:24:1000 --eq 3:-24:16000 --json "$T/mix.json" > /dev/null
    r=$(python3 - "$T" <<'PY'
import json, sys
t = sys.argv[1]
b = json.load(open(t + "/base.json"))
BAND = ["band_45_250", "band_250_2k", "band_2k_6k", "band_6k_16k"]
FAR = ["band_2k_6k", "band_6k_16k", "band_45_250", "band_45_250"]   # each band's far one, the EQ's band left alone
def rel(d, k):
    return d[BAND[k]] - d[FAR[k]]
out = []
for k in range(4):
    du, dd = json.load(open(f"{t}/up{k}.json")), json.load(open(f"{t}/dn{k}.json"))
    up, dn = rel(du, k) - rel(b, k), rel(dd, k) - rel(b, k)
    ok = up >= 3.0 and dn <= -3.0 and max(du["limiter_sat_frac"], dd["limiter_sat_frac"]) < 0.001
    out.append(f"{k} {up:+.1f}/{dn:+.1f}{'' if ok else ' FAIL'}")
for name in ("all", "mix"):
    d = json.load(open(f"{t}/{name}.json"))
    held = d["limiter_sat_frac"]
    ok = d["nonfinite"] == 0 and d["denormal"] == 0 and held < 0.001
    out.append(f"{name} sat {100 * held:.3f}%{'' if ok else ' FAIL'}")
print("; ".join(out))
PY
)
    echo "  piece $p: $r"
    case "$r" in *FAIL*) fail=1 ;; esac
done
rm -rf "$T"
[ $fail -eq 0 ] && echo "eq: every band heard where it should be, the extremes safe" || echo "EQ FAILED"
exit $fail
