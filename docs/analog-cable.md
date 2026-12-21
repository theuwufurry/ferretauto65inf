# Analog link cable (normal build)

The normal build links **left J3** to **right J1** straight through: the same pin number at both ends,
with pin 1 being the square pad on each board.

## Quick test cable
14 female-to-female Dupont jumpers, pin 1 → 1 … 14 → 14. Keep them short (≤20 cm) and bundled.
Hot-glue the 14 plugs at each end into a block so they plug in as one connector.

## 10-core shielded cable (movable, low noise)

![10-core shielded cable](images/analog_cable_10core.png)

| Core | Pins (both ends) | Signal |
|---|---|---|
| 1 | 1 | 3.3 V |
| 2–5 | 3, 4, 5, 6 | S0–S3 (mux select) |
| 6 | 8 | AOUT2 |
| 7 | 10 | AOUT3 |
| 8 | 12 | AOUT4 |
| 9 | 14 | DETECT (left) ↔ GND (right) |
| 10 | 13 | GND |
| braid / drain wire | 2 | GND |

Pins 7, 9 and 11 stay empty. They're GND on both boards already.

**Shield as GND:** strip the jacket about 3 cm. For a braid, push it back, pull the cores out through a hole in its side,
and twist the braid into a pigtail. For foil, cut the foil away and use the bare drain wire. Heat-shrink the pigtail
and solder it to pin 2 at **both** ends.

Solder each end to a 1×14 female header so it plugs onto the pins on the boards.

**Check before plugging in (Ω mode):** each core is about 0 Ω end to end. The shield is about 0 Ω to GND at both ends.
No core is near 0 Ω to its neighbour. Then run the tester: right-half noise should stay under 15.

With both halves on this cable, U1 on the left powers all 69 sensors, so touch-check it during the first few minutes.
