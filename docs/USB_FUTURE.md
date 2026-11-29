# HALF-LIGHT and USB: the screen on the computer, and four tracks into a DAW

A study, nothing built. Each fact cites the file it comes from (`base/` is fm1-base, `base/bsp/` is felucca-bsp).
"Estimated" means worked out from the code and not measured on an FM-1.

## 1. The Visuals on the computer, over USB-C

### What exists: the screen mirror

- **What it is:** fm1-base mirrors the screen over USB-MIDI when a firmware is built with `mirror = true`
  (`base/tools/build.py:101`, `base/device/mirror.c`). A browser page shows it (`base/web/mirror/index.html`), and
  `base/tools/fm1_mirror.py` saves a PNG.
- **How it sends:** every rectangle the app blits goes as SysEx, run-length coded on RGB565
  (`base/device/mirror.c:8-45`). The SysEx is packed seven bits to the byte.
- **It never takes from the music** (`base/device/mirror.c:47-53`, `base/bsp/chip/usb.c:1511-1527`):
  - the frames go last, after notes, clock and other SysEx, through their own ring (`MRQ` = 4096 B,
    `base/bsp/chip/usb.c:306-309`)
  - a rectangle that does not fit is dropped and drawn again later
- **The link's ceiling:** `usb_poll` runs from TIMER5 at 2 kHz (`base/bsp/chip/usb.c:7`) and sends at most one
  64-byte MIDI packet each time (`base/bsp/chip/usb.c:1456-1530`, `n < 64u`).
  - That is **128 KB/s of USB-MIDI**, and three bytes in four are data.
  - After the seven-bit packing, about **84 KB/s of picture**. This is estimated.

**What the Visuals would reach through it** (estimated):
- **Simple figures** (thin lines on a flat ground, After Dark and Clean Signal): about 6–15 KB a frame, so
  **5–12 fps** at best.
- **Busy figures** (Long Glow's halos, After Dark's grain, Cut & Paste's shifted blocks): every pixel changes and the
  runs break up, up to 3 bytes a pixel. That is **under 1 fps**.
  - The mirror's "send only what changed" (each row's 30-pixel segments hashed, `base/device/mirror.c:51`) does not
    help a screen that moves everywhere.
- **The cost on the FM-1:**
  - The coding runs in the main loop, never the audio (`base/device/mirror.c:58`), so it takes frames from the screen
    itself.
  - The RAM does not fit HALF-LIGHT today:
    - the segments' hashes: 240 × 8 × 4 B = 7 680 B (pool, `mirror.c:126`)
    - the message buffers: about 2 KB (pool, `mirror.c:128-129`)
    - the frame ring: 4 096 B (`usb.c:309`)
  - HALF-LIGHT has about 3.4 KB of `.data+.bss` and about 3.8 KB of pool left (HARDWARE_BUDGET.md).

**Verdict:** right for a still or a slow page, not for the Visuals.

### The alternative: send the state, draw on the computer

The FM-1 sends only what moves the figure, and a web page on the computer draws the same geometry at any size.

- **What to send:**
  - the era
  - the chord (root and notes)
  - the sixteenth playing
  - the kick's and snare's hits
  - the four layers' levels
  - a count of the cuts
  - the Live key playing
  - the four Visuals knobs
  - the figure's seed and family

  About 24 bytes, 30 times a second. That is under 1 KB/s, against the link's 128 KB/s.
- **How:** one SysEx frame of fm1-base's own framing (the `F0 7D ...` family `mirror.c` and `fm1_remote.py` use), sent
  from the main loop when the Visuals page is up or a host asks. The ring for SysEx already exists.
  - **The firmware side:** about 100 lines.
  - **Its RAM:** a 32-byte frame.
  - **Its CPU:** negligible.
- **The page:**
  - Web MIDI (Chrome or Edge, as fm1-base's installer and mirror page already need) receives the frames.
  - A port of `app/geom.c`'s figures to JavaScript and canvas draws at the computer's resolution.
  - **The same seed gives the same figure:** `geom.c` draws from its own generator (`grand`), so the page and the
    FM-1 show the same geometry. The page may also draw more of it: more recursion and true anti-aliasing.
- **The latency:** one USB frame plus one screen frame, about 20–40 ms. That is estimated, and below what the eye
  joins to the sound.
- **What would need building:**
  1. the state frame in the firmware, with a host test
  2. the page, `web/visuals/`, with the port of the eight families and the four eras' styles
  3. a sync test: the host simulator and the page fed the same frames give the same picture
- **The size of the work:** about a week, most of it the page.

**Recommendation: send the state.** It is cheap on the FM-1, needs no RAM it does not have, runs at the computer's
frame rate and resolution, and keeps the mirror for what it does well.

## 2. Four separate tracks (Pad, Bells, Bass, Pulse) into Logic or another DAW

### What exists

**The audio input:**
- HALF-LIGHT is built with `usb_audio_in = true` (`app/fm1.toml`). The FM-1 is a class-compliant UAC1 audio input
  that macOS sees as "HALF-LIGHT FM-1" (`base/bsp/chip/usb.c:17-22`).
- **What it sends:** the master output, 16-bit stereo, 44.1 kHz (or 48 kHz, resampled), on one isochronous
  asynchronous endpoint (EP4 IN, 1 ms packets: `base/bsp/chip/usb.c:496`).
- **Where it taps:** `uac_tap` takes the app's render, the mix as heard (`base/device/uac_mix.h:3-6`).
- **Its ring:** 512 frames × 4 B = 2 KB (`base/bsp/chip/usb.c:164-188`).

**The bus is full speed** (`base/bsp/chip/usb.c:5`):
- An isochronous endpoint carries at most 1 023 bytes a 1 ms frame.

| Format | Bytes a 1 ms frame | Fits? |
|---|---|---|
| 4 mono tracks, 16-bit, 44.1 kHz (45 frames a packet) | 360 | yes |
| 4 stereo tracks, 8 channels, 16-bit | 720 | yes |
| 8 channels, 24-bit | 1 080 | **no** |
| 4 stereo tracks plus the stereo mix, 10 channels, 16-bit | 900 | yes, just |

**Class compliance:** macOS and Logic take a UAC1 input of more than two channels (an input terminal with more
channels, one wider format type), without a driver. The descriptors would change in `D_AC` and `D_FMT`
(`base/bsp/chip/usb.c:470-500`), in fm1-base, which every firmware shares.

### The shared effects

The layers share the echo, the plate, the Master, the cuts and now the EQ. Each layer sends into them
(`app/dsp/amb.c`, `render_chunk`: `rsend`, `esend`). There are three honest choices:
- **Dry tracks:** each layer before the effects, plus a stereo "effects" track (the echo and plate returns). The
  most useful in a DAW: re-balanced and re-effected there.
- **Wet tracks:** each layer with its own share of the effects. That needs the echo and the plate run once per
  layer, four times the costliest part (25 % of a block at 120 MHz, HARDWARE_BUDGET.md). Not affordable.
- **The mix and the dry layers:** the mix as now, plus four dry mono layers. The safest change, since the mix is
  untouched.

### The cost

- **CPU:** small. Keeping each layer's dry samples is a copy, and the packing is a few instructions a sample.
- **RAM: the blocker.**

  | Need | Size |
  |---|---|
  | The engine: four mono layer buffers for a block, 4 × 256 × 4 B (float) | 4 KB |
  | The USB ring for 10 channels of 16 bits at 512 frames | 10 KB |
  | Today's ring (it goes) | −2 KB |

  - So about 12 KB more, against 3.4 KB of `.data+.bss` and about 3.8 KB of pool left.
  - A shorter ring (256 frames: `UA_LO`..`UA_HI` would have to shrink, `usb.c:166-176`) halves it, but risks
    dropouts under load. The ring is sized for a render that takes up to ~40 % of its time.
- **Risks:**
  - a descriptor change in fm1-base reaches every firmware built on it
  - more channels means larger isochronous packets in the same 1 ms service (`uac_service` runs in TIMER5, nested in
    the render)
  - the recording side grows from 2 to 10 channels at 48 kHz too, through the polyphase resampler (`uac_fir.h`), five
    times its work
- **What fm1-base would need:**
  - a `usb_audio_channels` setting in `fm1.toml`
  - the descriptors built from it
  - `uac_tap` taking an interleaved block of N channels
  - the ring in the pool (`FELUCCA_UAC_RING_ATTR` already allows it, `usb.c:158-160`)
- **What HALF-LIGHT would need:**
  - its RAM reclaimed first (the plate's or the cut buffer's lines in the pool)
  - the layers kept dry before the mix
  - tests for the sum (the dry layers plus the effects track equal the mix)

### The cheaper alternative: stems rendered offline

The render harness already plays the firmware's own engine on the computer, the same code compiled for the host
(`tests/host/render.c`, `--solo pad|bells|bass|pulse`, `--wav`). The same seed plays the same piece sample for sample:
that is what the null test relies on.

So four renders of a piece, one per layer alone, plus one with all, give **stems that line up exactly**, at any
length, in 24- or 32-bit float. No change to the device, no RAM. What it lacks is the live performance: the knobs
turned and Live played on the FM-1.

A small step closes most of that gap:
- the FM-1 could send its knob moves and Live keys as MIDI (it already sends MIDI out)
- recorded in the DAW, they could be replayed into the harness (`--at T:P=V`, `--at T:key=A` exist)

**The size of the work:** a script around `render.c` that writes the five WAVs for a piece and a seed, about a day.
Replaying a recorded performance, about three more.

**Recommendation: offline stems first.** They give exact, aligned, high-resolution tracks now, with no risk to the
device. Live multitrack over USB is possible within full speed's bandwidth, but it needs about 12 KB of RAM HALF-LIGHT
does not have and a change to fm1-base's USB descriptors. Weigh it only after the RAM is reclaimed, as an fm1-base
feature shared by every firmware. Then it is about two weeks, with its tests on the device.
