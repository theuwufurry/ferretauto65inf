# split65 switch plates

Upload `left_plate_gerbers_JLCPCB.zip` / `right_plate_gerbers_JLCPCB.zip` to JLC as a normal PCB.

JLC settings: FR-4, 2 layers, **1.6 mm**, Black, LeadFree HASL (there is no copper, so the finish doesn't matter),
qty 5, **no PCB Assembly**. PCB Remark: "Switch plate - no copper, outline and holes only".

- Switch cutouts are 14.0 x 14.0 mm (MX / Lekker standard).
- The stabilizer cutouts fit the PCB-mount (screw-in) stabilizers that the main PCB is drilled for.
- Open-housing style: straight edges. The left plate stops at a straight line past the Black Pill/switch/header strip,
  and both plates stop at a straight line below the cable headers. Other edges are flush with the PCB. Outer corners are rounded (R3 mm); the corners on the split side stay square so the halves sit tight together.
- M2 holes (5 left, 6 right) line up with the main PCB's mounting holes.
- No silkscreen on the plates, for a clean look.
- Aluminum also works (non-magnetic; never use steel with hall-effect switches): JLC aluminum board, 1 layer, 1.6 mm, no assembly.
- Mount it with **M2 x 3.5 mm standoffs** between the plate and the PCB (a 4 mm standoff also works).
  Use M2 x 4 mm screws from the top and the bottom.
- Assembly order: standoffs on the PCB, then stabilizers screwed into the PCB, plate on top, then click the switches into the plate.

# Bottom plates

Upload `left_bottom_plate_gerbers_JLCPCB.zip` / `right_bottom_plate_gerbers_JLCPCB.zip` the same way
(FR-4, 2 layers, 1.6 mm, Black, no assembly, PCB Remark: "Bottom plate - no copper").

- Same outline as the PCB (including the stepped split edge), outer corners rounded R3 mm, split-side corners square.
- M2 holes at all 7 PCB mounting holes on each half.
- The ferret art is printed on the outside (bottom) of the left bottom plate, since the plate covers the PCB's back.
- Bottom-plate art is hand-drawn by Theuwufurry on the templates (`*_bottom_plate_template.png`), plus the Comic Neue credits: ferret auto 65 inf, made by Theuwufurry with thousands of GPUs, based on Macrolev by heiso (github.com/heiso/macrolev).
- Use FR-4 for the bottom plate. It is an insulator, so soldered pins and stabilizer screws can't short against it.
  Aluminum only with a layer of Kapton tape on the inside. Never steel (the hall sensors read magnets).

# Hardware (both halves)

| Where | Part | Qty |
|---|---|---|
| Between top plate and PCB | M2 x 3.5 mm female-female standoffs | 11 (5 left, 6 right) |
| Between PCB and bottom plate | M2 x 5 mm male-female standoffs (male end up through the PCB) | 14 (7 + 7) |
| Holes with no top plate (3) | M2 nuts, on top of the PCB | 3 |
| Top plate screws | M2 x 4 mm | 11 |
| Bottom plate screws | M2 x 4 mm | 14 |
| Feet | Rubber bumpers, about 10 mm | 8 |

The 5 mm gap under the PCB clears the soldered header pins (trim them to about 2 mm) and the bottom-side chips.
