# HALF-LIGHT v2: report

What v2 is, where the firmware is, what to listen and look for, the measurements before and after, and what is not
done. The decisions behind it are in [V2_DECISIONS.md](V2_DECISIONS.md), and the plan in [V2_PLAN.md](V2_PLAN.md).

## The firmware

- **`app/build/halflight.fwsc`**, built by CI from `main` after the v2 merge. It is also the *firmware* artifact of
  that CI run.
- **In the emulator:** open <https://joakimeriksson.github.io/fm1-emu/?fw=local&mhz=120>, choose **Open .fwsc…**,
  pick `halflight.fwsc`, then press **Start**.
- **On the FM-1:** use your usual installer (`python3 base/tools/fm1_install.py app/build/halflight.fwsc`, or
  fm1-base's web installer). Saved projects from the eras (format 5) are kept whole.
- **Back to yesterday's version:** the branch `backup-eras` is `main` as it was before v2. Its CI artifact, or
  `./build.sh` on that branch, gives yesterday's `halflight.fwsc`. Install it the same way. Its project format is 5,
  so a project saved by v2 (format 6) is not read by it and starts from the recipes.

## The controls

Pressing the button of the page you are on cycles its layers. Another page's button, or SELECT, lands on layer A.
Holding a button for a second shows its card, for the layer you are on.

| Button | A | B | C |
|---|---|---|---|
| HOME | Garden: Tempo, Evolve, Motion, Drift | Mixer: Pad, Bells, Bass, Pulse (the layers' levels), with meters | |
| ENV | Pad: Level, Swell, Bright, Voice | Pad texture: Cutoff, Width, Air, Attack | |
| ARP | Bells: Level, Density, Tone, Octave | Bell texture: Decay, Metal, Stutter, Spread | |
| LFO | Bass: Level, Octave, Glide, Fifth | Bass texture: Drive, Cutoff, Sub, Grain | |
| SEQ | Pulse: Level, Pattern, Swing, Hats | Drum texture: Kick, Snare, Hat decay, Crush | |
| FX | Space: Echo, Echo time, Reverb, Size | Master: HP, LP, Res, Drive | Live: Repeat, Stop, Wash, DJ filter |
| GLO | Setup: Root, Tune, MIDI out, Lights | | |
| SEL | Colour: Chorus, Phaser, Cuts, Room | | |

These are unchanged:
- PLAY, REC and EDIT, ALGORITHM (the mode), PRESETS (the piece), and OCT− / OCT+.
- HOME held + SELECT sets the tempo.
- SAVE saves; held, it puts the piece back to its recipe, and now also sets Live to neutral.
- OCT− + OCT+ held for 5 s is update mode.

Live is never saved. It is neutral at power-on, after a piece change and after SAVE held.

## What changed in each era, and what to listen for

Every v2 texture and master value starts at the piece's own sound. Proof: with the cuts off, v2 renders every piece
sample for sample as the eras did (`tools/null_test.sh`, in CI). The only change to the default sound is each era's
**cuts**, always on the pulse's grid.

| Era | Pieces (Cuts) | The cuts | A/B to compare |
|---|---|---|---|
| After Dark | Monochrome (10), Night Bus (20) | tape dropouts for a sixteenth, darker as they dip; the pad flickering; a slow wow in the pad's chorus | `app/build/ab/01-monochrome-A.wav` / `-B.wav`, `02-night-bus-…` |
| Long Glow | Pale Piano (8), Neon Fog (10) | now and then a bell's strike repeated an octave up on the next sixteenths, into the reverb (Pale Piano's 8 may play none in a minute) | `03-pale-piano-…`, `04-neon-fog-…` |
| Clean Signal | Glass Choir (30), Glitch Garden (45) | the last 32nd repeated with fewer bits; the pad cut dry for a sixteenth | `05-glass-choir-…`, `06-glitch-garden-…` |
| Cut & Paste | Fragments (55), Static Folk (60) | 32nds reordered, a beat repeat (crushed), the pad gated on the 32nds | `07-fragments-…`, `08-static-folk-…` |

The A/B files are 60 s at the same seed. A is `backup-eras` and B is v2. Make them with `tools/ab_renders.sh`; they
are already in `app/build/ab/` on this machine.

**What to try:**
- **Master:** HP, LP and Res, and watch the curve move.
- **Live:** Repeat at 1/16, then at 1/4 (the echo fades away and comes back); Stop at 100 (the sound slows to a
  standstill); Wash; the DJ filter.
- **Textures:** Air on the pad, Grain and Drive on the bass, Crush on the drums.

**What to look at:**
- After Dark is strictly black and white now.
- Long Glow's neon is more saturated.
- Each knob has its own colour.
- The new pages are panels in the era's colours: the Mixer's faders and meters, the Master's live response curve,
  Live's slices and reel, and the texture shapes.

## Before and after

Before is the eras (`backup-eras`); after is v2 at its recipes, with the cuts in.

| Piece | LUFS before → after (60 s) | Peak dBFS after | Cuts in 60 s (off the grid) |
|---|---|---|---|
| Monochrome | −30.2 → −30.5 | −18.5 | 16 (0) |
| Night Bus | −29.6 → −29.8 | −16.3 | 24 (0) |
| Pale Piano | −28.2 → −28.2 | −15.6 | 0 (0) |
| Neon Fog | −29.6 → −29.6 | −14.7 | 3 (0) |
| Glass Choir | −30.8 → −31.0 | −17.9 | 31 (0) |
| Glitch Garden | −28.7 → −28.9 | −15.6 | 64 (0) |
| Fragments | −29.2 → −29.4 | −17.2 | 81 (0) |
| Static Folk | −29.1 → −29.4 | −13.8 | 96 (0) |

- **All of ERA_BIBLE's targets are met at the defaults** (`tools/render_all.sh`): loudness spread 2.8 dB, no harsh
  peaks, kicks 46–61 Hz, the bass slow, the 30 minutes clean.

| Build | Eras (yesterday) | v2 |
|---|---|---|
| Image | 147 648 B | 175 012 B (of 581 564) |
| RAM `.data+.bss` | 68 428 B | 94 852 B (of 98 304) |
| Pool | 332 208 B | 332 208 B (unchanged; the 8 KB spare kept) |

**Audio CPU, emulator at 120 MHz, 5 minutes per piece.** "Worst" is the highest load over the run. "End" is the
load at the end of the run, not an average: this gate did not measure averages.

| Piece | Eras: worst | v2 normal: end / worst | v2 at its worst: end / worst | xruns |
|---|---|---|---|---|
| Monochrome | – | 73 / 83 | 56 / 82 | 0 |
| Night Bus | – | 62 / 82 | 61 / **93** | 0 |
| Pale Piano | – | 54 / 65 | 54 / 73 | 0 |
| Neon Fog | – | 63 / 80 | 68 / 84 | 0 |
| Glass Choir | – | 50 / 80 | 61 / 84 | 0 |
| Glitch Garden | 82 | 62 / 79 | 81 / **91** | 0 |
| Fragments | – | 62 / 83 | 71 / 84 | 0 |
| Static Folk | 81 | 69 / 84 | 64 / **89** | 0 |

- **Yesterday's gate** measured the eras at 49–71 % on average and 67–82 % at worst. It read them from screenshots,
  so not every piece has a number in the first column.
- **The worst case** (`tools/emu_worst.py`) is everything new at its costliest:
  - the master's filters open and resonant, the drive full
  - Air, the bass's Drive and Grain, and Crush full
  - the cuts at 100
  - Wash full, the DJ filter swept, and the repeat and tape stop played in turn
- **The limit of 85 % is met by 5 of the 8 pieces at their worst. It is not met by Night Bus (93), Glitch Garden
  (91) and Static Folk (89).** None of them has an xrun.

**Fallbacks.**
- The plan's fallbacks (Air, then the high-pass's resonance, then Crush's sample hold) are in the code as
  `HL_AIR`, `HL_HP_RES` and `HL_CRUSH_SR` in `app/dsp/amb.c`, all set to 1 (on).
- A build with all three taken out still measured up to 101 %, so they are not what decides this.
- Instead a guard (`HL_GUARD`, on) applies the same order and more, only while the FM-1 is busy, and gives each back
  after 8 s of room. You should not hear it at normal settings. It is the MANUAL's "When the FM-1 is busy".
- **To revert:** to take an effect out for good, set its `#define` to 0. To switch the guard off, set `HL_GUARD` to
  0. In either case, rebuild.

**Screen.**
- 21–27 fps at 120 MHz in normal runs and 17–27 at worst. **The 30 fps target is not reached at the test clock.**
- Long Glow is the costliest era to draw (17–36 ms per frame at 120 MHz).
- On the FM-1 (240 MHz) the drawing runs twice as fast. Check it on Setup.

## Checklist on the FM-1

1. **Boot:** the splash, then the intro, then After Dark. Saved pieces from the eras are still yours.
2. **CPU:** open Setup (GLO) in each piece. The foot of the page shows the audio load now and at its worst, the
   xruns and the fps. Note them. Then turn on everything in Night Bus or Glitch Garden and look again (xruns should
   stay 0).
3. **Layers:** press each page's button again: the tab moves (A, B, C) and the page changes. SELECT always lands on
   A. Hold a button for its layer's card.
4. **Mixer:** the faders are the levels (they move the Pad page's Level too), and the meters move.
5. **Master:** HP and LP move the curve. Res 100 + Drive 100 + LP swept should never sound clipped.
6. **Live:**
   - Repeat 1/16 (the echo stays) and 1/4 (the echo fades, then returns).
   - Stop to 100, then back.
   - Wash, and the DJ filter both ways.
   - Change the piece: everything on Live goes back to neutral.
7. **Saving:** turn a texture, SAVE, power off and on: the texture is kept and Live is neutral. Hold SAVE: the
   recipe comes back.
8. **From format 5:** a project saved by yesterday's version loads with every piece as you left it.
9. **Update mode:** OCT− + OCT+ held for 5 s still goes into update mode, so the installer can reach it.
