# Fixing the FB1 short on rev A left boards

Only for left boards made from the **original** rev A gerbers. The gerbers now in `hardware/fab/left/` are fixed.

## Symptoms
- C2 (22 µF, next to U1) gets hot, and U1 can get hot too.
- The tester shows sensor readings of about 400–600 instead of about 2000, and VDDA/PA0 at about 1 V.
- Unplugged, in Ω mode: **C3 to GND ≈ 0 Ω** and **C2's power end to GND ≈ 0 Ω**.

## Cause
FB1 was changed from 0603 to 0805, but the ground copper fill was never refilled. The old fill overlaps both FB1 pads,
so the 3.3 V rail (+3.3VA) and the regulator output (LDO_OUT) are both tied to ground.

## Fix: two cuts and one wire

All of this is on the **back** of the left PCB, top edge up. The parts row from left to right is
**C3 · FB1 · C2 · U1**. On each capacitor, the end toward the top edge is GND, and the end toward the middle of the board is power.

![Where to cut and where the wire goes](images/fb1_fix.png)

1. **Cut 1:** the trace between FB1's lower pad and C2. Scrape with a hobby knife until you see the board, with no copper bridging.
2. **Cut 2:** the short diagonal trace between C3's pad and FB1's upper pad.
3. Cover both cuts with UV solder mask, or nail polish for now.
4. **Wire:** solder a short insulated wire (30 AWG wire-wrap works great) from **C2's power end** to **C3's power end**.
   You don't need to remove C2 or C3; solder onto the ends of the caps.

![Wire detail](images/wire_fix.png)

## Check it (unplugged, Ω mode)

![Probe points](images/final_tests.png)

| Test (numbers as in the picture) | Good |
|---|---|
| 1: C2 power end → C3 power end (across your wire) | about 0.4 Ω or less |
| 2: across C2 (GND end → power end) | not near 0 (climbs to about 10 kΩ or more) |
| 3: C2 GND end (black) → C3 power end (red) | not near 0 (about 10 kΩ or more) |

Then power up with the tester firmware. You should see readings of about 1900–2200 with noise 2–8, and U1 and C2 should stay cool.
