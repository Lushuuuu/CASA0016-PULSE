# References

Check the exact title, version, year and URL of each source you actually used before citing it in the report (Harvard style).

## Components and protocols

- Hi-Link Electronic (n.d.) *HLK-LD2450 user manual* and *HLK-LD2450 serial communication protocol*. Available at: https://www.hlktech.net
- Hi-Link Electronic (n.d.) *HLK-LD2412 user manual* and *HLK-LD2412 serial communication protocol*. Available at: https://www.hlktech.net
- Espressif Systems (n.d.) *ESP32-S3-DevKitC-1 user guide v1.1*. Available at: https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html
- Texas Instruments (n.d.) *INA219 zero-drift, bidirectional current/power monitor with I2C interface* (datasheet).
- LCD Wiki (n.d.) *MSP2807 2.8" TFT module size drawing*. Available at: https://www.lcdwiki.com/res/MSP2807/MSP2807_Size.pdf (reference only; the module was measured).

## Software

- Adafruit (n.d.) *Adafruit_ILI9341* and *Adafruit-GFX-Library*. Available at: https://github.com/adafruit
- Espressif Systems (n.d.) *arduino-esp32* (WiFi, WebServer, ESPmDNS). Available at: https://github.com/espressif/arduino-esp32
- Espressif Systems (n.d.) *esp-csi*, `csi_send` example (used for the CSI prototypes P2 to P2.2). Available at: https://github.com/espressif/esp-csi
- ESPHome (n.d.) `ld2450` and `ld2412` components (command codes and frame layouts cross-checked for firmware v4 to v5). Available at: https://esphome.io
- KiCad (2025) *KiCad EDA 9.0*. Available at: https://www.kicad.org
- CadQuery (n.d.) *CadQuery*. Available at: https://cadquery.readthedocs.io

## Design and theory

- Kozakoff, D.J. (2010) *Analysis of Radome-Enclosed Antennas*. 2nd edn. Norwood, MA: Artech House. (Half-wavelength radome wall.)
- Field equipment used as form references for case v6 and v7: hand-held through-wall radars and tripod-mounted ground-surveillance radars.
- Published two-radar presence designs that combine an LD2450 for position with an LD24xx for stillness (cited in firmware v4.0's notes: Apollo R PRO-1, atomic14, SHS-Z2M-Presence; the per-gate "learn the room" idea from CYD-Human-Detector). The code in this repository was written for PULSE.

## Reviewed and not used

- RuView: claims of Wi-Fi-based through-wall pose and localisation. Reviewed on 28 Nov 2026 and not adopted, because the claims could not be verified. See [`references/2026-11-28-ruview-review.md`](references/2026-11-28-ruview-review.md).
