# HALF-LIGHT: the FM-1's real budget

Before v2.1 everything was measured in fm1-emu at 120 MHz, a test clock. This page sets the budget against the device
itself. Each fact cites the file and line it comes from (in this repository, `base/` is fm1-base and `base/bsp/` is
felucca-bsp). "Not confirmed" means no source here confirms it; the most conservative value is then used.

## The hardware

| What | Value | Source |
|---|---|---|
| Chip | JieLi AC791N (the WL82 family of the AC79 SDK) | `base/bsp/chip/fm1_ble.h:2`, `base/bsp/chip/ble_rf_tables_v15.h:5-6` |
| CPU core | pi32v2 | **not confirmed** in these sources: the earlier docs' name, kept as a name only |
| Clock, under M-VAVE's bootloader (stock) | **360 MHz**: PLL1 = 24 MHz / 12 × 270 = 540 MHz, the system clock 2/3 of it | `base/bsp/chip/fm1_clock.h:5-7`, `:64`, `:70`; `base/include/plat.h:481-485` |
| Clock, under m-bootloader 1.2 | **320 MHz** ("every firmware was 11 % slower") | `base/bsp/chip/fm1_clock.h:8-10` |
| The start sets the stock clock whichever bootloader ran | yes | `base/bsp/chip/fm1_clock.h:12`, `base/include/plat.h:482` |
| The timebase of every load measure | TIMER4, 24 ticks a µs, from the 24 MHz crystal (not from the CPU clock) | `base/include/plat.h:489-493`, `base/device/plat_fm1.c:469-470` |
| Audio block | 256 frames at 44.1 kHz = 5.8 ms, one render per half buffer | `base/device/main_fm1.c:13-16`, `base/device/unity.c:83` |
| Audio load | the render's µs over the block's µs, smoothed over ~16 blocks (`plat_cpu_pct`) | `base/device/main_fm1.c:57`, `:104`, `:109-113` |
| Flash | 1 MiB (Puya P25Q80, JEDEC 85 60 14) stock | `base/bsp/chip/fm1_flash_ext.h:3`, `base/bsp/chip/fm1_flash.h:151` |
| The app's slot in it | 0x8DFBC = 581 564 B | `base/tools/fm1pkg_make.py:25`, `base/device/app.ld:45` |
| RAM for `.data` + `.bss` | 96 KiB = 98 304 B (0x01C08000) | `base/device/app.ld:20` |
| RAM for code run from RAM | 32 KiB (`.ram_text`) | `base/device/app.ld:19` |
| The pool (large buffers) | 0x54000 = 344 064 B; the build keeps 8 KiB spare | `base/device/app.ld:21`, `base/tools/build.py:1136-1153` |
| Main stack | 0x01C74100..0x01C7A000 = 24 320 B, its own region (not in the 96 KiB) | `base/device/app.ld:56` |
| Interrupt stack (the audio render runs on it) | 0x01C7A100..0x01C7C000 = 7 936 B | `base/device/app.ld:57` |
| Heap | none: HALF-LIGHT never allocates (no `malloc` in `app/`) | `grep -r malloc app/`: nothing |
| Second core | a worker for a part of the render (`fm1.toml cpu2 = true`, `plat_cpu2_run`). A failed job restarts the FM-1, or with `cpu2_fallback` the core is given up | `base/include/plat.h:518-538`, `base/tools/build.py:120` |

## The budget

| Resource | Budget | v2.1 | Note |
|---|---|---|---|
| Audio CPU, worst block | **≤ 85 %**, measured in fm1-emu with `FM1_STRICT=1` (each instruction its measured cycles, the flash cache's misses) at **320 MHz**, the FM-1's lowest clock | normal 39–46 %, worst case 43–55 %, 0 xruns (V21_REPORT.md) | 0 xruns is required |
| Audio CPU, stress | plain emulation at 120 MHz, a third of the device's clock | normal 0 xruns; worst case: xruns in 3 pieces | informative: the FM-1 never runs that slow |
| RAM `.data+.bss` | ≤ 98 304 B | 94 900 B (3 404 B free) | static only, no heap. The stacks are elsewhere, so the 3.4 KB left is unused room, not a risk to them |
| Interrupt stack | the render's deepest call path under 7 936 B | Setup's `stk` in the diagnostics build | `plat_stack_left(PLAT_STK_IRQ)`, measured on the device |
| Main stack | under 24 320 B | Setup's `stk` in the diagnostics build | `plat_stack_left(PLAT_STK_MAIN)` |
| Pool | 344 064 B less 8 KiB | 332 208 B | unchanged since the eras |
| Flash | ≤ 581 564 B (the app slot) | 175 120 B | the image, checked by the build |

## From the emulator to the device

- **The 120 MHz in fm1-emu was a stress clock, not the device.** The FM-1 runs at 360 MHz, or 320 MHz under
  m-bootloader. Plain emulation at 120 MHz has a third of the device's cycles a second, and it is gentler per
  instruction than the device.
- **The strict mode is the device's model** (`fm1-live --help`: "as an FM-1 is"):
  - a taken branch costs ~5 cycles, a call ~5, an ALU instruction ~0.6
  - the flash cache misses
  - it is slower to run (about 2.4× slower than real time at 320 MHz)
- **The same v2 build and piece, three ways:**
  - Static Folk: 115 % and xruns at 120 MHz strict, but 38 % (worst block 46 %) at 320 MHz strict, 0 xruns
  - so the device has room, and plain 120 MHz both under- and over-states it
- **The gate's budget measure** is therefore `MHZ=320 STRICT=1 tools/emulator_check.sh …`.
- **The device's own numbers** are on Setup in the diagnostics build (`halflight-diag.fwsc`): the audio load now,
  at its worst and on average, the xruns, the frame rate, the RAM left and both stacks' room. They are the final
  word, and the checklist in V21_REPORT.md asks for them.

## The second core

fm1-base offers it (`plat_cpu2_*`, `fm1.toml cpu2 = true`): the render hands one job a block to the second core and
waits for it. It is **not used**:
- The measured margin at the device's clock (worst block ~50 % in normal runs) leaves no need for it.
- A failed job restarts the FM-1 unless `cpu2_fallback` is on (`plat.h:518-525`).
- No HALF-LIGHT test has run it.

It stays an option, for example for the plate reverb, which is the costliest part (25 % of a block at 120 MHz). It
would need its own tests on the device first.
