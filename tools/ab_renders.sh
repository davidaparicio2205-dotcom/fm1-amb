#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
# Before and after, to listen to: every piece rendered by the engine of REF (A: the eras before v2, backup-eras) and by
# this one (B: v2 at its recipes, the era's cuts in), 60 s each, the same seed, into app/build/ab/NN-name-A.wav / -B.wav.
#   tools/ab_renders.sh [REF] [SECONDS]
set -eu
cd "$(dirname "$0")/.."
REF="${1:-backup-eras}"
SECS="${2:-60}"
CC="${CC:-cc}"
T=app/build/ab
mkdir -p "$T/ref/app/dsp" "$T/ref/tests/host"
for f in app/dsp/amb.c app/dsp/amb.h tests/host/render.c; do
    git show "$REF:$f" > "$T/ref/$f"
done
FL="-O2 -ffp-contract=off -std=c99 -DEN_HOST -Ibase/include"
$CC $FL -I"$T/ref/app/dsp" -o "$T/render_a" "$T/ref/tests/host/render.c" "$T/ref/app/dsp/amb.c" -lm
$CC $FL -Iapp/dsp -o "$T/render_b" tests/host/render.c app/dsp/amb.c -lm
set -- monochrome night-bus pale-piano neon-fog glass-choir glitch-garden fragments static-folk
p=0
for n in "$@"; do
    "$T/render_a" $p "$SECS" --master 2048 --wav "$T/0$((p + 1))-$n-A.wav" > /dev/null
    "$T/render_b" $p "$SECS" --master 2048 --wav "$T/0$((p + 1))-$n-B.wav" --json "$T/0$((p + 1))-$n-B.json" > /dev/null
    echo "  0$((p + 1))-$n: A and B"
    p=$((p + 1))
done
rm -rf "$T/ref" "$T/render_a" "$T/render_b"
