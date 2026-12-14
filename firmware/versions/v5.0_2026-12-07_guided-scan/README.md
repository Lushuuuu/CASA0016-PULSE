# v5.0: One screen, clear buttons, strict rule

| | |
|---|---|
| Date | 7 Dec 2026 |
| Status | Withdrawn |
| Code | `pulse_handheld/pulse_handheld.ino` + `fusion.h` |

**Why this version:** User testing: the software was too complicated, the buttons were confusing ("you get lost into them"), the range control did not work, and there were misreads.

## What changed

- A single 3D view plus a HELP page; each button's job is printed on the screen right above it.
- A guided room scan at start-up (learn the empty room).
- A strict rule: a person is drawn only if the LD2450 has followed them for 1 s, the LD2412 has energy at the same distance, they are inside the range, not at the edge of the view and not behind someone.

## Result

On the real device it was worse: people appeared when nobody was there and real people were missed. (`mockups/preview_v5.png` is a layout mock-up drawn with example people, not a real reading.)

## What it taught us

The strict rule relied on the unverified LD2412 gate data, so it rejected real people and the learned background accepted ghosts. Complexity that cannot be tested on the hardware is a liability. This is the turning point of the software story.

## Running it

Open `pulse_handheld/pulse_handheld.ino` in the Arduino IDE (the folder name must match the sketch name, so keep `pulse_handheld/` as it is). Board **ESP32S3 Dev Module**, PSRAM **OPI PSRAM**, flash **16MB**, libraries **Adafruit ILI9341** and **Adafruit GFX Library**. `NOTES_AT_THE_TIME.md`, where present, is the guide written for this version when it was current.

[All firmware versions](../README.md) · [Current firmware](../../README.md)
