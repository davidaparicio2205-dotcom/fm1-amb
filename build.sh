#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Charles Vestal
# Build AMB-1 with fm1-base (base/, a git submodule).
#   ./build.sh [--release X.Y] [--host | --web]
#   ./build.sh --diag [--host]   the diagnostics build: app/build/halflight-diag.fwsc (Setup: load avg, RAM, stacks)
#   JIELI_TOOLCHAIN  JieLi Linux toolchain (default: ~/.jieli/toolchain)
#   AC79_SDK         JieLi AC79 SDK checkout (default: ~/fw-AC79_AIoT_SDK)
#   PYTHON           a Python with Pillow (and libraqm, for the fonts)
set -e
cd "$(dirname "$0")"
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
PY="${PYTHON:-python3}"
[ -f base/tools/build.py ] || { echo "build.sh: no fm1-base in base/ (git submodule update --init --recursive)"; exit 1; }
"$PY" -c 'import PIL' 2>/dev/null || { echo "build.sh: $PY has no Pillow (pip3 install Pillow)"; exit 1; }
if [ "${1:-}" = "--diag" ]; then             # the diagnostics build: halflight-diag.fwsc (app/diag.h set to 1, the
    shift                                      # stacks painted: crash_history), from a copy of the app
    D=build/diag
    rm -rf "$D" && mkdir -p "$D"
    cp -R app "$D/app"
    rm -rf "$D/app/build"
    printf '#define HL_DIAG 1\n' > "$D/app/diag.h"
    sed -i.bak 's/^name = "HALFLIGHT"/name = "HALFLIGHT-DIAG"/' "$D/app/fm1.toml" && rm -f "$D/app/fm1.toml.bak"
    printf '\ncrash_history = true         # (the diagnostics build: the stacks painted, their room on Setup)\n' >> "$D/app/fm1.toml"
    "$PY" base/tools/build.py "$D/app" "$@"
    if [ -f "$D/app/build/halflight-diag.fwsc" ]; then
        mkdir -p app/build
        cp "$D/app/build/halflight-diag.fwsc" app/build/halflight-diag.fwsc
        echo "build.sh: app/build/halflight-diag.fwsc"
    fi
    exit 0
fi
exec "$PY" base/tools/build.py app "$@"
