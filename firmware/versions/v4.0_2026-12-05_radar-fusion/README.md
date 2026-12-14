# v4.0: Two-radar fusion

| | |
|---|---|
| Date | 4 to 5 Dec 2026 |
| Status | Superseded |
| Code | `pulse_handheld/pulse_handheld.ino` + `fusion.h` |

**Why this version:** Still people vanished in v3.

## What changed

- `fusion.h`: tracks are kept while the LD2412 has energy in the distance gates at the track's range.
- Per-gate background learned with the LD2450 running (the two 24 GHz radars disturb each other).
- LD2412-only detections (someone at a distance with no position), a device-moving check, a motion-predicting tracker.
- Radar setup commands sent at start (multi-target mode, 0.5 m gates, engineering mode).
- FUSION diagnostic page; `tools/fusion_sim` runs the same `fusion.h` on simulated radar models.
- Display rotation 3 so the picture is upright with the buttons below it in the case (5 Dec).

## Result

In simulation a still person stayed on screen 99 % of the time (21 % in v3). Those numbers come from models, not from the radars.

## What it taught us

The fusion depended on the LD2412's per-gate energies, whose byte positions came from a third-party driver and had not been checked on this module.

## Running it

Open `pulse_handheld/pulse_handheld.ino` in the Arduino IDE (the folder name must match the sketch name, so keep `pulse_handheld/` as it is). Board **ESP32S3 Dev Module**, PSRAM **OPI PSRAM**, flash **16MB**, libraries **Adafruit ILI9341** and **Adafruit GFX Library**. `NOTES_AT_THE_TIME.md`, where present, is the guide written for this version when it was current.

[All firmware versions](../README.md) · [Current firmware](../../README.md)
