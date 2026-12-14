# v2.0: Radar-style display

| | |
|---|---|
| Date | 4 Dec 2026 |
| Status | Superseded |
| Code | `pulse_handheld/pulse_handheld.ino` |

**Why this version:** The custom PCB arrived and was assembled. The first screen was text-heavy; the brief from the user was a radar-style picture.

## What changed

- Radar page: LD2450 targets as dots, LD2412 detections as arcs at their distance.
- Tap the touch screen to switch pages.
- LD2412 baud-rate search (the module's rate was unknown).
- Wi-Fi: hysteresis and a percentile threshold; hold times on the summary line.

## Result

The radar picture worked on the real hardware.

## What it taught us

Raw targets flickered: one-frame blips and lost frames made people jump or vanish.

## Running it

Open `pulse_handheld/pulse_handheld.ino` in the Arduino IDE (the folder name must match the sketch name, so keep `pulse_handheld/` as it is). Board **ESP32S3 Dev Module**, PSRAM **OPI PSRAM**, flash **16MB**, libraries **Adafruit ILI9341** and **Adafruit GFX Library**. `NOTES_AT_THE_TIME.md`, where present, is the guide written for this version when it was current.

[All firmware versions](../README.md) · [Current firmware](../../README.md)
