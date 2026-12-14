# PULSE carrier v0.1c-PRELIM — validation summary (25 Nov 2026, purchased parts: Diymore DevKitC-1 N16R8, Hailege 2.8" TFT, LD2412, LD2450)

## Automated checks (KiCad 9.0.3)

| Check | Result | Evidence |
|---|---|---|
| ERC, all severities | **0 errors, 0 warnings** | `erc-report.txt` |
| Netlist vs design table (157 pin assignments, footprint of all 52 parts) | **0 mismatches** | `scripts/kicad_gen/check_netlist.py` on `pulse_carrier.net` |
| DRC, all severities | **0 violations** | `drc-report.txt`, `drc-report.json` |
| Unconnected items | **0** | `drc-report.txt` |
| Schematic ↔ PCB parity | **0 issues** | `drc-report.txt` (`--schematic-parity`) |
| Fab hole rules (script) | Drills 0.6–3.2 mm (range 0.5–6.5), **0 slots, 0 NPTH**, min annular ring 0.25 mm | board query in build log |
| Track widths used | 0.3 (signal), 0.5 (3V3, GND tree), 0.6 mm (power); 31 signal vias | board query |
| Hand-soldering spacing | **No two part outlines closer than 1.5 mm** | `scripts/kicad_gen/check_spacing.py` (runs in `build.sh`) |
| Gem Circuits standard spec | Mask clearance 0.1 mm (≥ 0.076), silk stroke ≥ 0.15 mm (≥ 0.127), drill ≥ 0.6 mm, annular ≥ 0.25 mm | board query |
| Board outline | 120 × 80 mm rounded rectangle, no internal cut-outs | Edge.Cuts |

## Documented exceptions (none suppressed or excluded in DRC)

1. **SW1 tab-to-pin gap of 0.25 mm** (rule `SW1 library footprint internal pad gap` in `pulse_carrier.kicad_dru`). This is the KiCad library land pattern for the C&K OS102011MS2Q, between the switch's own mounting tabs and pins. It is 0.05 mm below the project's 0.3 mm preference and above every candidate fab's minimum (≤ 0.2 mm; Daleba 0.10 mm).
2. **Solid zone connection** on C11.2 (GND) in the current build. KiCad's DRC reported its thermal relief could not get two spokes into the main pour; the exact pads depend on the route and are listed in the build log.

## Not yet validated (required before fabrication approval)

The full list, with how to check each item, is in `../verification/hardware-verification.md` → *Open items blocking fabrication* (17 items, 7 critical). In short:

- [ ] Diymore ESP32-S3: pinout, orientation, row spacing (J3 row A or B) and **5 V-pin output with USB** measured on the delivered board
- [ ] Hailege TFT: 14-pin and SD header order checked against J6/J7
- [ ] LD2450 supplied lead and LD2412 pins identified with module labels and a meter
- [ ] 1:1 print of `outputs/pulse_carrier_assembly_top.pdf` with the real parts laid on it
- [ ] Bench test of this exact pin map on the breadboard
- [ ] Measured currents (each radar, display, ESP32, total USB)
- [ ] Human review of the generated route in KiCad
- [ ] Manufacturer chosen and options confirmed by quote
- [ ] ERC and DRC re-run and clean on the final files, then explicit approval before any order

A clean ERC/DRC shows the files are self-consistent and manufacturable. It does **not** show that the hardware works: that needs the physical checks above.
