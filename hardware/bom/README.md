# BOM notes (v0.2, plug-in)

`pulse_carrier_bom.csv` is exported from the schematic, one line per value and footprint. The module sockets are listed below because the CSV names them by the module they carry. Quantities are per board.

| Item | Qty | Where | Notes |
|---|---|---|---|
| 1×22 female header, 2.54 mm, ~8.5 mm tall | 2 | U1, back | ESP32 DevKit sockets, rows 25.4 mm apart |
| 1×14 female header, 2.54 mm | 1 | J6, front | Display socket |
| 2×4 female header (double row), 2.54 mm | 1 | J5, back | LD2450 socket |
| 1×6 female header, 2.54 mm | 1 | J2, back | INA219 socket |
| 1×3 + 1×4 female headers, 2.54 mm | 1 each | J4, back | LD2412 sockets (one at each end of the module) |
| Male pin header 2.54 mm: 1×2 ×2, 1×3 ×1, 1×6 ×1 (optional) | — | JP1, JP6, JP5, J8 | Jumpers and expansion |
| Jumper shunt (or a resistor-lead offcut) | 1 | JP5 1–2 | JP1 stays **open** while the INA219 is plugged in; JP6 stays open |
| 10 kΩ / 4.7 kΩ axial resistors | 4 / 2 | R1–R4 / R5–R6 | Check values with a meter (Ω range) |
| 100 nF ceramic disc, 5 mm pitch | 9 | C2, C5, C7, C9–C14 | |
| 22 µF electrolytic, 2.5 mm pitch, ≥ 16 V | 2 | C6, C8 | 25 V parts from class are fine |
| 47 µF electrolytic (100 µF also fine), ≥ 16 V | 1 | C1 | |
| 6 × 6 mm THT push buttons | 4 | SW1–SW4 | |
| 10 mm spacers + washers, M3 screws and nuts | 4 | display corners | Spacers rest under the display (≈ 11 mm gap). To screw it down, use ~16–20 mm M3 screws with nuts on the back |
| M3 standoffs for the enclosure | 4 | H1–H4 | Optional |

Removed since v0.1c: Dupont leads, J1/SW1/D1 (external power input), J3 and JP2–JP4 (measurement links), J7 (display SD), TP5–TP8 and C4. No supplier part numbers are given: any parts matching the footprint pitches listed in the CSV will do.
