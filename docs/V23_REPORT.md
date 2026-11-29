# HALF-LIGHT v2.3: report

The decisions are in [V23_DECISIONS.md](V23_DECISIONS.md), the device's budget in [HARDWARE_BUDGET.md](HARDWARE_BUDGET.md).

## The firmware

Built by CI from `main` after the v2.3 merge (run 46260534961), and that run's *firmware* artifact:
- **`app/build/halflight.fwsc`**, the normal build (SHA-256 `dfc3708b…26ca`). **This is the one installed on your FM-1**,
  running, out of update mode. It is byte for byte the build the emulator and the device tests passed.
- **`app/build/halflight-diag.fwsc`**, the diagnostics build (SHA-256 `dca64534…e39f`). Setup's foot shows the audio
  load (now, its peak, its average), the xruns, the guard, the RAM and the stacks' room, and the screen reader now says
  all of it. Visuals shows its frame rate.

**To load them:** `python3 base/tools/fm1_install.py app/build/halflight.fwsc`. The pieces are kept: format 8 reads
v2.2's and v2.1's.

**Back to v2.2:** branch `backup-v22`, through its CI artifact or `./build.sh`. v2.2 reads v2.3's project (format 8) as an
unknown format and starts from the recipes, so keep a note of what you love before going back.

## The faults, fixed and tested

| Fault | Cause | Fix | Test |
|---|---|---|---|
| Slow glitched and repeated, cuts at 0 | Held, its reading fell the whole tape behind about every 1.5 s and jumped to the newest sound (8 jumps in 14 s, measured on v2.2's engine). Let go, the tape's old sound played on before the crossfade | In full (the keys, the knob at 95+), never a jump: the writing stops and the tape plays on, ever slower. Let go, it crossfades back while it spins up (60 ms). In part (the knob), a 40 ms crossfaded splice. A cubic reading | `slow_test.py`, the 8 pieces, 14 holds of 0.2–6 s: 0 repeats, 0 cuts, 0 jumps, no more clicks than the piece alone |
| A pop at rest | The autosave (a flash erase stalls the audio) waited only for the pad and cut the tails. The engine's fade itself is clean in every render | It waits for the whole output under −66 dBFS. PLAY to rest also cancels bell strikes still waiting | `transitions_test.py`: the fade after PLAY in the 8 pieces, no click, no step above the piece's own |
| A piece's change clicked (found while checking) | All its settings at once, under sounding voices | The output ducked 15 ms first, back in 30 ms (SAVE held too) | `transitions_test.py`: each piece to each other, 0 clicks at the change |
| The pad's frequencies hurt | Its 2–6 kHz flare 8–16 dB over their own median (Glass Choir, Static Folk, Glitch Garden) | A dynamic band: held at +3 dB over its 30 s average or −24 dB of the pad, 6 dB at most | The brightest moments 0.5–2.4 dB down, the median within 0.5 dB, the body unchanged. New target: the pad's share of 2–6 kHz ≤ −16.0 dB at its brightest, ≤ −20.8 dB at its brightest 1 % (v2.2: −15.7, −20.3) |

On the FM-1: every function was walked through on the device by its panel (`fm1_remote.py`) and its screen reader:
- the bells' Voice (Bells, Piano, Felt)
- the drum EQ, its frequency gesture and HOME + EDIT
- Live's keys with Slow over a repeat
- Visuals and its scenes by ALGORITHM
- v2.2's project carried over (format 7 to 8: the piece, its key and tempo)

0 xruns and no crash in any of it. The sound itself could not be recorded from the device (see below).

## The controls

| Button | A | B | C |
|---|---|---|---|
| HOME | Garden: Tempo, Evolve, Motion, Drift | Mixer: Pad, Bells, Bass, Pulse | EQ: Low, Low mid, High mid, High |
| ENV | Pad: Level, Swell, Bright, Voice | Pad texture | |
| ARP | Bells: Level, Density, Tone, **Voice** (Bells, Piano, Felt) | Bell texture | |
| LFO | Bass | Bass texture | |
| SEQ | Pulse | Drum texture | **Drum EQ: Low, Low mid, High mid, High** |
| FX | Space | Master: **Slow**, Repeat, Res, Drive | Live: Mix, Decay, Wash, DJ filter (now small, live, in its cell) |
| GLO | Setup | Visuals: Speed, Complexity, Zoom, Reactivity | |
| SEL | Colour | | |

- **Live's keys:** D4 Slow, E4 Slow fast; **Slow plays over any other key**. The page is a record.
- **OCT− / OCT+:** the bells' (or the piano's) octave (knob 4 is Voice now).
- **ALGORITHM:** the mode; **on Visuals, the scene** (the mode is left alone there).
- **Either EQ:** HOME held + a knob moves its frequency; HOME + EDIT sets it flat.
- **Unchanged:**
  - HOME + SELECT: the tempo
  - a button held: its card
  - SAVE held: the recipe, and Live neutral
  - REC held at power-on: update mode

## What it looks like

| | |
|---|---|
| Live, the record: normal, a repeat (its slice lit, the record jumping back), Slow, Slow over a 1/8, Reverse, Gate, Crush, Wash, the DJ filter both ways | ![](visuals/v23/vinyl-sheet.png) |
| The record moving | ![](visuals/v23/vinyl.gif) |
| The DJ filter small (its low-pass, its high-pass) | ![](visuals/v23/vinyl_dj_lp.png) ![](visuals/v23/vinyl_dj_hp.png) |
| The Drum EQ, and HOME held: its frequencies | ![](visuals/v23/drumeq_set.png) ![](visuals/v23/drumeq_freq.png) |
| The scenes, 2D and 3D, by ALGORITHM | ![](visuals/v23/visuals-scenes-sheet.png) ([GIF](visuals/v23/visuals-scenes.gif)) |
| At rest | ![](visuals/v23/vis_rest.png) |
| The intro, "by CONEX" | ![](visuals/v23/intro.png) |

## What to listen to

`sh tools/render_ab.sh` makes them (they are build output, not in git), a minute a piece:
- **`app/build/ab/v23/pieceN-v22.wav` and `pieceN-v23.wav`:** each piece as v2.2 and as v2.3 render it, the same
  seed. What differs is the two chosen changes:

  | Piece | Loudness | 45–250 Hz | 2–6 kHz |
  |---|---|---|---|
  | Monochrome | +0.00 dB | +0.0 | +0.0 |
  | Night Bus | +0.19 | +0.2 | −0.3 |
  | Pale Piano | −0.08 | +0.0 | −1.2 |
  | Neon Fog | −0.01 | +0.1 | −0.1 |
  | Glass Choir | −0.11 | +0.2 | −0.5 |
  | Glitch Garden | +0.22 | +0.2 | −0.4 |
  | Fragments | +0.13 | +0.1 | −0.2 |
  | Static Folk | +0.38 | +0.2 | −0.5 |

  With those two off (`HL_V22=1`), every piece is v2.2's sample for sample (the null test, also in CI).
- **`app/build/ab/piano/pieceN-bells.wav`, `-piano.wav`, `-felt.wav`:** each piece with the bells' three voices.

## Measurements

**The emulator** (fm1-emu, strict, 320 MHz: the FM-1's lowest clock), 2 min a run:

| Run | Audio load, worst block | xruns | fps (lowest) |
|---|---|---|---|
| The 8 pieces, normal (Setup) | 42–50 % | 0 | 27–30 (26) |
| The 8 at their worst: the piano, both EQs at +12, cuts 100, Wash, Slow held over each other key in turn | 64–79 % | 0 | 25–28 (25) |
| Visuals at its costliest, an era each (every knob at 100, every scene by ALGORITHM, the worst's sound) | 65–74 % | 0 | 26–27 (22) |
| The modes and pages; a save and a restart | 49 % | 0 | 28 (25) |

v2.2's own worst block was 47–58 %: the piano, the drum EQ and Slow over the rest are what costs more.

**The FM-1** (the diagnostics build, Setup's foot as its screen reader says it; an FM-1 at 360 MHz):

| Run | Load now | Peak since the start | Average | xruns | fps |
|---|---|---|---|---|---|
| Monochrome, Pale Piano, Glass Choir, Fragments, 25 s each on Setup | 51–57 % | 69 % | 52–54 % | 0 | 28–29 |
| Night Bus, Neon Fog, Glitch Garden, Static Folk (read on Visuals) | | | | 0 | 27–28 |
| The 8 at their worst (as the emulator's, through the panel) | 59–72 % | 80–84 % | 56–63 % | 0 | 22–28 on Setup (the audio's load takes the screen's time) |
| Visuals at its costliest, an era each, every scene | 45–57 % after | 84 % | 57–62 % | 0 | 26–28 |

- **The guard** stepped in once (step 2, Static Folk at its worst), and let go again.
- **RAM** left: 1 364 B. **The stacks' room:** main 22 340 B of 24 320, interrupt 7 060 B of 7 936.
- **No crash** recorded (`fm1_remote.py crashes`).
- **The first v2.3 build** did 5 xruns here at a peak of 96 %, and once 22 fps on Visuals. The fixes are in
  V23_DECISIONS.md, 28–29.

**Memory:** RAM `.data+.bss` 96 924 B of 98 304 (1 380 free; v2.2: 95 304), the pool 332 208 B (unchanged), the image
215 724 B of 581 564. The 1.6 KB more are the piano's six voices (720 B), the drum EQ (~300 B), the tamer and the
record's state.

**The host:** every test green:
- `tests/run_tests.sh`, with the new `slow_test.py`, `transitions_test.py`, `deq_test.sh`, `piano_test.sh` and the
  scenarios `drumeq`, `vinyl`, `visuals3d`, `splash`
- the render metrics' targets, the pad's new one included
- the null test against `backup-v22`, `backup-v21`, `backup-v2` and `backup-eras`
- the 30 minutes' stability in CI

## What could not be done, and why

- **The FM-1's audio recorded over USB.** The Mac gives this session's processes silence from the "HALF-LIGHT FM-1"
  input (all zeros, the FM-1 playing, before and after a restart). That is macOS's microphone permission, which only
  you can grant. Clicks, pops and glitches on the device were therefore checked through the engine itself, the same
  code, in the render tests and the emulator, not by ear on the device. Your ears are the last check: see the
  checklist.
- **The screen mirror** (`fm1_mirror.py`) needs a build with `mirror = true`, and its ~12 KB of RAM is not there
  (USB_FUTURE.md). The diagnostics build was made to say all of Setup's foot to the screen reader instead.
- **"OCT− + OCT+ 5 s = update mode"** does not exist in fm1-base while running. Update mode is REC held at power-on,
  left untouched (V22_REPORT.md).

## Checklist for when you are back

1. **Slow.** Live (FX three times), hold D4 in a few pieces, short and long: a tape slowing, nothing more. Then hold
   F3 (a 1/4) and D4 over it.
2. **The pause.** PLAY to rest after turning a knob, and listen to the tail: no pop (the autosave now waits for
   silence).
3. **A change of piece** (PRESETS) while it plays: no click.
4. **The pad.** Glass Choir and Static Folk, a few minutes: the bright moments a little softer.
5. **The drums.** A touch deeper; the Drum EQ (SEQ three times), HOME + knob for its frequencies.
6. **The piano.** ARP, knob 4: Piano, then Felt, in Pale Piano and Monochrome.
7. **Visuals.** GLO twice, turn ALGORITHM through the scenes; PLAY to rest and back.
8. **The splash.** "by CONEX" under the name (`APP_BY` in `app/app.h` changes it).
