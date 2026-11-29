# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
"""v2.4, the EQs' own measure: what a band moves in the output's spectrum at its centre (render.c's third octaves).

    python3 tests/host/eq_center.py BASE.json EQ.json HZ    prints the change at HZ's third octave (dB), and how far
                                                            that third octave sits under the loudest (dB)
"""
import json
import math
import sys


def third(d, hz):
    t = d["third_oct_db"]
    i = max(0, min(len(t) - 1, round(3 * math.log2(hz / d["third_oct_hz0"]))))
    return t[i], max(t)


b, top = third(json.load(open(sys.argv[1])), float(sys.argv[3]))
u, _ = third(json.load(open(sys.argv[2])), float(sys.argv[3]))
print("%.2f %.1f" % (u - b, top - b))
