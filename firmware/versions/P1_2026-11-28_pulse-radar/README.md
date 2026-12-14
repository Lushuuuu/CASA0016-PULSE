# P1: pulse_radar: first LD2450 picture

| | |
|---|---|
| Date | 28 Nov 2026 |
| Status | Prototype (breadboard) |
| Code | `pulse_radar/pulse_radar.ino` |

**Why this version:** The LD2450 had just sent its first data to the ESP32-S3 on the breadboard (256000 baud), so the next step was to see the targets.

## What changed

- Up to 3 LD2450 targets drawn as a top-down 2D radar on the 2.8" ILI9341 display.
- The same picture in a browser: PULSE opens its own Wi-Fi network (`PULSE-radar`) with a small web page.
- Movement-based labels for each target: `new`, `person`, `still?`, `object?`. These are simple rules on how a point moves, not a person detector.
- One CSV line per target over USB serial, 10 times a second, for logging measurements on the laptop.

## Result

The LD2450 decoding and drawing worked first time. The frame reader written here (`AA FF 03 00 ... 55 CC`, sign in the top bit) is the one the final firmware still uses.

## What it taught us

The LD2450 ignores things that do not move, including a person standing still. This limit shaped every version after it.

## Running it

Open `pulse_radar/pulse_radar.ino` in the Arduino IDE (the folder name must match the sketch name, so keep `pulse_radar/` as it is). Board **ESP32S3 Dev Module**, PSRAM **OPI PSRAM**, flash **16MB**, libraries **Adafruit ILI9341** and **Adafruit GFX Library**. `NOTES_AT_THE_TIME.md`, where present, is the guide written for this version when it was current.

[All firmware versions](../README.md) · [Current firmware](../../README.md)
