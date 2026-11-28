# HALF-LIGHT v2: plan (approved, with the adjustments below)

Branch `v2-performance`, cut from `main` after PR #1 (the eras) was merged. `backup-eras` is that `main`, kept as
it is. The decisions taken while building it are in [V2_DECISIONS.md](V2_DECISIONS.md), and the result is in
[V2_REPORT.md](V2_REPORT.md).

## Adjustments (approved with the plan)

1. **Controls**: as proposed, with no changes.
   - Pressing the page's button again cycles its layers.
   - Stutter (P_GLITCH) moves to Bell texture, and Cuts takes its place on Colour.
   - Room stays on Colour, and Kick is one knob.
2. **The repeat is hybrid.**
   - 1/16 and 1/32 read the cut buffer (free when LIVE wins over the cuts) and never touch the echo.
   - Only 1/4 and 1/8 borrow the tape and pause the echo.
   - If a mono repeat from the cut buffer were clearly worse than stereo, the cheapest fix within budget applies.
     (It was built stereo from the start.)
3. **Cuts by default**: Pale Piano and Neon Fog (and any other calm piece) ≤ 10, the others as proposed.
   - A/B renders go in `app/build/ab/`: before = `backup-eras`, after = v2, 60 s, all eight pieces, the same seed,
     named `NN-name-A.wav` and `-B.wav`.
4. **CPU fallback**: if a piece passes 85 % at its worst after the savings, apply in order Air → the HP's
   resonance → Crush's sample-rate half.
   - One at a time, only as far as needed.
   - Each behind a documented `#define` and logged in V2_DECISIONS.md.
5. **Savings of section 6**: null-tested against `backup-eras` (same seed). Any that leaves a residual above
   −60 dB of the piece's level is dropped.
6. **A safe master**: gain compensation on the resonance.
   - Res 100 + Drive 100 + a swept LP must not hold the output tanh in saturation.
   - This case goes into the gate's worst-case script.

## 0. Where we start (measured, PR #1)

| | Now | Limit | Free |
|---|---|---|---|
| Audio, emulator 120 MHz, worst block per piece | 67–82 % (Static Folk 81, Glitch Garden 82) | ≤ 85 % (15 % headroom) | **3–18 points** |
| Audio, average | 49–71 % | | |
| RAM `.data+.bss` | 68 428 B | 98 304 B | 29 876 B |
| Pool | 332 208 B | 344 064 − 8 192 spare | 3 664 B |
| Image | 147 648 B | 581 564 B (app slot) | 433 916 B |
| Saved project | ~630 B | 3 840 B (one flash object) | |
| UI main band | 20–27 fps in the emulator | 30 fps target | (already short) |

At 120 MHz, one sample has 2 721 cycles, so **1 % of audio ≈ 27 cycles a sample**. The worst pieces have about
3 points (≈ 80 cycles a sample) for everything new in their worst case. That decides most of the design below. All
costs here are **estimates**. Phase 1 starts by adding a per-section cycle count to the host harness and the
Setup page so the emulator measures them.

**The budget conflict.** With every new effect at its worst at once, my estimate is +6 to +8 points. Static Folk
and Glitch Garden would then reach ~88–90 %. To stay ≤ 85 % without cutting the margin, the plan:
1. Takes ~3–4 points back from what runs today (section 6), measured before anything new goes in.
2. Makes the costly new parts exclusive. The LIVE repeat and tape stop pause the echo tape while they play (they
   share its buffer). The era's cuts and a LIVE repeat never run at once: LIVE wins.
3. Cuts effects in a fixed order if a piece still goes over: Air first, then the HP's resonance, then Crush's
   sample-rate half.

## 1. Controls: layers on each page

**Pressing the button of the page you are on cycles its layers.** It acts on release, like the pages today, so a
held button still opens its help card and does not cycle. Moving to another page always lands on layer A. The
knob strip's rule reads `BASS · B` with A/B/C tabs at its right, in place of today's page dots. The header keeps
the piece.

| Button | A (today) | B | C |
|---|---|---|---|
| HOME | Garden: Tempo, Evolve, Motion, Drift | **Mixer**: Pad, Bells, Bass, Pulse (the same P_PAD…P_PULSE) + a peak meter each | |
| ENV | Pad: Level, Swell, Bright, Voice | **Pad texture**: Cutoff, Width, Air, Attack | |
| ARP | Bells: Level, Density, Tone, Octave | **Bell texture**: Decay, Metal, Stutter, Spread | |
| LFO | Bass: Level, Octave, Glide, Fifth | **Bass texture**: Drive, Cutoff, Sub, Grain | |
| SEQ | Pulse: Level, Pattern, Swing, Hats | **Drum texture**: Kick, Snare, Hat decay, Crush | |
| FX | Space: Echo, Echo time, Reverb, Size | **Master**: HP, LP, Res, Drive | **Live**: Repeat, Stop, Wash, DJ filter |
| GLO | Setup: Root, Tune, MIDI out, Lights | | |
| SEL | Colour: Chorus, Phaser, **Cuts**, Room | | |

Changes against your table, and why:
- **Bell texture's Stutter is today's Glitch** (P_GLITCH, the bell stutter), moved there. The Colour page's third
  knob becomes **Cuts**, the era's own glitch (section 3), so Glitch is not two things.
- **Drum texture: Kick** is one knob for decay and pitch together (longer and deeper, or shorter and higher).
  **Snare** is its tone. The snare's room stays on Colour (P_ROOM), so it is not on two pages.
- **DJ filter does not add a filter**: it moves the Master's LP down (left) or its HP up (right), with the Master's
  resonance. It costs nothing extra.

Gestures that do not change: HOME held + SELECT = tempo (HOME's release after it is already ignored, so it does not
cycle). Holding a button 0.9 s = its card, for the layer you are on. SAVE held = the piece to its recipe, which now
also sets LIVE to neutral. OCT− + OCT+ for 5 s = update mode, untouched. SELECT steps through pages (layer A).

## 2. New parameters

Every saved parameter's default is the value that **sounds like today**. The parameter is then bypassed or a
no-op, so Phases 1 and 2 change nothing audible until a knob is turned. Bipolar ones are offsets from today's
behaviour.

| P_* | Name | Range | Default (all pieces) | What | Bypass |
|---|---|---|---|---|---|
| P_HPF | HP | 0..100 | 0 | 20 Hz–2 kHz, exponential | 0 and DJ ≤ 0 |
| P_LPF | LP | 0..100 | 100 | 20 kHz–150 Hz | 100 and DJ ≥ 0 |
| P_RES | Res | 0..100 | 20 | Q 0.7–6, both filters | |
| P_DRIVE | Drive | 0..100 | 0 | up to +18 dB into the output soft clip, level-matched | 0 = today |
| P_PCUT | Cutoff | −50..50 | 0 | the pad bus low-pass, ±2 octaves | |
| P_PWIDTH | Width | 0..100 | 50 | pad voices' pan spread and the saw voices' detune (50 = today) | |
| P_AIR | Air | 0..100 | 0 | breath noise, band-passed, follows each voice's swell | 0 |
| P_PATK | Attack | −50..50 | 0 | the breath's rise ×¼..×4 | |
| P_BDECAY | Decay | −50..50 | 0 | bells' ring ×½..×2 | |
| P_METAL | Metal | 0..100 | 0 | the modulator off its integer ratio (inharmonic) | |
| P_GLITCH | Stutter | 0..100 | (recipe, unchanged) | today's bell stutter, moved | 0 |
| P_SPREAD | Spread | 0..100 | 50 | the loops' pan spread (50 = today) | |
| P_BDRIVE | Drive | 0..100 | 0 | tanh on the bass, level-matched | 0 |
| P_BCUT | Cutoff | 0..100 | 100 | 1-pole low-pass, 100 = open | 100 |
| P_BSUB | Sub | −50..50 | 0 | the sub-octave's share | |
| P_BGRAIN | Grain | 0..100 | 0 | the upper harmonics (3rd, 4th, 5th) | 0 |
| P_KICK | Kick | −50..50 | 0 | decay and drop together | |
| P_SNARE | Snare | −50..50 | 0 | the noise band's centre | |
| P_HATDEC | Hat decay | −50..50 | 0 | both hats' length | |
| P_CRUSH | Crush | 0..100 | 0 | drum bus: 16 → 4 bits, then sample-hold to ÷8 | 0 |
| P_CUTS | Cuts | 0..100 | per piece, phase 3 | the era's glitch amount | 0 |
| P_CUTSTYLE | (recipe) | 0..3 | the piece's era | which era's glitch; on no page, as Trim | |
| P_REPEAT | Repeat | 0..4 | 0 | off, 1/4, 1/8, 1/16, 1/32; **not saved** | 0 |
| P_TSTOP | Stop | 0..100 | 0 | the tape's speed down to standstill; not saved | 0 |
| P_WASH | Wash | 0..100 | 0 | the whole mix into the plate, decay toward hold; not saved | 0 |
| P_DJF | DJ filter | −50..50 | 0 | LP left, HP right; not saved | 0 |

The 22 saved ones bring the project to 55 parameters a piece, ~1 050 B (limit 3 840). The 4 LIVE ones sit after the
saved range, so the project never stores them. They go to neutral at power-on, on a piece change and on SAVE held.
**PROJ_FORMAT 6**: from 5, every value is kept and the new ones take the recipe's default. Formats 3 and 4 still
reset to the recipes as today. There is a `storev5` in the host and a test `migrate5.amb`.

Smoothing: every continuous new value glides over ~20 ms (one-pole, once a 32-sample block for coefficients,
per sample for gains). Repeat engages and leaves on the grid with a 3 ms crossfade. Tape stop's speed glides
~150 ms.

## 3. Glitches with each era's character (Phase 3)

All of them are **cut to the pulse's grid**: they start on a sixteenth (or a 32nd), last whole grid steps, and are
drawn from the same seeded generator, so a bar's cuts repeat when the groove repeats. At 0 nothing runs. They play
from a new **cut buffer**: 20 KB in `.bss`, 10 240 mono int16 samples at 22.05 kHz (0.46 s: a 1/8 at ≥ 65 bpm, a
1/16 at any of the pieces' tempos). Each era records from a different bus:

| Era | Cuts do | Source |
|---|---|---|
| After Dark | tape dropouts (−12 to −24 dB for a 16th, the tape's darkening) and a slow wow on the pad, through the chorus's delay. The pad "flickers": one 16th dipped and back, like a streetlight passing | pad bus |
| Long Glow | bell stutters whose repeats climb an octave, sent harder to the plate (a shimmer made of the bells, not a pitch shifter, which would not fit) | bells |
| Clean Signal | short 1/32 repeats of the bells and the formant choir, dry cuts (the pad gated to silence for a 16th), bits 12 → 8 on the repeats | bells + pad |
| Cut & Paste | 1/32 slices of the last 1/8 played back reordered, a repeat on the drums, a rhythmic gate on the pad, crush on the repeats | drums + pad |

Defaults (**this changes how all eight pieces sound, Pale Piano and Neon Fog included**, which the first round
asked me to confirm with you): Cuts 15 and 20 (After Dark), 20 and 15 (Long Glow), 35 and 45 (Clean Signal),
55 and 60 (Cut & Paste). Each is tuned against the targets and scored by ear-proxy metrics.

`tools/metrics.py` gets **"cuts on the grid"**. The harness logs every cut's start sample (engine, `EN_HOST`). The
check is that each start sits within 1 ms of a sixteenth or 32nd of the tempo, and that the same bars of a groove
cut at the same steps. ERA_BIBLE gets each era's cut and why, and the self-audit stays: no melodies, patterns or
names from the band, and the cut rules are generic (dropout, stutter, slice, gate).

## 4. Visual (Phase 4)

The scenes stay. On top:
- **Purer eras**:
  - After Dark: strict black and white, no grey ground tint, contrast up, grain kept.
  - Long Glow: pink and blue more saturated, the glows 15 % larger (inside the cost of today's, with the integer
    glows).
  - Clean Signal and Cut & Paste: sharper edges and the palette's accents only.
- **The module language** (inspiration only: no logos, no copied screens):
  - small capitals as labels (`HP`, `DRV`)
  - exact readings on the knob strip (`HP 120 Hz`, `LP 4.2k`, `DRV 42`, `1/16`)
  - a hairline grid in the new pages
  - **each knob its own colour** (KNOB 1–4: four of the era's palette entries; the ring, the value and the
    matching mark in the page)
  - one geometric icon per instrument (pad: circle, bells: triangle, bass: square, pulse: bar)
- **The new pages draw in the main band, in the era's palette, instead of the scene**:
  - Mixer: four faders, each with its peak meter and its icon.
  - Master: the filter's response curve, live (HP, LP, resonance peak, the DJ's offset), drawn as 60 segments from
    the coefficients, plus a drive bar.
  - Live: a 1/4 bar cut into the repeat's slices, the playing slice lit, the tape stop as a slowing reel, and
    Wash as a rising fill.
  - Textures: each instrument's shape changed by its four values (the bass's wave clipped by Drive, the bells'
    decay curve, the pad's noise grain).
  - These pages are cheaper than the scenes (rects and lines), so they hold 30 fps.
- The scenes' frame rate is already below 30 in the emulator (20–27). Phase 4 starts with the scorecards' noted fix
  (Long Glow's glows every other frame) and does not add per-pixel work to the scenes.
- Captures regenerated, scorecards round 4, VISUAL_SYSTEM updated.

## 5. Docs and accessibility (Phase 5)

- A help card for each new layer (hold the page's button while on that layer).
- The screen reader says page, layer and values ("Bass texture: Drive 0, Cutoff open …"). The new words go into
  words.tsv.
- MANUAL gets a new section, "Layers, Mixer and Performance", the parameter table and the control map. The README's
  "In short" table gets the new gestures.
- Tests:
  - scenarios: `layers.amb` (cycling, landing on A, help per layer), `mixer.amb`, `live.amb` (neutral after a piece
    change and after SAVE held, never saved), `migrate5.amb`
  - `amb_test.c`: each new DSP stable at its extremes, bit-exact bypass at 0 (the output equals today's for the
    same seed), no NaN or denormals over 10 minutes

## 6. CPU and memory, per new part

Estimates at 120 MHz; Phase 1 measures them.

| Part | Cycles a sample (est.) | Audio % | RAM | When off |
|---|---|---|---|---|
| Layer peak meters (max\|x\| per layer per block) | ~8 | 0.3 | 32 B | always on (cheap) |
| Master HP (stereo SVF) | ~25 | 0.9 | 32 B | skipped |
| Master LP + Res (stereo SVF) | ~25 | 0.9 | 32 B | skipped |
| Master Drive (a gain into today's output tanh) | ~2 | 0.1 | | gain 1 |
| Pad Cutoff, Width, Attack (coefficients, every 32 samples) | ~1 | 0 | | |
| Pad Air (one noise, one band-pass, on the pad bus) | ~10 | 0.4 | 16 B | skipped |
| Bell Decay, Metal, Spread (at the strike) | 0 | 0 | | |
| Bass Drive + Cutoff + Grain (mono, one voice) | ~20 | 0.7 | 16 B | skipped |
| Drum Kick, Snare, Hat decay (at the hit) | 0 | 0 | | |
| Drum bus + Crush | ~12 | 0.4 | 2 KB (the drum bus) | the drums write the mix directly, as today |
| Cuts: record + play the cut buffer | ~20 | 0.7 | **20 KB** | skipped |
| LIVE Repeat / Stop (the tape buffer, the echo paused) | ~20 (the tape's own ~15 saved) | ~0.2 net | 0 | skipped |
| LIVE Wash (the mix into the plate's input) | ~4 | 0.1 | | skipped |
| LIVE DJ (moves the Master filters) | 0 | 0 | | |
| **Worst case, all on** | **~170** | **~6.5** | **~22.2 KB** | |

**LIVE Repeat reuses the echo's tape buffer** (124 KB in the pool). That buffer runs at 11 kHz and only holds the
echo send, so it cannot be read as-is. While Repeat or Stop is engaged, the tape echo fades out (50 ms) and the
buffer records the full mix: stereo int16 at 22.05 kHz, 1.4 s, a 1/4 down to 43 bpm. A 1/4 at a slower tempo
falls back to a 1/8. When they let go, the echo comes back from silence, so its tail is lost. That is the trade:
there is no room for a second buffer this size.

Totals after the plan: RAM ~90.6 KB of 98.3 (7.7 KB free), pool unchanged, image ~+10 KB (≈ 158 KB of 582).

Today's costs, to take back first (Phase 1, each measured, none audible):
- the bells' FM at amplitude < −40 dB, computed every other sample, with the same tail
- the plate's input, skipped while its send is 0 on a block
- the phaser's 4 all-passes, computed at half rate (its sweep is 8 s)
- the bass's 4 sines, read from one phase table pass

The target is −3 points on Static Folk and Glitch Garden. If the measured gains are smaller, the fallback order of
section 0 applies, and I report it.

## 7. Phases and gates

Each phase ends green on:
- `sh tests/run_tests.sh`
- `tools/render_all.sh` (all ERA_BIBLE targets at the defaults)
- the build (RAM, pool, image)
- `tools/emulator_check.sh` at 120 MHz, 8 pieces × 5 min, **worst ≤ 85 % with the phase's new parts at their
  worst** (a `FM1_BENCH_KEYS` script that opens every filter, drive and Crush, and Cuts at 100)

Then a short summary each time: what changed, before/after (CPU average and worst, RAM, pool, image, LUFS per
piece), and what to hear and see.

1. **Mixer and Master/Performance**: the layers, Mixer + meters, Master, Live, the drum bus, format 6, the
   savings, the cycle counters.
2. **Textures**: pad, bell, bass and drum textures.
3. **Era cuts**: the cut buffer, the four styles, the defaults, the grid metric, ERA_BIBLE.
4. **Visual**: purer eras, the knob colours, the module pages, fps.
5. **Docs**: help, reader, manual, README, captures; the final `halflight.fwsc` and report.

## 8. Decisions for you

1. **Layers by pressing the same button again**, LIVE not saved, Textures and Master saved per piece: as you
   proposed. No change.
2. **Stutter moves to Bell texture, Cuts takes its place on Colour, the room stays on Colour, Kick is one knob**:
   my change to your table.
3. **Repeat and Stop take over the echo's tape** (the echo's tail is lost while they play), or no 1/4 repeat
   (1/16 and 1/32 only, from the cut buffer, the echo untouched).
4. **Phase 3 changes the default sound of all eight pieces**, Pale Piano and Neon Fog included.
5. **Static Folk and Glitch Garden at their worst** may need the fallback cuts if the savings do not reach −3
   points.
