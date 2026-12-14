# v6.1: LD2450 only

| | |
|---|---|
| Date | 7 Dec 2026 |
| Status | Superseded |
| Code | `pulse_handheld/pulse_handheld.ino` |

**Why this version:** Some misreads remained; to isolate the cause, the LD2412 was switched off (`USE_LD2412 = false`).

## What changed

- LD2450 only; still people are kept for 1.5 s.

## Result

Clean tracking while the device stood still. Misreads appeared when it was carried, which led to the key finding below.

## What it taught us

Radar finds people by what changes. When PULSE itself moves, the whole room changes, so both radars report ghosts. PULSE must be set down to sense.

## Running it

Open `pulse_handheld/pulse_handheld.ino` in the Arduino IDE (the folder name must match the sketch name, so keep `pulse_handheld/` as it is). Board **ESP32S3 Dev Module**, PSRAM **OPI PSRAM**, flash **16MB**, libraries **Adafruit ILI9341** and **Adafruit GFX Library**. `NOTES_AT_THE_TIME.md`, where present, is the guide written for this version when it was current.

[All firmware versions](../README.md) · [Current firmware](../../README.md)
