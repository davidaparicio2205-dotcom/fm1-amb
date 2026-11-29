# HALF-LIGHT v2.4: report

The decisions are in [V24_DECISIONS.md](V24_DECISIONS.md).

## The firmware

@@FIRMWARE@@

**Back to v2.3:** branch `backup-v23` (`main` as v2.3 left it), through its CI artifact or `./build.sh`. v2.3 reads
v2.4's project as it is (the same format 8; an EQ gain past ±12 dB comes back flat).

## 1. The cuts

**Why they didn't sound on your FM-1:** the pieces kept in its project were not at their recipes. Cuts at 0 in
Monochrome, Night Bus and Glitch Garden, 2 in Static Folk, 13 in Glass Choir, 10 in Fragments (the recipes: 10, 20, 45,
60, 30, 55). Keys, tempos and the Colour page had moved too. No code moves them: MIDI in only plays notes and the
clock, the format migrations keep every value (v2.2's and v2.3's layouts are the same), and the LIVE resets don't touch
Cuts. They are settings turned on the panel and kept per piece. Every piece is back at its recipe now, and saved.
**SAVE held** brings a piece back to its recipe at any time.

**And a real fault that could take them away too:** the CPU guard's third step set new cuts aside, and one burst of
heavy blocks (a piece change, Slow, a piano strike with both EQs up) could lift it to that step in a few tens of
milliseconds. On v2.3's engine, with the guard at its top, Glitch Garden, Fragments and Static Folk fall from 64, 81
and 96 cuts a minute to 0. **The cuts are never the guard's now**; its third step is the drum EQ on the drums' sends.

**Proof they're back, as v2.2's:**

| Piece | Cuts | v2.2, cuts a minute (render) | v2.4 | v2.4, guard at its top | The FM-1, the minute counted |
|---|---|---|---|---|---|
| Monochrome | 10 | 16 | 16 | 16 | 16 |
| Night Bus | 20 | 24 | 24 | 24 | 38 |
| Pale Piano | 8 | 0 | 0 | 0 | 3 |
| Neon Fog | 10 | 3 | 3 | 3 | 1 |
| Glass Choir | 30 | 31 | 31 | 31 | 32 |
| Glitch Garden | 45 | 64 | 64 | 64 | 47 |
| Fragments | 55 | 81 | 81 | 81 | 162 |
| Static Folk | 60 | 96 | 96 | 96 | 72 |

- In CI (`tests/host/cuts_test.sh` against `backup-v22`): each piece within 10 % of v2.2's, with and without the guard.
- In the whole app (the scenario `cuts.amb`): each piece picked with PRESET cuts as v2.2's did.
- **On the FM-1, the guard is at 0, and 0 at most, in all 8 pieces at their defaults.**
- The cuts come in phrases, so a single minute swings around the average (Monochrome makes 16 in its first minute, 1
  in its second).

## 2. The drums

v2.2's kick and snare, exactly: the drums alone, the drum EQ flat, are `backup-v22`'s **sample for sample** in all 8
pieces (the null test's new "drums" mode, in CI). The drum EQ is how to make them deeper.

## 3. The EQs

Neither EQ pays for its boosts in level any more. v2.3 took half of each boost off the whole mix, so +12 dB was heard
as about +6. A protection only steps in when the output nears the limiter. ±15 dB; the peaks a little wider (Q 0.7);
the knobs half a dB a detent within 6 dB of flat, a whole dB beyond. The drum EQ now also reaches the drums' sends (the
plate, the echo, the snare's room), so the tails follow it.

**What each band moves, at its centre, at +12 / −12 dB** (the third octave there; the lowest and the highest of the 8
pieces):

| Band | General EQ | Drum EQ (the drums alone) |
|---|---|---|
| Low (shelf; general 80 Hz, drum 63 Hz) | +10.1 … +11.5 / -9.9 … -11.5 | +9.6 … +11.1 / -9.2 … -11.0 |
| Low mid (350 / 250 Hz) | +11.4 … +11.9 / -11.4 … -11.9 | +11.2 … +11.9 / -11.1 … -11.9 |
| High mid (3 / 3.5 kHz) | +11.7 … +11.9 / -11.7 … -11.9 | +11.5 … +11.7 / -11.5 … -11.6 |
| High (shelf, 10 kHz) | +11.4 … +11.7 / -9.4 … -11.5 | +11.5 … +11.6 / -11.5 … -11.6 |

(The drum EQ's high mid and high in Monochrome, and its high mid in Fragments: those drums have nothing there, more than
45 dB under their loudest; not counted.)

v2.3 for comparison: the general EQ's +12 dB at 350 Hz was +5.6 dB. Safety: all eight bands at +15 dB, at the default
master and at the master's top, in the 8 pieces: the limiter held 0.000 % of the time.

## 4. FX: the record on the Master and on Live, the DJ filter small on Live

As you asked from the FM-1: **the record on the page where Slow is turned** (FX B, the Master: Slow, Repeat, Res,
Drive) **and on Live** (FX C), and **the DJ filter small, only on Live**, its page. The Master no longer shows the DJ
filter. The scenario `fxlayers.amb` checks what each FX layer and every other page draws. These are the simulator's
screens (the same drawing code; mirroring needs RAM the FM-1 doesn't have, below):

| FX A, the Space | FX B, the Master: the record | B, Slow at 60 | B, Repeat 1/8 |
|---|---|---|---|
| ![](visuals/v24/fx_a.png) | ![](visuals/v24/fx_b.png) | ![](visuals/v24/fx_b_slow.png) | ![](visuals/v24/fx_b_repeat.png) |

| FX C, Live: the record, the DJ filter small | C, the DJ filter LP 30 | C, HP 25 | C, a repeat and Slow held |
|---|---|---|---|
| ![](visuals/v24/fx_c.png) | ![](visuals/v24/fx_c_lp.png) | ![](visuals/v24/fx_c_hp.png) | ![](visuals/v24/fx_c_slow.png) |

The EQ and the drum EQ at ±15 dB: ![](visuals/v24/eq_max.png) ![](visuals/v24/drumeq_max.png)

## Measurements

@@MEASURE@@

## A/B renders

`sh tools/render_ab.sh` (build output, not in git), a minute a piece, in `app/build/ab/v24/`:
- `pieceN-v22.wav` and `pieceN-v24.wav`: each piece as `backup-v22` and as v2.4 render it, the same seed. The cuts are
  the same count in each piece (16, 24, 0, 3, 31, 64, 81, 96). What differs is v2.3's pad tamer, which stays: loudness
  within 0.13 dB, 2–6 kHz down 1.2 dB in Pale Piano, 0.5 dB in Glass Choir, unchanged elsewhere.
- `pieceN-eqlow-v22.wav` and `-v24.wav`: the general EQ's Low at +12 dB, as v2.2 heard it and as v2.4 does.
- `pieceN-deq-hi.wav`: the drum EQ's High at −12 dB (v2.2 had no drum EQ).

## What could not be done, and why

- **Mirroring:** `fm1_mirror.py` needs about 12 KB of RAM for its frame buffer; the FM-1 has 1 232 B left. The screens
  above are the simulator's; the device was read through its screen reader.
- **Recording the FM-1 over USB:** the fm1 tools' meter fails on this Mac (in v2.3, silence: the macOS microphone
  permission, which only you can grant). The sound was checked through the renders (the same engine) and the device's
  own numbers.
- **SAVE while it plays costs one xrun** (a short gap). It's the flash erase in fm1-base, the same since v2.2, not v2.4.
  It's being softened in a separate PR (the output faded down and back up around the save). The count itself can only
  go to 0 in fm1-base.

## Checklist for when you're back

1. **The cuts:** Glitch Garden, Fragments, Static Folk, a few minutes each. If a piece sounds without cuts, check its
   Cuts (SEL, knob 3) or hold SAVE for its recipe.
2. **The drums:** as v2.2's. Deeper with the Drum EQ (SEQ three times), Low up.
3. **The EQs:** HOME three times, Low +12: a clear change now. Half a dB a detent near 0.
4. **FX B, the Master:** the record. Turn Slow up: it brakes. Repeat: its slice lights.
5. **FX C, Live:** the record with the keys; the DJ filter small under the keys' map, both ways.
6. **The gestures:** HOME + SELECT (tempo), a button held (its card), SAVE held (the recipe), HOME + EDIT (EQ flat).
