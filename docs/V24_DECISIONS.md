# HALF-LIGHT v2.4: decisions

The decisions taken during v2.4 without asking. In each case I took the most conservative option: the one that changes
the sound least and carries the least risk.

## Before starting

1. **`backup-v23`** is `main` as it was after v2.3 (1500ea9), pushed and not touched since. **`v24`** was cut from that
   `main`.
2. **The FM-1 had v2.3's final normal build installed** (`halflight.fwsc`, SHA-256 `dfc3708b…26ca`, CI run 46260534961,
   built from 0642751, the v2.3 merge). Its screen reader said "Pale Piano, F Mixolydian, tempo 81"; its crash log was
   empty.
3. **The prompt arrived cut off** in section 4, after "El disco y el DJ filter: cada cosa en su página (FX). Hoy". What
   section 4 asks beyond its title, and anything after it, never reached me. Section 4 was read by its title alone (see
   12), and the rest was done as v2.3's prompt asked: the gates, the device tests, the PR merged after green CI, the
   final normal build installed, a report.

## 1. The cuts

4. **What the render and the simulator say.** The 8 pieces at their recipes, the same seed, count exactly as many cuts as
   `backup-v22`'s, both in the engine alone (`render.c`) and in the whole app with its UI (fm1-base's simulator, the
   pieces picked with PRESET). With v2.3's two sound changes off (`HL_V22`), the output is v2.2's sample for sample,
   the cuts included (the null test). Neither the pad's tamer nor the Slow redesign nor the format 8 migration stops
   them: the engine holds each piece's Cuts after a migration from format 7 (`expect enpar52`), and Live's keys, Slow
   over a repeat included, never leave them blocked (a probe with every key, then 30 s more).
5. **The emulator** (the real firmware, 320 MHz strict) cuts as the host does: Monochrome 17 in 2 min (the host app: 1,
   16, 16, 17 at each 30 s: the cuts come in phrases).
6. **The guard is what takes them away on the FM-1.** Its third step sets new cuts aside, and the guard climbs a step
   every 256 frames while any single block passes 90 % of its time. A burst of heavy blocks (a piece change, Slow, a
   piano strike with both EQs up) can lift it from 0 to 3 in a few tens of milliseconds. Each step back needs 2 s with
   the average under 70 %, so the cuts are gone for 6 s or more, and again at the next burst. The device's diagnostics
   said only the guard's step at that moment (0 at each look), never its highest. The test that fails on v2.3's engine
   (`tests/host/cuts_test.sh`, the guard at its top through `--fake-load`): Glitch Garden, Fragments and Static Folk
   fall from 64, 81 and 96 cuts a minute to 0.
7. **The fix: the cuts are never the guard's.** They are the eras' own sound. The guard's third step is now the drum
   EQ on the drums' sends (see 10), the least audible of what v2.4 adds. The others are as before (1 Air and the pad's
   tamer, 2 Crush's sample hold and the piano's upper partials, 4 the bass's Grain and Drive).
8. **Tests.**
   - `tests/host/cuts_test.sh`, in CI against `backup-v22`: each piece's cuts a minute within 10 % of v2.2's, and the
     same with the guard at its top.
   - The scenario `cuts.amb`: the whole app, each piece a minute, picked with PRESET, the engine's Cuts as the piece's
     and its count at least 70 % of v2.2's in the same simulator.
   - The diagnostics build's Setup foot (and its screen reader, and the emulator's RAM dump) now says the cuts begun
     since the start, the piece's Cuts as the engine holds it, why there are none now (1 off, 2 Slow, 4 a repeat on
     the cut buffer, 8 the guard: v2.3 only), and the guard's highest step.

## 2. The drums

9. **v2.2's drums, exactly.** The kick's fundamental and the snare's body are v2.2's code again (not a switch). Tested:
   the drums alone (`--solo pulse`), the drum EQ flat, as built for the FM-1, are `backup-v22`'s sample for sample in
   all 8 pieces (the null test's new "drums" mode, against `backup-v22` and `backup-v2`). `HL_V22` now switches off
   the pad's tamer alone.

## 3. The EQs

10. **The drum EQ reaches the tails.** While it is on, the drums are rendered first, so the plate's, the echo's and
    the snare room's send buffers hold only the drums. The EQ then runs on those three sends too (mono, the bands that
    are on). The side (only the hats lean) now gets the high mid as well as the high shelf. The low bands still run on
    the mid only, since neither the kick nor the snare has any side. Flat, nothing changes: the drums render where
    they always did (the null test).
11. **No compensation, a protection instead.** v2.2's compensation took the weighted average of the boosts, and never
    less than half the highest, off the whole output: +12 dB was heard as about +6, the rest of the mix 6 dB down
    (measured: +5.6 dB at 350 Hz, −6 dB everywhere else). Both EQs now leave the level alone. While a band of either
    is above 0 dB, a protection watches the output just before the limiter. Over 0.85 (−3 dB out of the limiter) it
    brings the level down on that sample, and lets it back in about a second. With all eight bands at +15 dB, at the
    default master and at the master's top, the limiter is never held (0.000 % of the samples in the 8 pieces).
12. **Range, Q and the knobs.**
    - ±15 dB, in half dB, kept as before; a project's values from v2.2 and v2.3 (±12) load as they were.
    - The peaks' Q is 0.7 (v2.2's 0.9).
    - The gain knobs are progressive and never accelerated: half a dB a detent within 6 dB of flat, a whole dB beyond.
    - The format stays 8: the values only widened, the layout is the same.
13. **What it measures now** (`eq_test.sh`, `deq_test.sh`, the third octave at each band's centre: the low shelf's at
    half its corner, the peaks' at theirs, the high shelf's at 1.6 times its corner). At ±12 dB:
    - The general EQ moves every band 9.4–11.9 dB, in the 8 pieces.
    - The drum EQ moves every band 9.2–11.9 dB, drums alone, the era's cuts off (their repeats' lowered bits come after
      the EQ and are the era's). The exceptions are bands where a piece's drums hold nothing within 45 dB of their
      loudest third octave, such as Monochrome's above 3 kHz.

## 4. The record and the DJ filter

14. **Read by its title** ("each on its own page, in FX"):
    - FX has a fourth layer, **the DJ filter**: Space, Master, Live, DJ filter, and round. It draws the master's two
      filters' response large as they glide, which way it cuts and where (LOW-PASS 1424 HZ, HIGH-PASS, OPEN), and the
      knob as a bar from the middle. Its knobs are DJ filter and Res.
    - **Live keeps the record alone.** The small DJ curve v2.3 drew in Live's knob strip is gone.
    - **Live's knobs are unchanged** (Mix, Decay, Wash, DJ filter), so every gesture works as before.
    - The DJ filter is still LIVE's: never kept, neutral at a piece change, SAVE held and a start.
