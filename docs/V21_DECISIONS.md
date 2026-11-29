# HALF-LIGHT v2.1: decisions

The decisions taken during v2.1 without asking. In each case I took the most conservative option: the one that
changes the sound least and carries the least risk.

## Before starting

1. **`backup-v2`** is `main` as it was after v2's merge (5c917b3), pushed and not touched since. **`v21`** was cut
   from that `main`.
2. **Every fix was reproduced first by a test that failed**, then fixed with that test turned green. The failing
   runs are quoted in the commits.

## Fix: the master and the DJ filter were not heard

3. **The cause was the guard.** Its 64 % threshold sat under several pieces' normal load. It reached its eighth step
   in under half a second, and that step opened the master's filters and zeroed the DJ filter. To come back it needed
   8 s under 52 %, which hardly ever happened.
   - **The test:** `tests/host/filters_test.sh` puts every piece under a load the guard believes is 75 %
     (`--fake-load`, a host hook) and turns HP, LP and the DJ filter both ways.
   - **Before:** 0.0 dB of change, with the guard at 8.
   - **After:** 7–36 dB of change, and the guard at 0.
4. **The 24 MHz tick constant is right.** It is TIMER4's real time (`plat.h:489-493`, `plat_fm1.c:469-470`), the
   same base as the platform's own load, so the guard's arithmetic was not the bug. The threshold was.
5. **What the guard does now.**
   - It acts only against a real risk of an xrun: the render past 88 % of the block's real time (smoothed), or one
     block past 95 %.
   - It sets aside only the least audible costs: Air, Crush's sample hold, new cuts, then the bass's Grain and Drive.
   - It never touches what the player is turning: the master, the DJ filter, Wash or Live.
   - The status strip shows **LOAD** while it acts.
   - At the device's clock it should not act at all (see HARDWARE_BUDGET.md).

## Fix: Stop hung

6. **The cause.** Once the reading ran out of tape, the stop went silent for good (`dead`), and only Stop at exactly
   0 brought it back. Easing it to a slower but audible speed stayed silent, and the hard cut clicked.
   - **The test:** `tests/host/tapestop_test.py` runs Static Folk, Stop at 100 for 30 s then let go, 100 times in a
     row; then once eased to 30 after running out of tape.
   - **Before:** a click (a step of 0.285, against the piece's own 0.118) and the silence that stayed.
   - **After:** the sound is back within 180 ms every time, the largest step is 0.139, and it is never silent.
7. **The new stop.**
   - It keeps its curve (0.25 s; the fast stop 0.08 s) but bottoms at a twentieth of the speed instead of a dead
     stop. A deep, slow rumble while held is closer to a real tape than silence.
   - When the reading is about to run out of tape, it jumps back near the writing through a 3 ms dip.
   - Let go, it spins up (40 ms) and crossfades to the live sound (20 ms).

## Live on the keys

8. **The map.**
   - White keys F3–E4: repeat 1/4, 1/8, 1/16, 1/32, 1/8 triplet, Stop, Stop fast.
   - Black keys F#3–D#4: repeat reversed (1/8), pitched down an octave over 0.6 s (1/8), the drums alone (1/16),
     crushed to 6 bits (1/16), and a rhythmic gate (open on the sixteenths, shut on the 32nds between).
   - The higher keys do nothing, so a wrong reach never plays something unexpected.
9. **Several keys held: the last pressed plays.** Letting it go brings back the one before, if it is still held.
10. **A release lets go at once, through the 3 ms crossfade** (the repeat's own fade). Its start is always on the grid,
    but its end is not held for the next grid point. Waiting for the grid would make a key feel late.
11. **The variants and their fixed sizes.** Reverse, pitch, drums, crush and gate are fixed variants, each with the
    size chosen above. A "variation of the last size" would make a key's sound depend on history.
12. **Live's knobs are Mix, Decay, Wash and DJ filter.** Mix sets how much of the repeat is heard (100: the repeat
    alone). Decay makes each pass quieter, down to 40 %. Mix and Decay are the UI's own values, never in the project,
    so **the project format stays 6** and nothing needs migrating. P_REPEAT and P_TSTOP stay as engine parameters (the
    harness and tests drive them), but they are no longer on any page.
13. **The drums-alone repeat records the drums' own bus**, the pad's two buffers borrowed, as Crush does. No new
    buffer.
14. **MIDI notes play Live only on its layer** (F3 = note 53). Elsewhere they edit the scale, as before.

## The real budget

15. **The FM-1 runs at 360 MHz** under M-VAVE's bootloader, and 320 MHz under m-bootloader (`fm1_clock.h:5-10`). The
    earlier "240 MHz" was wrong. The budget uses **320 MHz**, the lower one.
16. **The emulator's strict mode is the device's model.** `FM1_STRICT=1` uses each instruction's measured cycles and
    the flash cache's misses. The same v2 build gives Static Folk 115 % with xruns at 120 MHz strict, and 46 % at
    worst at 320 MHz strict. The gate's budget is therefore `MHZ=320 STRICT=1`. The 120 MHz run is kept as a 3×
    stress.
17. **RAM: 3.4 KB free of the 96 KiB is not a risk.** The stacks have their own regions (main 24 320 B, interrupts
    7 936 B: `app.ld:56-57`) and there is no heap. Nothing was reclaimed. The diagnostics build shows both stacks'
    room on the device.
18. **The second core is not used.** The margin does not need it, a failed job restarts the FM-1, and no HALF-LIGHT
    test covers it. It is documented as an option.
19. **The diagnostics build is a copy of the app** with `app/diag.h` set to 1, named HALFLIGHT-DIAG, with
    `crash_history` on so the stacks are painted and measured. fm1-base's build has no per-build define, so a copy was
    the least intrusive route.

## The layout

20. **Three proposals were made as mock-ups from the firmware's own screens.** The scenes and palettes are exactly
    as they are; only the frame around them changes.
21. **A, "Rack", is built**: the knobs on top as four cells, the scene in the middle, a status strip at the bottom
    with the page and its layers. It is the furthest from AMB-1's (the header on top, rings below), and the values
    are larger than before.
    - The main band keeps its 240 × 144, so no scene had to change.
22. **The screen reader is unchanged.** It already reads the page and its four values before the piece, which is
    now also the screen's order, top to bottom.
23. **The values are in capitals in the cells.** Their large font holds capitals, digits and punctuation only
    (`gen_font.py:40`), so "Rhodes" reads "RHODES". Anything that would not fit falls back to the smaller font.

## After v2.1: the Stop keys, and Stop on the Master

24. **The Stop keys (D4, E4) did not stop the sound on the FM-1.** The stop ran, but the mix into it only opened while
    the Stop *knob* was above 0, and a key does not move the knob. The tape stop test now holds both keys too, and
    checks D4 against the knob at 100: before the fix the key left the piece unchanged, after it they are identical.
25. **The Master's first two knobs are Stop and Repeat.** The player wanted the slower song back (v2's Stop knob held at
    a middle value) and the DJ filter alone for the high-pass and low-pass. Stop and Repeat are LIVE's (never saved),
    so the project format stays 6.
26. **HP and LP start neutral.** With no knob left for them, a value saved by v2 or v2.1 would stay stuck, so they are
    opened when a piece is taken and at every start. The recipes never set them, so every piece sounds as before.
