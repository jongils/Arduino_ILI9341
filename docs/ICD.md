# Interface Circuit Diagram (ICD)

Signal-level interconnect between the Arduino UNO and the 2.4" ILI9341
shield. The shield is a direct plug-on shield: every signal below rides on
the UNO's own header pins, there is no loose wiring for display/touch/SD.

> LCD control/data pins and the SD pins are derived from documentation for
> this shield class and the `MCUFRIEND_kbv` library's target pinout, not
> individually measured. The **touch pins were wrong in an earlier version
> of this document** (assumed `XP=D8, YP=A3, XM=A2, YM=D9`) and have since
> been corrected by running `MCUFRIEND_kbv`'s `diagnose_Touchpins` example
> on the physical board, which auto-probes the pins by testing pull-up
> resistance. Trust the touch row below; still re-verify the rest with a
> multimeter/silkscreen if something else misbehaves.

## Pin map

| Function | Signal | Arduino UNO pin |
|---|---|---|
| LCD control | RESET | A4 |
| LCD control | CS | A3 |
| LCD control | RS / CD (data/command) | A2 |
| LCD control | WR | A1 |
| LCD control | RD | A0 |
| LCD data bus | D0 | D8 |
| LCD data bus | D1 | D9 |
| LCD data bus | D2 | D2 |
| LCD data bus | D3 | D3 |
| LCD data bus | D4 | D4 |
| LCD data bus | D5 | D5 |
| LCD data bus | D6 | D6 |
| LCD data bus | D7 | D7 |
| Touch (resistive) | XP | D6 (verified) |
| Touch (resistive) | YP | A1 (verified) |
| Touch (resistive) | XM | A2 (verified) |
| Touch (resistive) | YM | D7 (verified) |
| microSD | CS | D10 (unverified — check board silkscreen) |
| microSD | MOSI | D11 (hardware SPI) |
| microSD | MISO | D12 (hardware SPI) |
| microSD | SCK | D13 (hardware SPI) |
| Backlight (LED) | LED+ | tied to 5V/3.3V on the shield, no MCU pin by default |

Notice touch pins XP/YM alias LCD data-bus lines D6/D7, and YP/XM alias LCD
control lines WR/RS. This is intentional on this class of shield: the touch
panel is read by re-purposing those same pins as analog inputs, then
restoring them to LCD-bus outputs afterward. **The LCD cannot be written to
and the touch panel read at the same instant.**

## Block diagram

```mermaid
graph LR
    subgraph UNO["Arduino UNO"]
        A0["A0 (RD)"]
        A1["A1 (WR / touch YP)"]
        A2["A2 (RS/CD / touch XM)"]
        A3["A3 (CS)"]
        A4["A4 (RESET)"]
        A5["A5 (spare)"]
        D2_5["D2-D5 (LCD bus)"]
        D6["D6 (LCD bus / touch XP)"]
        D7["D7 (LCD bus / touch YM)"]
        D8_9["D8-D9 (LCD bus)"]
        D10_13["D10-D13 (SD: CS/MOSI/MISO/SCK)"]
    end

    subgraph SHIELD["2.4in ILI9341 Shield (stacks directly on UNO headers)"]
        LCD["ILI9341 panel\n8-bit parallel"]
        TOUCH["4-wire resistive touch"]
        SD["microSD slot"]
        LED["Backlight LED"]
    end

    A0 --- LCD
    A1 --- LCD
    A2 --- LCD
    A3 --- LCD
    A4 --- LCD
    D2_5 --- LCD
    D6 --- LCD
    D7 --- LCD
    D8_9 --- LCD

    A1 -.shared.-> TOUCH
    A2 -.shared.-> TOUCH
    D6 -.shared.-> TOUCH
    D7 -.shared.-> TOUCH

    D10_13 --- SD

    PWR5V["UNO 5V rail"] --> LED
    LED -. "hardware mod: cut jumper,\nwire to A5" .-> A5
```

## Backlight ON/OFF hardware modification (required for software control)

By default `LED+` is hard-wired to the 5V (or 3.3V) rail on the shield PCB —
there is no way to turn the backlight off from the Arduino without this
modification, since no MCU pin is in that circuit at all.

1. Power off and disconnect the UNO.
2. Inspect the back of the shield PCB near the backlight LED pin for a
   solder-jumper pad or a cuttable trace (often silkscreened `LED`, `BL`, or
   `LITE`; exact label/location vary by manufacturer — there is no universal
   photo for this, inspect the specific board in hand).
3. Cut the trace/jumper so `LED+` is no longer connected to 5V directly.
4. Solder a wire from `LED+` to a spare Arduino pin. `A5` is recommended —
   it is the only fully free pin left after the display/touch/SD wiring
   above. (`D0`/`D1` are free but shared with USB serial; avoid unless you
   are not using `Serial` at runtime.)
5. In firmware, drive that pin `HIGH` to turn the backlight on and `LOW` to
   turn it off (a plain digital I/O pin is sufficient for ON/OFF — no PWM
   needed). This project's `firmware/ili9341_shield/backlight.h` defines
   `BACKLIGHT_PIN` for this purpose; update it if you wire to a different
   pin.

Until this modification is done, the backlight stays on whenever the board
is powered, regardless of what the firmware does — this is expected, not a
bug.
