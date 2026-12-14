# P2: pulse_radar_csi: radar + Wi-Fi CSI (beacon mode)

| | |
|---|---|
| Date | 28 Nov 2026 |
| Status | Prototype (two boards) |
| Code | `pulse_radar_csi/pulse_radar_csi.ino` + `csi_tx/csi_tx.ino` |

**Why this version:** The idea was to sense movement beyond the radar's line of sight using Wi-Fi channel state information (CSI).

## What changed

- `csi_tx.ino` runs on the spare ESP32 and broadcasts 100 ESP-NOW packets a second on channel 6, following Espressif's esp-csi `csi_send` example.
- `pulse_radar_csi.ino` measures the CSI of those packets, calibrates on a still room for 10 s, and flags motion when the channel changes.
- Radar targets and the Wi-Fi motion level on the display, in the browser and as serial CSV.

## Result

CSI reacted to people moving between the two boards, but it needs a second board and gives motion only: no position, no count.

## What it taught us

One Wi-Fi link can say *something moved*, not *where*.

## Running it

Open `pulse_radar_csi/pulse_radar_csi.ino` in the Arduino IDE (the folder name must match the sketch name, so keep `pulse_radar_csi/` as it is). Board **ESP32S3 Dev Module**, PSRAM **OPI PSRAM**, flash **16MB**, libraries **Adafruit ILI9341** and **Adafruit GFX Library**. `NOTES_AT_THE_TIME.md`, where present, is the guide written for this version when it was current.

[All firmware versions](../README.md) · [Current firmware](../../README.md)
