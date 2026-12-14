# v1.1: Nothing is saved

| | |
|---|---|
| Date | 28 Nov 2026 |
| Status | Superseded |
| Code | `pulse_handheld/pulse_handheld.ino` |

**Why this version:** Design decision: the device must not store anything about the people it senses.

## What changed

- Removed the flash log, the RECORD page, the download and all serial data lines.
- Everything is shown live and then forgotten. Every later version keeps this rule.

## Result

Privacy by design: there is nothing on the device to leak or delete.

## What it taught us

Evaluation data is now recorded only on demand, on the laptop, in a test session with consenting people (v6.3 `L` key).

## Running it

Open `pulse_handheld/pulse_handheld.ino` in the Arduino IDE (the folder name must match the sketch name, so keep `pulse_handheld/` as it is). Board **ESP32S3 Dev Module**, PSRAM **OPI PSRAM**, flash **16MB**, libraries **Adafruit ILI9341** and **Adafruit GFX Library**. `NOTES_AT_THE_TIME.md`, where present, is the guide written for this version when it was current.

[All firmware versions](../README.md) · [Current firmware](../../README.md)
