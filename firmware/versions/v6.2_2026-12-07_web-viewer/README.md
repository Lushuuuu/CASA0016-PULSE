# v6.2: Live web viewer and CLEAR

| | |
|---|---|
| Date | 7 Dec 2026 |
| Status | Superseded |
| Code | `pulse_handheld/pulse_handheld.ino` |

**Why this version:** PULSE has to be left somewhere to sense, so the user wanted to watch it from a phone, and to restart it after moving to a new spot. The LD2412 was turned back on to hold still people.

## What changed

- Live web viewer: PULSE makes its own Wi-Fi network `PULSE-radar`; http://192.168.4.1 shows the same 3D scene, updated 10 times a second. Nothing is recorded.
- ACTION = CLEAR: wipe the screen, restart the LD2450 and wait 2.5 s for it to settle.
- PAGE cycles VIEW, HELP, TEST.
- LD2412 back on: a still person stays on screen while the LD2412 still senses someone at that distance.

## Result

The demo flow: set down, CLEAR, watch on the device or a phone (`mockups/preview_web.png`, the real page run in a browser against made-up radar data, not real readings).

## What it taught us

Remaining ghosts came from reflections at the edge of the view and behind people.

## Running it

Open `pulse_handheld/pulse_handheld.ino` in the Arduino IDE (the folder name must match the sketch name, so keep `pulse_handheld/` as it is). Board **ESP32S3 Dev Module**, PSRAM **OPI PSRAM**, flash **16MB**, libraries **Adafruit ILI9341** and **Adafruit GFX Library**. `NOTES_AT_THE_TIME.md`, where present, is the guide written for this version when it was current.

[All firmware versions](../README.md) · [Current firmware](../../README.md)
