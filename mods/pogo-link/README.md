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
| Magnetic pogo pair, 2.54 mm, 8-pin | 1 | male on the cable end, female in the right pod |
| AMS1117-3.3 module | 1 | right pod: powers the right sensors and muxes |
| Resettable fuse (PTC), **0.75 A hold**, radial (e.g. RXEF075) | 1 | left end, in series with 5 V |
| Resistor 330 Ω | 3 | left end, in series with SCK, MOSI, MISO |
| Electrolytic cap 47–100 µF, ≥10 V, **≤5 mm diameter** | 1 | left, 5 V to GND, laid flat (only about 5 mm under the PCB) |
| Stranded multi-core cable | ~30 cm | left board to the pogo male |
| Solid wire (24–26 AWG) | ~20 cm | the 5 V run along the top edge of the left board |

## Pogo pinout (mirror-safe)

| Pin | Signal | If the connector is snapped on flipped, it lands on |
|---|---|---|
| 1 | GND | 8 (GND) |
| 2 | SCK | 7 (not connected) |
| 3 | MOSI | 6 (MISO, both through 330 Ω) |
| 4 | 5 V | 5 (5 V) |
| 5 | 5 V | 4 (5 V) |
| 6 | MISO | 3 (MOSI, both through 330 Ω) |
| 7 | not connected | 2 |
| 8 | GND | 1 (GND) |

Easiest wiring: run **one** red and **one** black wire down the cable. At the pogo, jumper **4↔5** and **1↔8**.

## Left half

![Left half wiring](images/pogo_left.png)

- **A, J3:** pins **2 and 13 = GND**. **8 = SCK**, **10 = MISO**, **12 = MOSI**, each through 330 Ω. Leave 1, 3–6 and 14 empty.
- **B, Black Pill socket J2 (back side):** **pin 20 = 5 V** goes to the fuse, then the cable. The cap goes across **pin 20 (+)** and **pin 19 (− stripe)**.
  **Pin 18 is 3V3: don't use it.** (SW1 pin 2 is the same 5 V net if you prefer it.)
- Tape or hot-glue the wires flat (Kapton is best). Anchor the cable where it leaves the board.

## Right half

![Right half wiring](images/pogo_right.png)

- **J1:** pin 1 ← AMS1117 VOUT; 3/4/5/6 → Black Pill B12/B13/B14/B15; 8/10/12 → A0/A1/A2; 13 → GND. Leave 2, 7, 9, 11 and 14 empty.
- **Pogo:** 1+8 → GND (Black Pill, AMS1117, J1-13); 2 → A5; 3 → A7; 6 → A6; 4+5 → Black Pill **5V** pin and AMS1117 **VIN**.
- **Never** connect the Black Pill's 3V3 pin to the AMS1117 or J1 pin 1.
- Keep the pogo magnets **2–3 cm from the nearest key**.

## Checks (unplugged, Ω mode)
- Cable 5 V to GND: not near 0 (it may climb because of the cap).
- Each data wire, J3 pin to pogo pin: about 330 Ω.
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
