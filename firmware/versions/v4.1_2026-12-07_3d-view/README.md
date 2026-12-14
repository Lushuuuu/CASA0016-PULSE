# v4.1: 3D view and screen flip

| | |
|---|---|
| Date | 7 Dec 2026 |
| Status | Superseded |
| Code | `pulse_handheld/pulse_handheld.ino` + `fusion.h` |

**Why this version:** A flat radar plot is hard to read at a glance; the case also needed the picture flipped.

## What changed

- 3D page: people drawn standing on a perspective floor, seen from behind and above.
- Hold PAGE for 1 s to turn the picture 180 degrees.
- Fix: the `P3` struct moved above the first function (same Arduino prototype issue as v3).

## Result

The 3D view became the main screen from here on (`mockups/preview_3d.png`, a layout mock-up drawn with example people, not real readings).

## What it taught us

The radars measure floor position only: the height of the figures is drawn, not measured.

## Running it

Open `pulse_handheld/pulse_handheld.ino` in the Arduino IDE (the folder name must match the sketch name, so keep `pulse_handheld/` as it is). Board **ESP32S3 Dev Module**, PSRAM **OPI PSRAM**, flash **16MB**, libraries **Adafruit ILI9341** and **Adafruit GFX Library**. `NOTES_AT_THE_TIME.md`, where present, is the guide written for this version when it was current.

[All firmware versions](../README.md) · [Current firmware](../../README.md)
