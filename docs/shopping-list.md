# split65 shopping list

Hall-effect split 65% (Macrolev-based). Quantities are **per keyboard**; the last column is for **5 keyboards**.
Files: board gerbers/BOM/CPL in `hardware/fab/left` and `hardware/fab/right`, plates in `hardware/plates/`.
The left gerbers here include the FB1 fix (see `docs/fb1-short-fix.md`).

---

## 1. JLCPCB (two separate orders, each kept under $60)

| Item | Settings | Per order |
|---|---|---|
| **Left PCB + assembly** | `left_gerbers_JLCPCB.zip`, BOM `left_BOM_JLCPCB_no_fuses.csv`, `left_CPL_JLCPCB.csv`. FR-4, 2 layers, 1.6 mm, **Black**, LeadFree HASL, PCB qty 5. Economic PCBA, **Bottom** side, PCBA qty 5, no edge rails, Confirm Parts Placement **Yes** | 5 boards |
| **Right PCB + assembly** | `right_gerbers_JLCPCB.zip`, `right_BOM_JLCPCB.csv`, `right_CPL_JLCPCB.csv`. Same settings, color **Purple**, LeadFree HASL | 5 boards |
| **Switch (top) plates** | `left_plate_gerbers_JLCPCB.zip`, `right_plate_gerbers_JLCPCB.zip`. FR-4 **1.6 mm**, or aluminum **1.5 mm** (never thinner, never steel). Black, no assembly. Remark: "Switch plate - no copper, outline and holes only" | 5 each |
| **Bottom plates** | `left_bottom_plate_gerbers_JLCPCB.zip`, `right_bottom_plate_gerbers_JLCPCB.zip`. **FR-4** (not aluminum), 1.6 mm, Black, no assembly. Remark: "Bottom plate - no copper" | 5 each |

BOM checks before paying:
- Muxes = **C179326** (74HC4067PW), FB1 = **C1015**, U1 = C435835 (placed).
- F1/F2 not placed (they're not in the no-fuses BOM).
- In Part Placement, every part sits on its pads.

---

## 2. AliExpress — electronics

Buy from listings with the **Choice** badge (free shipping). Check the **selected option** before adding to cart.

| Item | Search | Per kb | x5 |
|---|---|---|---|
| Black Pill **STM32F411CEU6** (not F401/H523/F103/AT32) | `STM32F411CEU6 core board USB-C` | 1 (+1 spare) | 5-6 |
| Female header 1x20, 2.54 mm (Black Pill socket) | `2.54mm 1x20 female header` | 2 | 10 |
| Male header 1x14, 2.54 mm (J3 left / J1 right) | `2.54mm 1x14 male pin header` or `1x40 male header` | 2 | 10 |
| **GX20 14-pin** panel-mount socket (link between halves) | `GX20 14 pin aviation connector panel mount` | 2 | 10 |
| GX20 14-pin cable, male-male (or plugs + 14-core shielded cable) | `GX20 14 pin cable` | 1 | 5 |
| Female Dupont jumpers (header to GX20 solder cups) | `dupont jumper wire female 20cm` | 28 | 140 |
| Hack-power slide switch (SW1) | `JS202011AQN` or `SS22F25 right angle DPDT slide switch` | 1 | 5 |
| USB-A to USB-C cable | `USB A to USB C cable` | 1 | 5 |
| *Optional:* 2x8 male header (J4 breakout) | `2.54mm 2x8 male pin header` | 1 | 5 |
| *Optional:* 1x8 right-angle male header (J5 joystick) | `2.54mm 1x8 right angle pin header` | 1 | 5 |

Wiring: header pin 1 -> GX20 pin 1, straight through, same on both halves. Pin 1 = square pad.
**Unplug USB before connecting or disconnecting the halves.**

## 3. AliExpress — switches, caps, stabs

| Item | Search / notes | Per kb | x5 |
|---|---|---|---|
| **Hall-effect magnetic switches** (Wooting/Lekker compatible, not normal MX) | `magnetic switch wooting compatible`, `Gateron magnetic jade` | 69 (29 L + 40 R) | 345 |
| **65% keycap set** + an extra **2.75u spacebar** (board has two 2.75u spaces) | Left: 1.5u Tab, 1.75u Caps, 2.25u Shift, 3x 1.25u, 2.75u Space. Right: 2u Bksp, 1.5u `\`, 2.25u Enter, 1.75u Shift, 6x 1u bottom row, 2.75u Space | 1 set + 1 spacebar | 5 + 5 |
| PCB-mount **screw-in** stabilizers, 2u | `screw in PCB mount stabilizer 2u` (2 left: Shift, Space; 3 right: Bksp, Enter, Space) | 5 | 25 |

## 4. AliExpress — mounting

Use **brass** standoffs and **stainless** screws (non-magnetic, near the hall sensors).

| Item | Search | Per kb | x5 |
|---|---|---|---|
| M2 brass standoff **female-female 3.5 mm** (plate to PCB; 4 mm also OK) | `M2 brass standoff female female 3.5mm` | 11 (5 L + 6 R) | 55 |
| M2 brass standoff **male-female 5 mm** (PCB to bottom plate, male end up) | `M2 brass standoff male female 5mm` / `M2*5+3` | 14 (7 + 7) | 70 |
| M2 x 4 mm stainless button-head screws | `M2x4 stainless button head screw` | 25 | 125 |
| M2 stainless hex nuts (holes with no top plate) | `M2 hex nut stainless` | 3 | 15 |
| Silicone anti-slip pads / strips for the bottom plates | `silicone anti-slip pad adhesive sheet` or `silicone non-slip feet strip` | 4 pads or 4 strips | x5 |

Tip: an `M2 brass standoff kit` is cheaper for 5 keyboards. Check it has 3.5/4 mm F-F and 5 mm M-F.

## 5. LCSC (only when you build add-ons)

| Item | LCSC # | Per kb | x5 |
|---|---|---|---|
| Resettable fuse 200 mA hold, 1206 (F1, F2) | C20984 (SMD1206P020TF) | 2 | 10 |

The keyboard types fine without them; they only power the hack headers.

## 6. Sound (optional, for thocky)

| Item | Search |
|---|---|
| Plate foam, 3-3.5 mm Poron or EVA | `keyboard plate foam poron 3.5mm` |
| Dielectric grease for stab wires | `dielectric grease` |
| Painter's tape for the tape mod (back of PCB) | any |
| Thick PBT keycaps (~1.5 mm walls) | part of the keycap choice |

## 7. Tools (if you don't have them)

- Soldering iron (e.g. Pinecil), solder, flux, solder wick
- Flush cutters (trim header pins under the PCB to ~2 mm)
- Heat-shrink tubing (GX20 solder cups)
- Multimeter (check 3.3 V at the regulator before plugging in the right half)

## First-power checklist

1. Black Pill DFU test: hold BOOT0, tap NRST -> shows as "STM32 BOOTLOADER". Crystal should read 25.000.
2. Plug in the left half alone, check ~3.3 V on the sensor rail.
3. Connect the right half (USB unplugged), then power up.
4. Flash firmware, calibrate keys.
