# PULSE carrier PCB — KiCad project (v0.2-PRELIM, plug-in)

> **Status: PRELIMINARY. Not approved for fabrication.** v0.2 replaces the cabled v0.1c (kept in Git as tag `v0.1c`): **every module now plugs straight into the board, no cables.** The schematic and layout pass ERC and DRC. The LD2412 socket is built from the seller's dimension drawing and still has to be checked against the real module, and other items are still open (see `../verification/hardware-verification.md`).

| | |
|---|---|
| KiCad version | 9.0 (generated and checked with 9.0.3). Opens in KiCad 9 or newer |
| Board | 120 × 80 mm, 2 layers, FR-4 1.6 mm, 1 oz Cu, black mask, white legend **on both sides**, R = 3 mm corners, 4 × M3 enclosure holes + 4 × 3.5 mm display holes |
| Parts | 39 footprints, all through-hole, parts on **both faces**; ≥ 1.5 mm between part outlines on each face and ≥ 1.0 mm between pads of different parts |
| Results | ERC: 0 errors, 0 warnings. DRC: 0 violations, 0 unconnected, 0 schematic-parity issues |

## 1. Opening the project

Open `pulse_carrier/pulse_carrier.kicad_pro` in KiCad. The project library (`PULSE`) is referenced with a project-relative path (`${KIPRJMOD}/../../libraries/…`), so the project works on any computer with a standard KiCad 9 install. Press **B** then use *View → Flip board view* to look at the back.

| File | What it is |
|---|---|
| `pulse_carrier.kicad_sch` | Editable schematic (single A3 sheet, functional blocks) |
| `pulse_carrier.kicad_pcb` | Editable, fully routed layout with GND pours on both layers |
| `pulse_carrier.kicad_pro` / `.kicad_dru` | Net classes (Default 0.3, 3V3 0.5, Power 0.6 mm) and the conservative fab rules |
| `../libraries/PULSE.pretty/` | DevKit (25.4 mm rows), Hailege display, LD2450 and INA219 socket footprints, built from **measurements of the delivered parts** |
| `outputs/` | Schematic PDF, assembly drawings (front, back), copper drawing, **1:1 fit-check print** |

## 2. What goes where

```
FRONT (faces you)                            BACK (faces the scene)
 ┌───────────────────────────────────┐        ┌───────────────────────────────────┐
 │ C8 C9   ┌─ 2.8" display ───────┐  │        │ ESP32 DevKit   INA219   LD2450    │  (back view)
 │ JP5 JP6 │ on 1x14 socket +     │  │        │ (USB at top)   (1x6)    (2x4)     │
 │ R5 R6   │ 4 spacers            │  │        │                C1 JP1   C6 C7     │
 │         └──────────────────────┘  │        │                PULSE    LD2412    │
 │ J8 TP1-4    UP DOWN SEL BACK  [ant]│        │ [ant]          LD2412 (1x3+1x4) C5 │
 └───────────────────────────────────┘        └───────────────────────────────────┘
```

```
USB-C ──► ESP32-S3-DevKitC-1 ── 5V pin ─► +5V ──► INA219 Vin+ → shunt → Vin− ─► +5V_MEAS ─┬─► LD2450 (5V)
             │                           (JP1 bypass, only without INA219)                 ├─► LD2412 (5V)
             │ 3V3 pin ─► +3V3 (INA219 Vcc, pull-ups, buttons, backlight via JP5, J8)       └─► display VCC
             ├─ UART1 GPIO17/18 + GPIO8 ─► LD2412 (TX/RX/OUT)
             ├─ UART2 GPIO15/16 ─────────► LD2450 (TX/RX) via its 2x4 header
             ├─ FSPI GPIO9–14, 39, 47 ───► ILI9341 display + XPT2046 touch (shared SPI)
             ├─ I2C GPIO41/42 ───────────► INA219, J8 expansion (+ GPIO1/2 spare)
             └─ GPIO4–7 ─────────────────► 4 buttons (RC debounced)
```

This is a **carrier** board, not a custom MCU board: every active module plugs into a socket, so each can be removed, inspected and measured on its own.

## 3. Key engineering decisions (and how to defend them)

1. **Plug-in, no cables (v0.2).** Display, ESP32, LD2450 and INA219 plug into 2.54 mm female sockets. Each footprint was built from the **delivered part**: the display's 76 × 44 mm hole pattern and pin-1 offset, the LD2450's 2×4 header position, the INA219's pin order and the DevKit's measured 25.4 mm row spacing (`testing/data/2026-11-27_*.csv`). The LD2450 header's 5V, GND, RX and TX were proven, by continuity, to be the same signals as its normal socket.
2. **Two faces, one job each.** The display and buttons face the user. The radars face away, like a motion tracker, so the user's body is behind the antennas rather than in front of them. The ESP32 and INA219 also sit on the back, keeping the front clear under the display.
3. **The display sits about 11 mm above the board** (8.5 mm socket + 2.5 mm header plastic). Nothing is placed on the front under it; only flat solder joints of back-side parts are there. The 10 mm spacers (plus a washer) rest under its corners so the touchscreen does not flex the header. The holes are 3.5 mm, slightly oversized, so a ruler error of about 0.3 mm still lets an M3 screw through. The 14-pin socket sets the display's position.
4. **Radar orientation.** Both radars plug in **chip side down, antenna side out**. The LD2412 is held at both ends (1×3 and 1×4 sockets), and its 3V3 and G pins are not connected, so it can only be powered from 5 V. The LD2450's long side is horizontal (its azimuth axis) when the device is held landscape. Its BLE antenna stays off, and Bluetooth is disabled in firmware during CSI runs.
5. **ESP32 DevKit on the back, rotated 180°, single row at 25.4 mm.** USB-C comes out of the top edge. The unused 22.86 mm row from v0.1c is gone, so there is no wrong row to solder into. The antenna end points down over a **copper-free keep-out** on both layers that runs to the bottom edge, outside the display's shadow.
6. **Measurement-first power.** +5V comes from the DevKit 5V pin (USB powered; IN-OUT jumper bridged; 4.83 V measured). The INA219 sits high-side between `+5V` and `+5V_MEAS` and logs the radar and display load. The per-module ammeter links of v0.1c are gone: because every module now unplugs, the current of each module is measured by plugging in one at a time. **JP1** shorts the INA219's shunt and must be fitted **only** when the INA219 is unplugged.
7. **Decoupling at each load.** The LD2450 and the display get 22 µF + 100 nF each; the LD2412 gets 100 nF at its 5 V pin and shares the LD2450's 22 µF about 10 mm away (no room for a second electrolytic that does not sit over another part's pins). The main rail gets 47 µF + 100 nF. Total bulk on the USB rail is about 91 µF, above the USB 2.0 inrush guideline of 10 µF: a known deviation, acceptable for a bench prototype.
8. **No external power input.** The v0.1c battery input (J1, SW1, D1) is removed: the board runs from USB only. Never feed 5 V into the board while USB is connected.
9. **Logic levels need no shifting:** the LD2412/LD2450 UARTs are 3.3 V, and the red ILI9341 module uses 3.3 V logic (its VCC takes 5 V through its own regulator; leave the module's J1 pads open).
10. **Display bus.** The display and the XPT2046 touch controller share FSPI on the IO_MUX pins: GPIO10 CS, 11 MOSI, 12 SCK, 13 MISO, plus GPIO9 DC and GPIO14 RST; touch CS on GPIO47 and IRQ on GPIO39. **JP6** (display SDO → MISO) stays **open** by default because these modules' ILI9341 often does not release MISO. The display's microSD is not connected in v0.2: its pads are unpopulated on the delivered module, and data is logged over USB.
11. **UART pins.** LD2412: UART1 default pins (GPIO17 TX, GPIO18 RX) plus OUT on GPIO8. LD2450: UART2 via the GPIO matrix on GPIO15/16 at 256000 baud.
12. **I2C** on GPIO41/42 with 4.7 kΩ pull-ups. The INA219's A0 pads appear bridged (address 0x41?), so firmware scans the bus. GPIO1/GPIO2 (ADC1, usable with Wi-Fi on) are brought out on J8.
13. **Avoided pins.** Strapping pins (GPIO0/3/45/46), native USB (19/20), the UART0 console (43/44), octal PSRAM (35–37) and both possible RGB-LED pins (38/48).
14. **Buttons:** active-low, 10 kΩ pull-up + 100 nF (τ ≈ 1 ms) hardware debounce.
15. **Backlight jumper JP5:** 1–2 (square pad = 1) gives an always-on backlight (default). 2–3 hands the LED pin to GPIO40 for PWM, once its current has been measured.
16. **Hand soldering.** All parts are through-hole with large oval pads. There is ≥ 1.5 mm between part outlines on each face, and a cross-face check keeps pads of different parts ≥ 1.0 mm apart, so a back-side socket can never land on a front-side pin. A third check stops any pin tail from poking up under the body of a low part (capacitor, resistor, jumper) on the other face. Both checks run on every build (`check_spacing.py`).
17. **Manufacturing.** A standard 2-layer board, black mask, white legend on both sides. Rules: 0.3/0.3 mm, drills 0.6–3.5 mm, solder-mask clearance 0.1 mm, silkscreen ≥ 0.8 mm high with 0.15 mm strokes.

## 4. ESP32-S3-DevKitC-1 pin map (generated from `scripts/kicad_gen/design.py`)

| DevKit pin | Header | Signal (ESP32-S3) | Net | Use / reason unused |
|---|---|---|---|---|
| 1 | J1.1 | 3V3 | `+3V3` |  |
| 2 | J1.2 | 3V3 | `+3V3` |  |
| 3 | J1.3 | RST | — | EN: reset button on DevKit |
| 4 | J1.4 | GPIO4 | `BTN_UP` |  |
| 5 | J1.5 | GPIO5 | `BTN_DOWN` |  |
| 6 | J1.6 | GPIO6 | `BTN_SELECT` |  |
| 7 | J1.7 | GPIO7 | `BTN_BACK` |  |
| 8 | J1.8 | GPIO15 | `ESP_TX_LD2450` |  |
| 9 | J1.9 | GPIO16 | `ESP_RX_LD2450` |  |
| 10 | J1.10 | GPIO17 | `ESP_TX_LD2412` |  |
| 11 | J1.11 | GPIO18 | `ESP_RX_LD2412` |  |
| 12 | J1.12 | GPIO8 | `LD2412_OUT` |  |
| 13 | J1.13 | GPIO3 | — | strapping pin (JTAG source) |
| 14 | J1.14 | GPIO46 | — | strapping pin (ROM log / boot) |
| 15 | J1.15 | GPIO9 | `TFT_DC` |  |
| 16 | J1.16 | GPIO10 | `TFT_CS` |  |
| 17 | J1.17 | GPIO11 | `SPI_MOSI` |  |
| 18 | J1.18 | GPIO12 | `SPI_SCK` |  |
| 19 | J1.19 | GPIO13 | `SPI_MISO` |  |
| 20 | J1.20 | GPIO14 | `TFT_RST` |  |
| 21 | J1.21 | 5V | `+5V` |  |
| 22 | J1.22 | GND | `GND` |  |
| 23 | J3.1 | GND | `GND` |  |
| 24 | J3.2 | GPIO43/TX | — | UART0 console via USB-UART bridge |
| 25 | J3.3 | GPIO44/RX | — | UART0 console via USB-UART bridge |
| 26 | J3.4 | GPIO1 | `EXP_IO1` | spare on J8 (ADC1_CH0, usable with Wi-Fi on) |
| 27 | J3.5 | GPIO2 | `EXP_IO2` | spare on J8 (ADC1_CH1) |
| 28 | J3.6 | GPIO42 | `I2C_SCL` |  |
| 29 | J3.7 | GPIO41 | `I2C_SDA` |  |
| 30 | J3.8 | GPIO40 | `TFT_BL_PWM` | via JP5 to display LED pin |
| 31 | J3.9 | GPIO39 | `TOUCH_IRQ` | XPT2046 T_IRQ |
| 32 | J3.10 | GPIO38 | — | RGB LED on DevKitC-1 v1.1 |
| 33 | J3.11 | GPIO37 | — | octal PSRAM (N8R8) - unusable |
| 34 | J3.12 | GPIO36 | — | octal PSRAM (N8R8) - unusable |
| 35 | J3.13 | GPIO35 | — | octal PSRAM (N8R8) - unusable |
| 36 | J3.14 | GPIO0 | — | BOOT strapping pin / BOOT button |
| 37 | J3.15 | GPIO45 | — | strapping pin (VDD_SPI) |
| 38 | J3.16 | GPIO48 | — | RGB LED on DevKitC-1 v1.0 |
| 39 | J3.17 | GPIO47 | `TOUCH_CS` | XPT2046 T_CS |
| 40 | J3.18 | GPIO21 | — | spare (display SD not connected in v0.2) |
| 41 | J3.19 | GPIO20/USB_D+ | — | native USB D+ |
| 42 | J3.20 | GPIO19/USB_D- | — | native USB D- |
| 43 | J3.21 | GND | `GND` |  |
| 44 | J3.22 | GND | `GND` |  |

## 5. Sockets, connectors and jumpers

| Ref | Face | Part that plugs in | Pins |
|---|---|---|---|
| U1 | back | ESP32-S3 DevKit on 2 × 1×22 sockets (25.4 mm apart) | as §4 |
| J6 | front | Hailege 2.8" display on a 1×14 socket + 4 × 3.5 mm holes | VCC, GND, CS, RESET, DC, SDI(MOSI), SCK, LED, SDO(MISO), T_CLK, T_CS, T_DIN, T_DO, T_IRQ |
| J5 | back | HLK-LD2450 by its 2×4 header (2×4 socket) | 1 5V, 2 RX, 3 3.3V (NC), 4 TX, 5 PA9 (NC), 6 DP (NC), 7 GND, 8 DM (NC) |
| J4 | back | HLK-LD2412 on a 1×3 + 1×4 socket pair (seller drawing; check on the part) | 1 OUT, 2 GND, 3 +5V, 4 TX, 5 RX, 6 G (NC), 7 3V3 (NC) |
| J2 | back | INA219 breakout by its 1×6 header (1×6 socket) | Vcc (3V3), Gnd, Scl, Sda, Vin− (+5V_MEAS), Vin+ (+5V) |
| J8 | front | Expansion (optional male header) | GND, 3V3, SDA, SCL, GPIO1, GPIO2 |
| JP1 | back | INA219 shunt bypass | fit a link **only** without the INA219 |
| JP5 | front | Backlight source | 1–2 = 3V3 (default), 2–3 = GPIO40 |
| JP6 | front | Display SDO → MISO | **open by default** |

Test points (front, bottom left): TP1 +5V, TP2 +5V_MEAS, TP3 +3V3, TP4 GND.

## 6. Layout notes

- **Net classes:** Power (+5V, +5V_MEAS, GND) 0.6 mm nominal, never below 0.5 mm. That carries over 1 A at a 10 °C rise on 1 oz outer copper (IPC-2221), against an expected peripheral load of about 0.4 A. 3V3 is 0.5 mm and signals 0.3 mm. Vias are 1.2/0.6 mm.
- **Routing:** produced by the project's own scripted router (`scripts/kicad_gen/router.py`) on a 0.635 mm grid aligned with the socket pins. It is DRC-clean but not hand-optimised: review it in KiCad.
- **Silkscreen:** every display pin is named beside its socket, and each back-side module has its outline and "which way it faces" label (outlines are on the fab layer and in the 1:1 print). The back carries the project branding in a via-free area.
- **1:1 fit-check print:** `outputs/pulse_carrier_print_1to1.pdf`. Page 1 shows the front as seen from the front; page 2 shows the back as seen from the back. Print at 100 %, check the 50 mm scale bar, then lay the real modules on it.

## 7. Regenerating from scripts (reproducibility)

```
cd scripts/kicad_gen
./build.sh ../..     # libraries, schematic, ERC, netlist check, PCB, spacing checks, routing, clean-up, DRC
./export.sh ../..    # PDFs (incl. 1:1 print), BOM, renders, PRELIMINARY gerbers + drill + zip
```

`design.py` is the single source of truth for parts, nets and placement. `check_netlist.py` cross-checks KiCad's netlist against it pin by pin. Once you start editing in KiCad by hand, treat the KiCad files as the master and stop regenerating.
