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
19. **Cuts defaults:** Pale Piano 8, Monochrome 10, Neon Fog 10 (the calm ones ≤ 10), Night Bus 20, Glass Choir 30,
    Glitch Garden 45, Fragments 55, Static Folk 60. Pale Piano's 8 may play no cut at all in a minute: its bells are
    few and soft, and its cuts ride on their strikes. That is deliberate.
20. **A bug found by the 30-minute stability run, and fixed.**
    - **What happened:** a cut that was refused for want of recorded past still overwrote the slice of the cut
      fading out before it. Read from outside its slice, the fade's window went to −45, and the output spiked:
      Static Folk peaked at −0.71 dBFS, with 1.67 into the limiter.
    - **The fix:** a cut is now judged before anything is touched, a repeat waits for the last one's fade, and both
      windows are clamped to 0..1.
    - **After:** 30 minutes per piece peak at −12.5 to −15 dBFS, with at most 0.24 into the limiter, the same as
      without the cuts.

## CPU (section 2's limit: the worst block ≤ 85 % at 120 MHz, everything new at its costliest)

21. **The savings of section 6 were not made.** Each one changes the eras' own render, and the null test showed
    there was no free room to take from it without a residual. Instead, the render at rest went back to the eras'
    single pass, so v2 costs nothing while it is not playing.
22. **The fallback order was applied, and it was not enough.**
    - A probe build with all three fallbacks in (Air out, the high-pass one pole, Crush without its sample hold)
      still measured a worst block of 74–101 % at 120 MHz.
    - The phase-1 gate had already shown the cause: in the busiest pieces the eras' own peaks reach 79–84 % (the
      same procedure as PR #1's gate, which measured 67–82 %). That leaves too little room for everything new at
      once.
23. **So the same order is applied by a guard, only while it is needed** (`HL_GUARD`).
    - The device times its own render. When the render's smoothed load passes 64 % of its time, v2's costs are set
      aside one at a time: Air, the high-pass's resonance, Crush's sample hold, new cuts, the bass's Grain and
      Drive, Wash (it fades), the master's Drive (it glides off), and finally the master's filters (they glide
      open).
    - Each comes back after 8 s with the load under 52 %.
    - The eras' sound and LIVE's repeat and stop are never touched. On the host it never acts, so the null test is
      unaffected.
    - The three fallbacks stay as `#define`s (`HL_AIR`, `HL_HP_RES`, `HL_CRUSH_SR`), all left in. They did not
      decide anything the guard does not.
24. **What is still over 85 % is reported, not hidden.** The final gate's numbers are in V2_REPORT.md. Where a piece's
    worst block still passes 85 %, the excess is the moment when everything is turned on at once, before the guard
    has stepped, on top of that piece's own busiest moments. There are no xruns.
25. **Stutter is not in the worst case.** The bells' Stutter is the eras' Glitch, moved to Bell texture, so the
    worst-case script leaves it at the recipe's value.

## UI

26. **The main band is drawn by the clock** (every 30 ms at most) instead of every second frame, so a slow frame
    no longer costs the next one. The glows' pixels are added inline: no call and no bounds check per pixel, the
    same pixels.
27. **30 fps at 120 MHz is not reached in every era.** The scenes draw in 3–35 ms at 120 MHz, Long Glow being the
    costliest. The UI only gets what the audio interrupt leaves. Measured numbers are in V2_REPORT.md. On the FM-1
    (240 MHz) the audio takes half as much and the drawing runs twice as fast. That device frame rate is a check for
    the hardware test.

## Closing

28. **The v2 PR is merged by me, as asked**, after its CI is green. No tags and no public releases.
29. **`v2-floor-probe`**, a branch I created for the CPU probe, was deleted once it had been measured.
