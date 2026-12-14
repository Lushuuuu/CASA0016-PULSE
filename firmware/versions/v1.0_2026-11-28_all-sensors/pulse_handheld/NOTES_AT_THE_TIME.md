# PULSE handheld firmware v1

One program for the whole device. It replaces `pulse_radar`, `pulse_radar_csi` and the test sketches for normal use. The older sketches are kept for fault-finding.

## What each sensor does

| Sensor | Gives | Limits |
|---|---|---|
| HLK-LD2450 | x/y position and speed of up to 3 moving targets, in front of the device | Line of sight only. Loses people who stay still. |
| HLK-LD2412 | presence (moving / still) and distance, including people sitting still | One distance, no left/right position. Protocol not yet checked on the real module. |
| Wi-Fi CSI (home router) | "something moved" anywhere the router-to-device signal passes, including behind walls | Motion only: no position, no count. The device must stay still. |
| INA219 | current taken by the radars and display | — |

The RADAR screen combines these into one line:
- **Person in view**: the LD2450 sees a target that moves like a person.
- **Someone still nearby**: the LD2412 reports a still target and the LD2450 sees nothing.
- **MOVEMENT OUT OF VIEW**: neither radar sees anyone, but Wi-Fi shows motion.
- **All quiet**: none of the sensors detect anything.

## Setup

1. Install the libraries **Adafruit ILI9341** and **Adafruit GFX Library** (Library Manager).
2. Choose these board settings:
   - Board: **ESP32S3 Dev Module**
   - PSRAM: **OPI PSRAM**
   - Flash size: **16MB**
   - Partition scheme: **Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS)**. LittleFS uses the "spiffs" partition. FATFS schemes have no such partition. The STATUS screen shows "Flash log: OK" if storage mounted.
3. Set `WIFI_SSID` / `WIFI_PASS` to your 2.4 GHz home network. Leave them empty to use beacon mode with `csi_tx` on a second board.
4. Upload. Put the device down and keep the room still for 10 seconds while the Wi-Fi calibrates.

## Buttons

| Screen | UP / DOWN | BACK |
|---|---|---|
| RADAR | range 3 m / 6 m | mirror left/right |
| WI-FI | — | recalibrate |
| RECORD | choose label | start / stop recording |
| STATUS | — | — |

**SELECT** moves to the next screen.

Without buttons wired, use the Serial Monitor at 115200 baud:
- `c` recalibrates the Wi-Fi.
- `r` starts or stops recording.

## Recording experiments

1. Choose a condition label, for example *walk behind wall*.
2. Press BACK to start recording, and press it again to stop.
3. Download the file from `http://<address>/log`. The address is on the STATUS screen.
4. Clear the file at `/clear`.

Each line in the file has a type, the time in ms and the label:

| Type | Contents |
|---|---|
| `R` | LD2450 target, x/y position and speed |
| `P` | LD2412 presence |
| `C` | Wi-Fi motion and threshold |
| `I` | current |
| `M` | marks the start of a recording |

Save downloaded files in `testing/data/` with the date, unedited.

Record only people who have agreed to take part.

## Status

- Not compiled on the real toolchain yet. It passed a syntax check against stand-in headers only.
- First compile and run: Luca.
- LD2412 parsing is based on the LD2410-family frame format and the reseller's 115200 baud. If the STATUS screen says "no data", the presence line falls back to the OUT pin (GPIO8).
