# PULSE handheld firmware v3

One program for the whole device: LD2450 + LD2412 radars, Wi-Fi CSI, INA219, display, buttons. Nothing is saved.

## What the screen means

| Bottom line | Meaning | From |
|---|---|---|
| PERSON IN VIEW / 2 PEOPLE IN VIEW | someone moving or recently moving in front | LD2450 (confirmed tracks) |
| MOVEMENT NEARBY | motion the LD2450 does not see (outside its angle, or behind a thin wall) | LD2412 |
| SOMEONE STILL NEAR | a still person | LD2412 |
| MOVEMENT OUT OF VIEW | Wi-Fi motion while neither radar has seen anyone for 2 s | Wi-Fi CSI |
| ALL QUIET | nothing detected | all |

Dots (LD2450): filled = person (moving), ring with a hole = still, grey ring = static? (has not moved for 30 s, e.g. furniture, fan, reflection) or object? (too fast). Arcs (LD2412): orange = moving, blue = still, at their distance (no direction).

## Reliability measures (v3)

- LD2450 tracker: reports are matched to tracks by distance (not radar slot), smoothed, shown only after 3 reports, kept through 0.7 s dropouts. Simulated on synthetic data (30 s, two people, dropouts, one-frame ghosts): no lost frames, no identity swaps, no ghosts shown.
- LD2412: on after 2 (moving) / 3 (still) frames in a row, off after 0.8 s / 1.5 s; smoothed distance; baud rate found automatically.
- Wi-Fi CSI: 52 real subcarriers only; robust spread (median absolute deviation) over 1 s; threshold 1.5 x the 95th percentile of a 10 s still calibration; 3 checks to switch on, 10 to switch off.
- Summary: "out of view" needs 2 s with no radar detection, then holds 3 s; "in view" holds 1 s.

All thresholds are at the top of the sketch. Wi-Fi sensing needs the device to stay still.

## Setup

1. Install the libraries **Adafruit ILI9341** and **Adafruit GFX Library** (Library Manager).
2. Choose these board settings:
   - Board: **ESP32S3 Dev Module**
   - PSRAM: **OPI PSRAM**
   - Flash size: **16MB**
   - Partition scheme: leave the default. Nothing is stored in flash.
3. Set `WIFI_SSID` / `WIFI_PASS` to your 2.4 GHz home network. Leave them empty to use beacon mode with `csi_tx` on a second board.
4. Upload. Put the device down and keep the room still for 10 seconds while the Wi-Fi calibrates.

## Buttons

| Screen | UP / DOWN | BACK |
|---|---|---|
| RADAR | range 3 m / 6 m | mirror left/right |
| WI-FI | — | recalibrate (room still for 10 s) |
| STATUS | — | restart the LD2450 tracker |

Tapping the screen also changes page. Serial keys: s page, r range, m mirror, c recalibrate, d live debug line.

**SELECT** moves to the next screen.

Without buttons wired, type `c` in the Serial Monitor (115200 baud) to recalibrate the Wi-Fi.

## Nothing is saved

The device only shows what is happening right now:

- No flash storage, no recording and no download page.
- No data lines on the USB serial monitor. It prints only a start-up line and errors.
- The web page and display show live values only.
- The only history is the 30 s Wi-Fi graph, held in memory. It is lost when the power goes off.

## Status

- Not compiled on the real toolchain yet. It passed a syntax check against stand-in headers only.
- First compile and run: Luca.
- LD2412 parsing is based on the LD2410-family frame format and the reseller's 115200 baud. If the STATUS screen says "no data", the presence line falls back to the OUT pin (GPIO8).
