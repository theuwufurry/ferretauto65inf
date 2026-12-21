# ferret auto 65 inf

A split 65% hall-effect keyboard (69 keys) with analog rapid-trigger, based on
[Macrolev](https://github.com/heiso/macrolev) by heiso. Made by Theuwufurry.

- **Left half:** WeAct Black Pill (STM32F411CEU6, 25 MHz crystal), 2× 74HC4067 mux, 29 GH39FKSW hall sensors, LDL1117 3.3 V regulator.
- **Right half:** 3× 74HC4067 mux, 40 sensors. No MCU in the normal build.
- **Link:** 14-pin cable between the halves (J3 left ↔ J1 right) carrying 3.3 V, mux select and three analog lines.
- **Firmware:** Macrolev, adapted for this board. Works with the Macrolev web configurator.

![PCB preview](docs/images/split65_preview_top.png)

## Two builds

| Build | What it is | Where |
|---|---|---|
| **Normal** (build this first) | One Black Pill on the left. The right half is read over the analog cable. | `hardware/`, `firmware/` |
| **Pogo-link mod** | A second Black Pill in a pod on the right half. The halves talk digital SPI over a magnetic pogo connector, so the link is hot-pluggable. | `mods/pogo-link/` |

## ⚠️ Rev A left board: FB1 short

The first rev A left-board gerbers had a stale ground fill over FB1. Every left board made from them has
**+3.3VA and the regulator output shorted to ground**: C2 gets hot and the sensors read about 1 V.

- **Gerbers in this repo are fixed** (zones refilled; `hardware/fab/left/`).
- **Boards already made from the old gerbers** need two trace cuts and one wire: see [`docs/fb1-short-fix.md`](docs/fb1-short-fix.md).
- The right board was never affected.

## Folders

```
hardware/
  left/, right/          KiCad projects (schematic + PCB)
  split65.pretty/        switch + stabilizer footprints
  fab/left, fab/right    JLCPCB gerbers, BOM, CPL (left uses the no-fuses BOM)
  plates/                switch plates + bottom plates (KiCad + gerbers)
  art_templates/         bottom-plate art templates
firmware/
  bin/                   ready-to-flash split65.bin / .hex, split65_test.bin
  split65/               keyboard firmware source
  tester/                hardware tester firmware source
  lib/                   shared STM32 HAL/CMSIS + TinyUSB (used by every firmware here)
  hosttest/              PC-side logic test for the key map
mods/pogo-link/          two-Black-Pill digital link: firmware, binaries, wiring pictures
docs/                    FB1 fix, shopping list, images
```

## Quick start (normal build)

1. **Order:** see [`docs/shopping-list.md`](docs/shopping-list.md). JLC settings for the plates are in [`hardware/plates/README.md`](hardware/plates/README.md).
2. **Check the left board:** with the Black Pill out, measure C3 and C2 to GND in Ω mode. A reading near 0 means it needs the [FB1 fix](docs/fb1-short-fix.md).
3. **Flash the tester** (`firmware/bin/split65_test.bin`), open
   <https://googlechromelabs.github.io/serial-terminal/>, and check every key: about 2000 at rest, noise under 15.
4. **Connect the halves:** J3 ↔ J1 straight through. Cable options: [`docs/analog-cable.md`](docs/analog-cable.md).
5. **Flash the keyboard firmware** (`firmware/bin/split65.bin`). Steps: [`firmware/README.md`](firmware/README.md).
6. Configure actuation / rapid trigger at <https://heiso.github.io/macrolev/>.

## Credits and licenses

- Based on **Macrolev** by heiso: <https://github.com/heiso/macrolev>. Macrolev has no license file, so this repo
  is shared for personal use with credit. Ask heiso before redistributing or selling.
- **TinyUSB**: MIT license (`firmware/lib/tinyusb/LICENSE`).
- **STM32 HAL / CMSIS**: ST BSD-3-Clause / Apache-2.0 (`firmware/lib/Drivers/*/LICENSE.txt`).
- **Artwork** (the ferret art, the "ferret auto 65 inf" name/lettering, and the art in the PCB/plate files and renders):
  © Theuwufurry, **personal, non-commercial use only**. See [`ART_LICENSE.md`](ART_LICENSE.md).
