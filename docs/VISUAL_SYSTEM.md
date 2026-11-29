# HALF-LIGHT: the visual system

The screen is a 240 × 240 RGB565 panel. HALF-LIGHT keeps its three bands: the **header** (28 px: the piece, the
key, the tempo, the beat light, the battery), the **main band** (144 px) and the **knob strip** (68 px: the
page's four values). The header and the knobs take each era's palette and stay plain, so a value can be read at a
glance. The main band is the era's **scene**. It redraws every second UI frame (30 fps) and is
the instrument itself, drawn in that era's way. Code: `app/era_palette.h` (palettes), `app/visuals.c` (scenes),
`app/ui.c` (the bands).

## Principles

1. **Nothing is lost.** Every scene shows what AMB-1's garden showed: the chord and its name, the scale with its
   root, the four bell loops (13, 17, 23, 29 steps) with their notes and playheads, the three drums' bars and
   their steps, the four layers' levels, and the way to the next chord (or "held" when frozen). The scenes only
   change how these look.
2. **Sound moves light, never the reverse.** Each visual element follows one engine value the UI already reads
   (`en_pad_amp`, `en_loop_glow`, `en_drum_glow`, `en_bass_level`, `en_arc`, `par[P_ECHO]`, `par[P_REVERB]`).
   Nothing is random except the grain and the paper's fibres.
3. **Tight, not flashing.** The kick and snare pulses are ~70 ms (`en_drum_glow` decays ×0.95 a chunk). They move
   a hairline, a ring or a grid's weight, never the whole screen's brightness.
4. **Slow things are slow.** The bass breathes on a 9 s cycle. The pad's glows drift at 0.01–0.02 Hz. The arc
   changes grain, haze and the glitch share over minutes.
5. **Cheap.** Fills and rows (`cv_rect`), blends of 1/256 (`px_mix`), additive light with ordered dither (`px_add`:
   no rings in dark gradients). Only the glows (radius ≤ 50 px, falloff `(1 − d²/r²)²`, no square root) are
   per-pixel.

## The mapping, per era

| Sound | After Dark | Long Glow | Clean Signal | Cut & Paste |
|---|---|---|---|---|
| Pad (each voice) | a reflection shimmering down a wet road | a big soft glow, pink or cold blue, drifting | a signal line, as tall as it sings | a paper bar |
| Bells (loops) | four rows of city lights; a strike: a star glint | neon rings round the scale; a strike: a bloom | sequencer rows; a strike lights its cell | torn strips; a strike: the accent |
| Echo | the glint's streak, as long as Echo × the strike | trailing blooms of the last three strikes | (clean: no trails) | (cut: no trails) |
| Reverb | (haze) | the glows' size | – | – |
| Bass | haze along the horizon, breathing | violet haze rising from the bottom | the ground's light | halftone dots swelling |
| Kick | the horizon tightens: a second, brighter hairline | a ring of light closing in | the grid's lines darken | a cut: the tiles turn cold on the hit |
| Snare | a short line above the horizon | – | a slice shifts (machine half) | a cut |
| Arc | more grain when sparse | – | the machine's half: glitch slices, a coral beat cursor | – |
| Pattern rests | – | – | – | a freeze: the tiles hold until the next hit |

## Era 1: After Dark

- **Brief:** monochrome, high contrast, film grain, a night city's light, strict minimal geometry, slow and
  intimate motion.
- **Palette:** greys only: ground `#0A0A0C` to `#181818`, lines `#3A3A40`, text `#E4E4E8`, accent pure white. No
  hue anywhere: grey light is added to green at twice the steps of red and blue, so it stays grey in RGB565.
- **Light:** points with small halos. Star glints with horizontal streaks. One hairline horizon.
- **Texture:** ~400 grain specks a frame, light and dark, denser as the arc thins.
- **Geometry:** horizontal only: four rows, the horizon, vertical reflections.
- **Motion:** the reflections shimmer (two slow sines per row). The rest moves only with the sound.

## Era 2: Long Glow

- **Brief:** neon pink and cold blue glow, haze and bloom, big soft shapes, cinematic and slow.
- **Palette:** indigo `#120A28` to plum `#3A1040`, pink `#FF60B8`, cold blue `#6ED6FF`, violet haze.
- **Light:** additive: glows stack and bloom. The scale and the chord sit in the middle, white-pink.
- **Geometry:** the garden's rings (as AMB-1's, a reference to its origin), round dots, the meters rounded.
- **Motion:** the four glows drift on independent slow Lissajous paths. Blooms decay with the bell's glow.

## Era 3: Clean Signal

- **Brief:** clean, bright, digital. Scanlines, a soft grid. Data and glitch accents enter in the middle of the
  cycle, with the same two halves as the sound.
- **Palette:** white `#ECF0F5`, slate, one blue `#0070E0`, a coral `#FF5C46` reserved for the pulse and the
  machine.
- **Geometry:** a 17 × 12 px grid. Cells, squares, one-pixel rules.
- **The two halves:** while the arc is sparse (floating), the screen is still and clean. As it turns full
  (`en_arc > 0`), on the pulse's hits 1–3 slices of the scene shift sideways by up to 12 px (the canvas's rows,
  moved in place) with a coral tint, and a beat cursor marks the kick.

## Era 4: Cut & Paste

- **Brief:** fragmented collage, cuts and freezes, cold and warm contrast, irregular timing that stays exactly in
  sync with the fixed pattern.
- **Palette:** warm paper `#E0A064`, card `#F2CEA0`, cold card `#96A8B6`, ink `#24140A`, a cold blue accent.
- **Geometry:** six overlapping cards with offset shadows: the chord (two typefaces, letter by letter), the loops,
  the pad, the bass, the scale, the drift.
- **Timing:** on each step where the kick or snare plays, the step's number (hashed) picks which two cards are
  cold. Between hits nothing changes: the freeze. The pattern is fixed, so the cuts are irregular within a bar and
  identical bar after bar.

## v2: purer eras, and the module pages

**Purer eras.**
- After Dark is strictly black and white. Its frost (the frozen chord's colour) was the one blue left and is now
  a grey, its black is deeper, and its lines and text have more contrast.
- Long Glow's pink and blue are more saturated, and the pad's glows are stronger (not larger: their cost is per
  pixel).
- Clean Signal's lines and Cut & Paste's ink are a step sharper.

**Each knob its own colour.** KNOB 1–4 take four of the era's palette entries: the pad's, the bells', the
bass's and the pulse's colours. Each knob's ring and a short rule under its name show that colour in the knob
strip, and the module pages use the same colours for that knob's value. So turning KNOB 3 changes the thing drawn
in KNOB 3's colour.

**The module language** (inspiration only: no logo, no brand, no copied screen):
- small capital labels with a sub-label in the dim colour (`MASTER HP LP RES DRV`)
- a dotted hairline grid every 12 px
- exact readings (`HP 80Hz`, `LP 2.2k`, `1/16`, `LP 20`)
- one geometric mark per instrument: the pad a circle, the bells a triangle, the bass a square, the pulse a bar
- the layer shown as tabs (A, B, C) after the page's name, in the knob strip

**The layers' pages** draw in the main band instead of the era's scene (`app/modules.c`). They use rects and lines
only, so they cost less than the scenes.

| Page | What it shows |
|---|---|
| Mixer | four channel strips: the instrument's mark and name, a fader (the layer's level, the same value as KNOB 1 on its page), a 21-segment meter of the layer's envelope (−48..0 dB, the top three in the accent) with its peak held for a second |
| Master | the response of the two filters as they glide (61 points, 20 Hz–20 kHz, −24..+12 dB, the resonance's peak and its gain compensation included, the DJ filter in it), a log grid at 100 Hz, 1 kHz and 10 kHz; under it the four readings in their knobs' colours and the drive as a bar |
| Live | the bar cut into the repeat's slices with the one playing lit (16, or the repeat's own count); a reel turning at the tape's speed (it slows with Stop); a vessel filling with Wash; the DJ filter as a bar from the centre, LP left, HP right |
| Textures | the four values as bars (centred for the bipolar ones) with their readings; at the right, the instrument's shape from its values: the pad's breath (its rise from Attack, Width's span, Air as specks), the bells' ring (Decay, Metal's sidebands, Spread), one cycle of the bass (Sub and Grain in it, clipped by Drive, Cutoff's line), the kick's fall stepped by Crush |

Captures: `visuals/layers-era1-after-dark.png` … `layers-era4-cut-and-paste.png` (every layer page in every era)
and `visuals/modules-sheet.png` (the Mixer, the Master and Live in each era).

## v2.1: the Rack layout

The screen's frame is HALF-LIGHT's own now. AMB-1's frame, the header on top and the rings below, is gone; the
scenes, palettes and module pages are unchanged inside the same 240 × 144 main band (`app/ui.c`: `KNB_Y`, `MAIN_Y`,
`HDR_Y`).
- **Top (56 px): the four knobs as cells.** Each has its name in small capitals and its value large (capitals; the
  smaller bold when it wouldn't fit). Under the value is a bar in the knob's colour: from the middle for a signed
  value, as steps for a switch. The cell being turned is tinted.
- **Middle (144 px):** the era's scene, or a layer's module page.
- **Bottom (40 px): the status strip.**
  - Its first line holds the piece in its tag, the key and the mode, the beat light, the tempo, LOAD (the CPU
    guard), the unsaved dot and the battery.
  - Its second line, under a hairline, holds the page in small capitals, its layers as tabs and the eight pages'
    dots.

The two proposals not built, B "Readout" and C "Cells", are in `visuals/layouts/` with A, each over the four eras,
the Mixer and Live (`tools/layout_mocks.py`).

The Live page draws the keyboard's map: the keys F3–E4 as they lie, each named, the one playing lit, and what plays
under it (the repeat's slices, or the tape's speed).

## Transitions, intro, splash

- **A change of era** (PRESETS to the other piece of a pair stays in the era): over 0.9 s (smoothstep) the
  palette morphs (header, knobs, scene colours) and the old era's ground dissolves through a 4 × 4 Bayer dither.
  See `visuals/era-changes.gif` and `visuals/era-change-frames.png`.
- **Splash** (`app_splash`, the first frame at power-on): the name in white on near-black, a hairline, the tagline.
- **Intro** (1.8 s, once the app's screen is up): the name revealed by a line of light from the left, then the era
  name fades in. See `visuals/intro.gif`.

## Performance

- The main band is drawn every second frame: 30 fps when the main loop runs at its 60 passes a second.
  `expect fps >27` in `tests/scenarios/first.amb` checks it in the simulator.
- Setup's header shows the frame rate. Setup's main band shows the audio load now and at its worst, the xruns and
  the frame rate (`draw_diag`), so the emulator and the device report their own numbers.
- Measured in fm1-emu at 120 MHz (half the FM-1's clock), 5 minutes a piece: **20–27 fps** (`visuals/emulator/`).
  The simulator, which has no CPU limit, draws 30. Before the performance pass (integer glows, row grounds,
  scanlines in the ground), the emulator measured 8–25 fps.
- v2: the main band is drawn by the clock (every 30 ms at most), not every second frame, and the glows' pixels are
  added inline. Final gate at 120 MHz, end of 5 minutes on Setup:
  - **21–27 fps** in the normal runs (lowest second 17–25)
  - **17–27 fps** with every piece at its worst
  - drawing time per frame 3.6 ms (Glass Choir) to 19 ms (Long Glow, Monochrome), and up to 36 ms for Long Glow at
    its worst
  - **30 fps is not reached at the test clock.** The gate reads these numbers from the app (`hl_diag`:
    `tools/emu_diag.py`).
- No tearing: the panel has no TE line. Each band goes out in one DMA transfer (12.6 ms for the main band at
  ~44 MHz SPI), and the next frame's drawing waits for it (`cv_begin` → `lcd_sync`).

## Critique (scorecards)

`visuals/scorecards.md` scores each era from 1 to 5 on era identity, beauty and craft, motion quality, sync with
the sound, legibility, and cohesion, with the iteration's frames.

## The Visuals page (v2.2)

GLO's second layer gives the whole screen (240 × 240) to a figure: recursive geometry drawn as lines, generated and
never the same twice, in the era's palette (`app/geom.c`; the decisions in V22_DECISIONS.md).

- **The figures:**
  - a tunnel of nested polygons
  - Sierpinski's triangle and carpet, zoomed into forever
  - Koch's snowflake
  - Pythagoras' tree
  - kaleidoscopes of 6, 8 or 12 axes
  - spirograph curves and the flower of life
  - flat dials
- **The flat style:** over all of them, bold two-pixel strokes, round corner dots and solid shapes.
- **The eras:**
  - After Dark: white hairlines and grain on black
  - Long Glow: neon with a halo, breathing
  - Clean Signal: ink on white, mirrored, cut clean
  - Cut & Paste: ink on paper, cut into blocks that shift and swap on the pulse
- **The music:**
  - the chords mutate the figure
  - the kick pushes it
  - the pad, bass and bells light, weigh and spark it
  - the cuts and Live glitch it
- **How it is drawn:** in two strips with the existing canvas, no buffer of its own. GIFs:
  `visuals-era1-after-dark.gif` … `visuals-era4-cut-and-paste.gif`, and `visuals-sheet.png`.
