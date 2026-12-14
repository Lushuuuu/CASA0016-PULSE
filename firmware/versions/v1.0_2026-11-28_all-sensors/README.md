# v1.0: Handheld firmware: all sensors in one program

| | |
|---|---|
| Date | 28 Nov 2026 |
| Status | Superseded the same day |
| Code | `pulse_handheld/pulse_handheld.ino` |

**Why this version:** All parts of the device (two radars, Wi-Fi CSI, INA219 power monitor, display, four buttons) needed one program for the carrier PCB v0.2 pin map.

## What changed

- LD2450 position + LD2412 presence/distance + Wi-Fi CSI motion + INA219 current.
- Pages: RADAR, WI-FI, RECORD, STATUS, switched with SELECT.
- Recording of labelled sessions to the ESP32's flash (LittleFS), with download.

## Result

Written and syntax-checked before the PCB arrived.

## What it taught us

The recording feature conflicted with the project's privacy aim; see v1.1.

## Running it

Open `pulse_handheld/pulse_handheld.ino` in the Arduino IDE (the folder name must match the sketch name, so keep `pulse_handheld/` as it is). Board **ESP32S3 Dev Module**, PSRAM **OPI PSRAM**, flash **16MB**, libraries **Adafruit ILI9341** and **Adafruit GFX Library**. `NOTES_AT_THE_TIME.md`, where present, is the guide written for this version when it was current.

[All firmware versions](../README.md) · [Current firmware](../../README.md)
