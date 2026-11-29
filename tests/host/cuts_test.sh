#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
# v2.4, the era's cuts as v2.2 played them (the player: "the cuts don't sound any more"): every piece at its recipe, the
# same seed, as this engine is built for the FM-1 (no switch), counts its cuts a minute within 10 % of REF's (render.c's
# count: each cut the grid begins, Long Glow's shimmers too); and none counts none where REF counted some. And with the CPU guard at its top (the load it believes, --fake-load: every step set aside), the same count:
# the cuts are never the guard's.
#   tests/host/cuts_test.sh [REF] [SECONDS]
set -eu
cd "$(dirname "$0")/../.."
REF="${1:-backup-v22}"
SECS="${2:-120}"
CC="${CC:-cc}"
T="${TMPDIR:-/tmp}/hl_cuts.$$"
mkdir -p "$T/ref/app/dsp" "$T/ref/tests/host"
for f in app/dsp/amb.c app/dsp/amb.h tests/host/render.c; do
    git show "$REF:$f" > "$T/ref/$f"
done
FL="-O2 -ffp-contract=off -std=c99 -DEN_HOST -Ibase/include"
$CC $FL -I"$T/ref/app/dsp" -o "$T/render_ref" "$T/ref/tests/host/render.c" "$T/ref/app/dsp/amb.c" -lm
$CC $FL -Iapp/dsp -o "$T/render" tests/host/render.c app/dsp/amb.c -lm
fail=0
for p in 0 1 2 3 4 5 6 7; do
    "$T/render_ref" $p "$SECS" --json "$T/a.json" > /dev/null
    "$T/render" $p "$SECS" --json "$T/b.json" > /dev/null
    "$T/render" $p "$SECS" --fake-load 0.99 --json "$T/g.json" > /dev/null
    r=$(python3 - "$T" "$SECS" <<'PY'
import json, sys
t = sys.argv[1]
a, b, g = (json.load(open(f"{t}/{n}.json")) for n in "abg")
m = 60.0 / float(sys.argv[2])
ca, cb, cg = a["cuts"] * m, b["cuts"] * m, g["cuts"] * m
ok = abs(cb - ca) <= 0.1 * ca + 1e-9 and (a["cuts"] == 0 or b["cuts"] > 0) and abs(cg - ca) <= 0.1 * ca + 1e-9
print(f'{b["name"]}: {cb:.1f} a minute (v2.2 {ca:.1f}, Cuts {b["cuts_set"]}); the guard at {g["guard_max"]}: {cg:.1f}'
      f'{"" if ok else " FAIL"}')
PY
)
    echo "  $r"
    case "$r" in *FAIL*) fail=1 ;; esac
done
rm -rf "$T"
[ $fail -eq 0 ] && echo "cuts: every piece's as $REF's (within 10 %)" || echo "CUTS FAILED"
exit $fail
