#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
# v2.3's renders to listen to (the engine itself, offline: tests/host/render.c), a minute a piece:
#   app/build/ab/v23/pieceN-v22.wav and pieceN-v23.wav   each piece as backup-v22 renders it, and as this one does (the
#                                                         same seed: what differs is v2.3's chosen changes, the drums'
#                                                         weight and the pad's flares)
#   app/build/ab/piano/pieceN-bells.wav, -piano.wav, -felt.wav   each piece with the bells' three voices
#   tools/render_ab.sh [REF] [SECONDS]
set -eu
cd "$(dirname "$0")/.."
REF="${1:-backup-v22}"
SECS="${2:-60}"
CC="${CC:-cc}"
T="app/build/ab"
mkdir -p "$T/ref/app/dsp" "$T/ref/tests/host" "$T/v23" "$T/piano"
for f in app/dsp/amb.c app/dsp/amb.h tests/host/render.c; do
    git show "$REF:$f" > "$T/ref/$f"
done
FL="-O2 -ffp-contract=off -std=c99 -DEN_HOST -Ibase/include"
$CC $FL -I"$T/ref/app/dsp" -o "$T/render_ref" "$T/ref/tests/host/render.c" "$T/ref/app/dsp/amb.c" -lm
$CC $FL -Iapp/dsp -o "$T/render" tests/host/render.c app/dsp/amb.c -lm
for p in 0 1 2 3 4 5 6 7; do
    "$T/render_ref" $p "$SECS" --master 2048 --wav "$T/v23/piece$p-v22.wav" > "$T/v23/piece$p-v22.json"
    "$T/render" $p "$SECS" --master 2048 --wav "$T/v23/piece$p-v23.wav" > "$T/v23/piece$p-v23.json"
    for v in 0 1 2; do
        n=$(echo "bells piano felt" | cut -d' ' -f$((v + 1)))
        "$T/render" $p "$SECS" --master 2048 --set 66=$v --wav "$T/piano/piece$p-$n.wav" > "$T/piano/piece$p-$n.json"
    done
    echo "  piece $p: $(python3 -c "import json;a=json.load(open('$T/v23/piece$p-v22.json'));b=json.load(open('$T/v23/piece$p-v23.json'));print(a['name'], 'loudness %+.2f dB, 45-250 Hz %+.1f dB, 2-6 kHz %+.1f dB' % (b['lufs']-a['lufs'], b['band_45_250']-a['band_45_250'], b['band_2k_6k']-a['band_2k_6k']))")"
done
rm -rf "$T/ref" "$T/render_ref" "$T/render"
echo "renders in $T/v23 and $T/piano"
