# split65 rev A: split 65% hall-effect keyboard PCBs (based on Macrolev)

Two boards, ANSI 65% split at 6|7, T|Y, G|H, B|N. Hall sensors sit on the back of the PCB directly
under each switch, the same approach as Macrolev (heiso/macrolev). All SMD parts are on the BOTTOM side,
so JLC only has to assemble one side.

| | Left | Right |
|---|---|---|
| Size | 164.1 x 105.2 mm | 181.0 x 105.2 mm |
| Keys | 29 (` 1-6, Tab Q-T, Caps A-G, LShift Z-B, Ctrl Win Alt Space 2.75u) | 40 (7-0 - = Bksp Del, Y-\ PgUp, H-' Enter PgDn, N-/ RShift Up End, Space 2.75u RAlt RGui RCtrl arrows) |
| Parts | Black Pill (sockets, left edge), LDL1117S33R, 2x 74HC4067 mux, 29 sensors, 2 hacking headers (J4, J5) | 3x 74HC4067 mux, 40 sensors |
| Cable header | top edge, right end | top edge, left end (same height as the left one) |
| Hacking area | bottom-left: SW1 power switch, J4 digital, J5 joystick | - |
| DRC (KiCad 7) | 0 errors, 0 unconnected | 0 errors, 0 unconnected |

Only warnings remain: vias that touch copper on one layer only. They're harmless.
Every PCB pad was cross-checked against the schematic netlist (0 mismatches), and every footprint is linked
to its schematic symbol, so "Update PCB from Schematic" in KiCad 8 works.

## Folder
- `left/`, `right/`: KiCad project per half (`.kicad_sch` Rev B schematic, `.kicad_pcb`, `.kicad_pro`)
- `split65.pretty/`: switch (Lekker 2-peg, from Macrolev) and MX PCB-stabilizer footprints
- `fab/left`, `fab/right`: `*_gerbers_JLCPCB.zip`, `*_BOM_JLCPCB.csv`, `*_CPL_JLCPCB.csv`. The left side uses `left_BOM_JLCPCB_no_fuses.csv`.
- `plates/`: switch plates and bottom plates
- Zones are refilled in both PCB files (fixes the rev A FB1 short, see `../docs/fb1-short-fix.md`). Refill zones (press B in KiCad) before every gerber export.

## Before you order (please do these)
1. Open both projects in KiCad 8 and run DRC there. I could only run KiCad 7 here.
2. Upload the Gerbers to JLC and check the board preview (outline, holes, both copper layers).
3. Assembly: choose **Economic PCBA, assemble BOTTOM side**, upload the BOM and CPL. **Check every part's
   rotation in JLC's 3D preview.** Bottom-side SOT-23 and TSSOP rotations often need fixing there.
   Pin 1 of each sensor must match the footprint.
4. Black Pill: it goes on the TOP side in 1x20 female sockets, in the strip along the left edge, components
   facing up, with the USB-C pointing out the back (top edge). Silkscreen marks 5V / G / 3V3 / B12 / VB. **Before plugging it in, check that the Black Pill's
   5V pin lines up with the "5V" silkscreen**, or you'll feed 5 V into a GPIO.
5. Cable: 1x14 2.54 mm headers on both halves, pin 1 on the left end of each, wired straight through 1:1.

## Hacking headers (left half)
Both are empty 2.54 mm footprints. Solder in pin headers or wires yourself; JLC doesn't place them.
Everything is **3.3 V logic**. Never put 5 V on a signal pin.

**J4 – digital breakout (2x8, bottom of the left strip)**
Left column = power and plain GPIO, right column = the bus pins, each labelled on the board with its function.
| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | GND | 2 | PB6 / I2C SCL |
| 3 | 5V (switched, via F1) | 4 | PB7 / I2C SDA |
| 5 | 3V3 (switched, via F2) | 6 | PA9 / UART TX |
| 7 | PA8 | 8 | PA10 / UART RX |
| 9 | PB8 | 10 | PB3 / SPI SCK |
| 11 | PB9 | 12 | PB4 / SPI MISO |
| 13 | PB10 | 14 | PB5 / SPI MOSI |
| 15 | GND | 16 | PA15 / SPI CS |

**J5 – analog / joystick (1x8 horizontal row along the front edge, under J4)**
Left to right: 1 3V3 (switched, via F2) · 2 GND · 3 PA0 = X · 4 PA1 = Y · 5 PA2 = button · 6 PB1 = spare analog ·
7 NRST (short to GND = reset) · 8 GND. PA0 is also the Black Pill's KEY button, so don't press KEY with a joystick attached.

Power switch:
- SW1 (left edge of the left half, just below the Black Pill) turns the hacking headers' 5V and 3V3 on or off without unplugging
  the keyboard. It's a C&K JS202011AQN right-angle DPDT slide switch (through-hole, hand-solder, not assembled by
  JLC). Its lever sticks ~1.3 mm past the left edge, so a case needs a small slot there. Slide toward "ON" to power
  the headers.
- It only cuts power. The signal pins stay connected through their 220 ohm resistors, so set those GPIOs to
  inputs in firmware when the add-on is off.

Protection:
- F1 / F2: 200 mA-hold / 460 mA-trip resettable fuses (LCSC C20984). A short trips them, and they recover
  once you remove it. F2 feeds the 3V3 pins of both J4 and J5.
- Each GPIO / analog pin has a 220 ohm series resistor (C25091) next to the Black Pill. A pin shorted to GND or 3V3
  is then limited to ~15 mA. That protection is not a licence to feed 5 V signals in, though.
- I2C has no pull-ups on the board (most OLED/sensor modules include them).
- Joystick: power hall joysticks from pin 1 (3V3), not 5V, so X/Y never exceed 3.3 V. Read X/Y with the ADC
  (PA0 = ADC ch0, PA1 = ch1, PB1 = ch9) and the button with a pull-up input on PA2.

## Mechanical notes
- Switches: Wooting Lekker / Gateron magnetic style, plate-mounted (two 1.75 mm locating pegs, no metal pins).
  A plate is required and is NOT included. Neither is a case.
- Stabilizers (PCB-mount MX, 2u wire spacing, outlined on the silkscreen and labelled "stab"): Backspace, Enter,
  Left Shift, both 2.75u spacebars. That's 5 in total. Right Shift is 1.75u (no stab).
- M2 mounting holes sit between rows (7 per half). They aren't matched to any existing case.

## Firmware
Same parts as Macrolev Rev 1 (STM32F411 Black Pill + 16:1 mux + GH39FKSW), but different pins. The mux is the Nexperia 74HC4067PW (C179326), a pin-for-pin drop-in for the CD4067 that is cheaper and has lower on-resistance at 3.3 V:
S0-S3 = PB12-PB15, mux outputs on PA3-PA7 (ADC ch 3-7), DETECT = PB0 (low when the right half is connected).
Net names `A<adc>_M<mux channel>` give each key's ADC/mux address. The sensor's "Key" field gives the key.

## Known limitations
- Auto-routed by a custom router, then straightened to straight and 45-degree runs. Tidier than before, but not hand-routed.
- Sensor rail current: 69 sensors at 6-9 mA each, so ~415-620 mA total from USB. Keep add-ons on J4/J5 light
  (an OLED or joystick is fine; LEDs or motors need their own supply).
