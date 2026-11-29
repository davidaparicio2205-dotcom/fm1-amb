# HALF-LIGHT v2.3: decisions

The decisions taken during v2.3 without asking. In each case I took the most conservative option: the one that changes
the sound least and carries the least risk.

## Before starting

1. **`backup-v22`** is `main` as it was after v2.2 (522b453), pushed and not touched since. **`v23`** was cut from that
   `main`.
2. **Every fault was reproduced first.** The render harness (`tests/host/render.c`) gained what that needed:
   - `--at T:play=`, `freeze=`, `piece=` and `slow=` (Slow's keys held apart from the others)
   - `--watch` windows
   - a click detector: a second difference 8 times its own 30 ms mean and above −54 dBFS
   - Slow's and the repeats' counters

   The v2.2 engine with those counters showed the faults below. The new tests fail on it and pass now.

## The faults

3. **Slow repeated itself.** Held, its reading fell the whole tape behind about every 1.5 s and jumped back to the
   newest sound (8 jumps in 14 s held). Let go, the tape's old sound played on at speed before the crossfade.
   - **Now, with the keys or the knob at 95 or more,** the reading never jumps. When it falls the whole tape behind,
     the writing stops and the reading plays on through what the tape holds, ever slower. If it ever reached the end,
     it would fall silent there, as a stopped record.
   - **With the knob part way** (a slower tape that keeps playing), it is spliced to the newest sound through a 40 ms
     equal-power crossfade of two readings.
   - **Let go,** it crossfades back to the live sound in 60 ms while it spins up.
   - **The reading** is a line between frames, with two samples averaged after it, which takes out the half rate's
     top image. A cubic was tried, but the FM-1's load at its worst asked for the line (see 28).
   - **The test** (`slow_test.py`): the eight pieces, the cuts at 0, 14 holds from 0.2 to 6 s. It finds 0 repeats,
     0 cuts, 0 jumps, and no more clicks than each piece has alone.
4. **The pop at rest.** The engine's fade at PLAY is clean in every render (no click, its largest step never above the
   piece's own). The pop is the autosave:
   - It waited only for the pad to fall under −40 dB.
   - A flash erase stalls the audio for a moment, and it cut the plate's and the bells' tails.
   - It now waits for the whole output under −66 dBFS (`en_out_level`, a held peak).
   - PLAY to rest also cancels bell strikes still waiting (a stutter's).
5. **A piece's change clicked, every time.** All its settings land at once, the pad's colour among them, under voices
   that are sounding. The UI now posts `en_duck()` first: the output goes down in 15 ms, the settings are taken, and it
   comes back in 30 ms. SAVE held (the recipe) does the same. Tested from each piece to each other
   (`transitions_test.py`).
6. **The pad's flares.** In the renders, the pad's 2–6 kHz rise now and then 8 to 16 dB over their own median for a
   second or two: Glass Choir's and Static Folk's formants, Glitch Garden's strings.
   - **The measure:** a 4th-order high-pass at 2 kHz on the pad, against its own 30 s average and against the whole
     pad.
   - **The action:** above +3 dB over the first, or −24 dB of the second, a band-pass at 2.6 kHz (Q 0.6) is subtracted
     to hold it at that line, 6 dB at most. Below, nothing changes.
   - **Measured** (the pad alone, 2 min a piece, 93 ms frames):

     | | Change |
     |---|---|
     | The loudest moments of 2–6 kHz | 0.5 to 2.4 dB down (Pale Piano −1.9, Glitch Garden −2.4) |
     | The median | within 0.5 dB |
     | The pad's body (under 2 kHz) | within 0.04 dB |

   - **The pad's new target** in `metrics.py`: its share of 2–6 kHz at most −16.0 dB in its brightest frame and
     −20.8 dB in its brightest 1 %. v2.2's pads reach −15.7 and −20.3.
   - **What was looked at and left:**
     - The steady 2.1 kHz peak in five pieces moves with the root: it is a harmonic, not a resonance.
     - The pad's flares with the era's cuts on come from the cuts' crushed repeats, the era's own sound.

## Live

7. **Stop is Slow** everywhere: the screen, the cards, the knob, the reader, the MANUAL. "STOP FAST" is "SLOW FAST".
8. **Slow is held apart** (`en_live_keys(key, slow)`):
   - The other keys and the knobs play under it, and Slow is the last of LIVE's stages.
   - The DJ filter and the master come after it, so the filter turned keeps moving in real time over a slowed tape.
   - **The tape is cut in two**, so Slow plays over a 1/4 or 1/8 repeat without either touching the other: the
     repeats' part is 0.95 s, Slow's 0.45 s. No RAM was needed: it is the same tape, in the pool.
   - **The cost:** a 1/4 repeat fits down to 63 bpm (before, 43 bpm). Every piece's own tempo is 64 or more. Slower,
     it plays a 1/8, as it already did for tempos too slow for the tape.
9. **The record:**
   - It turns at 33⅓ rpm times the speed heard (`en_tape_speed`, the mix of the tape and the live sound).
   - **A repeat:** the record jumps back to its slice's start at every pass. Its arc is the slice's real length: a bar
     over the repeat's slices a bar, at the tempo.
   - **Reverse** turns it backwards, **Pitch down** slows it with the reading.
   - **Gate** dims it (`en_gate_g`), **Crush** draws it in blocks, **Wash** hazes it as much as it is turned.
   - The engine publishes the repeat's state, place and speed.
   - It is drawn in thin lines and the era's colours. Nothing of a real deck is copied, and the OP-1 style is taken
     in spirit only.
10. **The DJ filter, small:** in its knob's cell, the master's two filters as they glide, 20 Hz–20 kHz across and 0 to
    −24 dB down 8 px, at 12 dB an octave as heard. Live's page lost its DJ bar to the record.

## The drums

11. **Deeper:** the kick's fundamental 2.6 dB up against its second harmonic (which still carries it on small
    speakers), and the snare's body (its 190 Hz tone) 4.6 dB up.
    - **Heard in the mix:** 45–250 Hz up 0.1–0.2 dB, the loudness up to 0.4 dB.
    - **Kept:** the kick at 46.7–61.2 Hz, inside 40–65 Hz, and every ERA_BIBLE target with it.
    - **The highs:** unchanged in level; their share falls by the body added.
12. **The Drum EQ** (SEQ's third layer):
    - **The bands:** v2.2's four (63 Hz, 250 Hz, 3.5 kHz, 10 kHz), on the drums' bus, the one Crush has, before
      Crush. Their ranges: 40–160 Hz, 100 Hz–1 kHz, 1–8 kHz, 5–16 kHz.
    - **Each piece's own:** saved with it, and SAVE held sets it flat (the recipe's).
    - **In mid and side:** the kick and the snare sit in the middle and only the hats lean, so the side gets the high
      shelf alone. That is five biquads a sample instead of eight (see 28).
    - **No level compensation**, unlike the general EQ: a boost is heard as one. With all four at +12, the general
      EQ's too and Crush at 100, the limiter stays clear in every piece (`deq_test.sh`).
    - **The sends:** the plate's and the room's are taken before it, as Crush's always were. So a −12 dB high shelf
      takes 2.5 dB or more off the drums' 6–16 kHz, not 12: the tails keep their own top (the test asks −2 there).
    - **The same gesture as the EQ:** HOME held + a knob its frequency, HOME + EDIT flat.
    - **The screen:** the EQ's page, smaller, with the drums' bus measured behind it.

## The bells' voice

13. **Knob 4 of the Bells page is Voice**, where Octave was. OCT− and OCT+ change the bells' octave (`ui.c`, `B_OCTDN`,
    `B_OCTUP`: `knob_set(P_BOCT)`), so nothing is lost. The voice is the piece's.
14. **Synthesis, not samples.**
    - Samples would have been read from flash in the audio interrupt, where the cache misses.
    - Samples would also have needed recording or licensing.
    - Synthesis needs no flash, and 720 B of RAM for six voices.
15. **The piano** (and the felt piano) is additive:
    - four partials of a string, stretched by its stiffness (`f_n = n f (1 + B n²/2)`)
    - each partial falling in two stages, the higher ones and the higher notes sooner
    - a second string 1.2 cents sharp
    - the hammer a short burst of low-passed noise; the felt's softer, darker and longer, so the mechanism is heard

    Partials above 1.8 kHz are softened, so the voices are warm on the FM-1's speaker. Every piece has 0 harsh peaks
    with either voice.
16. **The textures on the piano:**
    - Decay its ring.
    - Metal the strings' stiffness: more stretched, more metallic.
    - Tone (the Bells page) the hammer's hardness.
    - Stutter and Spread as the bells'.

    It plays in the bells' register (an octave down was tried: too dark against the bass). It is as loud as the bells
    (within 1.2 dB in every piece).
17. **Renders to listen to:** `app/build/ab/piano/` (`tools/render_ab.sh`), each piece with its bells, the piano and the
    felt.

## The Visuals

18. **The whole music**, each source its own way:

    | Source | What it does |
    |---|---|
    | The kick | a push and a turn |
    | The snare (the engine now tells it from the open hat: `en_snare_glow`) | a flash |
    | The hats | a pixel's shimmer |
    | Each bell's or piano's note | a burst of sparks |
    | The pad's swells | a breath, in every era |
    | The bass | one more level of recursion, and its weight |
    | The chords | the figure mutates |
    | The cuts and Live | glitches |
    | Slow | slows the whole page with the tape |
    | The DJ filter | its low-pass dims the lines, its high-pass takes their weight |

    The EQ and the master are left out: they move the sound's colour, and nothing on the screen said it better.
19. **The 3D scenes:**
    - five families: nested cubes, a torus, an icosahedron, a terrain flown over, a tunnel in perspective
    - each turned in three axes, seen in perspective, in thin lines
    - among the eight 2D ones, at most every other change of family
20. **ALGORITHM on the Visuals page** steps the scene and the reader says its name. The mode is left alone there, and
    elsewhere ALGORITHM is the mode as always. The card says it.
21. **At rest** the page fades with the sound, to near black in about 1.3 s, with small sparks in the era's colours now
    and then. Back in 0.5 s at PLAY.
22. **The emulator's worst case** turns ALGORITHM every 8 s on the Visuals page, so every scene, 3D or not, is measured
    at its costliest.

## The name

23. **`APP_BY "by CONEX"`** in `app.h`, under the name on the splash and the intro. The README and the MANUAL say
    "HALF-LIGHT by CONEX", and every credit to Charles Vestal and the others is kept.

## The format

24. **Format 8:** nine settings more a piece (the drum EQ's gains and frequencies, the bells' voice).
    - Formats 6 and 7 are read as their own layout and kept whole: the EQ and the Visuals' knobs from 7, the drum EQ
      flat and the bells' voice the bells.
    - The host's `storev7` writes a format 7 project, and `eq.amb` checks it.

## What did not change

25. **The update gesture is not touched.** The prompt's "OCT− + OCT+ 5 s" does not exist in fm1-base while running
    (V22_REPORT.md). Update mode is REC held at power-on, and it is untouched.
26. **The bootloader and the panel's calibration are untouched.**
27. **The null test against `backup-v22`** (and v2.1, v2, the eras) is built with `HL_V22=1`: v2.3's two chosen changes
    to the sound off (the drums' weight and the pad's flares). Everything else is identical, sample for sample. Those
    two are heard in `app/build/ab/v23/`.

## From the FM-1's own numbers

28. **The first v2.3 build, on the FM-1 (360 MHz), at its worst:**
    - The worst case was the piano, both EQs at +12, Slow pressed over a repeat, and everything else of v2 at its
      costliest.
    - It reached a load of 96 % in a block, with 5 xruns, in Fragments. The emulator at 320 MHz had said 83 %.
    - The device runs about 15 points above the emulator here (its averages too: 53–54 % against ~40 %).

    The emulator's parts at the worst block, against v2.2: the piano +730 µs, the drum EQ +570 µs, Slow's cubic
    +520 µs. So:
    - **The piano:** its partials drawn with their level as a line across the chunk, a faded partial skipped, the
      hammer only while it sounds. The same sound: its renders are unchanged to the hundredth of a dB.
    - **Slow:** read with a line again.
    - **The drum EQ:** in mid and side.
    - **The guard sooner:** 80 % smoothed or 90 % in a block, where it was 88 % and 95 %. It lets go under 70 % (was 75 %).
      Its first step also sets aside the pad's tamer; its second, the piano's two upper partials and second string.
29. **The Visuals' detail by the frame rate too.** Static Folk's Visuals page ran at 22 fps on the FM-1. The drawing's
    own cost did not see the audio's load taking the main loop's time. Under 25 fps a level of detail is given up; it
    comes back at 28 fps and a cheap frame, 2 s apart.
