# PCB v0.1: First carrier layout (preliminary)

| | |
|---|---|
| Date | 24 Nov 2026 |
| Status | Never ordered |
| Files | `kicad/` (KiCad 9 project), `libraries/` (project footprints and symbols), `bom/`, `gerbers/`, `validation/` (ERC/DRC reports, renders) |

**Why this version:** A first complete board was needed to find out what the design would demand, before the parts were chosen.

## What changed

- KiCad 9 project generated entirely by Python scripts (`../../generator/`), from one design table.
- Espressif DevKitC-1 reference footprint with a dual-row socket that absorbs the unverified 22.86 / 25.40 mm row spacing.
- Two layouts tried: A (antenna up) did not route cleanly; B (DevKit turned 180 degrees, USB at the top edge, antenna over a keep-out) routed every net on the first pass.
- A small A* router written for the project, judged by KiCad's own DRC: 0 violations, 0 unconnected.
- 110 x 66 mm, 0.3 mm tracks and gaps.

## Result

Clean ERC and DRC, preliminary Gerbers for review only.

## What it taught us

Footprints from reference drawings are guesses until the real parts are measured.

Open `kicad/pulse_carrier/pulse_carrier.kicad_pro` in KiCad 9 or newer.

[All PCB versions](../README.md) · [Current PCB](../../../README.md)
