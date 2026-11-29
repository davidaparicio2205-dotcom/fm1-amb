#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
# The null test: this engine at rest renders every piece sample for sample as the engine of REF did, the same seed, the
# same compiler. REF backup-v2 (v2): at the recipes, and with the cuts off. REF backup-eras (before v2): this side's
# cuts off (the eras had none). This side is built with HL_V22=1: v2.3's chosen change to the sound (the pad's flares
# tamed, docs/V23_DECISIONS.md) off, so the rest is proved unchanged. (v2.4) And the drums alone, the drum EQ flat, as
# this side is built for the FM-1 (no switch): v2.2's, sample for sample.
#   tools/null_test.sh [REF] [SECONDS]
set -eu
cd "$(dirname "$0")/.."
REF="${1:-backup-v2}"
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
$CC $FL -DHL_V22=1 -Iapp/dsp -o "$T/render_v2" tests/host/render.c app/dsp/amb.c -lm   # (v2.3's chosen change to the
# sound, the pad's flares tamed, off: everything else the same, sample for sample)
$CC $FL -Iapp/dsp -o "$T/render_now" tests/host/render.c app/dsp/amb.c -lm   # (as built for the FM-1: the drums)
fail=0
# a REF that knows the era's cuts (v2 on): compared with its recipes as they are, and with the cuts off; one from
# before them (the eras): with the cuts off on this side only
if grep -q -- "--cuts-off" "$T/ref/tests/host/render.c"; then MODES="recipe cuts-off drums"; else MODES="eras"; fi
for m in $MODES; do
    for p in 0 1 2 3 4 5 6 7; do
        case $m in
        recipe) a=""; b="" ;;
        cuts-off) a="--cuts-off"; b="--cuts-off" ;;
        eras) a=""; b="--cuts-off" ;;
        drums) a="--solo pulse"; b="--solo pulse" ;;
        esac
        "$T/render_ref" $p "$SECS" --wav "$T/ref$p.wav" $a > /dev/null
        if [ $m = drums ]; then
            "$T/render_now" $p "$SECS" --wav "$T/v2$p.wav" $b > /dev/null
        else
            "$T/render_v2" $p "$SECS" --wav "$T/v2$p.wav" $b > /dev/null
        fi
        if cmp -s "$T/ref$p.wav" "$T/v2$p.wav"; then
            echo "  null  piece $p ($m): identical"
        else
            echo "  DIFF  piece $p ($m)"
            fail=1
        fi
    done
done
[ $fail -eq 0 ] && echo "null test: at rest, the render of $REF, sample for sample" || echo "NULL TEST FAILED"
exit $fail
