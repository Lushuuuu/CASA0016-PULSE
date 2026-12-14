# 2026-11-24 — Hardware selection update (Kunkune ESP32-S3 N16R8, Adafruit 1770, UK fab shortlist)

## Decisions received
- Manufacturer is not restricted to PCB Train Express. The shortlist is Daleba, Wrekin and GSPK. The board keeps solder mask and silkscreen: black mask, white legend, LF-HASL or ENIG.
- MCU: Kunkune ESP32-S3 N16R8 44-pin board with soldered pins (third-party). The footprint follows the Espressif DevKitC-1 reference and must be physically verified.
- Display: Adafruit 1770 (ILI9341, raw 4-wire resistive touch, microSD).

## Changes
- **J6** replaced by a 1×20 header matching the 1770's SPI-side header 1:1. The order comes from Adafruit's own Eagle PCB file. J7 (separate microSD header) was removed.
- **Touch** needs two analog pins. Y+ and X− go to GPIO1/GPIO2 (ADC1, which works while Wi-Fi CSI is running); ADC2 is unusable with Wi-Fi. X+ and Y− go to GPIO39/GPIO47.
- **I2C** moved from GPIO1/2 to GPIO41/42. The expansion header J8 is now 4-pin I2C only. All 23 safe GPIOs are now in use.
- **JP5** is now Lite → GPIO40 (the 1770 pulls Lite high by default). **JP6** now ties IM1–IM3 to the module's 3Vo to force SPI mode; the old MISO-isolation function is no longer needed.
- The design rules were renamed as a general UK-fab baseline; the values are unchanged (0.3/0.3 mm, drill ≥ 0.6 mm).
- Fixed a crash in the clean-up script: pcbnew's footprint iterator is invalid after removing a via, so pad changes now run before removals, and connectivity is rebuilt before the zone refill.
- Rebuilt: ERC 0/0. The netlist matches the design table on all 156 pins. DRC: 0 violations, 0 unconnected, 0 parity issues.

## Still open
See `hardware/verification/hardware-verification.md`, *Open items blocking fabrication* (16 items, 6 critical). The project remains **PRELIMINARY** and no order is to be placed without explicit approval.
