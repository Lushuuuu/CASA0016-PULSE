# PULSE carrier PCB — KiCad project (v0.1-PRELIM)

> **Status: PRELIMINARY. Not approved for fabrication.** The schematic, footprints and layout are complete and pass ERC and DRC. Several module facts are still **UNVERIFIED** (see `../verification/hardware-verification.md`), and nothing has been bench-tested yet.

| | |
|---|---|
| KiCad version | 9.0 (generated and checked with 9.0.3). Opens in KiCad 9 or newer |
| Board | 120 × 80 mm (v0.1c, enlarged for hand soldering), 2 layers, FR-4 1.6 mm, 1 oz Cu, black mask, white legend, R = 3 mm corners, 4 × M3 plated holes |
| Parts | 52 footprints, all through-hole, at least 1.5 mm between part outlines, every header pin labelled |
| Results | ERC: 0 errors, 0 warnings. DRC: 0 violations, 0 unconnected, 0 schematic-parity issues |

## 1. Opening the project

Open `pulse_carrier/pulse_carrier.kicad_pro` in KiCad. The project-specific library (`PULSE`) is referenced with a project-relative path (`${KIPRJMOD}/../../libraries/…`) in `sym-lib-table` and `fp-lib-table`, so the project works on any computer that has a standard KiCad 9 install.

| File | What it is |
|---|---|
| `pulse_carrier.kicad_sch` | Editable schematic (single A3 sheet, functional blocks) |
| `pulse_carrier.kicad_pcb` | Editable, fully routed layout with GND pours on both layers |
| `pulse_carrier.kicad_pro` | Net classes (Default 0.3 mm, 3V3 0.5 mm, Power 0.6 mm) and board rules |
| `pulse_carrier.kicad_dru` | Conservative fab baseline (0.3/0.3 mm, drills 0.6–6.5 mm) plus one documented exception |
| `../libraries/PULSE.kicad_sym`, `PULSE.pretty/` | ESP32-S3-DevKitC-1 symbol and dual-row socket footprint |
| `outputs/` | Schematic PDF, assembly drawing, copper/fabrication drawing |

## 2. Architecture

```
USB-C ──► ESP32-S3-DevKitC-1 (on sockets) ── 5V pin ─► +5V ──► J3 ⇄ INA219 shunt ⇄ +5V_MEAS
                │                                    │   (JP1 bypass)          │
                │ 3V3 pin ─► +3V3 (pull-ups, INA219,  │                         ├─ JP2 ─► +5V_LD2412 ─► J4 → LD2412 (cable)
                │            TFT backlight, J8)       │                         ├─ JP3 ─► +5V_LD2450 ─► J5 → LD2450 (cable)
                │                                    │                         └─ JP4 ─► +5V_TFT ────► J6/J7 → Hailege 2.8" TFT
                │                                    └─ D1 ◄─ SW1 ◄─ J1 EXT 5V (DNP in v0.1)
                ├─ UART1 GPIO17/18 + GPIO8 ─────► LD2412 (TX/RX/OUT)
                ├─ UART2 GPIO15/16 ─────────────► LD2450 (TX/RX)
                ├─ FSPI GPIO9–14, 21, 39, 47 ───► ILI9341 TFT, XPT2046 touch, microSD (shared SPI)
                ├─ I2C GPIO41/42 ───────────────► J2 INA219, J8 expansion (+ GPIO1/2 spare)
                └─ GPIO4–7 ──────────────────────► 4 buttons (RC debounced)
```

This is a **carrier** board, not a custom MCU board. Every active module plugs in or connects by cable, so each can be swapped out, inspected and measured on its own.

## 3. Key engineering decisions (and how to defend them)

1. **The ESP32 board sits on sockets, with a dual-row J3 landing.** The purchased board is a Diymore ESP32-S3-DevKitC-1 N16R8 copy. The footprint follows the Espressif DevKitC-1 reference (22.86 mm row spacing, 2.54 mm pitch), but copies and CAD models are also seen at 25.40 mm. J3 is therefore duplicated at both spacings (rows A and B): measure, then fit the J3 socket in the matching row. Pinout, orientation and 5 V-pin behaviour still have to be checked on the delivered board (verification items 1–4).
2. **The ESP32 board is rotated 180°.** J1, which carries most of the used GPIOs, faces the rest of the board. The SPI/TFT pins land near the display headers, the UART pins near the radars and the button pins near the buttons. USB-C comes out at the top edge. The antenna end points down over a **copper-free keep-out** (no copper on either layer) that runs to the bottom edge of the board.
3. **Oval socket pads (2.0 × 1.5 mm).** They leave a 1.04 mm gap between pins, enough for one 0.3 mm track with 0.3 mm clearance either side. They are also large and easy to solder.
4. **Everything off-board connects through plain 2.54 mm pin headers and Dupont leads.** Both radars came with pins or a Dupont lead, and the display has standard 2.54 mm headers, so **no crimping, no special connectors and no cable soldering** are needed. Every header pin is named on the silkscreen (radar headers use the radar's names: 5V, GND, TX, RX, OUT), so each lead goes to the matching label. The trade-off is that Dupont leads aren't keyed, so check 5V and GND with a meter before first power-up.
5. **Designed for hand soldering (v0.1c).** The board grew from 110 × 66 to 120 × 80 mm so there is **at least 1.5 mm between every pair of part outlines** (checked by `scripts/kicad_gen/check_spacing.py` on every build). All parts are through-hole, GND pads use thermal reliefs so they heat quickly, and the ground pour is kept 0.5 mm back from pads.
6. **Measurement-first power distribution.** +5V comes from the ESP32 board's USB-powered 5V pin. The INA219 sits high-side between `+5V` and `+5V_MEAS` and logs the radar and display load. JP2/JP3/JP4 split `+5V_MEAS` per module, and each jumper doubles as a place to insert an ammeter. The ESP32's own current is measured with a USB power meter.
7. **Decoupling at each load.** Each radar and the display get 22 µF bulk + 100 nF; the main rail gets 47 µF + 100 nF. The radars need a supply able to deliver > 200 mA. Total bulk on the USB rail is about 113 µF, above the USB 2.0 limit of 10 µF at plug-in: a known deviation, acceptable for a bench prototype.
8. **Logic levels need no shifting.** The LD2412 and LD2450 have 3.3 V UARTs, and the red ILI9341 module uses 3.3 V logic (its VCC takes 5 V through its own regulator).
9. **Display: Hailege red ILI9341 module.** J6 (14-pin) and J7 (4-pin SD) match the module's headers 1:1. The display, its XPT2046 touch controller and the SD card share the FSPI bus on IO_MUX pins: GPIO10 CS, 11 MOSI, 12 SCK, 13 MISO, plus GPIO9 DC and GPIO14 RST. Touch CS and IRQ are on GPIO47 and GPIO39, SD CS on GPIO21. **JP6** (display SDO → MISO) is left **open** by default, because on these modules the ILI9341 often doesn't release MISO, which upsets touch and SD.
10. **UART pins.** LD2412: UART1 default pins (GPIO17 TX, GPIO18 RX) plus OUT on GPIO8. LD2450: UART2 via the GPIO matrix on GPIO15/16 at 256000 baud.
11. **I2C on GPIO41/42 with 4.7 kΩ pull-ups;** GPIO1/GPIO2 (ADC1-capable, usable while Wi-Fi is on) are brought out on J8 as spares.
12. **Avoided pins.** Strapping (GPIO0/3/45/46), native USB (19/20), the UART0 console (43/44), octal PSRAM (35–37) and both possible RGB-LED pins (38/48).
13. **Buttons.** Active-low, 10 kΩ pull-up + 100 nF (τ ≈ 1 ms) hardware debounce.
14. **Backlight jumper (JP5).** 1–2 gives an always-on backlight (default); 2–3 hands the LED pin to GPIO40 for PWM, once its current has been measured.
15. **External power input (J1) is DNP.** A future battery input: switch SW1, then Schottky D1 into +5V. It stays unfitted until real loads are measured and the ESP32 board's 5 V-pin behaviour is known.
16. **Manufacturing.** A standard 2-layer board with black mask and white legend. Rules: 0.3/0.3 mm, drills ≥ 0.6 mm, solder-mask clearance 0.1 mm, silkscreen strokes ≥ 0.15 mm. It meets Gem Circuits' standard specification and the published limits of the other UK quick-turn fabs considered.
17. **Ground.** GND pours on both layers, a lattice of stitching vias, and a 0.5 mm GND track to every GND pad.

## 4. ESP32-S3-DevKitC-1 pin map (reference order; check on the Diymore board) (generated from `scripts/kicad_gen/design.py`)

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
| 40 | J3.18 | GPIO21 | `SD_CS` | display SD_CS |
| 41 | J3.19 | GPIO20/USB_D+ | — | native USB D+ |
| 42 | J3.20 | GPIO19/USB_D- | — | native USB D- |
| 43 | J3.21 | GND | `GND` |  |
| 44 | J3.22 | GND | `GND` |  |

## 5. Connectors and jumpers

| Ref | Function | Pin 1 → pin n |
|---|---|---|
| J1 | External 5 V input (DNP) | +5 V in, GND |
| J2 | INA219 I2C (STEMMA QT order) | GND, 3V3, SDA, SCL |
| J3 | INA219 shunt leads | to VIN+, from VIN− |
| J4 | LD2412 (Dupont to module pins) | +5V, GND, radar TX, radar RX, OUT |
| J5 | LD2450 (supplied 4-wire lead) | +5V, GND, radar TX, radar RX |
| J6 | 2.8" ILI9341 TFT | VCC, GND, CS, RST, DC, MOSI, SCK, LED, MISO, T_CLK, T_CS, T_DIN, T_DO, T_IRQ |
| J7 | TFT microSD | SD_CS, SD_MOSI, SD_MISO, SD_SCK |
| J8 | Expansion | GND, 3V3, SDA, SCL, GPIO1, GPIO2 |
| JP1 | INA219 shunt bypass | fit when no INA219 |
| JP2/JP3/JP4 | LD2412 / LD2450 / TFT supply link | fit link, or insert an ammeter |
| JP5 | Backlight source | 1–2 = 3V3 (default), 2–3 = GPIO40 |
| JP6 | Display SDO → MISO | **open by default**; fit only if reading back from the display |

Test points: TP1 +5V, TP2 +5V_MEAS, TP3 +3V3 and TP4 GND (power row). In the column beside the radars: TP8 LD2412 OUT, TP6 LD2412 TX, TP5 GND, TP7 LD2450 TX.

## 6. Layout notes

- **Net classes:** Power (all 5 V rails and GND) 0.6 mm nominal, never below 0.5 mm. That carries over 1 A at a 10 °C rise on 1 oz outer copper (IPC-2221), against an expected peripheral load of about 0.4 A. 3V3 is 0.5 mm and signals 0.3 mm. Vias are 1.2/0.6 mm (power 1.4/0.7 mm).
- **Routing:** the first-pass route was produced by the project's own scripted router (`scripts/kicad_gen/router.py`). It works on a 0.635 mm grid aligned with the socket pins, so tracks pass exactly mid-gap. Clearance and edge rules are enforced by construction, and KiCad's DRC remains the authority. It is a valid, DRC-clean route but not hand-optimised. Review it in KiCad, and use the interactive router or Freerouting if you want to tidy it.
- **Silkscreen:** each connector and jumper is labelled with its reference and function, every header pin is named, and each radar connector shows its pin order. The back carries the project branding, kept in a reserved via-free and pad-free area.

## 7. Regenerating from scripts (reproducibility)

The whole project is generated by `scripts/kicad_gen/` (Python + KiCad 9 `pcbnew`/`kicad-cli`, numpy, scipy):

```
cd scripts/kicad_gen
./build.sh ../..     # libraries, schematic, ERC, netlist check, PCB, routing, clean-up, DRC
./export.sh ../..    # PDFs, BOM, renders, PRELIMINARY gerbers + drill + zip
```

`design.py` is the single source of truth for parts, nets and placement, and `check_netlist.py` cross-checks KiCad's exported netlist against it pin by pin. Once you start editing in KiCad by hand, treat the KiCad files as the master and stop regenerating.
