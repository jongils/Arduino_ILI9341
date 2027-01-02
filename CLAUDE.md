# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

Arduino UNO firmware for a 2.4" ILI9341 TFT shield (8-bit parallel bus, MCUFRIEND-style,
4-wire resistive touch, panel model QD243701). The shield plugs directly onto the UNO
headers — no loose wiring for display/touch. README.md is bilingual (Korean primary,
English below it); keep both in sync when editing it.

## App list

Seventeen standalone apps live under `firmware/examples/`, each its own sketch with its
own `display.h`/`.cpp` copy (see below for why they don't share one). Sixteen are
portrait; Paint is landscape and uses the swapped touch-axis calibration documented
below, not the others' portrait one:

| App | Path | Orientation | What it does |
|---|---|---|---|
| Sand Timer | `firmware/examples/sand_timer` | Portrait | Hourglass countdown timer, 1/5/10/30/60 min presets |
| Calculator | `firmware/examples/calculator` | Portrait | 4-function calculator with a continuously-updated expression readout |
| Car Game | `firmware/examples/car_game` | Portrait | 5-lane car-dodging game, fireworks celebration every 100 points up to 1000 |
| Car Dealer | `firmware/examples/car_dealer` | Portrait | Used-car-lot game over a 5x15 grid; first app with real text (hand-authored 5x7 font) |
| Paint | `firmware/examples/paint_touch_demo` | Landscape | Touch finger-painting: a vertical color palette down the left edge, draw/erase on the canvas |
| Gomoku | `firmware/examples/gomoku` | Portrait | Five-in-a-row on 15x15, against a pattern-scoring CPU (`ai.cpp`) or two players: tap to select, OK (or tap again) to place, undo/new game |
| Bowling | `firmware/examples/bowling` | Portrait | Ten-frame one-player bowling: tap to set ball position, tap again for direction; physics in `lane.cpp`, scoring in `score.cpp` |
| Marbles | `firmware/examples/marbles` | Portrait | Knock marbles out of a ring, vs. CPU or two players; physics in `phys.cpp`; a person's shooter is deliberately heavier than the CPU's |
| Vacuum | `firmware/examples/vacuum` | Portrait | Vacuum cleaner game: touch to drive, dock charges and sucks the bin into its box, touch-steered person empties the box |
| Yummy Chef | `firmware/examples/cooking` | Portrait | Cooking game: 20 dishes from a PROGMEM table, 25 touch actions each, 4 points apiece |
| Driving Test | `firmware/examples/driving_test` | Portrait | License test course: one-finger controls, gear lever, hill rollback, reverse parking, 70 to pass |
| 3D Driving School | `firmware/examples/driving_3d` | Portrait | Pseudo-3D road redrawn by changed row spans; school test and Akina downhill race; latched pen pedals, finger wheel |
| Chef and Vacuum | `firmware/examples/chef_vacuum` | Portrait | Cooking, then vacuuming, in turns; cooking in the `.ino`, vacuum in `cleanup.cpp`; 300 crumbs leave little spare RAM |
| Cook and Clean | `firmware/examples/cook_clean` | Portrait | Cooking or vacuum chosen on the title screen; own copy of `cleanup.cpp` |
| Kitchen | `firmware/examples/kitchen` | Portrait | Cook-then-clean, cooking or vacuum from one menu; own copy of `cleanup.cpp` |
| Driving | `firmware/examples/driving` | Portrait | License test, 3D school and Akina race from one menu; all text in flash (`PSTR`) so both fit |
| Home Drive | `firmware/examples/home_drive` | Portrait | Cooking, vacuum, license test; only fits with the flags in its `build.sh` |

(`firmware/ili9341_shield` and `firmware/examples/hello_world_test`/
`tftpaint_shield_adafruit` are landscape-orientation bring-up sketches, not part of
this app list.)

## SD card launcher

`firmware/launcher/` boots an app menu and loads the chosen app from the SD card:
a 4 KB boot loader (`sdboot/`, needs an ISP programmer to burn) and the menu sketch
(`menu/`, `LAUNCHER.BIN`). `build_sdcard.sh` builds every app into `sdcard/`; add a
new app to its list and to `kTitles` in `menu.ino`. With this boot loader apps are
limited to 28672 bytes. Checked only in simavr so far, not on the board; see its
README.

## Build & upload

Each sketch directory under `firmware/` is compiled and uploaded independently:

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli monitor -p /dev/ttyACM0 -c baudrate=9600
```

Same pattern for each app in the app list above. There is no test suite —
verification means compiling, flashing to the physical UNO at `/dev/ttyACM0`, and
checking on the actual screen.

Only one external library is needed (for touch input — the display uses a fully
custom driver, no library):

```sh
arduino-cli lib install "Adafruit TouchScreen"
```

## Architecture

### Custom display driver — do not reintroduce a display library

The display does **not** use `MCUFRIEND_kbv`, `LCDWIKI_KBV`, or `Adafruit_ILI9341`.
Both `MCUFRIEND_kbv` and the manufacturer's own `LCDWIKI_KBV` corrupt sustained bulk
pixel writes on this exact panel (garbled/hazy/white screen) — their WR-strobe timing
is too fast for it. The fix (see `docs/known-issues.md` for the full investigation)
was a from-scratch register-level driver per sketch (`display.h`/`.cpp`) that:

- Hardcodes the ILI9341 init register sequence (no `readID()` — it's unreliable on
  this board) and manufacturer-tuned delays.
- Re-resolves the pin lookup on every single I/O call instead of caching a port/mask
  pointer for the WR strobe. This is slower but is the specific thing that prevents
  screen corruption — it was deliberately reintroduced and confirmed necessary during
  the `car_game` performance pass (see `memory.md` item 13). **Never "optimize" this
  back to a cached-pointer fast path.**
- Implements only what each sketch needs on top of raw pixel writes: `displayFillRect`,
  `displayDrawRect` (built from four filled edges, not a stroked primitive), and
  `displayFillCircle` (horizontal scanline spans).

Each sketch under `firmware/examples/*` and `firmware/ili9341_shield` carries its own
copy of `display.h`/`.cpp` (and, where used, `touch.h`/`.cpp`) rather than sharing one
via a library — they're standalone Arduino sketches, not linked against a shared
module in this repo. When fixing a display/touch bug, check whether it applies to
the other sketch copies too.

### Pin sharing between LCD and touch

The touch panel's 4 analog lines physically alias LCD data/control lines (XP=D6,
YP=A1, XM=A2, YM=D7 — YP/XM double as LCD WR/RS, XP/YM double as LCD data bus D6/D7).
**The LCD cannot be driven and the touch panel read at the same instant.**
`touchRead()` must restore the pins to what the display driver expects before
returning. Full pin map: `docs/ICD.md`.

### Orientation and touch calibration differ by sketch

- `firmware/ili9341_shield` and `paint_touch_demo` run **landscape**
  (`MADCTL=0x28`, 320x240), where raw touch X tracks the screen's *vertical* axis and
  raw Y tracks the *horizontal* axis (swapped from the naive assumption).
- `sand_timer`, `calculator`, `car_game`, and `car_dealer` run **portrait**
  (`MADCTL=0x48`, 240x320), where the touch axes are *not* swapped.

Both orientations have their own separately-measured `TS_*` raw ADC calibration
constants in each sketch's touch code — don't copy one orientation's calibration
values into the other.

### Screen-edge flicker workaround

A thin, unexplained flicker at the screen edge (root cause never found — see
`docs/known-issues.md`) is masked in `sand_timer`, `calculator`, `car_game`, and
`car_dealer` by drawing a 3px white/opaque border along the top/left/right edges
after every screen clear (a button row's own border covers the bottom edge where one
exists; `car_dealer`'s grid screen has no buttons, so it draws all 4 edges). Keep
this border redraw when touching screen-clearing code in those sketches.

### Backlight

Wired directly to 5V by default (always on) — there is no MCU pin in that circuit
until a hardware modification (cut a jumper/trace, wire `LED+` to a spare pin,
recommended `A5`) is done; see `docs/ICD.md`. `firmware/ili9341_shield/backlight.h`
defines `BACKLIGHT_PIN` for this. The toggle *logic* works and is verified even
though the physical LED doesn't currently respond, since the mod hasn't been done.

## Key docs

- `docs/hardware-spec.md` — board/shield/panel specs, driver IC (auto-detect vs.
  hardcoded caveat), manufacturer link.
- `docs/ICD.md` — full pin interconnect map, block diagram, backlight hardware-mod
  steps.
- `docs/known-issues.md` — the full display-corruption and touch-detection
  investigations, including hypotheses that were later proven wrong (kept for
  the record, clearly marked).
- `docs/gomoku-ai.md` — gomoku CPU difficulty steps, their parameters and PC test results.
- `memory.md` — chronological log of what's been built and verified on real
  hardware, one numbered section per milestone; the README's Status section and
  Session Log are a condensed version of this.

When making a hardware-relevant change (pins, timing, orientation, calibration),
update the relevant doc(s) above and the README Status section together — they're
treated as living records of what's actually been verified on the physical board,
not aspirational documentation.
