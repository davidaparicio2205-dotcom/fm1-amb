# HALF-LIGHT v2.2: report

The decisions are in [V22_DECISIONS.md](V22_DECISIONS.md), the USB study in [USB_FUTURE.md](USB_FUTURE.md), and the
device's budget in [HARDWARE_BUDGET.md](HARDWARE_BUDGET.md).

## The firmware

Both packages are built by CI from `main` after the v2.2 merge, and are that run's *firmware* artifact:
- **`app/build/halflight.fwsc`**: the normal build.
- **`app/build/halflight-diag.fwsc`**: the diagnostics build. Setup's foot shows the audio load, xruns, RAM and the
  stacks' room. The Visuals page shows its frame rate in a corner, and the screen reader says it on Visuals and Setup.

**To load them:**
- **FM-1:** `python3 base/tools/fm1_install.py app/build/halflight.fwsc`, or fm1-base's web installer. The saved pieces
  are kept.
- **Emulator:** <https://joakimeriksson.github.io/fm1-emu/?fw=local&mhz=320>, **Open .fwsc…**, then **Start**.
- **Back to v2.1:** branch `backup-v21`, through its CI artifact or `./build.sh`. Its project (format 6) is the same
  layout, and v2.1 reads a v2.2 project as format 7, an unknown format: it would start from the recipes. Keep a
  backup of the pieces you love before going back.

## The controls

| Button | A | B | C |
|---|---|---|---|
| HOME | Garden: Tempo, Evolve, Motion, Drift | Mixer: Pad, Bells, Bass, Pulse | **EQ: Low, Low mid, High mid, High** |
| ENV · ARP · LFO · SEQ | the layer | its texture | |
| FX | Space | Master: Stop, Repeat, Res, Drive | Live: Mix, Decay, Wash, DJ filter |
| GLO | Setup: Root, Tune, MIDI out, Lights | **Visuals: Speed, Complexity, Zoom, Reactivity** | |
| SEL | Colour | | |

**New gestures** (both only on the EQ page):
- **HOME held + KNOB 1–4:** the band's frequency.
- **HOME + EDIT:** the EQ flat.

**Unchanged:**
- HOME + SELECT: the tempo.
- A button held: its card.
- SAVE held: the piece's recipe, and Live to neutral.
- REC held at power-on: the chip's update mode (`base/device/main_fm1.c:1315`). See "Update mode" below.
- Live on the keys.

## The EQ

![The EQ page](visuals/page-eq.png) ![HOME held: the frequencies](visuals/page-eq-freq.png)

| Knob | Band | Kind | Default | Frequency range |
|---|---|---|---|---|
| 1 | Low | shelf | 80 Hz | 40–250 Hz |
| 2 | Low mid | bell, Q 0.9 | 350 Hz | 160 Hz–1 kHz |
| 3 | High mid | bell, Q 0.9 | 3 kHz | 1–6.3 kHz |
| 4 | High | shelf | 10 kHz | 5–16 kHz |

- **Gain:** ±12 dB in half-dB steps. 0 dB is a true bypass: a flat EQ is the sound of v2.1, sample for sample.
- **Frequency:** hold HOME and turn the band's knob, a sixth of an octave a step. **Reset:** HOME + EDIT.
- **Where it sits:** at the very end, before the output's limiter. A boost brings the level down by its weighted
  average, so the sound doesn't jump out.
- **Global and saved:** the same for all eight pieces, kept by SAVE, and untouched by SAVE held.
- **The screen:** the curve as it moves, each band's point in its knob's colour, the output's level by band behind,
  and the exact values.

## The Visuals

![Each era, three moments](visuals/visuals-sheet.png)

GIFs: [After Dark](visuals/visuals-era1-after-dark.gif) · [Long Glow](visuals/visuals-era2-long-glow.gif) ·
[Clean Signal](visuals/visuals-era3-clean-signal.gif) · [Cut & Paste](visuals/visuals-era4-cut-and-paste.gif)

The whole screen, nothing but the figure.

**The figures:**
- a tunnel of polygons
- Sierpinski's triangle and carpet, zoomed into forever
- Koch's snowflake
- Pythagoras' tree
- kaleidoscopes of 6, 8 or 12 axes
- spirograph curves and the flower of life
- flat toy dials

Over all of them, a flat, playful drawing (OP-1 in spirit, nothing copied): bold strokes, round corner dots, solid
shapes.

| Era | Character |
|---|---|
| After Dark | white hairlines on black, slow, film grain |
| Long Glow | neon with a halo, breathing with the bass, sparks for the bells |
| Clean Signal | ink on white, mirrored, cut clean |
| Cut & Paste | ink on paper, cut into blocks that shift and swap on the pulse |

| What moves it | How |
|---|---|
| A chord change | the figure mutates; every 3–6 chords, another family |
| The kick | a small push of zoom and turn |
| The pad · the bass · the bells | the lines' brightness · their weight · sparks |
| The cuts · Live | glitches, strongest in Cut & Paste |

**The knobs:** Speed, Complexity, Zoom, Reactivity. They are global and saved. The detail follows the frame rate:
if a frame costs too much, the figure gives up a level of recursion until there is time again.

## Measurements

**The emulator (fm1-emu, strict, 320 MHz: the FM-1's lowest clock, HARDWARE_BUDGET.md), 2 min a run:**

| Run | Audio load, worst block | xruns | fps (lowest) | CPU guard |
|---|---|---|---|---|
| The 8 pieces, normal | 40–47 % | 0 | 28–30 (26) | never acted |
| The modes and pages | 47 % | 0 | 29 (26) | never acted |
| The 8 pieces at their worst (every texture, the EQ's four bands at +12, cuts at 100, Live's keys) | 47–58 % | 0 | 26–30 (26) | never acted |
| Visuals at its costliest, an era each (every knob at 100, the EQ at +12, a repeat held) | 47–51 % | 0 | 25–28 (22) | never acted |

At its very costliest and at the lowest clock, the frame rate dips for a moment to 22–23 while the detail adjusts.
The average stays at 25–28.

**The FM-1 itself** (the diagnostics build, the frame rate as its screen reader says it; an FM-1 at 360 MHz):

| Visuals | fps |
|---|---|
| After Dark (Monochrome), the knobs at their defaults | 28 |
| Long Glow (Pale Piano), the knobs at their defaults | 28 |
| Long Glow (Pale Piano), every knob at 100 | 25 |
| Clean Signal (Glass Choir), the knobs at their defaults | 27 |
| Cut & Paste (Fragments), the knobs at their defaults | 28 |

No crash was recorded in any of these.

**The EQ on the FM-1** (its USB audio recorded, 8 s each, Glass Choir):
- High at +12 dB: the band at 6–16 kHz 11 dB up against flat.
- Low between −12 and +12 dB: the band under 120 Hz moves by about 10 dB.

**Also checked on the FM-1:**
- the frequency gesture (Low from 80 to 112 Hz, the page held)
- HOME + EDIT (flat, the frequency kept)
- saved and kept over a restart
- SAVE held leaving the EQ
- the migration: a v2.1 project loaded with its piece, key and tempo, the EQ flat
- Visuals in all four eras, its card, leaving it
- HOME + SELECT still the tempo

**The host:**
- `tests/run_tests.sh`, with the new `eq_test.sh` and the scenarios `eq.amb` and `visuals.amb`: every band moves its
  part of the spectrum in all eight pieces, and the extremes stay finite and never hold the limiter.
- The null test against `backup-v21`, `backup-v2` and `backup-eras`: identical.
- ERA_BIBLE's targets and the 30-minute stability run: green in CI.

**Memory:**

| | Value |
|---|---|
| RAM `.data+.bss` | 95 304 B of 98 304 (3 000 free; v2.1: 94 900) |
| Pool | 332 208 B (unchanged) |
| Image | 196 068 B of 581 564 |

## Update mode: a correction

The help cards of OCT− and OCT+, and the README, say "OCT− + OCT+, 5 s: update mode". They come from AMB-1, and this
fm1-base has no such gesture while running: no code for it in `base/device` or `base/bsp`. Held 6 s on an FM-1 through
the remote, it did nothing.

What fm1-base does:
- **REC held at power-on:** the chip's update mode (`base/device/main_fm1.c:1315`).
- **OCT− + OCT+ held at power-on:** the panel's calibration (`main_fm1.c:1313`).

The cards' text was not changed in v2.2: it is left for you to decide.

## USB (summary of USB_FUTURE.md)

- **The Visuals on a computer:**
  - The screen mirror exists in fm1-base, but over USB-MIDI it would give the Visuals 5–12 fps at best and under 1 in
    busy eras. It also needs about 12 KB of RAM HALF-LIGHT doesn't have.
  - **Recommended:** the FM-1 sends its state (about 24 bytes, 30 times a second) and a web page draws the same
    figures in high resolution, from the same seed. About a week.
- **Four tracks into a DAW:**
  - Full-speed USB carries 4 stereo tracks of 16 bits (720 of 1 023 bytes a frame), but it needs about 12 KB more RAM
    and a change to fm1-base's descriptors.
  - **Recommended first:** stems rendered offline by the firmware's own engine on the computer, exactly aligned and in
    any resolution. About a day for the script.

## Checklist for your FM-1

Install **halflight-diag.fwsc** first.
1. **The EQ, each band.** HOME three times. Turn each knob both ways and listen: Low (the bass), Low mid (the body),
   High mid (presence), High (air).
2. **The frequency gesture.** Hold HOME and turn a knob: the cells show Hz, and the sound's focus moves. Let go: you
   stay on the EQ.
3. **The reset.** HOME + EDIT: flat. Turn a band, SAVE, switch off and on: kept. Hold SAVE: the piece goes back to its
   recipe, and the EQ stays.
4. **Visuals in the four eras.** GLO twice, in a piece of each era. The corner shows the fps: expect 24 or more. Turn
   Complexity to 100 too.
5. **Saving and restarting.** The Visuals' knobs and the EQ are kept, the pieces as you left them.
6. **The migration.** Your v2.1 pieces came through (checked on yours: Glass Choir, G Mixolydian, tempo 72).
7. **Update mode.** Hold REC while switching on: the chip's update mode, which the installer reaches. (The installer
   also reaches the running firmware directly over USB: every install of v2.2 went that way.)
8. **Then the normal build:** install halflight.fwsc, the same, without the diagnostics.
