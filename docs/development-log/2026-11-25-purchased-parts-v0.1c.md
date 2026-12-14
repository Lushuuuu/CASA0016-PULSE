# 2026-11-25 — v0.1c: redesigned around the purchased parts, spaced for hand soldering

## Parts actually bought
- Diymore ESP32-S3-DevKitC-1 N16R8 (2 pcs, soldered pins). A DevKitC-1 copy with two USB-C ports.
- Hailege 2.8" ILI9341 SPI TFT with touch. The common red module: XPT2046 touch, SD socket, 14-pin + 4-pin SD headers.
- HLK-LD2450 (Qeunrtiy), supplied with a 4-wire lead (Dupont ends) and a USB-TTL adapter.
- Hi-Link LD2412 (selectrouk), with 2.54 mm pins fitted.

## Changes
- Display interface back to J6 (1×14) + J7 (1×4 SD), matching the red module. Touch uses XPT2046 T_CS = GPIO47 and T_IRQ = GPIO39; SD_CS = GPIO21. JP6 (display SDO → MISO) is now **open by default**. JP5 is back to a 3-way backlight select (3V3 or GPIO40).
- GPIO1/2 freed (no analog touch needed) and brought out on J8 as spares. I2C stays on GPIO41/42.
- Radar connectors J4/J5 changed from JST-XH to **2.54 mm male pin headers**, so the supplied leads and Dupont wires plug straight in with no crimping. J3 (INA219 shunt) is a 2.54 mm header too.
- Board enlarged from 110 × 66 to **120 × 80 mm**, and parts re-placed with **≥ 1.5 mm between all part outlines**. A new `check_spacing.py` enforces this in `build.sh`.
- Gem Circuits standard-spec fixes: 0.1 mm solder-mask clearance (was 0); silkscreen strokes ≥ 0.15 mm (library outlines were 0.12 mm). Ground-pour clearance to pads raised to 0.5 mm.
- ESP32 antenna keep-out now runs from the antenna end to the bottom board edge (no copper on either layer).
- Results: ERC 0/0; netlist matches the design table on all 157 pins; DRC 0 violations, 0 unconnected, 0 parity issues; 31 signal vias.

## New verification item
- With USB connected, measure the ESP32 board's 5 V pin. It must output about 5 V, because the radars and display are fed from it.

Still **PRELIMINARY**; nothing ordered.
