# HALF-LIGHT v2.1: report

The decisions are in [V21_DECISIONS.md](V21_DECISIONS.md) and the device's budget, with its sources, in
[HARDWARE_BUDGET.md](HARDWARE_BUDGET.md).

## The firmware

Both packages are built by CI from `main` after the v2.1 merge, and are that run's *firmware* artifact:
- **`app/build/halflight.fwsc`**: the normal build.
- **`app/build/halflight-diag.fwsc`**: the diagnostics build. Its Setup page (GLO) adds a line with the average
  audio load, the RAM left and both stacks' room.

**To load them:**
- **Emulator:** open <https://joakimeriksson.github.io/fm1-emu/?fw=local&mhz=120>, choose **Open .fwsc…**, then
  **Start**. Choose 320 or 360 MHz there to hear it as the FM-1 runs.
- **FM-1:** `python3 base/tools/fm1_install.py app/build/halflight.fwsc`, or fm1-base's web installer. The
  diagnostics build installs the same way and replaces the normal one, since they share one identity. The saved
  pieces are kept.
- **Back to v2:** branch `backup-v2`, through its CI artifact or `./build.sh`. Back to the eras: `backup-eras`.

## The fixes, and the test of each

Each was reproduced first by a test that failed, then fixed. Both tests are in `tests/run_tests.sh`, in CI.

| Fix | Test | Before | After |
|---|---|---|---|
| The Master's HP and LP and the DJ filter were not heard | `tests/host/filters_test.sh`: every piece at a busy, normal load, each filter turned | 0.0 dB of change; the CPU guard had opened the filters | the band past each cutoff 7–36 dB down, in all eight pieces; the guard untouched |
| Stop hung in silence | `tests/host/tapestop_test.py`: Stop at 100 for 30 s then let go, 100 times; and eased to 30 after running out of tape | a click (step 0.285 against the piece's 0.118); silent and stuck when eased | back within 180 ms every time, the largest step 0.139, never silent |

What changed:
- **The guard** now acts only against a real risk of an xrun. It sets aside only the least audible extras (Air,
  Crush's hold, new cuts, the bass's Grain and Drive), never what you play, and **LOAD** shows while it does.
- **The tape stop** keeps its curve, bottoms at a twentieth of the speed instead of a dead stop, re-catches the tape
  through a 3 ms dip, and spins back up when let go.

## Live on the keys

FX three times. The keys then play Live while held, and the scale is never touched from them. MIDI notes do the same
on this page (F3 = 53).

```
 black:   F#3 REVERSE   G#3 PITCH DOWN   A#3 DRUMS ONLY        C#4 CRUSH   D#4 GATE
 white: F3 1/4  G3 1/8  A3 1/16  B3 1/32  C4 1/8 TRIPLET  D4 STOP  E4 STOP FAST
```

- Of several keys held, the last pressed plays; let it go and the one before comes back.
- Leaving Live, a piece change, SAVE held or a restart: everything back to neutral.
- The knobs: **Mix** (the repeat against the live sound), **Decay** (each pass quieter), **Wash**, **DJ filter**.
- The screen shows the keyboard's map, the key playing lit.

## The FM-1's real budget (summary of HARDWARE_BUDGET.md)

**The hardware, with sources:**
- **Clock:** the FM-1 runs at **360 MHz** (320 MHz under m-bootloader) (`fm1_clock.h:5-10`). The earlier "240 MHz"
  was wrong, and the emulator's 120 MHz is a third of it.
- **Load timebase:** TIMER4 at 24 MHz.
- **Audio block:** 256 frames (5.8 ms).
- **RAM:** `.data+.bss` 96 KiB. The stacks are separate (main 24 320 B, interrupts 7 936 B), and there is no heap.
- **Pool:** 344 064 B.
- **App slot:** 581 564 B.
- **Second core:** available, not used (not needed, and not tested here).

**How it is measured.** The budget is measured in fm1-emu's strict mode (each instruction's measured cycles and the
flash cache's misses) at **320 MHz**, the FM-1's lowest clock: `MHZ=320 STRICT=1 tools/emulator_check.sh`.

**Final measurements, v2.1 at 320 MHz strict, 2 min per run.** "End" is the load at the end of the run, "Average"
the mean over it, "Worst" the highest block.

| Piece | Normal: end / average / worst | Worst case: end / average / worst | xruns | fps (lowest) |
|---|---|---|---|---|
| Monochrome | 33 / 35 / 41 % | 38 / 39 / 46 % | 0 | 30 (27) |
| Night Bus | 32 / 35 / 44 % | 40 / 43 / 55 % | 0 | 27–30 (26) |
| Pale Piano | 30 / 27 / 39 % | 35 / 35 / 43 % | 0 | 29–30 (27) |
| Neon Fog | 33 / 34 / 43 % | 39 / 39 / 50 % | 0 | 28 (27) |
| Glass Choir | 32 / 35 / 43 % | 44 / 40 / 50 % | 0 | 27–29 (27) |
| Glitch Garden | 41 / 40 / 44 % | 43 / 47 / 53 % | 0 | 28–29 (26) |
| Fragments | 41 / 40 / 45 % | 41 / 43 / 50 % | 0 | 27–28 (26) |
| Static Folk | 43 / 40 / 46 % | 46 / 45 / 53 % | 0 | 27–28 (26) |

- **The worst case** is every texture, the Master, Wash and the cuts at their costliest, and Live's keys held in
  turn.
- **The worst block is at most 55 %** against the 85 % limit, with **0 xruns**, and the guard never acted.
- **The modes run** reached 45 % at worst.
- **The screen** runs at 27–30 fps.

**Stress test (plain emulation at 120 MHz, a third of the device's clock).**
- The normal runs have 0 xruns, with a worst block of 67–88 %.
- At the worst case, Night Bus (157 xruns), Glitch Garden (63) and Static Folk (20) overrun. Now that the guard no
  longer silences what you play, a clock that slow cannot carry everything at once. The FM-1 never runs that slow.

**Memory.**

| | Value |
|---|---|
| RAM `.data+.bss` | 94 900 B of 98 304 |
| Pool | 332 208 B (unchanged) |
| Image | 175 120 B of 581 564 |

**Sound.**
- At rest, every piece is identical to `backup-v2`, sample for sample: `tools/null_test.sh`, in CI, at the recipes
  and with the cuts off.
- All of ERA_BIBLE's targets pass at the defaults.

## The layout

Built: **A, "Rack"**.
- The four knobs on top as cells: the name, the value large, a bar in the knob's colour.
- The scene in the middle, unchanged.
- A status strip at the bottom: the piece, the key, the tempo, LOAD and the battery; under them the page with its
  layers as tabs and the eight pages' dots.

Captures: `docs/visuals/contact-sheet.png` (the eight pieces) and `docs/visuals/modules-sheet.png` (the Mixer,
Master and Live in each era). The three proposals, each over the four eras, the Mixer and Live, are in
`docs/visuals/layouts/`: `layout-A-rack.png` (built), `layout-B-readout.png` and `layout-C-cells.png`.

## Checklist for the FM-1

Install **halflight-diag.fwsc** first.
1. **Setup (GLO) in each of the eight pieces.** Note the audio load now, at its worst and on average, the xruns,
   the fps, the RAM left and the stacks' room (`stk main/irq`). Expect xruns 0, the worst well under 85 %, about
   30 fps, and both stacks above zero.
2. **Filters.** On the Master (FX twice), HP up then LP down: the sound thins, then darkens. On Live, the DJ filter
   both ways. LOAD should never appear.
3. **Stop at the extreme.** Hold D4 on Live for 30 s, then let go: the sound is back at once, with no click. Do the
   same with E4.
4. **Every Live key.** Hold each one (F3–E4 white, F#3–D#4 black), and two at once. Check the scale is the same
   when you leave Live.
5. **Saving.** Turn a texture, SAVE, switch off and on: kept, with Live neutral. Hold SAVE: the recipe comes back.
6. **Migration.** A project saved by v2 (format 6) or by the eras (format 5) loads with every piece as you left it.
7. **Update mode.** Hold OCT− + OCT+ for 5 s: update mode, then the installer reaches it.
8. **Then the normal build.** Install halflight.fwsc, the same, without the diagnostics line.
