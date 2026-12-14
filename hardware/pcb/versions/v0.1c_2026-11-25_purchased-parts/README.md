# PCB v0.1c: Redesigned around the purchased parts

| | |
|---|---|
| Date | 25 Nov 2026 |
| Status | Never ordered (Git tag `v0.1c` in the working repository) |
| Files | `kicad/` (KiCad 9 project), `libraries/` (project footprints and symbols), `bom/`, `gerbers/`, `validation/` (ERC/DRC reports, renders) |

**Why this version:** The parts that arrived were a Diymore DevKitC-1 copy, a red Hailege 2.8" ILI9341 module with XPT2046 touch, an LD2450 with a 4-wire lead and an LD2412.

## What changed

- Display interface matched to the red module (1x14 + 1x4 SD header).
- Radar connectors changed to 2.54 mm pin headers, so the supplied leads plug straight in.
- Board enlarged to 120 x 80 mm with at least 1.5 mm between all parts for hand soldering; `check_spacing.py` enforces it.
- Antenna keep-out to the board edge; solder-mask and silkscreen fixes for the fab.

## Result

ERC 0, DRC 0, 31 vias.

## What it taught us

It still needed cables between the board and the modules, which made a handheld messy.

Open `kicad/pulse_carrier/pulse_carrier.kicad_pro` in KiCad 9 or newer.

[All PCB versions](../README.md) · [Current PCB](../../../README.md)
