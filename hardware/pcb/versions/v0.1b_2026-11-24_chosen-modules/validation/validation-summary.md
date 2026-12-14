# PULSE carrier v0.1-PRELIM — validation summary (24 Nov 2026, rev. for Kunkune N16R8 + Adafruit 1770)

## Automated checks (KiCad 9.0.3)

| Check | Result | Evidence |
|---|---|---|
| ERC, all severities | **0 errors, 0 warnings** | `erc-report.txt` |
| Netlist vs design table (156 pin assignments, footprint of all 51 parts) | **0 mismatches** | `scripts/kicad_gen/check_netlist.py` on `pulse_carrier.net` |
| DRC, all severities | **0 violations** | `drc-report.txt`, `drc-report.json` |
| Unconnected items | **0** | `drc-report.txt` |
| Schematic ↔ PCB parity | **0 issues** | `drc-report.txt` (`--schematic-parity`) |
| Fab hole rules (script) | Drills 0.6–3.2 mm (range 0.5–6.5), **0 slots, 0 NPTH**, min annular ring 0.25 mm | board query in build log |
| Track widths used | 0.3 (signal), 0.5 (3V3, GND tree), 0.6 mm (power); 39 signal vias | board query |
| Board outline | 110 × 66 mm rounded rectangle, no internal cut-outs | Edge.Cuts |

## Documented exceptions (none suppressed or excluded in DRC)

1. **SW1 tab-to-pin gap of 0.25 mm** (rule `SW1 library footprint internal pad gap` in `pulse_carrier.kicad_dru`). This is the KiCad library land pattern for the C&K OS102011MS2Q, between the switch's own mounting tabs and pins. It is 0.05 mm below the project's 0.3 mm preference and above every candidate fab's minimum (≤ 0.2 mm; Daleba 0.10 mm).
2. **Solid zone connection** on C1.2 and C2.2 (GND) in the current build. The exact pads are listed in the build log, because they depend on the route. KiCad's DRC reported that their thermal reliefs could not get the minimum two spokes into the main pour, so these pads connect solidly instead. They are also joined by GND tracks. Expect slightly more heat needed when soldering these pins.

## Not yet validated (required before fabrication approval)

The full list, with how to check each item, is in `../verification/hardware-verification.md` → *Open items blocking fabrication*. In short:

- [ ] Kunkune ESP32-S3 N16R8: pinout, orientation and row spacing measured on the delivered board (J3 row A or B chosen); module variant, USB-C position, outline
- [ ] Adafruit 1770: SPI-side header order on the delivered revision; IM1–IM3 or JP6; backlight current
- [ ] LD2450 and LD2412 harness pin order and pitch checked against each module and its documentation
- [ ] 1:1 print of `outputs/pulse_carrier_assembly_top.pdf` with the real parts laid on it (footprint fit)
- [ ] Bench test of this exact pin map on the breadboard prototype, including resistive touch on ADC1 with Wi-Fi CSI running
- [ ] Measured currents: each radar, display, ESP32, total USB current
- [ ] Human review of the generated route in KiCad
- [ ] Manufacturer chosen and options confirmed by quote (black mask, white legend, LF-HASL/ENIG, minimum silkscreen)
- [ ] ERC and DRC re-run and clean on the final files, then explicit approval before any order

A clean ERC/DRC shows the files are self-consistent and manufacturable. It does **not** show that the hardware works: that needs the physical checks above.
