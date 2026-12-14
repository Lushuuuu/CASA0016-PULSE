# P2.1: pulse_radar_csi v2: one-device mode

| | |
|---|---|
| Date | 28 Nov 2026 |
| Status | Prototype |
| Code | `pulse_radar_csi/pulse_radar_csi.ino` |

**Why this version:** Needing a second board for CSI was impractical for a handheld.

## What changed

- One-device mode (default): PULSE joins the home router and pings it 100 times a second; CSI is measured on the router's replies.
- Beacon mode with `csi_tx` kept as a fallback when no Wi-Fi name is set.

## Result

Worked with a single board, but only while the device was completely still.

## What it taught us

Through-wall *localisation* was researched at this point and rejected: it needs many links (radio tomography, 6 to 8+ nodes), multi-antenna wideband hardware or per-room machine learning. The claims of the RuView project could not be verified (see `docs/references/2026-11-28-ruview-review.md`). Locating people through their phones was also dropped, because it would identify them.

## Running it

Open `pulse_radar_csi/pulse_radar_csi.ino` in the Arduino IDE (the folder name must match the sketch name, so keep `pulse_radar_csi/` as it is). Board **ESP32S3 Dev Module**, PSRAM **OPI PSRAM**, flash **16MB**, libraries **Adafruit ILI9341** and **Adafruit GFX Library**. `NOTES_AT_THE_TIME.md`, where present, is the guide written for this version when it was current.

[All firmware versions](../README.md) · [Current firmware](../../README.md)
