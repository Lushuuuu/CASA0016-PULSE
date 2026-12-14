# BOM notes

`pulse_carrier_bom.csv` is exported from the schematic: one line per value and footprint, with DNP parts flagged. These items are needed to build and use the carrier but are **not** board footprints. Quantities are per board.

| Item | Qty | Notes |
|---|---|---|
| 1×22 female header, 2.54 mm, about 8.5 mm tall | 2 | Sockets for the Diymore ESP32-S3-DevKitC-1 (soldered pins): J1 row plus J3 row **A or B** (choose after measuring) |
| 2.54 mm jumper shunts | 5 | JP1 (only if no INA219), JP2, JP3, JP4, JP5 (1–2). JP6 stays open |
| Female–female Dupont leads, 2.54 mm (assorted, 10–20 cm) | about 30 | J4 → LD2412 pins (5), J6 → TFT (14), J7 → TFT SD (4), J2 → INA219 (4), J3 → INA219 VIN± (2) |
| LD2450 lead | 1 | **Supplied with the module** (4 Dupont ends → J5) |
| M3 × 8 mm standoffs + screws | 4 | Plated M3 holes (3.2 mm) |

No supplier part numbers are given except where verified (C&K OS102011MS2QN1 for SW1). Choose equivalents to the footprint pitches listed in the CSV: 2.54 mm headers, 5 mm-pitch 100 nF capacitors, 2.5 mm-pitch 6.3 mm electrolytics, 0.25 W axial resistors, 6 × 6 mm THT tactile switches. J1, SW1 and D1 are not needed for v0.1, because the external power input is not fitted.
