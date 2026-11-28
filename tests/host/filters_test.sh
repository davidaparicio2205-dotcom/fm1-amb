#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
# v2.1, the Master and the DJ filter are heard (they went silent under the CPU guard): every piece at a busy but normal
# load (the guard believes 75 % of each block), the high-pass, the low-pass and the DJ filter both ways each turned;
# each must move the spectrum where it should (the band below or above its cutoff down by 6 dB or more), and the
# guard must not have set anything aside.
#   tests/host/filters_test.sh RENDER_BINARY
set -eu
R="$1"
T="${TMPDIR:-/tmp}/hl_filters.$$"
mkdir -p "$T"
fail=0
band() { python3 -c "import json,sys; d=json.load(open('$1')); print(d['$2'])"; }
for p in 0 1 2 3 4 5 6 7; do
    "$R" $p 20 --fake-load 0.75 --json "$T/base.json" > /dev/null
    # P_HPF 33 at 60 (~320 Hz): 45-250 Hz down; P_LPF 34 at 30 (~650 Hz): 2-6 kHz down; P_DJF 57 at -50 (LP ~250 Hz)
    # and +50 (HP ~1.1 kHz)
    "$R" $p 20 --fake-load 0.75 --at 1:33=60 --json "$T/hp.json" > /dev/null
    "$R" $p 20 --fake-load 0.75 --at 1:34=30 --json "$T/lp.json" > /dev/null
    "$R" $p 20 --fake-load 0.75 --at 1:57=-50 --json "$T/djl.json" > /dev/null
    "$R" $p 20 --fake-load 0.75 --at 1:57=50 --json "$T/djh.json" > /dev/null
    r=$(python3 - "$T" <<'PY'
import json, sys
t = sys.argv[1]
b = json.load(open(t + "/base.json"))
out = []
def lvl(d, band):                     # a band's level, absolute: relative band level + the whole's RMS
    return d[band] + d["rms_dbfs"]
for name, band, sign in (("hp", "band_45_250", -1), ("lp", "band_2k_6k", -1), ("djl", "band_2k_6k", -1),
                         ("djh", "band_45_250", -1)):
    d = json.load(open(f"{t}/{name}.json"))
    drop = lvl(b, band) - lvl(d, band)
    ok = drop >= 6.0 and d["guard_max"] == 0
    out.append(f"{name} {drop:+.1f}dB guard {d['guard_max']}{'' if ok else ' FAIL'}")
print("; ".join(out))
PY
)
    echo "  piece $p: $r"
    case "$r" in *FAIL*) fail=1 ;; esac
done
rm -rf "$T"
[ $fail -eq 0 ] && echo "filters: heard in every piece, the guard quiet" || echo "FILTERS FAILED"
exit $fail
