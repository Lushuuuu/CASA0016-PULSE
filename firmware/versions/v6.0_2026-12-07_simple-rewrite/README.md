# v6.0: Simple rewrite

| | |
|---|---|
| Date | 7 Dec 2026 |
| Status | Superseded |
| Code | `pulse_handheld/pulse_handheld.ino` |

**Why this version:** v5 failed on the hardware. The decision was to go back to what had been proven to work and remove everything else, including Wi-Fi CSI.

## What changed

- The LD2450 is read with the same code as the first test sketch, which had worked perfectly, and drawn almost directly (3 frames to appear, 0.5 s to disappear).
- The LD2412's own built-in decision only (nobody / moving / still + distance), no gate energies.
- Removed: Wi-Fi CSI, the web page, the INA219 page, `fusion.h`, all radar settings at start-up.
- TEST page with each radar's raw output; `Z Z` over serial resets both radars to factory settings, undoing what v4/v5 had written into them.

## Result

Clearly better than v5 on the device.

## What it taught us

Small, testable rules beat clever ones that cannot be checked.

## Running it

Open `pulse_handheld/pulse_handheld.ino` in the Arduino IDE (the folder name must match the sketch name, so keep `pulse_handheld/` as it is). Board **ESP32S3 Dev Module**, PSRAM **OPI PSRAM**, flash **16MB**, libraries **Adafruit ILI9341** and **Adafruit GFX Library**. `NOTES_AT_THE_TIME.md`, where present, is the guide written for this version when it was current.

[All firmware versions](../README.md) · [Current firmware](../../README.md)
