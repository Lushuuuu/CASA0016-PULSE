# PULSE carrier PCB — KiCad project (v0.1-PRELIM)

> **Status: PRELIMINARY. Not approved for fabrication.** The schematic, footprints and layout are complete and pass ERC and DRC. Several module facts are still **UNVERIFIED** (see `../verification/hardware-verification.md`), and nothing has been bench-tested yet.

| | |
|---|---|
| KiCad version | 9.0 (generated and checked with 9.0.3). Opens in KiCad 9 or newer |
| Board | 110 × 66 mm, 2 layers, FR-4 1.6 mm, 1 oz Cu, R = 3 mm corners, 4 × M3 plated holes |
| Parts | 52 footprints, all through-hole, hand-solderable |
| Results | ERC: 0 errors, 0 warnings. DRC: 0 violations, 0 unconnected, 0 schematic-parity issues |

## 1. Opening the project

Open `pulse_carrier/pulse_carrier.kicad_pro` in KiCad. The project-specific library (`PULSE`) is referenced with a project-relative path (`${KIPRJMOD}/../../libraries/…`) in `sym-lib-table` and `fp-lib-table`, so the project works on any computer that has a standard KiCad 9 install.

| File | What it is |
|---|---|
| `pulse_carrier.kicad_sch` | Editable schematic (single A3 sheet, functional blocks) |
| `pulse_carrier.kicad_pcb` | Editable, fully routed layout with GND pours on both layers |
| `pulse_carrier.kicad_pro` | Net classes (Default 0.3 mm, 3V3 0.5 mm, Power 0.6 mm) and board rules |
| `pulse_carrier.kicad_dru` | PCB Train custom rules plus the one documented exception |
| `../libraries/PULSE.kicad_sym`, `PULSE.pretty/` | ESP32-S3-DevKitC-1 symbol and dual-row socket footprint |
| `outputs/` | Schematic PDF, assembly drawing, copper/fabrication drawing |

## 2. Architecture

```
USB-C ──► ESP32-S3-DevKitC-1 (on sockets) ── 5V pin ─► +5V ──► J3 ⇄ INA219 shunt ⇄ +5V_MEAS
                │                                    │   (JP1 bypass)          │
                │ 3V3 pin ─► +3V3 (pull-ups, INA219,  │                         ├─ JP2 ─► +5V_LD2412 ─► J4 → LD2412 (cable)
                │            TFT backlight, J8)       │                         ├─ JP3 ─► +5V_LD2450 ─► J5 → LD2450 (cable)
                │                                    │                         └─ JP4 ─► +5V_TFT ────► J6 → MSP2807 TFT
                │                                    └─ D1 ◄─ SW1 ◄─ J1 EXT 5V (DNP in v0.1)
                ├─ UART1 GPIO17/18 + GPIO8 ─────► LD2412 (TX/RX/OUT)
                ├─ UART2 GPIO15/16 ─────────────► LD2450 (TX/RX)
                ├─ FSPI GPIO10–14, 9, 21, 39, 47 ─► TFT, touch, microSD (shared SPI)
                ├─ I2C GPIO1/2 ─────────────────► J2 INA219, J8 expansion
                └─ GPIO4–7 ──────────────────────► 4 buttons (RC debounced)
```

This is a **carrier** board, not a custom MCU board. Every active module plugs in or connects by cable, so each can be swapped out, inspected and measured on its own.

## 3. Key engineering decisions (and how to defend them)

1. **The DevKit sits on sockets, with a dual-row J3 landing.** Published row spacing for this board is inconsistent: 22.86 mm in Espressif's KiCad footprint, 25.4 mm in several CAD models and user reports. Rather than guess, J3 is duplicated at both spacings (rows A and B). Pads with the same number are the same net, and A/B pairs are joined by short links. Measure the real board, then fit the J3 socket in the matching row. One design covers both possibilities without a re-spin.
2. **The DevKit is rotated 180°.** J1 carries 15 of the 23 signals used here and now faces the rest of the board, so those signals don't have to cross the J3 socket wall. The SPI/TFT pins (J1.15–20) land next to the display header, the UART pins next to the radar connectors, and the button pins next to the buttons. USB-C comes out at the top edge for programming, and the WROOM-1 PCB antenna overhangs the bottom edge. A copper keep-out (no tracks, vias or pour on either layer) protects the antenna region.
3. **Oval socket pads (2.0 × 1.5 mm).** The standard 1.7 mm round pads leave a 0.84 mm gap between pins, which is too narrow for one 0.3 mm track with 0.3 mm clearance either side (0.9 mm needed). The ovals keep a 0.25 mm annular ring around the 1.0 mm hole and open the gap to 1.04 mm.
4. **The radars are off-board, on locking, polarised JST-XH connectors.** The 24 GHz modules must face out through the enclosure with nothing conductive in front of their patch antennas. The datasheets' mounting guidance is about clear line of sight. A cable harness lets the enclosure set each radar's orientation, and a pin-order change on a module only changes the harness, never the PCB.
5. **Measurement-first power distribution.** +5V comes from the DevKit's USB-powered 5V pin. The INA219 sits high-side between `+5V` and `+5V_MEAS`, so it logs the *peripheral* load (radars + display), which is the quantity the sensing-technology comparison needs. JP2/JP3/JP4 split `+5V_MEAS` per load. Each jumper is also a place to insert a bench ammeter, so per-module current can be measured independently and used to cross-check the INA219. The ESP32's own consumption is measured separately with a USB power meter.
6. **Decoupling at each load.** Each radar connector has 22 µF bulk + 100 nF HF. Hi-Link requires a supply able to deliver > 200 mA, and FMCW chirps cause current steps. The display has the same arrangement, and the main +5V rail has 47 µF + 100 nF. Total bulk on the USB rail is about 113 µF. That is above the USB 2.0 limit of 10 µF for a device at plug-in, a known deviation that's acceptable for a lab prototype on a bench supply or hub. It is recorded as a limitation to revisit.
7. **Logic levels need no shifting.** All modules use 3.3 V I/O (LD2412 per its manual, LD2450 per its manual, MSP2807 per LCDWiki), so no level shifters were added. Each claim is sourced in the verification matrix.
8. **SPI on IO_MUX pins.** GPIO10–13 are the ESP32-S3's FSPI IO_MUX pins (CS0/D/CLK/Q), so the display can run at full IO_MUX SPI speed. The SD card and touch controller share the bus with separate chip selects (GPIO21, GPIO47). **JP6** isolates the display's SDO in case it doesn't tri-state, a known problem on some ILI9341 boards.
9. **UART pins.** The LD2412 uses UART1's default pins (GPIO17 TX, GPIO18 RX) plus its OUT line on GPIO8. The LD2450 uses UART2 through the GPIO matrix on GPIO15/16 at 256000 baud.
10. **Avoided pins.** Strapping pins (GPIO0/3/45/46), native USB (19/20), the UART0 console (43/44), octal PSRAM (35–37) and both possible RGB-LED pins (38/48) are left unconnected, with no-connect flags in the schematic.
11. **Buttons.** Each button is active-low with a 10 kΩ pull-up and a 100 nF capacitor (τ ≈ 1 ms), giving hardware debouncing that still works if firmware debouncing is changed.
12. **Display backlight jumper (JP5).** 1–2 keeps the backlight always on (default, matching the LCDWiki recommendation). 2–3 hands it to GPIO40 for PWM dimming in power experiments. The backlight current must be measured before relying on direct GPIO drive.
13. **External power input (J1) is DNP.** A footprint for future battery power is provided (J1, SW1, Schottky D1 to block reverse current into the external source) but left unpopulated. Whether the DevKit isolates USB VBUS from its 5V pin is UNVERIFIED, and portable power should only be designed after the real load has been measured.
14. **Everything is through-hole.** This makes hand assembly, inspection and rework easy and suits PCB Train's plated-through-hole prototype process.
15. **Ground.** Both layers carry GND pours tied together by a lattice of stitching vias. Every GND pad also has a 0.5 mm track, so connectivity never depends on the pour alone.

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
| 26 | J3.4 | GPIO1 | `I2C_SDA` |  |
| 27 | J3.5 | GPIO2 | `I2C_SCL` |  |
| 28 | J3.6 | GPIO42 | `EXP_IO42` |  |
| 29 | J3.7 | GPIO41 | `EXP_IO41` |  |
| 30 | J3.8 | GPIO40 | `TFT_BL_PWM` |  |
| 31 | J3.9 | GPIO39 | `TOUCH_IRQ` |  |
| 32 | J3.10 | GPIO38 | — | RGB LED on DevKitC-1 v1.1 |
| 33 | J3.11 | GPIO37 | — | octal PSRAM (N8R8) - unusable |
| 34 | J3.12 | GPIO36 | — | octal PSRAM (N8R8) - unusable |
| 35 | J3.13 | GPIO35 | — | octal PSRAM (N8R8) - unusable |
| 36 | J3.14 | GPIO0 | — | BOOT strapping pin / BOOT button |
| 37 | J3.15 | GPIO45 | — | strapping pin (VDD_SPI) |
| 38 | J3.16 | GPIO48 | — | RGB LED on DevKitC-1 v1.0 |
| 39 | J3.17 | GPIO47 | `TOUCH_CS` |  |
| 40 | J3.18 | GPIO21 | `SD_CS` |  |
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
| J4 | LD2412 harness | +5V, GND, radar TX, radar RX, OUT |
| J5 | LD2450 harness | +5V, GND, radar TX, radar RX |
| J6 | MSP2807 TFT | VCC, GND, CS, RST, DC, MOSI, SCK, LED, MISO, T_CLK, T_CS, T_DIN, T_DO, T_IRQ |
| J7 | TFT microSD | CS, MOSI, MISO, SCK |
| J8 | Expansion | 3V3, GND, SDA, SCL, GPIO41, GPIO42 |
| JP1 | INA219 shunt bypass | fit when no INA219 |
| JP2/JP3/JP4 | LD2412 / LD2450 / TFT supply link | fit link, or insert an ammeter |
| JP5 | Backlight source | 1–2 = 3V3 (default), 2–3 = GPIO40 |
| JP6 | Display SDO → MISO | fit unless it disturbs SD/touch |

Test points: TP1 +5V, TP2 +5V_MEAS, TP3 +3V3, TP4 GND (top), TP8 LD2412 OUT, TP6 LD2412 TX, TP5 GND, TP7 LD2450 TX (right-hand column, for scope or logic-analyser probing).

## 6. Layout notes

- **Net classes:** Power (all 5 V rails and GND) 0.6 mm nominal, never below 0.5 mm. That carries over 1 A at a 10 °C rise on 1 oz outer copper (IPC-2221), against an expected peripheral load of about 0.4 A. 3V3 is 0.5 mm and signals 0.3 mm. Vias are 1.2/0.6 mm (power 1.4/0.7 mm).
- **Routing:** the first-pass route was produced by the project's own scripted router (`scripts/kicad_gen/router.py`). It works on a 0.635 mm grid aligned with the socket pins, so tracks pass exactly mid-gap. Clearance and edge rules are enforced by construction, and KiCad's DRC remains the authority. It is a valid, DRC-clean route but not hand-optimised. Review it in KiCad, and use the interactive router or Freerouting if you want to tidy it.
- **Silkscreen:** each connector and jumper is labelled with its reference and function, every TFT header pin has a legend, and each radar connector shows its pin order. The back carries the project branding, kept in a reserved via-free and pad-free area.

## 7. Regenerating from scripts (reproducibility)

The whole project is generated by `scripts/kicad_gen/` (Python + KiCad 9 `pcbnew`/`kicad-cli`, numpy, scipy):

```
cd scripts/kicad_gen
./build.sh ../..     # libraries, schematic, ERC, netlist check, PCB, routing, clean-up, DRC
./export.sh ../..    # PDFs, BOM, renders, PRELIMINARY gerbers + drill + zip
```

`design.py` is the single source of truth for parts, nets and placement, and `check_netlist.py` cross-checks KiCad's exported netlist against it pin by pin. Once you start editing in KiCad by hand, treat the KiCad files as the master and stop regenerating.
