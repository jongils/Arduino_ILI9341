# Hardware Specification

## Arduino UNO

| Item | Value |
|---|---|
| MCU | ATmega328P |
| Logic level | 5V |
| Flash / SRAM / EEPROM | 32KB / 2KB / 1KB |
| FQBN | `arduino:avr:uno` |
| Connection | USB, appears as `/dev/ttyACM0` on this host |
| Power | USB 5V (also powers the shield) |

## TFT LCD Shield

Generic 2.4" "MCUFRIEND-style" UNO shield. Plugs directly onto the UNO's
digital and analog headers — no loose wiring required for display/touch.

| Item | Value |
|---|---|
| Driver IC | ILI9341 (auto-detected at runtime via `MCUFRIEND_kbv::readID()`; some clones of this board ship with ST7789V or other IDs, so the ID is not hardcoded in firmware) |
| Resolution | 240 x 320 |
| Interface | 8-bit parallel (Intel 8080-style), not SPI |
| Touch panel | 4-wire resistive, read via shared analog pins (not a separate SPI touch controller such as XPT2046) |
| Storage | microSD slot, SPI (uses the UNO's hardware SPI bus) |
| Backlight | LED backlight wired directly to 5V/3.3V on the shield by default — no MCU-controlled pin. Software ON/OFF requires a hardware modification (see `ICD.md`) |

## Known constraint: shared pins

The touch panel's four analog lines are physically the same wires as the
LCD's data/control lines (this is standard for resistive-film touch shields
of this type). The LCD cannot be driven and the touch panel read at the same
instant — firmware must finish a touch read (and restore the pin modes the
LCD driver expects) before issuing the next LCD write.

## Note on pin verification

The LCD control/data pin map was cross-checked against two independent
sources (a wiring writeup for this shield class, and the `MCUFRIEND_kbv`
library, which is purpose-built for this exact shield family) and matched
exactly; it has not been individually measured on this physical board.

The touch panel pins were initially assumed from the same sources and
turned out to be **wrong** for this physical board (touch did not respond
at all). They were corrected by running `MCUFRIEND_kbv`'s built-in
`diagnose_Touchpins` example, which auto-probes the pins by testing pull-up
resistance — see `ICD.md` for the verified values and the resulting code
changes. If the display or backlight behaves unexpectedly, re-check those
pins the same way rather than trusting documentation alone.
