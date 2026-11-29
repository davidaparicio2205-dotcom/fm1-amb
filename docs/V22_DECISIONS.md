# HALF-LIGHT v2.2: decisions

The decisions taken during v2.2 without asking. In each case I took the most conservative option: the one that
changes the sound least and carries the least risk.

## Before starting

1. **`backup-v21`** is `main` as it was after the Stop fix (349c8b3), pushed and not touched since. **`v22`** was cut
   from that `main`.
2. **No RAM had to be reclaimed.** The EQ's state is about 250 B of `.bss`, the Visuals' a few dozen, and both of
   their saved settings fit in the project's spare bytes (12 of format 6's 16), so the project did not grow. The
   figure is drawn without a buffer of its own. The build's numbers are in V22_REPORT.md.

## The EQ

3. **Where it sits:** at the very end, after the Master's filters and drive and before the output's soft limiter (the
   `tanh`). The MASTER pot's gain comes after it.
4. **The filters:**
   - four RBJ biquads: a low shelf and a high shelf (slope 1), two peaks of Q 0.9
   - transposed direct form II, float, stereo
   - the gain and frequency glide over about 20 ms, and the coefficients are worked out once a chunk while they move
5. **The precision fix.** The coefficients take cos w from the half angle's sine, `1 - 2 sin²(w/2)`.
   - At 40–80 Hz, `1 - cos w` is about 4·10⁻⁵, and the firmware's fast cosine's error swamped it: the first build's
     low shelf answered +55 dB for a −12 dB cut.
   - The screen's curve uses the RBJ cookbook's φ form of |H|² for the same reason.
6. **A flat EQ costs nothing and changes nothing.**
   - A band at 0 dB is skipped.
   - With all four flat, the render takes the eras' own pass, as before. The null test against `backup-v21`, `backup-v2`
     and `backup-eras` is identical, sample for sample, and runs in CI.
7. **The level's compensation** (only downward, never up):
   - the weighted average of the boost over nine points (55 Hz–14 kHz, weighted toward the middle as loudness is heard)
   - and never less than half the highest band's boost
   - The first alone let a bass boost meet the limiter in bass-heavy pieces. With both, every band at its extremes and
     all four at +12 keep the limiter's knee under 0.1 % of samples in every piece (`tests/host/eq_test.sh`).
8. **The frequencies are sixth-octave steps** (the preferred numbers, 40 Hz to 16 kHz), each band moving in its own
   stretch of them. The ranges asked for, snapped to the nearest step:

   | Band | Range | Default |
   |---|---|---|
   | Low | 40–250 Hz | 80 Hz |
   | Low mid | 160–1000 Hz | 350 Hz |
   | High mid | 1–6.3 kHz | 3 kHz (the table takes 3000 in place of 3150) |
   | High | 5–16 kHz | 10 kHz |

9. **The gestures:**
   - **HOME held + a knob** moves the band's frequency. It had no function: on any page, a knob turned with HOME held
     only turned that knob, and HOME's release then changed the page. On the EQ page the turn now goes to the
     frequency, and HOME's release changes nothing. HOME + SELECT stays the tempo.
   - **HOME + EDIT on the EQ page** sets the EQ flat. EDIT alone is the next chord on its release, and HOME + EDIT had
     no function. It acts only on the EQ page, so it cannot be pressed by accident elsewhere. The frequencies are kept.
   - Holding HOME on the EQ page without turning shows the EQ's card, which says both gestures.
10. **The EQ is global and kept:**
    - it is saved in the project
    - SAVE held (the piece's recipe) and a change of piece leave it
    - it is sent to the engine at every start
11. **Format 7, migrated from 6 without loss.** The EQ's gains and frequencies and the Visuals' knobs take 12 of format
    6's 16 spare bytes, so a format 6 project (v2, v2.1) has the same layout. It loads whole, the EQ flat at its
    default frequencies and the Visuals' knobs at theirs. Formats 3–5 go through format 7's defaults as before. Values
    out of range in a saved project take their defaults instead of discarding the project.
12. **The meter behind the curve** is the output's level in four bands (three one-pole crossovers at about 200 Hz,
    1 kHz and 5 kHz), measured only while the EQ page is up. It is cheap, needs no FFT, and does not touch the audio.

## The Visuals

13. **Every pixel of the screen.** The canvas holds 240 × 144, so the page draws the same figure twice, rows 0–143
    then 144–239, each line clipped to its strip first. No new buffer. The figure is generated from its own seed, so
    both strips agree.
14. **The families:**
    - tunnel: nested polygons falling inward
    - Sierpinski's triangle and carpet: an endless zoom into a corner, seamless because each is itself at 2× and 3×
    - Koch's snowflake
    - Pythagoras' tree
    - a kaleidoscope of 6, 8 or 12 axes
    - spirograph and the flower of life
    - flat dials

    One at a time, a new one every three to six chord changes, in a varied order.
15. **The OP-1 style, asked for during the work, is taken in spirit only.** Its screens, graphics and brand are
    Teenage Engineering's, so nothing of them is copied. What is taken is general:
    - flat, bold drawing: strokes two pixels wide, round dots on the corners, solid shapes, plenty of empty ground
    - a family of playful "instruments": solid discs, thick rings with turning hands, a ball bounced by the kick, flat
      level bars

    After Dark keeps its hairlines.
16. **The eras on the figures:**
    - **After Dark:** white hairlines on black, slower, film grain.
    - **Long Glow:** neon lines with a halo, breathing with the bass, sparks for the bells.
    - **Clean Signal:** ink on white, every figure also mirrored (perfect symmetry), changes cut clean with no growing in.
    - **Cut & Paste:** ink on paper, the screen always cut into blocks shifted and swapped on the pulse's grid.
17. **What reacts, and how:** the engine's own screen state, so nothing costs the audio.

    | What | What it does |
    |---|---|
    | A chord change | a new seed |
    | The kick | a small zoom push and a step of turn |
    | The pad | the lines' brightness |
    | The bass | the lines' weight, and Long Glow's breath |
    | The bells | sparks |
    | The cuts (a counter added to the engine) and the Live key playing | glitches |

    Reactivity scales all of them.
18. **The four knobs are global, not per era.** Per era would take 16 bytes, and only 4 spare bytes are left in the
    project. The Visuals' knobs are not saved by piece either.
19. **Leaving the page:** any page's button leaves Visuals, and GLO again goes back to Setup. Holding GLO shows the
    card, drawn over the normal header and knob strip, which come back while it is up.
20. **A knob turned on Visuals** shows its name and value at the foot for a moment. The screen reader says "Visuals
    page" and the knobs' values, never the figures.
21. **No reference images:** `docs/visuals/reference/` does not exist, so the style follows the prompt's words and the
    eras' own palettes.

## USB

22. **A study, nothing built:** see USB_FUTURE.md.
    - For the Visuals on a computer, the FM-1 should send its state and a web page draw the figures.
    - For four tracks, offline stems from the render harness come first. Live multitrack over USB fits full speed's
      bandwidth but not HALF-LIGHT's RAM, and it needs an fm1-base change.
