# PCB v0.1b: Chosen modules

| | |
|---|---|
| Date | 24 Nov 2026 |
| Status | Never ordered |
| Files | `kicad/` (KiCad 9 project), `libraries/` (project footprints and symbols), `bom/`, `gerbers/`, `validation/` (ERC/DRC reports, renders) |

**Why this version:** Specific modules were chosen: a Kunkune ESP32-S3 N16R8 board and the Adafruit 1770 display; UK manufacturers were shortlisted.

## What changed

- Display header redrawn 1:1 from Adafruit's own board file; resistive touch on ADC1 pins (ADC2 does not work with Wi-Fi).
- I2C moved to GPIO41/42; expansion header reduced to I2C.
- Design rules set as a general UK-fab baseline (black mask, white legend).

## Result

ERC 0, netlist matches on 156 pins, DRC 0.

## What it taught us

The parts actually bought turned out to be different again (v0.1c).

Open `kicad/pulse_carrier/pulse_carrier.kicad_pro` in KiCad 9 or newer.

[All PCB versions](../README.md) · [Current PCB](../../../README.md)
