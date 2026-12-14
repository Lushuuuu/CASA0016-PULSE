# BOM notes

`pulse_carrier_bom.csv` is exported from the schematic: one line per value and footprint, with DNP parts flagged. These items are needed to build and use the carrier but are **not** board footprints. Quantities are per board.

| Item | Qty | Notes |
|---|---|---|
| 1×22 female header, 2.54 mm, about 8.5 mm tall | 2 | U1 sockets for the Kunkune ESP32-S3 N16R8 (soldered pins): J1 row plus J3 row **A or B** (choose after measuring) |
| 2.54 mm jumper shunts | 6 | JP1 (only if no INA219), JP2, JP3, JP4, JP5 (only for PWM backlight), JP6 (unless IM1–IM3 are soldered on the 1770) |
| JST-XH housings + crimped leads (2/4/5-way) | 1 each | Harnesses for J3 (INA219 shunt), J5 (LD2450), J4 (LD2412). Pre-crimped XH leads avoid needing a crimp tool |
| LD2450 module-side connector or lead | 1 | Pitch UNVERIFIED (1.25 vs 1.5 mm): check the module, or use the lead supplied with it |
| 20-way female–female ribbon or Dupont, 2.54 mm, straight-through | 1 | J6 ↔ Adafruit 1770 SPI-side header (1:1) |
| 1×20 male header (supplied with the 1770) | 1 | Solder to the 1770's SPI side |
| 4-way female Dupont | 2 | INA219 I2C (J2), expansion (J8) |
| M3 × 8 mm standoffs + screws | 4 | Plated M3 holes (3.2 mm) |

No supplier part numbers are given except where verified (C&K OS102011MS2QN1 for SW1). Choose equivalents to the footprint pitches listed in the CSV.
