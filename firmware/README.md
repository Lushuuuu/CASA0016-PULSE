# PULSE firmware

The current firmware is **v6.3**, in [`pulse_handheld/`](pulse_handheld/): one Arduino sketch, about 750 lines, with no extra files. Every earlier version is kept in [`versions/`](versions/README.md).

## Install

1. **Arduino IDE 2** with the **esp32 by Espressif** board package (developed with 4.0.0).
2. Libraries (Library Manager): **Adafruit ILI9341** and **Adafruit GFX Library**.
3. Board settings:

| Setting | Value |
|---|---|
| Board | ESP32S3 Dev Module |
| PSRAM | OPI PSRAM |
| Flash size | 16MB |
| Partition scheme | default (nothing is stored in flash) |

4. Open `pulse_handheld/pulse_handheld.ino` and upload over the ESP32's USB-C port.
5. **Only once, if the radars ever ran firmware v4 or v5:** open the Serial Monitor (115200) and type `Z` twice. This resets both radars to factory settings, undoing settings those versions stored inside them.

## Using it

PULSE senses only while it is still. Set it down (on its grips or on the stand), press **CLEAR**, step back, and watch.

| Button | Board label | What it does |
|---|---|---|
| **FAR** | UP | Show people up to 5 m |
| **NEAR** | DOWN | Show people up to 2.5 m. The fewest stray points, so best for a demonstration |
| **PAGE** | SELECT | Next page: VIEW → HELP → TEST → VIEW |
| **ACTION** | BACK | **CLEAR**: after moving PULSE. Wipes the screen, restarts the LD2450 and draws nothing for 2.5 s while it settles |

The screen always shows each button's job right above the button.

| Page | Shows |
|---|---|
| VIEW | The 3D floor, with a figure per person, its distance, and the label *still* when they stand still |
| HELP | What the picture means, what each button does, and how to join the web viewer |
| TEST | Each radar's raw output, before any rule is applied |

### Live web viewer

PULSE runs its own Wi-Fi network. On a phone or laptop:

1. Join **`PULSE-radar`**, password **`pulse1234`**.
2. Open **http://192.168.4.1** (or http://pulse.local).

The page draws the same 3D scene, updated 10 times a second, with an option to show the raw radar points. It is live only: nothing is recorded. To use your own Wi-Fi network instead, set `WIFI_SSID` and `WIFI_PASS` (2.4 GHz) at the top of the sketch; the address then appears on the HELP page.

### Serial Monitor (115200 baud)

| Key | Action |
|---|---|
| `d` | Print what both radars report, once a second (on/off) |
| `L` | Test log: one CSV line per second (time, people drawn, raw points, LD2412 state and distances, range, positions). Used with `tools/test_analysis` |
| `1` / `3` | LD2450 single-target / multi-target mode |
| `Z` `Z` | Reset both radars to factory settings |
| `f` | Turn the picture 180° (until restart) |

These lines are printed, never saved on the device.

## How the picture is made

Every 100 ms the LD2450 reports up to three targets as x, y on the floor. Each target slot becomes a *person* once these rules are met:

1. **Seen 3 frames in a row** (`SHOW_FRAMES`), so one-frame blips never appear.
2. **Inside the chosen range** and **not more than 57° to the side** (`EDGE_DEG`), where the LD2450 is noisiest.
3. **Not a reflection of someone else**: a point within 10° of a person and at least 0.5 m behind them is hidden (`BEHIND_DEG`, `BEHIND_MM`).
4. **The LD2412 agrees someone is there**: if it has said "nobody" for 3 s, LD2450 points are hidden (`LD2412_CAN_HIDE`, `NOBODY_MS`).

A person disappears 0.5 s after the last report, or 1.5 s if they were standing almost still. If the LD2450 stops reporting a still person but the LD2412 still senses someone within 0.9 m of that distance, the person is held and marked *still*.

The radars measure position on the floor only. The height of the figures is drawn, not measured.

## Settings

All settings are at the top of the sketch, each with a comment.

| Setting | Default | Change it when |
|---|---|---|
| `RANGE_FAR_MM` / `RANGE_NEAR_MM` | 5000 / 2500 | You want other ranges |
| `USE_LD2412` | true | You want the LD2450 alone |
| `LD2412_CAN_HIDE` | true | The LD2412 hides real people in your room |
| `SCREEN_UPSIDE_DOWN` | false | The picture is upside down |
| `MIRROR_LEFT_RIGHT` | false | People appear on the wrong side |
| `KEY_X` | 31, 95, 159, 223 | The on-screen labels do not sit over the buttons |
| `WIFI_SSID` / `WIFI_PASS` | empty | You want PULSE on your own Wi-Fi network instead of its own |
| `TFT_SPI_HZ` | 40 MHz | The screen shows noise (try 20 MHz) |

## Pins (carrier PCB v0.2)

| Part | Pins |
|---|---|
| LD2450 | radar TX → GPIO16, radar RX ← GPIO15, 256000 baud |
| LD2412 | radar TX → GPIO18, radar RX ← GPIO17, baud rate found automatically |
| ILI9341 | CS 10, DC 9, RST 14, MOSI 11, SCK 12, MISO 13; touch CS 47 held high |
| Buttons | GPIO 4, 5, 6, 7, active low |
| INA219 | I2C SDA 41, SCL 42 (not read by v6.3) |

## Radar protocols used

- **LD2450** data frame `AA FF 03 00` … `55 CC`: three targets of x, y, speed and resolution; the top bit of each value is the sign (set = positive).
- **Commands** to both radars: `FD FC FB FA`, length, command word, value, `04 03 02 01`. Used here: enable configuration `0xFF`, end configuration `0xFE`, restart `0xA3`, factory reset `0xA2`, LD2450 single-target `0x80` and multi-target `0x90`.
- **LD2412** basic frame `F4 F3 F2 F1` … `F8 F7 F6 F5`: target state, moving distance and still distance in cm.

## Tests

The bench sketches in [`tests/`](tests/) each check one part on its own: `ld2450_test` (raw LD2450 frames), `ld2450_radar_web` (LD2450 in a browser), `both_radars_screen` (both radars on the screen, with the LD2412 baud search), `ld2412_ina219_screen` (LD2412 and power readings). Their final versions are kept; `ld2412_ina219_screen` was revised once on 4 Dec to a radar-style display, whose planned layout is in [`tests/ld2412_ina219_screen/mockups/`](tests/ld2412_ina219_screen/mockups/) (a layout mock-up drawn with example numbers, not a reading).

## Next

**v6.4:** show the INA219 measurement (bus voltage, current, power) in the web viewer and on the HELP page.
