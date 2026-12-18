# Pogo-link mod: digital right half over a magnetic pogo connector

The right half gets its **own Black Pill** and its own 3.3 V regulator. The left half reads it over **SPI**
through a magnetic pogo connector. Only 5 V and digital signals cross the link, so it tolerates hot-plugging
and a wobbly contact. No copper changes beyond the [FB1 fix](../../docs/fb1-short-fix.md) on the left board.

| Board | Flash | Address |
|---|---|---|
| Left Black Pill | `bin/split65_link.bin` | 0x08000000 |
| Right Black Pill | `bin/split65_right.bin` | 0x08000000 |

Source: `firmware/left` (keyboard firmware, reads the right half over SPI1) and `firmware/right` (scanner and SPI slave).
Build each with `make`. They use `../../../../firmware/lib`.

## Parts (per keyboard)

| Part | Qty | Where |
|---|---|---|
| Black Pill STM32F411CEU6, 25 MHz | 1 | right half, in a printed pod |
| Magnetic pogo pair, 2.54 mm, **6-pin** | 1 | male on the cable end, female in the right pod |
| AMS1117-3.3 module | 1 | right pod: powers the right sensors and muxes |
| Resettable fuse (PTC), **0.75 A hold**, radial (e.g. RXEF075) | 1 | left end, in series with 5 V |
| Resistor 330 Ω (220–470 OK) | 3 | left end, in series with SCK, MOSI, MISO |
| Resistor **1 kΩ** (1–2.2 k OK) | 3 | right end, in series with SCK, MOSI, MISO, next to the right Black Pill |
| Electrolytic cap 47–100 µF, ≥10 V, **≤5 mm diameter** | 1 | left, 5 V to GND, laid flat (only about 5 mm under the PCB) |
| Stranded multi-core cable | ~30 cm | left board to the pogo male |
| Solid wire (24–26 AWG) | ~20 cm | the 5 V run along the top edge of the left board |

## Pogo pinout (6-pin)

| Pin | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| Signal | GND | SCK | MOSI | MISO | 5 V | GND |

Put a **paint dot** on the pin-1 end of both halves.

**If it's snapped on backwards:** GND still meets GND, and MOSI/MISO just swap. But the left's 5 V lands on the right
Black Pill's SCK pin. The **1 kΩ resistors at the right end** limit that to a safe couple of mA. The right half stays dead
until you flip the connector back, and nothing is damaged. Don't skip them.

Easiest wiring: one black wire down the cable to pin 1, plus a short jumper **1↔6** at the pogo.

(An 8-pin connector can be wired fully mirror-safe instead: 1 GND, 2 SCK, 3 MOSI, 4 5V, 5 5V, 6 MISO, 7 nc, 8 GND.)

## Left half

![Left half wiring](images/pogo_left.png)

- **A, J3:** pins **2 and 13 = GND**. **8 = SCK**, **10 = MISO**, **12 = MOSI**, each through 330 Ω. Leave 1, 3–6 and 14 empty.
- **B, Black Pill socket J2 (back side):** **pin 20 = 5 V** goes to the fuse, then the cable. The cap goes across **pin 20 (+)** and **pin 19 (− stripe)**.
  **Pin 18 is 3V3: don't use it.** (SW1 pin 2 is the same 5 V net if you prefer it.)
- Tape or hot-glue the wires flat (Kapton is best). Anchor the cable where it leaves the board.

## Right half

![Right half wiring](images/pogo_right.png)

- **J1:** pin 1 ← AMS1117 VOUT; 3/4/5/6 → Black Pill B12/B13/B14/B15; 8/10/12 → A0/A1/A2; 13 → GND. Leave 2, 7, 9, 11 and 14 empty.
- **Pogo:** 1+6 → GND (Black Pill, AMS1117, J1-13); 2 → 1 kΩ → A5; 3 → 1 kΩ → A7; 4 → 1 kΩ → A6; 5 → Black Pill **5V** pin and AMS1117 **VIN**.
- **Never** connect the Black Pill's 3V3 pin to the AMS1117 or J1 pin 1.
- Keep the pogo magnets **2–3 cm from the nearest key**.

## Checks (unplugged, Ω mode)
- Cable 5 V to GND: not near 0 (it may climb because of the cap).
- Each data wire, J3 pin to pogo pin: about 330 Ω. Right end, pogo pad to Black Pill pin: about 1 kΩ.
- Right J1 pin 1 to GND: not near 0. Right Black Pill 3V3 to J1 pin 1: open (OL).

## Bring-up
1. Right Black Pill on USB **by itself**: open <https://googlechromelabs.github.io/serial-terminal/> and pick "split65 right half". Readings should be about 2000, noise under 15.
2. Unplug it. Plug USB into the **left** half only, then snap the pogo on.
3. The right LED blinks fast, which means the link is up. (Slow blink: waiting. Solid: crystal failed.)
4. AMS1117 VOUT should be at least 3.2 V. Right-half keys type.
5. Pull the pogo off and on again: the right keys drop out and come back within about a second.

**Never power the right Black Pill from its own USB and the pogo at the same time.**

## Protocol
Left polls every 1 ms at 3 MHz (SPI1: PA5 SCK, PA6 MISO, PA7 MOSI). A frame is 101 bytes:
`A5 5A seq flags`, then 48 × uint16 LE readings, then a CRC-8 (poly 0x07). Shared code: `split_link.h`.
The right half counts as connected while good frames keep arriving (last one within 30 ms). DETECT isn't used.

## Going back
Flash `firmware/bin/split65.bin` on the left and rewire the analog cable.


## I do not recommend this mod as you should just redesign it 
