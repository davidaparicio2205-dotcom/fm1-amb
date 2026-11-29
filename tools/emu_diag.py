# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
"""Reads what HALF-LIGHT leaves for the emulator gate in fm1-live's RAM dump (FM1_DUMPRAM): app/visuals.c's hl_diag,
found by its magic. Prints it as one JSON object: the audio load now and at its worst (%), the xruns, the main band's
frame rate now and its lowest a second after the first 5 s, the page, the render's parts at their worst (us), the
main band's drawing (ms, smoothed and at worst), the UI's frames a second, and the CPU guard's steps (now, at most).

    python3 tools/emu_diag.py RAM.bin
"""
import json
import struct
import sys

PARTS = ["pad", "bass", "bells", "drums", "space", "master_live", "cuts"]


def read(path):
    data = open(path, "rb").read()
    at = data.find(b"HLDIAG01")
    if at < 0:
        return {"error": "no HLDIAG01 in the dump"}
    n = 6 + 2 * len(PARTS) + 11
    v = struct.unpack_from("<%dI" % n, data, at + 8)
    d = {"cpu_now": v[0], "cpu_max": v[1], "xruns": v[2], "fps": v[3], "fps_min": v[4], "view": v[5]}
    d["part_max_us"] = {p: round(v[6 + i] / 24.0, 1) for i, p in enumerate(PARTS)}
    d["part_last_us"] = {p: round(v[6 + len(PARTS) + i] / 24.0, 1) for i, p in enumerate(PARTS)}
    k = 6 + 2 * len(PARTS)
    d["draw_avg_ms"], d["draw_max_ms"], d["ui_fps"] = round(v[k] / 24000.0, 2), round(v[k + 1] / 24000.0, 2), v[k + 2]
    d["guard"], d["guard_max"] = v[k + 3], v[k + 4]
    d["cpu_avg"] = round(v[k + 5] / v[k + 6], 1) if v[k + 6] else None
    d["cuts"], d["cut_why"], d["cut_set"] = v[k + 7], v[k + 8], v[k + 9]   # (v2.4) the era's cuts begun, why none now
    d["save_xruns"] = v[k + 10]                  # (v2.4.1) a save's flash erase's, within xruns
    return d


if __name__ == "__main__":
    print(json.dumps(read(sys.argv[1])))
