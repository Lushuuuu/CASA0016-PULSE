# P2.2: pulse_radar_csi: team mode

| | |
|---|---|
| Date | 28 Nov 2026 |
| Status | Prototype |
| Code | `pulse_radar_csi/pulse_radar_csi.ino` + `csi_tx/csi_tx.ino` |

**Why this version:** The two sensors needed to tell one story on screen.

## What changed

- A combined summary line: *in view* (radar), *out of view* (Wi-Fi motion with no radar target) or *quiet*.
- A 30-second Wi-Fi motion graph.

## Result

This logic moved into the handheld firmware the same day (v1.0).

## What it taught us

A single summary line is easier to read than two raw sensor views.

## Running it

Open `pulse_radar_csi/pulse_radar_csi.ino` in the Arduino IDE (the folder name must match the sketch name, so keep `pulse_radar_csi/` as it is). Board **ESP32S3 Dev Module**, PSRAM **OPI PSRAM**, flash **16MB**, libraries **Adafruit ILI9341** and **Adafruit GFX Library**. `NOTES_AT_THE_TIME.md`, where present, is the guide written for this version when it was current.

[All firmware versions](../README.md) · [Current firmware](../../README.md)
