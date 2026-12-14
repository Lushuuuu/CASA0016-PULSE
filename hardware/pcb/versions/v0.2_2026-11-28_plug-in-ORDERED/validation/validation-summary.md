# PULSE carrier v0.2-PRELIM — validation summary (27 Nov 2026, plug-in revision)

## Automated checks (KiCad 9.0.3)

| Check | Result | Evidence |
|---|---|---|
| ERC, all severities | **0 errors, 0 warnings** | `erc-report.txt` |
| Netlist vs design table (140 pin assignments, footprint of all 39 parts) | **0 mismatches** | `scripts/kicad_gen/check_netlist.py` on `pulse_carrier.net` |
| DRC, all severities | **0 violations** | `drc-report.txt`, `drc-report.json` |
| Unconnected items | **0** | `drc-report.txt` |
| Schematic ↔ PCB parity | **0 issues** | `drc-report.txt` (`--schematic-parity`) |
| Hand-soldering spacing | No two part outlines on the same face closer than 1.5 mm; no pads of different parts closer than 1.0 mm on either face; no pin tail under a low part on the other face | `scripts/kicad_gen/check_spacing.py` (runs in `build.sh`) |
| Fab holes | Pad drills 0.8–3.5 mm, via drill 0.6 mm, **0 slots, 0 NPTH**, min annular ring 0.25 mm | board query |
| Track widths | 0.3 mm (signal), 0.5 mm (3V3, GND), 0.6 mm (+5V, +5V_MEAS); 63 signal vias + 162 GND stitching vias | board query |
| Module footprints vs measured parts | Display pin 1 and 76 × 44 mm holes, LD2450 2×4 position and pin functions, INA219 pin order, DevKit 25.4 mm rows: all match `testing/data/2026-11-27_*.csv` | pad-position query (27 Nov 2026) |
| Board outline | 120 × 80 mm rounded rectangle, no internal cut-outs | Edge.Cuts |
| JLCPCB silkscreen | All legend text ≥ 1.0 mm high with ≥ 0.16 mm strokes (JLCPCB: ≥ 1.0 mm, ≥ 0.153 mm); enforced by the board rules | board query |

No DRC rule exceptions remain: the v0.1c slide-switch rule was removed together with the switch.

## Not yet validated (required before fabrication approval)

The full list is in `../verification/hardware-verification.md` → *Open items blocking fabrication*. In short:

- [ ] **LD2412**: J4 now follows the seller's dimension drawing; check its labels, which side its pins come out and its size on the delivered module
- [ ] **1:1 fit check** of `../kicad/outputs/pulse_carrier_print_1to1.pdf`, with the real display, ESP32, LD2450 and INA219 laid on it (front page and back page)
- [ ] Bench test of this exact pin map on a breadboard (UARTs, display, touch, I2C INA219 address, buttons)
- [ ] Measured currents: each module plugged in alone, then all together (USB ≥ 1 A)
- [ ] Human review of the generated route in KiCad
- [ ] Manufacturer chosen and options confirmed by quote (legend on **both** sides)
- [ ] ERC and DRC re-run and clean on the final files, then explicit approval before any order

A clean ERC/DRC shows the files are self-consistent and manufacturable. It does **not** show that the hardware works: that needs the physical checks above.
