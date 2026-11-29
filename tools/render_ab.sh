#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
# The renders to listen to (the engine itself, offline: tests/host/render.c), a minute a piece:
#   app/build/ab/v24/pieceN-v23.wav and pieceN-v24.wav     each piece as REF (backup-v23) renders it, and as this one
#                                                         does (the same seed: what differs is the drums, v2.2's again)
#   app/build/ab/v24/pieceN-eqlow-v23.wav, -v24.wav       the general EQ's Low at +12 dB, as v2.3 heard it (half of it,
#                                                         the whole mix down) and as v2.4 does
#   app/build/ab/v24/pieceN-deqhi-v23.wav, -v24.wav       the drum EQ's High at -12 dB: v2.3's left the tails bright
#   app/build/ab/piano/pieceN-bells.wav, -piano.wav, -felt.wav   each piece with the bells' three voices
#   tools/render_ab.sh [REF] [SECONDS]
set -eu
cd "$(dirname "$0")/.."
REF="${1:-backup-v23}"
SECS="${2:-60}"
CC="${CC:-cc}"
T="app/build/ab"
mkdir -p "$T/ref/app/dsp" "$T/ref/tests/host" "$T/v24" "$T/piano"
for f in app/dsp/amb.c app/dsp/amb.h tests/host/render.c; do
    git show "$REF:$f" > "$T/ref/$f"
done
FL="-O2 -ffp-contract=off -std=c99 -DEN_HOST -Ibase/include"
$CC $FL -I"$T/ref/app/dsp" -o "$T/render_ref" "$T/ref/tests/host/render.c" "$T/ref/app/dsp/amb.c" -lm
$CC $FL -Iapp/dsp -o "$T/render" tests/host/render.c app/dsp/amb.c -lm
for p in 0 1 2 3 4 5 6 7; do
    "$T/render_ref" $p "$SECS" --master 2048 --wav "$T/v24/piece$p-v23.wav" > "$T/v24/piece$p-v23.json"
    "$T/render" $p "$SECS" --master 2048 --wav "$T/v24/piece$p-v24.wav" > "$T/v24/piece$p-v24.json"
    "$T/render_ref" $p "$SECS" --master 2048 --eq 0:24:80 --wav "$T/v24/piece$p-eqlow-v23.wav" > /dev/null
    "$T/render" $p "$SECS" --master 2048 --eq 0:24:80 --wav "$T/v24/piece$p-eqlow-v24.wav" > /dev/null
    "$T/render_ref" $p "$SECS" --master 2048 --set 61=-24 --wav "$T/v24/piece$p-deqhi-v23.wav" > /dev/null
    "$T/render" $p "$SECS" --master 2048 --set 61=-24 --wav "$T/v24/piece$p-deqhi-v24.wav" > /dev/null
    for v in 0 1 2; do
        n=$(echo "bells piano felt" | cut -d' ' -f$((v + 1)))
        "$T/render" $p "$SECS" --master 2048 --set 66=$v --wav "$T/piano/piece$p-$n.wav" > "$T/piano/piece$p-$n.json"
    done
    echo "  piece $p: $(python3 -c "import json;a=json.load(open('$T/v24/piece$p-v23.json'));b=json.load(open('$T/v24/piece$p-v24.json'));print(a['name'], 'loudness %+.2f dB, 45-250 Hz %+.1f dB, 2-6 kHz %+.1f dB' % (b['lufs']-a['lufs'], b['band_45_250']-a['band_45_250'], b['band_2k_6k']-a['band_2k_6k']))")"
done
rm -rf "$T/ref" "$T/render_ref" "$T/render"
echo "renders in $T/v24 and $T/piano"
