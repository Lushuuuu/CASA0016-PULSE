# v6.3: Ghost rules and test log (current)

| | |
|---|---|
| Date | 13 Dec 2026 |
| Status | **Current release**: identical to `firmware/pulse_handheld/` |
| Code | `pulse_handheld/pulse_handheld.ino` |

**Why this version:** Ghosts seen in v6.2, and the evaluation needed numbers.

## What changed

- Edge-of-view rule: points beyond 57 degrees off-axis are not drawn (`EDGE_DEG`).
- Behind-someone rule: a point within 10 degrees of a shown person and at least 0.5 m further away is treated as a reflection (`BEHIND_DEG`, `BEHIND_MM`).
- `L` over serial: one CSV line per second (people drawn, raw points, LD2412 state, positions) for test sessions; `tools/test_analysis` turns runs into accuracy figures.

## Result

Used for the final demonstration.

## What it taught us

A person really standing behind another person is also hidden. This is deliberate: otherwise it shows as a ghost.

## Running it

Open `pulse_handheld/pulse_handheld.ino` in the Arduino IDE (the folder name must match the sketch name, so keep `pulse_handheld/` as it is). Board **ESP32S3 Dev Module**, PSRAM **OPI PSRAM**, flash **16MB**, libraries **Adafruit ILI9341** and **Adafruit GFX Library**. `NOTES_AT_THE_TIME.md`, where present, is the guide written for this version when it was current.

[All firmware versions](../README.md) · [Current firmware](../../README.md)
