# 2026-11-24 — Carrier PCB v0.1-PRELIM

## Done
- Set up the KiCad 9.0.3 toolchain (`kicad-cli` and the `pcbnew` Python API).
- Researched module documentation. Results are in `hardware/verification/hardware-verification.md`; contradictions are flagged rather than resolved by guessing.
- Generated a project library: an ESP32-S3-DevKitC-1 symbol and a dual-row socket footprint that absorbs the unverified 22.86 / 25.40 mm row spacing.
- Built the schematic (one A3 sheet, functional blocks). ERC: 0 errors, 0 warnings. The netlist matches the design table on all 157 pins.
- PCB layout iterations:
  1. **Layout A**, DevKit with antenna up. The J1 signals had to cross the doubled J3 socket wall, and the standard 1.7 mm pads left 0.84 mm gaps, too narrow for a 0.3/0.3 mm track. This led to oval 2.0 × 1.5 mm pads. Routing then converged only with 1–3 failed nets and messy topology.
  2. **Layout B**, DevKit rotated 180°: USB at the top edge, antenna overhanging the bottom edge under a keep-out. Each GPIO group now sits beside its peripheral, and all nets routed on the first pass.
- Running the downloaded Freerouting autorouter was blocked by this environment's permission checks. I wrote a small scripted A* router instead (`scripts/kicad_gen/router.py`) and let KiCad's DRC judge its output.
- Final DRC: 0 violations, 0 unconnected, 0 parity issues. Two documented exceptions are listed in `hardware/validation/validation-summary.md`.
- Exported the schematic PDF, assembly and copper drawings, BOM, 3D renders and **preliminary** Gerbers (review only).

## Next
- Measure the DevKit row spacing; confirm the display model and the LD2450 connector.
- Print the board 1:1 and check part fit.
- Bench-test the exact pin map on the breadboard prototype.
- Review the route in KiCad, then confirm PCB Train options and approve as v1.0.
