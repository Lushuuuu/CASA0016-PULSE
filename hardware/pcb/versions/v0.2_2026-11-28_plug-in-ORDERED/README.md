# PCB v0.2: Plug-in carrier (ordered and built)

| | |
|---|---|
| Date | 27 to 28 Nov 2026 |
| Status | **Manufactured**: JLCPCB, 28 Nov 2026, 5 boards, green mask, lead-free HASL |
| Files | `kicad/` (KiCad 9 project), `libraries/` (project footprints and symbols), `bom/`, `gerbers/`, `validation/` (ERC/DRC reports, renders) |

**Why this version:** New requirement: no cables. Every module plugs straight into the board. The parts had arrived and were measured (`testing/data/2026-11-27_*.csv`).

## What changed

- Display plugs into the front (1x14 socket + 4 corner holes); the ESP32, LD2450 (2x4 header), INA219 and LD2412 plug into the back, radars facing the room.
- New footprints built from ruler and multimeter measurements of the real parts.
- LD2412 socket (1x3 + 1x4) drawn from the seller's dimension drawing.
- Spacing checks extended to pads across both faces and pin tails under low parts (they caught two real clashes).
- JLCPCB silkscreen minimums, "Designed by Luca Turea" on the back.
- v0.2 was reached in four steps on 27 to 28 Nov, each committed separately in the working repository: plug-in footprints from the measurements; JLCPCB silkscreen minimums and Gerber names; the name on the back silkscreen; the LD2412 socket from the seller's drawing, with C4 removed. Only the final, ordered state is kept here as files, because each step replaced the one before on the same day and none was ordered.

## Result

Arrived 4 Dec 2026. Visual inspection found no defects and every module fitted except the LD2450, whose 2x4 header did not match the footprint. Fallback used: pins in J5 holes 1, 2, 4 and 7 with the LD2450's own cable. The firmware did not change.

## What it taught us

A beep test proved the LD2450 header was wired correctly, but not that it fitted the footprint. The 1:1 paper fit check was still open when the board was ordered, and that was exactly the part that failed. Physical fit needs a physical check.

Open `kicad/pulse_carrier/pulse_carrier.kicad_pro` in KiCad 9 or newer.

[All PCB versions](../README.md) · [Current PCB](../../../README.md)
