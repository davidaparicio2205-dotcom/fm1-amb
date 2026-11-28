# HALF-LIGHT v2: decisions

Each decision taken during v2 without asking, and why. The rule was: the most conservative choice, meaning the
one that changes today's sound least and carries the least risk.

## Before starting

1. **PR #1 (`eras`) merged to `main`** with a merge commit, as asked. The merged tree is identical to the PR's last
   commit (71497d5): `git diff 71497d5 main` is empty. So the emulator gate measured on that commit (0 xruns, worst
   67–82 %) is main's gate.
   - CI does not run on pushes to `main` (`branches-ignore: [main]`), so it was dispatched by hand on `main`
     (run 46168092733): green.
2. **`backup-eras`** was cut from that `main` and pushed. Nothing has touched it since.
3. **`v2-performance`** was cut from that `main`.

## Phase 1: layers, Mixer, Master, Live

4. **The Mixer's meters follow each layer's envelope** (its loudest voice's amplitude times the layer's level),
   not a per-sample peak. They are computed once a chunk, so they cost nothing per sample and leave the render
   bit-exact. A sample peak would have cost a compare per sample on every layer for a display that updates at
   30 fps.
5. **The drive is a cubic soft clip (no division) with a makeup of `gain^-0.9`**, not `1/sqrt(gain)`.
   - With `1/sqrt(gain)`, a quiet signal came out up to +9 dB louder. A Padé clip needed a division per sample,
     which costs too much at 120 MHz, so the clip is the cubic `x − 4x³/27`.
   - With Res 100, Drive 100 (master and bass), Grain 100 and the LP swept, the limiter's input stayed at or below
     0.78 in the worst piece at full MASTER, and it never saturated. Loudness stayed within −1.8 to +2.7 dB of the
     piece without them (harness, 30 s per piece).
6. **Wash keeps its level.** The dry level drops as the plate builds, and the output is scaled by
   `1 − 0.4·wash`. Wash at 100 measured within ±3 dB of the piece without it, and never saturated. The first
   version was up to +9 dB louder.
7. **The repeat is hybrid**, as you specified.
   - 1/16 and 1/32 play from a 24 KB cut buffer (stereo, 22.05 kHz, 0.28 s) and leave the echo alone.
   - 1/4 and 1/8 borrow the echo's tape: the echo fades out in 50 ms, and when the repeat lets go, the tape is
     wiped before the echo fades back in.
   - The cut buffer is stereo, not mono, so the mono-against-stereo question never comes up. It costs
     24 KB of `.bss`.
8. **When a slice does not fit its buffer at a slow tempo, it falls to the next shorter size**, the same rule the
   echo time already used. At the tempo floor of 30 bpm, a 1/16 becomes a 1/32.
9. **The priority is Stop, then Repeat, then Cuts.** The tape stop suspends the repeat, and the repeat (on the cut
   buffer) suspends the cuts. The repeat needs the pulse running: it starts on the grid.
10. **LIVE's values live in the project but are never used from it.** They are set to neutral at boot, at a piece
    change and on SAVE held, and turning them never marks the project unsaved. This was simpler than a second
    struct, and it is invisible to the player.
11. **The engine's command queue grew from 64 to 128.** A piece change now posts about 62 commands, close to the
    old limit.
12. **The simulator's `spin` was never exact.** The app never read `plat_host_exact`, so two quick spins
    accelerated. It now reads it. No existing test changed its result.
13. **`reader.amb` line 33 was updated, with evidence.** Colour's third knob is now Cuts (the approved control
    map), so the page reads "Cuts Off" where it read "Glitch 70". Glitch moved to Bell texture as Stutter.
14. **In-process bit-exactness was dropped as a unit test.** `en_init` does not reset the random generator, so two
    renders in one process never match. It was replaced by `tools/null_test.sh`, which compares v2 against
    `backup-eras` in separate processes, sample for sample, and now runs in CI.

## Phase 2: textures

15. **Every texture's default is a no-op guarded by its value.** Nothing new runs until a knob moves, and the null
    test stays identical.
16. **The drum bus for Crush borrows the pad's two 256-sample buffers.** They are free once the pad's bus has
    played. This added no RAM.

## Phase 3: cuts

17. **The pulse's "bars alike" target is measured without the cuts** (`--cuts-off` on the pulse-only render).
    - The era's cuts are meant to change some bars; Cut & Paste's beat repeat on the drums is part of your spec.
    - The groove itself is still checked bar for bar.
    - The cuts have their own checks in `tools/metrics.py`: every cut on the grid, and, for every era except Long
      Glow, at least 0.6 of a phrase's bars cut on the same steps as the bar before.
18. **Long Glow's cuts follow the bells' strikes**, so its bars are not compared. Its repeats still land exactly on
    the next sixteenths: zero off-grid in every render.
