# Known Issues

## Display can come up garbled after re-flashing - needs a long power-off, not just a reset

**Status:** works around with a manual power cycle; not fixable from
firmware as far as we could tell.

### Symptom

After uploading a new sketch (this reproduced with several different
sketches, not just one), the panel sometimes comes up showing garbled
text/extra lines instead of the expected screen. Re-uploading again over
`avrdude` does not fix it. A quick unplug/replug of the USB cable does
not reliably fix it either. What **does** fix it is disconnecting power
for an extended period (tens of seconds), then reconnecting.

### What was tried

- Added an explicit `tft.reset()` call (which toggles the panel's
  hardware RESET line, `A4`) at the start of `displayInit()` before
  `readID()`/`begin()`, on the theory that `avrdude`'s upload-time reset
  only resets the ATmega328P, not the LCD controller. This did **not**
  fix it — the garbled screen still occurred after a plain re-upload,
  reset-call included.
- Confirmed `MCUFRIEND_kbv::reset()` already holds the reset pulse and
  waits (~50-100ms) before proceeding, i.e. the reset pulse itself is
  not too short.

### Leading hypothesis (unconfirmed)

Since a *logic-level* reset (the RESET pin, or the ATmega reset that
`avrdude` triggers) doesn't fix it, but fully removing power for a while
does, this looks like an analog/power-rail issue rather than a digital
one - e.g. a bulk capacitor feeding the panel's internal bias/boost
circuitry (common on cheap TFT panels for generating the LCD glass drive
voltage or backlight boost) that needs to fully discharge before the
panel's own power-on sequence behaves correctly. The RESET pin only
resets digital register state, not that kind of analog supply. This
would mean firmware cannot reliably force a clean re-init after a
software-only reset; only removing power resolves it.

### Practical takeaway

If the screen looks wrong after flashing new firmware, don't waste time
re-uploading or adding more reset calls - disconnect power for a good
while (not just a quick unplug/replug) and reconnect.

## Touch input does not register while the LCD is active

**Status:** unresolved, deferred. Display and backlight ON/OFF work
normally; touch input does not currently work on the integrated firmware.

### Symptom

`touchRead()` (in `firmware/ili9341_shield/touch.cpp`) never reports a
valid touch once `displayInit()` has run. Verified independently:

- With the LCD **not** initialized, reading the touch panel with the
  `Adafruit TouchScreen` library at pins `XP=6, YP=A1, XM=A2, YM=7` works
  correctly: idle pressure reads `z=0`, and a real touch reads `z` in the
  hundreds to low thousands.
- After `tft.begin()` is called (even with no further drawing), the same
  pin reads for the pressure calculation return `z=0` (or the intermediate
  analog reads code needs are stuck at `0`) regardless of touching the
  panel, using both the `Adafruit TouchScreen` library and a manual
  reimplementation of the same pressure-sensing technique.

### What was ruled out

- **Wrong pins.** `MCUFRIEND_kbv`'s `diagnose_Touchpins` example confirmed
  the pin pairing (`A1`/`D7` and `A2`/`D6`); this matches the library's own
  documentation for this shield family (see `extras/mcufriend_how_to.txt`
  in the installed `MCUFRIEND_kbv` library: "these Mcufriend-style shields
  tend to have a resistive TouchScreen on A1, 7, A2, 6").
- **Wrong pressure threshold.** Raised from the commonly-cited `~1000`
  ceiling to `4000` after measuring real touches reaching up to `~3600`
  with the LCD *not* yet initialized; this alone did not fix the
  post-`begin()` case.
- **ADC settling time.** Increasing the delay between `pinMode(..., INPUT)`
  and `analogRead()` from 2ms up to 300ms made no difference — the reading
  was hard-`0`, not a slowly-settling value.
- **Which physical pin is "XM" vs "YP".** Swapping the pin-role labels
  (trying `XM=A1, YP=A2` instead of `XM=A2, YP=A1` — both are documented as
  common configurations for this shield family) did not produce a reliable
  fix either.
- **A pure electrical/wiring fault.** A multimeter directly on the `A2`
  pin (while the board ran the exact pin configuration the touch read
  code uses) showed the expected behavior: ~0V untouched, ~1.3V when
  pressed. The signal is present on the pin; `analogRead()` in this
  context is not reflecting it.

### Leading hypothesis (unconfirmed)

Something in `MCUFRIEND_kbv`'s panel initialization (`tft.begin()`)
changes AVR-level state — a register, timing assumption, or pin state
elsewhere on the shared `PORTC`/ADC subsystem — that causes
`analogRead()` specifically for this application to stop reflecting the
true pin voltage, even though the voltage itself is verified correct with
external instrumentation. This was not root-caused; it would need an
oscilloscope on the signal (to see if it's an AVR-side sampling problem)
and/or a look at the shield's schematic/PCB (to rule out a buffer or
level-shifter IC on the control lines) to pin down further.

The library's own official calibration tool
(`MCUFRIEND_kbv/examples/TouchScreen_Calibr_native`, which ships a patched
`TouchScreen_kbv` class meant to coexist with an active LCD) was tried as
a more authoritative diagnostic, but produced a corrupted/garbled display
on this board and did not get far enough to give a conclusive answer.

### Current firmware behavior

`firmware/ili9341_shield/touch.cpp` still contains the pin map and
pressure-threshold fixes described above (they are correct improvements
over the original assumptions, just not sufficient on their own). The
backlight toggle button drawn on screen will not respond to touch until
this is resolved — for now, backlight ON/OFF would need to be triggered
some other way (e.g. temporarily via a hardcoded call, or a physical
button wired to a spare pin) if needed before touch is fixed.

### Suggested next steps (not yet attempted)

- Photograph the shield's front and back and check for a logic-level
  shifter/buffer IC (commonly a 20-pin part like a 74HC245/74LVC245
  family chip) between the Arduino header and the LCD/touch connector.
- Identify the exact shield product/model to find its schematic.
- Probe the `A2`/`XM` line with an oscilloscope during an `analogRead()`
  call (a logic analyzer capturing the ADC conversion window) to see
  whether the AVR is actually sampling a different pin state than a
  multimeter sees.
