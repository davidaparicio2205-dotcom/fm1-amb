# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 David (davidaparicio2205-dotcom)
"""v2.1's three layout proposals, as mock-ups made from the firmware's own screens (docs/visuals: a still of each era,
the Mixer and Live), so the scenes and palettes stay exactly as they are and only the layout around them changes.
Each proposal: the four eras, the Mixer and Live, in docs/visuals/layouts/. The proposal built (A) is then shot from
the firmware itself by tools/capture_visuals.py.

  A "Rack":     the knobs on top as a row of four cells, the scene in the middle, a status strip at the bottom (the
                piece, the key, the tempo, then the page and its layers as tabs)
  B "Readout":  a thin top line (the piece, the tempo); the scene; the four values as horizontal bars, a row each,
                with the page as a vertical tab at the right
  C "Cells":    the header as it was; the four values as tall cells with a large number and a colour bar, no rings

    python3 tools/layout_mocks.py          (needs Pillow; tools/capture_visuals.py first)
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
VIS = ROOT / "docs/visuals"
OUT = VIS / "layouts"
FONT = ROOT / "base/assets/fonts/BarlowSemiCondensed-SemiBold.ttf"
F9, F12, F20 = (ImageFont.truetype(str(FONT), s) for s in (9, 12, 20))
STILLS = ["piece1-monochrome.png", "piece3-pale-piano.png", "piece5-glass-choir.png", "piece7-fragments.png"]
# per still: the page's four knobs (name, value, 0..1) as shown in its knob strip
KNOBS = {"garden": [("TEMPO", "64", 0.38), ("EVOLVE", "20", 0.2), ("MOTION", "45", 0.45), ("DRIFT", "2:13", 0.7)],
         "mixer": [("PAD", "60", 0.6), ("BELLS", "34", 0.34), ("BASS", "44", 0.44), ("PULSE", "26", 0.26)],
         "live": [("MIX", "100", 1.0), ("DECAY", "0", 0.0), ("WASH", "40", 0.4), ("DJ", "LP 20", 0.3)]}


def tiles():
    """(screen, page name, knobs) for the four eras, the Mixer (era 2) and Live (era 3)"""
    out = [(Image.open(VIS / s).convert("RGB"), "GARDEN", KNOBS["garden"]) for s in STILLS]
    sheet = [Image.open(VIS / f"layers-era{e}-{n}.png").convert("RGB") for e, n in
             ((2, "long-glow"), (3, "clean-signal"))]
    out.append((sheet[0].crop((0, 0, 240, 240)), "MIXER", KNOBS["mixer"]))
    out.append((sheet[1].crop((2 * 248, 248, 2 * 248 + 240, 488)), "LIVE", KNOBS["live"]))
    return out


def colours(screen):
    """the era's background, text, dim and the four knobs' colours, sampled from its own knob strip"""
    bg = screen.getpixel((2, 236))
    text = (236, 236, 240) if sum(bg) < 384 else (24, 22, 30)   # the era's text: light on dark, ink on light
    dim = tuple((2 * a + b) // 3 for a, b in zip(text, bg))
    ks = []
    for i in range(4):                             # each knob's ring: its most saturated pixel
        best, bs = text, -1
        for x in range(i * 60 + 14, i * 60 + 46):
            for y in range(196, 226):
                p = screen.getpixel((x, y))
                s = max(p) - min(p) + abs(sum(p) - sum(bg)) // 6
                if s > bs:
                    best, bs = p, s
        ks.append(best)
    return bg, text, dim, ks


def layout_a(screen, page, knobs):
    bg, text, dim, ks = colours(screen)
    im = Image.new("RGB", (240, 240), bg)
    d = ImageDraw.Draw(im)
    for i, (n, v, f) in enumerate(knobs):          # the knobs on top: four cells
        x = i * 60
        if i:
            d.line((x, 4, x, 54), fill=dim)
        d.text((x + 5, 2), n, font=F9, fill=dim)
        d.text((x + 5, 14), v, font=F20, fill=text)
        d.rectangle((x + 5, 44, x + 55, 47), fill=tuple(c // 3 for c in ks[i]))
        d.rectangle((x + 5, 44, x + 5 + int(50 * f), 47), fill=ks[i])
    im.paste(screen.crop((0, 28, 240, 172)), (0, 58))
    d.line((0, 203, 240, 203), fill=dim)           # the status strip
    im.paste(screen.crop((0, 0, 240, 22)).resize((240, 22)), (0, 205))
    d.text((6, 226), page, font=F9, fill=text)
    for k, t in enumerate("AB"):
        x = 60 + k * 12
        if k == (1 if page in ("MIXER", "LIVE") else 0):
            d.rectangle((x - 2, 226, x + 8, 237), fill=text)
            d.text((x, 226), t, font=F9, fill=bg)
        else:
            d.text((x, 226), t, font=F9, fill=dim)
    for k in range(8):
        d.ellipse((150 + k * 10, 229, 155 + k * 10, 234), fill=text if k == 0 else dim)
    return im


def layout_b(screen, page, knobs):
    bg, text, dim, ks = colours(screen)
    im = Image.new("RGB", (240, 240), bg)
    d = ImageDraw.Draw(im)
    im.paste(screen.crop((0, 4, 240, 22)), (0, 0))
    im.paste(screen.crop((0, 28, 240, 172)), (0, 20))
    for i, (n, v, f) in enumerate(knobs):          # four rows: name, bar, value
        y = 168 + i * 18
        d.text((4, y), n, font=F9, fill=dim)
        d.rectangle((48, y + 6, 178, y + 9), fill=tuple(c // 3 for c in ks[i]))
        d.rectangle((48, y + 6, 48 + int(130 * f), y + 9), fill=ks[i])
        d.text((184, y - 1), v, font=F12, fill=text)
    d.rectangle((222, 166, 239, 239), fill=text)   # the page, as a vertical tab
    tab = Image.new("RGB", (72, 16), text)
    ImageDraw.Draw(tab).text((4, 1), page, font=F9, fill=bg)
    im.paste(tab.rotate(90, expand=True), (223, 167))
    return im


def layout_c(screen, page, knobs):
    bg, text, dim, ks = colours(screen)
    im = Image.new("RGB", (240, 240), bg)
    d = ImageDraw.Draw(im)
    im.paste(screen.crop((0, 0, 240, 172)), (0, 0))
    for i, (n, v, f) in enumerate(knobs):          # tall cells: a large number, a colour bar
        x = i * 60 + 2
        d.rectangle((x, 176, x + 55, 236), outline=dim)
        d.text((x + 4, 178), n, font=F9, fill=dim)
        d.text((x + 4, 194), v, font=F20, fill=text)
        d.rectangle((x + 1, 230, x + 54, 235), fill=tuple(c // 3 for c in ks[i]))
        d.rectangle((x + 1, 230, x + 1 + int(53 * f), 235), fill=ks[i])
    return im


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    ts = tiles()
    for name, fn in (("A-rack", layout_a), ("B-readout", layout_b), ("C-cells", layout_c)):
        ims = [fn(*t) for t in ts]
        s = Image.new("RGB", (3 * 248 - 8, 2 * 248 - 8), (0, 0, 0))
        for i, im in enumerate(ims):
            s.paste(im, ((i % 3) * 248, (i // 3) * 248))
        s.save(OUT / f"layout-{name}.png")
    print(f"layouts in {OUT}")


if __name__ == "__main__":
    main()
