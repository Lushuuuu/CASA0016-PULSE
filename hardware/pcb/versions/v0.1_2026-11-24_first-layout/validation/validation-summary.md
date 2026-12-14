# PULSE carrier v0.1-PRELIM — validation summary (24 Nov 2026)

## Automated checks (KiCad 9.0.3)

| Check | Result | Evidence |
|---|---|---|
| ERC, all severities | **0 errors, 0 warnings** | `erc-report.txt` |
| Netlist vs design table (157 pin assignments, footprint of all 52 parts) | **0 mismatches** | `scripts/kicad_gen/check_netlist.py` on `pulse_carrier.net` |
| DRC, all severities | **0 violations** | `drc-report.txt`, `drc-report.json` |
| Unconnected items | **0** | `drc-report.txt` |
| Schematic ↔ PCB parity | **0 issues** | `drc-report.txt` (`--schematic-parity`) |
| PCB Train hole rules (script) | Drills 0.6–3.2 mm (range 0.5–6.5), **0 slots, 0 NPTH**, min annular ring 0.25 mm | board query in build log |
| Track widths used | 0.3 (signal), 0.5 (3V3, GND tree), 0.6 mm (power) | board query |
| Board outline | 110 × 66 mm rounded rectangle, no internal cut-outs | Edge.Cuts |

## Documented exceptions (none suppressed or excluded in DRC)

1. **SW1 tab-to-pin gap of 0.25 mm** (rule `SW1 library footprint internal pad gap` in `pulse_carrier.kicad_dru`). This is the KiCad library land pattern for the C&K OS102011MS2Q, between the switch's own mounting tabs and pins. It is 0.05 mm below the project's 0.3 mm preference and still above PCB Train's 0.2 mm hard limit.
2. **Solid zone connection** on J2.1, J4.2, J6.2 and C8.2 (all GND). KiCad's DRC reported that their thermal reliefs could not get the minimum two spokes into the main pour, so these pads connect solidly instead. They are also joined by GND tracks. Expect slightly more heat needed when soldering these pins.

## Not yet validated (required before fabrication approval)

- [ ] DevKit J1–J3 row spacing measured (choose J3 row A or B)
- [ ] Display breakout confirmed as MSP2807, and its SD pad order checked
- [ ] Paper/PDF 1:1 print of `outputs/pulse_carrier_assembly_top.pdf` with the real DevKit, headers, switches and XH connectors laid on it (footprint fit)
- [ ] LD2450 and LD2412 harness pin order checked with a meter against each module
- [ ] Bench test of the breadboard prototype with this exact pin map (UARTs at 115200/256000, SPI display, SD, touch, I2C INA219, buttons)
- [ ] Measured currents: each radar, display (backlight on/off), total USB current
- [ ] Human review of the auto-generated route in KiCad (via count, track aesthetics, any preferences)
- [ ] PCB Train options confirmed (black mask, white legend, LF-HASL, minimum silk size)

A clean ERC/DRC shows the files are self-consistent and manufacturable. It does **not** show that the hardware works: that needs the physical checks above.
