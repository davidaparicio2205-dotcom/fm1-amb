#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
# The null test: v2's engine at rest (every v2 setting at its default, the era's cuts off) renders every piece sample
# for sample as the engine of REF did (a git ref: the eras before v2, backup-eras), the same seed, the same compiler.
#   tools/null_test.sh [REF] [SECONDS]
set -eu
cd "$(dirname "$0")/.."
REF="${1:-backup-eras}"
SECS="${2:-30}"
CC="${CC:-cc}"
T="app/build/null"
rm -rf "$T"
mkdir -p "$T/ref/app/dsp" "$T/ref/tests/host"
for f in app/dsp/amb.c app/dsp/amb.h tests/host/render.c; do
    git show "$REF:$f" > "$T/ref/$f"
done
FL="-O2 -ffp-contract=off -std=c99 -DEN_HOST -Ibase/include"
$CC $FL -I"$T/ref/app/dsp" -o "$T/render_ref" "$T/ref/tests/host/render.c" "$T/ref/app/dsp/amb.c" -lm
$CC $FL -Iapp/dsp -o "$T/render_v2" tests/host/render.c app/dsp/amb.c -lm
fail=0
for p in 0 1 2 3 4 5 6 7; do
    "$T/render_ref" $p "$SECS" --wav "$T/ref$p.wav" > /dev/null
    "$T/render_v2" $p "$SECS" --wav "$T/v2$p.wav" --cuts-off > /dev/null
    if cmp -s "$T/ref$p.wav" "$T/v2$p.wav"; then
        echo "  null  piece $p: identical"
    else
        echo "  DIFF  piece $p"
        fail=1
    fi
done
[ $fail -eq 0 ] && echo "null test: v2 at rest is the eras' render, sample for sample" || echo "NULL TEST FAILED"
exit $fail
