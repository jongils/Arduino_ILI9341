# Arduino UNO + 2.4" ILI9341 Parallel Shield

Starter firmware for an Arduino UNO with a 2.4" TFT LCD shield (ILI9341 driver,
8-bit parallel interface, 4-wire resistive touch, microSD slot). The shield
plugs directly onto the UNO headers — no jumper wiring is needed for the
display/touch itself.

See [`docs/hardware-spec.md`](docs/hardware-spec.md) for hardware details,
[`docs/ICD.md`](docs/ICD.md) for the full pin interconnect map, and
[`docs/known-issues.md`](docs/known-issues.md) for a known problem with
touch input (see **Status** below).

## Status

- Display: working
- Backlight ON/OFF (post hardware-mod): working
- Touch input: **not working yet** — see
  [`docs/known-issues.md`](docs/known-issues.md) for what was tried

## Hardware

- Board: Arduino UNO (`arduino:avr:uno`), connected at `/dev/ttyACM0`
- Shield: 2.4" TFT LCD, ILI9341 driver (MCUFRIEND-compatible clone), 8-bit
  parallel bus, 4-wire resistive touch, microSD slot
- Backlight is wired directly to 5V by default (always on). Software ON/OFF
  control requires a hardware modification — see `docs/ICD.md`.

## Libraries

Install with `arduino-cli`:

```sh
arduino-cli lib install "MCUFRIEND_kbv" "Adafruit GFX Library" "Adafruit TouchScreen"
```

## Layout

- `firmware/examples/` — minimal reference sketches (display-only test, and a
  touch paint demo) used to validate the pin map during bring-up
- `firmware/ili9341_shield/` — the integrated starter firmware (display demo,
  backlight ON/OFF; touch input code is present but not working yet, see
  `docs/known-issues.md`)
- `docs/` — hardware spec and interface/pin documentation

## Build & upload

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno firmware/ili9341_shield
arduino-cli monitor -p /dev/ttyACM0 -c baudrate=9600
```
