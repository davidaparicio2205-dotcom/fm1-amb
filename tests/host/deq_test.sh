#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
# v2.3, the drum EQ (SEQ, layer C): in every piece with drums, the drums alone (the era's cuts off), each band at +12
# and at -12 dB moves its own part of the drums' spectrum (its level against a far band, up or down by 3 dB or more;
# the high shelf's cut down by 2 dB or more: the plate's and the room's sends are taken before the EQ, as Crush's, and
# keep their own top),
# and in the whole mix, all four at +12 (with the general EQ's four at +12 too, and Crush at 100) stay finite, without
# denormals, and never hold the output's limiter (under 0.1 % of the samples). Flat, the drums never go through it: the
# null test's (tools/null_test.sh). The 30 minutes' stability: tools/render_all.sh, with every piece's own recipe.
#   tests/host/deq_test.sh RENDER_BINARY [SECONDS]
set -eu
R="$1"
S="${2:-15}"
T="${TMPDIR:-/tmp}/hl_deq.$$"
mkdir -p "$T"
fail=0
for p in 0 1 3 4 5 6 7; do                       # (Pale Piano has no drums)
    "$R" $p "$S" --solo pulse --cuts-off --json "$T/base.json" > /dev/null
    for b in 0 1 2 3; do
        "$R" $p "$S" --solo pulse --cuts-off --set $((58 + b))=24 --json "$T/up$b.json" > /dev/null
        "$R" $p "$S" --solo pulse --cuts-off --set $((58 + b))=-24 --json "$T/dn$b.json" > /dev/null
    done
    "$R" $p "$S" --set 58=24 --set 59=24 --set 60=24 --set 61=24 --set 51=100 --json "$T/all.json" > /dev/null
    "$R" $p "$S" --set 58=24 --set 59=24 --set 60=24 --set 61=24 --eq 0:24:80 --eq 1:24:350 --eq 2:24:3000 \
        --eq 3:24:10000 --json "$T/both.json" > /dev/null
    r=$(python3 - "$T" <<'PY'
import json, sys
t = sys.argv[1]
b = json.load(open(t + "/base.json"))
BAND = ["band_20_45", "band_250_2k", "band_2k_6k", "band_6k_16k"]   # (the low shelf at 63 Hz: the kick's thump, under 45)
FAR = ["band_6k_16k", "band_6k_16k", "band_45_250", "band_45_250"]
def rel(d, k):
    return d[BAND[k]] - d[FAR[k]]
out = []
for k in range(4):
    du, dd = json.load(open(f"{t}/up{k}.json")), json.load(open(f"{t}/dn{k}.json"))
    up, dn = rel(du, k) - rel(b, k), rel(dd, k) - rel(b, k)
    ok = up >= 3.0 and dn <= (-2.0 if k == 3 else -3.0) and not du["nonfinite"] and not dd["nonfinite"]
    out.append(f"{k} {up:+.1f}/{dn:+.1f}{'' if ok else ' FAIL'}")
for name in ("all", "both"):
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
[ $fail -eq 0 ] && echo "drum eq: every band heard where it should be, the extremes safe" || echo "DRUM EQ FAILED"
exit $fail
