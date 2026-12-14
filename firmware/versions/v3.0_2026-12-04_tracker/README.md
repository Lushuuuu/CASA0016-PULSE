# v3.0: Target tracker

| | |
|---|---|
| Date | 4 Dec 2026 |
| Status | Superseded |
| Code | `pulse_handheld/pulse_handheld.ino` |

**Why this version:** Flicker and blips in v2.

## What changed

- Tracker: reports matched to tracks by distance, smoothed, shown after 3 reports, kept through 0.7 s drop-outs.
- LD2412 on/off hysteresis; more robust CSI (guard bands, median absolute deviation).
- Buttons as the main control, faster 40 MHz display bus, a serial debug key.
- Fix: the `Track` type is defined before the first function, because the Arduino IDE generates function prototypes at the top of the sketch and the first build failed with `'Track' was not declared`.

## Result

Stable for people who walk.

## What it taught us

A person standing still disappeared: the LD2450 stops reporting still people, and v3 deleted a track 0.7 s after its last report.

## Running it

Open `pulse_handheld/pulse_handheld.ino` in the Arduino IDE (the folder name must match the sketch name, so keep `pulse_handheld/` as it is). Board **ESP32S3 Dev Module**, PSRAM **OPI PSRAM**, flash **16MB**, libraries **Adafruit ILI9341** and **Adafruit GFX Library**. `NOTES_AT_THE_TIME.md`, where present, is the guide written for this version when it was current.

[All firmware versions](../README.md) · [Current firmware](../../README.md)
