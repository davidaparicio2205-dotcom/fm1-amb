#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
"""The eras' screens captured from the host simulator (the firmware's own UI code, app/build/host/halflight_host):
for each piece, a few seconds at 30 frames a second after it has grown for a while, as a GIF, a still and a contact
sheet of every era; plus the intro, a change of era, every page over a scene and (v2) the layers' pages in every era.
Into docs/visuals/ (or OUTDIR).

  tools/capture_visuals.py [OUTDIR]          (needs Pillow; ./build.sh --host first)
  tools/capture_visuals.py --v22 [OUTDIR]    (v2.2's alone: the Visuals page in each era as GIFs, the EQ page)
"""
import subprocess
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
HOST = ROOT / "app/build/host/halflight_host"
V22 = "--v22" in sys.argv
ARGS = [a for a in sys.argv[1:] if a != "--v22"]
OUT = Path(ARGS[0]) if ARGS else ROOT / "docs/visuals"
WORK = ROOT / "app/build/capture"
ERAS = ["after-dark", "long-glow", "clean-signal", "cut-and-paste"]
NAMES = ["Monochrome", "Night Bus", "Pale Piano", "Neon Fog", "Glass Choir", "Glitch Garden", "Fragments", "Static Folk"]
FRAME_MS = 33
FRAMES = 90                                       # 3 s


def run(script, name):
    WORK.mkdir(parents=True, exist_ok=True)
    (WORK / f"{name}.amb").write_text(script)
    subprocess.run([str(HOST), str(WORK / f"{name}.amb"), str(WORK)], check=True, stdout=subprocess.DEVNULL)


def gif(frames, path, scale=1):
    ims = [Image.open(f).convert("RGB") for f in frames]
    if scale != 1:
        ims = [i.resize((i.width * scale, i.height * scale), Image.NEAREST) for i in ims]
    ims[0].save(path, save_all=True, append_images=ims[1:], duration=FRAME_MS, loop=0, optimize=True)


def sheet(files, path, cols, scale=1, pad=8, bg=(0, 0, 0)):
    ims = [Image.open(f).convert("RGB") for f in files]
    w, h = ims[0].size
    rows = (len(ims) + cols - 1) // cols
    s = Image.new("RGB", (cols * (w + pad) - pad, rows * (h + pad) - pad), bg)
    for i, im in enumerate(ims):
        s.paste(im, ((i % cols) * (w + pad), (i // cols) * (h + pad)))
    if scale != 1:
        s = s.resize((s.width * scale, s.height * scale), Image.NEAREST)
    s.save(path)


def v22():
    """v2.2: the Visuals page (GLO twice) in each era, 4 s as a GIF (at half rate: 15 frames a second) and a still,
    the knobs at their defaults then Complexity up; and the EQ page with a few bands turned"""
    script = ["wait 2000", "tap GLO", "tap GLO"]
    for e in range(4):
        if e:
            script.append("turn PRESET 2")
        script.append("wait 9000")
        for f in range(60):
            script += [f"shot vis{e}_{f:03d}.png", "wait 66"]
    run("\n".join(script) + "\n", "visuals")
    for e in range(4):
        frames = [WORK / f"vis{e}_{f:03d}.png" for f in range(60)]
        ims = [Image.open(f).convert("RGB") for f in frames]
        ims[0].save(OUT / f"visuals-era{e + 1}-{ERAS[e]}.gif", save_all=True, append_images=ims[1:], duration=66,
                    loop=0, optimize=True)
        Image.open(frames[30]).save(OUT / f"visuals-era{e + 1}-{ERAS[e]}.png")
    sheet([WORK / f"vis{e}_{f:03d}.png" for e in range(4) for f in (0, 20, 40)], OUT / "visuals-sheet.png", 6)
    script = ["wait 2000", "tap HOME", "tap HOME", "spin K1 6", "spin K2 -5", "spin K3 8", "spin K4 -10",
              "wait 1500", "shot eq.png", "press HOME", "spin K2 3", "wait 300", "shot eq_freq.png", "release HOME"]
    run("\n".join(script) + "\n", "eq")
    for n in ("eq", "eq_freq"):
        Image.open(WORK / f"{n}.png").save(OUT / f"page-{n.replace('_', '-')}.png")


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    if V22:
        v22()
        print(f"visuals in {OUT}")
        return
    # every piece: grown for 20 s, then 3 s of frames
    script = ["wait 2000"]
    for p in range(8):
        if p:
            script.append("turn PRESET 1")
        script.append("wait 20000")
        for f in range(FRAMES):
            script += [f"shot p{p}_{f:03d}.png", f"wait {FRAME_MS}"]
    run("\n".join(script) + "\n", "pieces")
    stills = []
    for p in range(8):
        frames = [WORK / f"p{p}_{f:03d}.png" for f in range(FRAMES)]
        slug = NAMES[p].lower().replace(" ", "-")
        gif(frames, OUT / f"piece{p + 1}-{slug}.gif")
        still = OUT / f"piece{p + 1}-{slug}.png"
        Image.open(frames[45]).save(still)
        stills.append(still)
        if p % 2 == 0:
            Image.open(frames[45]).save(OUT / f"era{p // 2 + 1}-{ERAS[p // 2]}.png")
    sheet(stills, OUT / "contact-sheet.png", 4)
    # the intro, and a change of era (the dissolve), frame by frame
    script = []
    for f in range(60):
        script += [f"shot intro_{f:03d}.png", f"wait {FRAME_MS}"]
    script += ["wait 8000"]
    for e in range(3):
        script.append("turn PRESET 2")
        for f in range(36):
            script += [f"shot change{e}_{f:03d}.png", f"wait {FRAME_MS}"]
        script.append("wait 6000")
    run("\n".join(script) + "\n", "intro")
    gif([WORK / f"intro_{f:03d}.png" for f in range(60)], OUT / "intro.gif")
    gif([WORK / f"change{e}_{f:03d}.png" for e in range(3) for f in range(36)], OUT / "era-changes.gif")
    sheet([WORK / f"change0_{f:03d}.png" for f in range(0, 36, 6)], OUT / "era-change-frames.png", 6)
    # every page over each era's scene (legibility)
    script = ["wait 2000"]
    pages = ["HOME", "ENV", "ARP", "LFO", "SEQ", "FX", "GLO", "SEL"]
    for e in range(4):
        if e:
            script.append("turn PRESET 2")
        script.append("wait 12000")
        for k, b in enumerate(pages):
            script += [f"tap {b}", "wait 400", f"shot page{e}_{k}.png"]
    run("\n".join(script) + "\n", "pages")
    for e in range(4):
        sheet([WORK / f"page{e}_{k}.png" for k in range(8)], OUT / f"pages-era{e + 1}-{ERAS[e]}.png", 4)
    # v2: the layers' pages (the Mixer, the textures, the Master, Live) in each era, a few values turned so their
    # drawings show something: the Master's filters, Live's wash and a repeat, the textures' shapes
    script = ["wait 2000"]
    layers = [("HOME", 1, []), ("ENV", 1, ["spin K3 60", "spin K4 -20"]), ("ARP", 1, ["spin K1 20", "spin K2 50"]),
              ("LFO", 1, ["spin K1 60", "spin K4 70"]), ("SEQ", 1, ["spin K1 20", "spin K4 40"]),
              ("FX", 1, ["spin K1 30", "spin K2 -45", "spin K3 50"]), ("FX", 2, ["spin K1 3", "spin K3 40",
                                                                                  "spin K4 -20"])]
    for e in range(4):
        if e:
            script.append("turn PRESET 2")
        script.append("wait 12000")
        for k, (b, n, turns) in enumerate(layers):
            script += ["tap GLO"] + [f"tap {b}"] * (n + 1) + turns + ["wait 1500", f"shot layer{e}_{k}.png"]
            if b == "FX" and n == 2:
                script += ["spin K1 -3", "spin K3 -40", "spin K4 20"]
    run("\n".join(script) + "\n", "layers")
    for e in range(4):
        sheet([WORK / f"layer{e}_{k}.png" for k in range(len(layers))], OUT / f"layers-era{e + 1}-{ERAS[e]}.png", 4)
    sheet([WORK / f"layer{e}_{k}.png" for e in range(4) for k in (0, 5, 6)], OUT / "modules-sheet.png", 6)
    v22()
    print(f"visuals in {OUT}")


if __name__ == "__main__":
    main()
