# BOM notes

`pulse_carrier_bom.csv` is exported from the schematic: one line per value and footprint, with DNP parts flagged. These items are needed to build and use the carrier but are **not** board footprints. Quantities are per board.

| Item | Qty | Notes |
|---|---|---|
| 1×22 female header, 2.54 mm, about 8.5 mm tall | 2 | U1 sockets: J1 row plus J3 row **A or B** (choose after measuring the DevKit) |
| 2.54 mm jumper shunts | 6 | JP1 (only if no INA219), JP2, JP3, JP4, JP5 (1–2), JP6 |
| JST-XH housings + crimped leads (2/4/5-way) | 1 each | Harnesses for J3 (INA219 shunt), J5 (LD2450), J4 (LD2412). Pre-crimped XH leads avoid needing a crimp tool |
| LD2450 module-side connector or lead | 1 | Pitch UNVERIFIED (1.25 vs 1.5 mm): check the module, or use the lead supplied with it |
| 14-way + 4-way female–female Dupont or ribbon | 1 each | TFT (J6) and microSD (J7) |
| 4-way female Dupont | 1 | INA219 I2C (J2) |
| M3 × 8 mm standoffs + screws | 4 | Plated M3 holes (3.2 mm) |

No supplier part numbers are given except where verified (C&K OS102011MS2QN1 for SW1). Choose equivalents to the footprint pitches listed in the CSV.
