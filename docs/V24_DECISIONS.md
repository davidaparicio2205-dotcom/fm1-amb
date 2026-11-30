# HALF-LIGHT v2.4: decisions

The decisions taken during v2.4 without asking. In each case I took the most conservative option: the one that changes
the sound least and carries the least risk.

## Before starting

1. **`backup-v23`** is `main` as it was after v2.3 (1500ea9), pushed and not touched since. **`v24`** was cut from that
   `main`.
2. **The FM-1 had v2.3's final normal build installed** (`halflight.fwsc`, SHA-256 `dfc3708b…26ca`, CI run 46260534961,
   built from 0642751, the v2.3 merge). Its screen reader said "Pale Piano, F Mixolydian, tempo 81"; its crash log was
   empty.
3. **The prompt arrived cut off** in section 4, after "Hoy"; the whole of it came later, with sections 4 to 6 (see 15).
   Everything after that is as the whole prompt asks.

## 1. The cuts

4. **What the render and the simulator say.** The 8 pieces at their recipes, the same seed, count exactly as many cuts as
   `backup-v22`'s, both in the engine alone (`render.c`) and in the whole app with its UI (fm1-base's simulator, the
   pieces picked with PRESET). With v2.3's two sound changes off (`HL_V22`), the output is v2.2's sample for sample,
   the cuts included (the null test). Neither the pad's tamer nor the Slow redesign nor the format 8 migration stops
   them: the engine holds each piece's Cuts after a migration from format 7 (`expect enpar52`), and Live's keys, Slow
   over a repeat included, never leave them blocked (a probe with every key, then 30 s more).
5. **The emulator** (the real firmware, 320 MHz strict) cuts as the host does: Monochrome 17 in 2 min (the host app: 1,
   16, 16, 17 at each 30 s: the cuts come in phrases).
6. **What the FM-1 itself showed** (v2.3's diagnostics build with the cut counter, CI run 46279509823, through the
   emulator gate first: 0 xruns, its cuts as the host's). Its engine cut, the guard stayed at 0, but **the pieces kept
   in its project were not at their recipes**:

   | Piece | Cuts kept | Recipe | Also changed |
   |---|---|---|---|
   | Monochrome | 0 | 10 | Chorus 41, Phaser 32, Room 2 (55, 45, 0) |
   | Night Bus | 0 | 20 | |
   | Pale Piano | 90 | 8 | F Mixolydian at 81 (F Lydian at 66) |
   | Neon Fog | 10 | 10 | |
   | Glass Choir | 13 | 30 | Chorus 3, Phaser 5, Room 18 |
   | Glitch Garden | 0 | 45 | A Custom at 73 (D Dorian at 112) |
   | Fragments | 10 | 55 | Chorus 35, Phaser 37, Room 9 |
   | Static Folk | 2 | 60 | E Dorian at 90 (E Pentatonic minor at 112) |

   With Cuts at 0–13 in six pieces there was almost nothing to hear. No code moves them: MIDI in only plays notes and
   the clock, the migrations from formats 5, 6 and 7 keep each value or take the recipe (v2.2's and v2.3's project
   layouts are byte for byte the same), and LIVE's neutral settings don't include Cuts. They are settings turned on
   the panel and kept per piece, as the project is meant to keep them. Whose they are (a player's, or my own v2.3 tests
   on the device; those always went back with SAVE held) I can't tell. As the prompt said nothing on the FM-1 needs
   keeping, every piece was put back to its recipe with SAVE held. Then, in a minute each on the FM-1: Pale Piano 2
   cuts, Neon Fog 2, Glass Choir 27, Glitch Garden 128, Fragments 102, Static Folk 90, Monochrome 6, Night Bus 29, the guard at 0 and no xrun (the count a minute
   swings with each piece's phrases, as in the host: Monochrome's 16 a minute in the render come in bursts). To have
   v2.2's cuts back on a piece: SAVE held.
7. **The guard could take them away too.** Its third step sets new cuts aside, and the guard climbs a step
   every 256 frames while any single block passes 90 % of its time. A burst of heavy blocks (a piece change, Slow, a
   piano strike with both EQs up) can lift it from 0 to 3 in a few tens of milliseconds. Each step back needs 2 s with
   the average under 70 %, so the cuts are gone for 6 s or more, and again at the next burst. The device's diagnostics
   said only the guard's step at that moment (0 at each look), never its highest. The test that fails on v2.3's engine
   (`tests/host/cuts_test.sh`, the guard at its top through `--fake-load`): Glitch Garden, Fragments and Static Folk
   fall from 64, 81 and 96 cuts a minute to 0.
8. **The fix: the cuts are never the guard's.** They are the eras' own sound. The guard's third step is now the drum
   EQ on the drums' sends (see 11), the least audible of what v2.4 adds. The others are as before (1 Air and the pad's
   tamer, 2 Crush's sample hold and the piano's upper partials, 4 the bass's Grain and Drive).
9. **Tests.**
   - `tests/host/cuts_test.sh`, in CI against `backup-v22`: each piece's cuts a minute within 10 % of v2.2's, and the
     same with the guard at its top.
   - The scenario `cuts.amb`: the whole app, each piece a minute, picked with PRESET, the engine's Cuts as the piece's
     and its count at least 70 % of v2.2's in the same simulator.
   - The diagnostics build's Setup foot (and its screen reader, and the emulator's RAM dump) now says the cuts begun
     since the start, the piece's Cuts as the engine holds it, why there are none now (1 off, 2 Slow, 4 a repeat on
     the cut buffer, 8 the guard: v2.3 only), and the guard's highest step.

## 2. The drums

10. **v2.2's drums, exactly.** The kick's fundamental and the snare's body are v2.2's code again (not a switch). Tested:
   the drums alone (`--solo pulse`), the drum EQ flat, as built for the FM-1, are `backup-v22`'s sample for sample in
   all 8 pieces (the null test's new "drums" mode, against `backup-v22` and `backup-v2`). `HL_V22` now switches off
   the pad's tamer alone.

## 3. The EQs

11. **The drum EQ reaches the tails.** While it is on, the drums are rendered first, so the plate's, the echo's and
    the snare room's send buffers hold only the drums. The EQ then runs on those three sends too (mono, the bands that
    are on). The side (only the hats lean) now gets the high mid as well as the high shelf. The low bands still run on
    the mid only, since neither the kick nor the snare has any side. Flat, nothing changes: the drums render where
    they always did (the null test).
12. **No compensation, a protection instead.** v2.2's compensation took the weighted average of the boosts, and never
    less than half the highest, off the whole output: +12 dB was heard as about +6, the rest of the mix 6 dB down
    (measured: +5.6 dB at 350 Hz, −6 dB everywhere else). Both EQs now leave the level alone. While a band of either
    is above 0 dB, a protection watches the output just before the limiter. Over 0.85 (−3 dB out of the limiter) it
    brings the level down on that sample, and lets it back in about a second. With all eight bands at +15 dB, at the
    default master and at the master's top, the limiter is never held (0.000 % of the samples in the 8 pieces).
13. **Range, Q and the knobs.**
    - ±15 dB, in half dB, kept as before; a project's values from v2.2 and v2.3 (±12) load as they were.
    - The peaks' Q is 0.7 (v2.2's 0.9).
    - The gain knobs are progressive and never accelerated: half a dB a detent within 6 dB of flat, a whole dB beyond.
    - The format stays 8: the values only widened, the layout is the same.
14. **What it measures now** (`eq_test.sh`, `deq_test.sh`, the third octave at each band's centre: the low shelf's at
    half its corner, the peaks' at theirs, the high shelf's at 1.6 times its corner). At ±12 dB:
    - The general EQ moves every band 9.4–11.9 dB, in the 8 pieces.
    - The drum EQ moves every band 9.2–11.9 dB, drums alone, the era's cuts off (their repeats' lowered bits come after
      the EQ and are the era's). The exceptions are bands where a piece's drums hold nothing within 45 dB of their
      loudest third octave, such as Monochrome's above 3 kHz.

## 4. The record and the DJ filter

15. **The prompt's section 4 arrived later, whole** (the first copy was cut after "Hoy"). Read by its title alone at
    first, FX had got a fourth layer, a DJ filter page. That was taken back out as soon as the whole text came: FX is
    Space, Master, Live again, as in v2.3.
16. **"The record and a copy of the DJ indicator on FX's page 2, not on Live's."** In the code and the simulator, v2.3's
    FX B (the Master) drew its filters' curve and Live (C) the record. What the Master did draw was a **reading of the
    DJ filter** ("DJ LP 30") whenever it was moved: that copy is gone.
17. **Then the player settled it, from the FM-1:** first (with a photo of Live) the record on the page where Slow is
    turned, the Master, and Live with the Master's curve; then, the same evening, **the record on both pages, and the
    DJ filter small, only on its own page (Live)**. So:
    - **FX B, the Master: the record.** It turns with the sound, the Slow knob brakes it (to a crawl at its top), the
      Repeat knob lights its slice and jumps it back at every pass, Wash hazes it. Beside it: the four knobs' values,
      what plays (a repeat, Slow), the speed heard, the drive as a bar. No DJ filter here.
    - **FX C, Live: the record too**, as v2.3's (it reacts to every key: Slow, the repeats, Reverse, Gate, Crush,
      Pitch, Wash), the keys' map, what plays and the speed, and **the DJ filter small** under them, in place of
      v2.3's curve in its knob's cell: LP at the left and HP at the right, lit in the knob's (the era's) colour on the
      side it cuts, the value between them, a 5 px bar from the middle as far as it is turned.
    - The Master's curve (v2.3's FX B) is gone: the record took its place.
    - Every knob and key as before: only what is drawn changed.
18. **The record on the Master and Live alone, the DJ filter's bar on Live alone** (`drawn_scene`, `drawn_dj`, read by
    the scenario `fxlayers.amb` on every FX layer and on the other pages: the Garden, the Mixer, the EQ, the drum
    texture, the drum EQ, Setup, Visuals).

## 5. The FM-1, the limits

19. **SAVE while it plays costs one xrun, as it always did.** Measured on the FM-1 (v2.4's diagnostics build): each tap
    of SAVE while the garden grows adds exactly one xrun (3, 4, 5, 6, then 7 on another piece). SAVE held (the
    recipe) and a piece change add none. A save erases a sector of the SPI flash (fm1-base's `device/storage.c`), and
    the audio stalls while it does. The path is fm1-base's and HALF-LIGHT's save is v2.2's, untouched by v2.3 and
    v2.4. The autosave already waits for silence for this reason (V23_DECISIONS 4). The prompt asks that nothing
    else change, so SAVE was left as it is: documented here and in the report, and proposed as its own piece of work
    (duck the output and save, or save only at rest). The device tests below press SAVE only where the prompt's own
    steps do (none), so their xrun count is the music's alone. The single xrun read in the first device run came
    from the eight recipes I restored and saved just before it.
20. **The device's project, put back to the recipes and saved** (see 6), once with v2.3's diagnostics build and once
    with v2.4's: the first time SAVE held only, which a restart undid, since the project in flash still held the old
    values.
21. **No mirroring.** `fm1_mirror.py` needs a build with `mirror = true`, and its frame buffer needs about 12 KB of
    RAM. The FM-1 has 1 232 B left (v2.4's diagnostics build). The FX pages' screens are the simulator's
    (`tests/scenarios/fxlayers.amb`, the same drawing code), in `docs/visuals/v24/`. The device's state was read with
    its screen reader: Setup's foot says the load (now, its peak, its average), the xruns, the guard (now and at most),
    the cuts (begun, the piece's Cuts, why none), the RAM and the stacks' room.
22. **No USB recording.** The fm1 tools' meter fails on this Mac (in v2.3 the "HALF-LIGHT FM-1" input gave silence: the
    microphone permission, which only the player can grant). The sound was checked through the engine's renders (the
    same code) and the device's own numbers.
23. **Guard on the device.** At the 8 pieces' defaults, 0, and 0 at most. Only the worst case (everything at its
    costliest, Slow over the keys) lifts it, to 3 at most in Glitch Garden and Fragments. Its steps there are Air
    and the tamer, Crush's rate, the piano's partials and the drum EQ's sends, never the cuts.

## v2.4.1: SAVE unheard (its own PR, asked after v2.4)

24. **SAVE while the music sounds** brings the output down to silence first (`en_hold`: 15 ms, the same fade the piece
    changes use), saves once it is there (or after 80 ms at most), and lets it back in 30 ms, 20 ms after the save
    returns. The flash erase still stops the audio (fm1-base: the buffer zeroed, the interrupts off), but now inside a
    silence of the app's own: a short dip instead of a cut. At rest and quiet it saves at once, as before; SAVE held is
    still the recipe; the autosave waits while a save is under way.
25. **The xruns:** the platform still counts the render the erase held up. fm1-base is upstream (Charles Vestal's
    submodule), so HALF-LIGHT can't stop that count. The diagnostics build counts a save's xruns apart
    (`hl_diag.save_xruns`, and Setup's foot says "xruns N and M saving"), so the music's own count stays honest: 0.
26. **Tests:** `amb_test` (held at silence within 30 ms, a piece's duck under it doesn't let it up, back after), the
    scenario `savequiet.amb` (held, saved, kept over a restart, twice in a row, SAVE held still the recipe).

## v2.4.2: the kick heard (asked after v2.4.1)

27. **"The kick barely sounds in any pattern, even with Kick at its top"** (on headphones). The kick was v2.2's, sample
    for sample (checked), and nothing of v2.4 touches it: the drum EQ barely on and off give the same, and the EQs'
    protection never acts at these levels (the peak before the limiter 0.68, its line 0.85). Two things explain it:
    - **The Kick knob is its shape, not its level** (longer and deeper, or shorter and higher): turning it up makes the
      kick lower and longer, if anything less present. The MANUAL now says so.
    - **v2.2's kick is a pure sine falling to the root, with 0.4 of its second harmonic and no attack:** round and soft
      next to the pad.
28. **The player chose "more attack", not deeper, and asked to look into what drums sound good on the FM-1**, keeping
    the kit's character. What the sources agree on: a synthesized kick has a body, a pitch sweep and a transient;
    on small speakers it is heard through its harmonics, which a little saturation adds; an 808 or 909 snare is tone
    plus noise with their own envelopes; kick and snare usually sit about equally prominent. Then each voice alone was
    measured against the mix (render.c `--mute-drum`; LUFS, Night Bus): the mix −29.0, v2.2's kick −37.7, snare −43.3,
    hats −61.4. So the snare sat ~6 dB under the kick and the hats ~30 dB under the mix, close to unheard. The kit keeps
    its sounds (the falling sine, the 808-like hats, the snare's tone and noise, the room); only their weight changes:
    - **the kick:** a click at its start (noise with its low part taken away, rising in 0.5 ms, gone in 3 ms, 0.35 of
      the hit; its own random sequence, so the hats stay as they were), its second harmonic 0.7 (v2.2's 0.4; 0.8 lifted
      Static Folk's measured kick to 87 Hz, past ERA_BIBLE's 40–65 Hz), its peaks rounded a little (a cubic soft clip
      at 0.85: odd harmonics at 150–250 Hz), and the whole kick +3 dB in its body (+5 dB of gain, 2 of them for what
      the soft clip takes);
    - **the snare +4 dB, both hats +8 dB.**
    Now (Night Bus): kick −32.9, snare −39.3, hats −53.4, the drums −35.8 against the mix's −29.2. In the mix 0.5 to 0.9
    LUFS more where there are drums; the limiter clear (at most 0.005 % at the master's top); every ERA_BIBLE target
    met. `HL_V22` switches it all off, so the null test still proves everything else v2.2's, the drums included.
29. **Tests:** `tests/host/kick_test.sh` (in `run_tests.sh`), against v2.2's: the kick's body +3.2 dB, 100 to 160 Hz
    +3.5 to +4.4 dB, its click +21.8 dB at 4 kHz in Monochrome (no hats there); the snare alone +4.0 dB, the hats alone
    +8.0 dB; the limiter clear in the mix. The transitions test excuses at PLAY again a blow the drums alone make at the
    same moment (the first kick lands on silence there, and its new attack crossed the click detector's line).

## v2.4.3: Slow without odd repeats, the DJ filter's curve, Crush cleaner, the record at rest (asked after v2.4.2)

30. **"When Slow is on, the pattern stops being the same: odd repeats, even with Cuts off."** The Master's Slow, part
    way, slowed a tape after the mix (Slow's 0.45 s of it). A tape read slower than it's written falls behind, so
    every second or two (0.45 s / (1 − speed)) it was spliced to the newest sound: the music jumped, and the pattern
    came out reordered. No tape that fits the FM-1's RAM can avoid it. So, part way, Slow now slows **the garden
    itself**: one speed (`vsp`, 1 down to 0.5) scales the clock (the sixteenth's length) and every pitch (`mtof`, and
    the snare's body), gliding 0.25 s, as a record on a slower turntable. The pattern is the same, slower and deeper,
    for as long as it is left there; the echo is no longer borrowed, and the cuts keep playing on the slowed grid.
    The knob: 2^(−knob/94), an octave down at 94. At 95 and over, and on Live's Slow keys, the tape's crawl as before
    (never a jump: it freezes), the garden back at its own speed on the tape's curve (both glide 0.25 s, so what is
    heard only slows on the way: 0.5 → 0.49 → 0.41 → … the crawl). The envelopes, the reverb and the chord's drift keep their
    own time (a sound slowed, not a clock stretched). At 0 `vsp` is exactly 1: nothing else changes, sample for sample.
31. **The DJ filter on Live: the curve again,** as the player chose (v2.4's first drawing, in place of v2.4.2's
    "LP · LP 30 · HP" words): the master filters' response as they glide, dropping on the side cut, and under it the
    bar from the middle. Its value stays in its knob's cell above.
32. **Crush "a little aggressive":** at its top 7 bits (was 4) and a quarter of the rate (11 kHz; was an eighth), the
    hold's steps rounded off above ~9 kHz (a one-pole). Live's Crush key, 8 bits (was 6). `HL_V22` keeps the old.
33. **The record stops at rest:** both records (the Master's, Live's) brake to a stop in 1.2 s when PLAY rests the
    garden and spin up in 0.4 s when it grows; SPEED reads 0 % stopped. Shown again after a while, it is as it is
    now (no brake replayed).
