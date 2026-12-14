# PULSE — Hardware verification matrix

Status of every module and part used on the **PULSE carrier PCB v0.2-PRELIM (plug-in, 27 Nov 2026)**. Compiled 24 Nov 2026, revised 25 Nov 2026 for the parts **actually purchased**, and revised 27 Nov 2026 with measurements of the delivered parts and the move to plug-in sockets (no cables):
- Diymore ESP32-S3-DevKitC-1 N16R8 (2 pcs, soldered pins)
- Hailege 2.8" ILI9341 SPI TFT with touch
- HLK-LD2450 from Qeunrtiy, supplied with a 4-pin lead and a USB-TTL adapter
- Hi-Link LD2412 from selectrouk, with pins

These replace the earlier Kunkune and Adafruit 1770 selections, which were never bought.

**Legend:** **VERIFIED** means confirmed from a manufacturer document or an authoritative mirror of one. **UNVERIFIED** means the information is missing, comes only from a reseller, or the sources conflict. **MEASURE** means it can only be settled with calipers or a meter on the real part.

> **Fabrication gate:** the board must not be ordered while any item marked **critical** below is still UNVERIFIED or MEASURE. See [Open items](#open-items-blocking-fabrication).

---

## 1. Microcontroller: Diymore ESP32-S3-DevKitC-1 N16R8 (soldered pins), purchased

**Part:** "Diymore 2PCS for ESP32 S3 DevKitC 1 N16R8 … ESP32-S3-WROOM-1 N16R8 … with soldered pins" (Amazon UK, ordered 25 Nov 2026). The photos show two USB-C ports, the BOOT/RST buttons and the module at one end, matching the Espressif DevKitC-1 layout. Similar third-party N16R8 DevKitC-1 boards state compatibility with the DevKitC-1 pinout. **It is still a third-party copy**, so the rows below marked UNVERIFIED apply until the delivered board is checked.

| Property | Value | Status | Source |
|---|---|---|---|
| Module | ESP32-S3-WROOM-1 **N16R8**: 16 MB quad flash, 8 MB octal PSRAM | listing; **confirm the module can marking** | listing, [W1] |
| PSRAM type | Octal, so GPIO35/36/37 are unavailable | VERIFIED for WROOM-1 N16R8 [2], [W1] | [2] |
| USB | Two USB-C ports (USB-UART and native USB), as on the official board | listing photo; **confirm** | [2] |
| Supply / logic | USB 5 V, on-board 3.3 V LDO; 3.3 V logic | VERIFIED (reference) | [2] |
| **Header pinout (44 pins)** | Design uses the Espressif DevKitC-1 J1/J3 order (`hardware/kicad/README.md` §4) | **UNVERIFIED (critical) on the delivered board.** Compare the silkscreen pin by pin | [2] |
| **Orientation** | J1 on the left, viewed from the component side with the antenna at the top | VERIFIED (reference); **UNVERIFIED on the delivered board** | [2] |
| **Row-to-row spacing** | Reference 22.86 mm; some copies 25.40 mm | **MEASURED ~25 mm (27 Nov 2026) → 25.40 mm → use row B** (silk "B") on the carrier. The footprint lands both rows | [3]–[6] |
| Pin pitch | 2.54 mm | VERIFIED (reference) / MEASURE | [2], [3] |
| Outline | Reference 62.74 × 25.40 mm | MEASURE | [3] |
| **5 V pin output with USB** | Must *output* about 5 V when USB is plugged in: the radars and display are fed from it | **PASSED on board #1 (27 Nov 2026)**: 0.14 V as delivered; **4.83 V** after bridging IN-OUT (item 4). Board #2 is unmodified | [Y1]–[Y3] |
| RGB LED pin | GPIO48 or GPIO38 depending on copy; both left unused | not needed | [2] |
| Current | Wi-Fi peaks of a few hundred mA | MEASURE | — |

## 2. 24 GHz presence radar: Hi-Link HLK-LD2412

| Property | Value | Status | Source |
|---|---|---|---|
| Manufacturer / model | Shenzhen Hi-Link Electronic, HLK-LD2412. Manual V1.01, 2024-04-18 | VERIFIED | [9], [10] |
| Supply | 5 V on `+5V` **or** 3.3 V on `3V3`, never both | VERIFIED | Hi-Link product page [10] |
| Supply capacity / current | Supply must provide > 200 mA; about 90 mA typical | UNVERIFIED (reseller figures) → MEASURE | [11] |
| I/O level | 3.3 V (GPIO and UART) | VERIFIED | Hi-Link manual [9] |
| Interface | UART plus OUT (presence high / absence low, configurable) | VERIFIED | [10] |
| UART baud | 115200 reported | UNVERIFIED | [12] (reseller). Check against the Hi-Link protocol document |
| Pin labels | OUT, GND, +5V, 3V3, G, RX, TX | VERIFIED (labels) | [10], [13] |
| Physical pin order / pitch | 2.54 mm reported | UNVERIFIED → MEASURE | [12] |
| Dimensions | 11 × 28 mm | UNVERIFIED (resellers agree) | [11], [13] |

**Purchased part:** "Hi-Link LD2412 24 GHz mmWave Wide Angle Human Presence Radar", eBay seller selectrouk. The photos show the module with pins fitted and labels including +5V, GND, OUT, G, RX and TX (there is also a 3V3 pin).

**Carrier interface:** J4 is a **1×5 male 2.54 mm pin header**: 1 = +5V, 2 = GND, 3 = radar TX (→ ESP RX), 4 = radar RX (← ESP TX), 5 = OUT. Connect it to the module's pins with **five female–female Dupont leads**, matching the labels on the module, so no crimping or harness is needed. Use the module's **+5V** pin and leave its **3V3** pin unconnected (power one or the other, never both). The silkscreen beside J4 names each pin from the radar's point of view.

## 3. 24 GHz tracking radar: Hi-Link HLK-LD2450

| Property | Value | Status | Source |
|---|---|---|---|
| Manufacturer / model | Shenzhen Hi-Link Electronic, HLK-LD2450 | VERIFIED | Hi-Link manual (mirror) [14] |
| Supply | 5 V, supply capacity > 200 mA; average current 120 mA | VERIFIED | [14] |
| UART | 3.3 V I/O, 256000 baud, 8N1 | VERIFIED | [14] |
| Pin functions | 5V, GND, Tx, Rx | VERIFIED (functions) | [14] |
| **Pin order on module connector** | Sources conflict: 5V-GND-TX-RX [15] vs VCC-RX-TX-GND [16]. **Delivered module (silk "V1.1") is labelled 5V, RX, TX, GND** beside its white 4-pin socket, matching [16] | **VERIFIED from silkscreen (27 Nov 2026)**; confirm 5V/GND with a meter before first power-up | photo `photos/2026-11-27_ld2450_usbttl_display_back.jpg` |
| Module connector pitch | 1.25 mm [17] vs "1.5 mm" [18] | UNVERIFIED → MEASURE | [17], [18] |
| Dimensions | 15 × 44 mm | VERIFIED | [14] |
| Extra 2.54 mm header (delivered board) | 2×4 male header labelled 5V, 3.3V, PA9, GND / RX, TX, DP, DM; the edge pads repeat GND, PA9, RX, TX, DP, DM. Also a u.FL socket for the optional BLE antenna | **VERIFIED 27 Nov 2026 by continuity**: header 5V, GND, RX and TX each beep through to the same-named leg of the white socket (`testing/data/2026-11-27_ld2450_header_continuity.csv`). v0.2 plugs the module in by this header; 3.3V, PA9, DP and DM stay unconnected | photo `photos/2026-11-27_ld2450_usbttl_display_back.jpg` |

**Purchased part:** "24G HLK-LD2450 Millimeter Wave Human Movement Tracking Radar Sensor Module", brand Qeunrtiy (Amazon UK). It comes with a **4-wire lead** (small socket connector on the module end, 4 Dupont female ends) and a USB-TTL adapter for PC configuration.

**Carrier interface:** J5 is a **1×4 male 2.54 mm pin header**: 1 = +5V, 2 = GND, 3 = radar TX, 4 = radar RX. Plug the supplied lead's Dupont ends onto J5 **by function, not by wire colour**. Lead colours aren't documented, and published module pin orders conflict. Before powering up, read the labels printed on the module next to its socket, then use a meter to confirm which wire is 5 V and which is GND. The USB-TTL adapter is useful for checking and configuring the module on a PC first.

## 4. Display: Hailege 2.8" ILI9341 240×320 SPI TFT with touch, purchased

**Part:** "Hailege 2.8" ILI9341 240*320 TFT LCD Screen Display Touch Panel SPI Serial 5V/3.3V" (Amazon UK, red PCB). This is the very common red ILI9341 module with an **XPT2046** resistive-touch controller, an SD socket, a 14-pin main header and a separate 4-pin SD header [H2], [H3]. It replaces the Adafruit 1770 selection, which was not bought.

| Property | Value | Status | Source |
|---|---|---|---|
| Controller / resolution | ILI9341, 240 × 320, 2.8" | VERIFIED (listing, datasheet) | listing, [H1] |
| Touch | Resistive via **XPT2046** on the shared SPI bus (T_CS, T_IRQ) | VERIFIED for this module type | [H2], [H3] |
| Supply | 5 V or 3.3 V on VCC (on-board regulator) | listing "5V/3.3V" | listing |
| Logic | 3.3 V (no 5 V-tolerant inputs on most versions, which is fine for the 3.3 V ESP32) | VERIFIED for this module type | [H1] |
| 14-pin header | 1 VCC, 2 GND, 3 CS, 4 RESET, 5 DC, 6 SDI(MOSI), 7 SCK, 8 LED, 9 SDO(MISO), 10 T_CLK, 11 T_CS, 12 T_DIN, 13 T_DO, 14 T_IRQ | **VERIFIED against the delivered module's silkscreen (27 Nov 2026)**, board marked "…X320 V1.2"; identical to J6 | photo `photos/2026-11-27_ld2450_usbttl_display_back.jpg` |
| SD header | SD_CS, SD_MOSI, SD_MISO, SD_SCK | names VERIFIED [H1]; **physical order on your module UNVERIFIED** | [H1] |
| LED pin | High = backlight on; tie to 3.3 V if not controlled. On the delivered V1.2 board the LED pin appears to drive a transistor (Q1, with R5/R6) rather than the LEDs directly | VERIFIED (module type); transistor drive OBSERVED, pin current still to MEASURE | [19], photo `photos/2026-11-27_ld2450_usbttl_display_back.jpg` |
| On-board J1 (3.3 V regulator bypass) | Open as delivered; keep it **open** because VCC is fed 5 V from J6 | OBSERVED | photo `photos/2026-11-27_ld2450_usbttl_display_back.jpg` |
| Shared-MISO issue | The ILI9341 SDO on these modules may not release MISO, which disturbs touch and SD | known issue, so JP6 is **open by default** | [21] |
| Size | about 86 × 50 mm | (module type) | [19] |

**Carrier interface:**
- **J6** (1×14) and **J7** (1×4) are male headers matching the module's headers 1:1. Use 14 + 4 female–female Dupont leads, or a ribbon, because the display sits on the enclosure front.
- **Touch:** XPT2046 T_CS on GPIO47 and T_IRQ on GPIO39. SD_CS is on GPIO21.
- **JP5** selects the backlight source: 1–2 = 3.3 V always on (default), 2–3 = GPIO40 PWM.
- **JP6** links the display's SDO to MISO. Leave it **open** unless you need to read back from the display.

## 5. Current monitor: INA219 breakout, assumed Adafruit #904

| Property | Value | Status | Source |
|---|---|---|---|
| Supply | 2.7–5.5 V (powered here from 3.3 V) | VERIFIED | Adafruit guide [22] |
| Shunt / range | 0.1 Ω; ±3.2 A, 26 V max | VERIFIED | [22], [23] |
| I2C address | 0x40 default (0x41/0x44/0x45 by jumper) | VERIFIED | [22] |
| On-board I2C pull-ups | Present on the Adafruit board (10 kΩ, per schematic) | UNVERIFIED for your board | — |
| Header pin order | Not stated in text | **UNVERIFIED** | [22] |
| Dimensions (STEMMA QT version) | 25.6 × 20.4 mm | VERIFIED | [23] |

**Carrier interface:** the breakout is wired off-board, so its header order does not matter. J2 carries I2C in STEMMA QT/Qwiic order (GND, 3V3, SDA, SCL). J3 (XH2) takes the shunt: pin 1 → VIN+, pin 2 ← VIN−. JP1 bypasses the shunt when the INA219 is absent.

## 6. Standard parts (KiCad library footprints)

| Ref | Part | Footprint | Notes / status |
|---|---|---|---|
| J1, J3 | JST B2B-XH-A | Connector_JST:JST_XH_B2B-XH-A_1x02_P2.50mm_Vertical | KiCad library; JST XH series |
| J4 / J5 | JST B5B-XH-A / B4B-XH-A | Connector_JST:…_Vertical | as above |
| SW1 | C&K OS102011MS2QN1 SPDT slide | Button_Switch_THT:SW_Slide_SPDT_Straight_CK_OS102011MS2Q | The library land pattern has 0.25 mm tab-to-pin copper gap (see DRC exception) |
| SW2–5 | 6 × 6 mm THT tactile | Button_Switch_THT:SW_PUSH_6mm | Generic; check the pin spacing of the switches you buy (6.5 × 4.5 mm) |
| D1 | 1N5819 Schottky, DO-41 | Diode_THT:D_DO-41_SOD81_P10.16mm_Horizontal | 40 V / 1 A |
| C1, C4, C6, C8 | Al-electrolytic, 6.3 mm, 2.5 mm pitch | CP_Radial_D6.3mm_P2.50mm | ≥ 10 V rating required (16 V specified) |
| C (100 nF) | MLCC disc / dipped, 5 mm pitch | C_Disc_D5.0mm_W2.5mm_P5.00mm | X7R preferred |
| R | 0.25 W axial, 7.62 mm pitch | R_Axial_DIN0207… | 1 % metal film |
| U1 sockets | 2 × 1×22 female 2.54 mm headers | (part of the U1 footprint) | Height adds about 8.5 mm under the DevKit |

## 7. Manufacturing configuration (manufacturer to be selected)

**Shortlist:** Daleba Electronics, Wrekin Circuits, GSPK Circuits (UK quick-turn). PCB Train Express is **not** suitable as specified: it supplies no solder resist or legend and an immersion silver finish only [P2]. **The design keeps solder mask and silkscreen.**

**Required specification:** 2 layers, FR-4, 1.6 mm, 1 oz copper, **black** solder mask, **white** legend, **lead-free HASL or ENIG** (whichever the chosen fab offers), all holes plated. Board **120 × 80 mm** (v0.1c). The board also meets **Gem Circuits' standard specification** (page 2 of their capability sheet):
- track ≥ 0.3 mm against their 0.127 mm recommendation, and gap ≥ 0.3 mm against 0.15 mm;
- smallest hole 0.6 mm against 0.25 mm, aspect ratio 2.7:1 against 6:1;
- annular ring ≥ 0.25 mm against 0.15 mm;
- solder-mask clearance 0.1 mm against their 0.076 mm minimum;
- silkscreen strokes ≥ 0.15 mm against 0.127 mm.

| Design value | Board uses | Daleba (published) [D1] | Wrekin | GSPK |
|---|---|---|---|---|
| Min track / gap | 0.3 / 0.3 mm (power 0.5 mm min) | 0.10 / 0.10 mm ✓ | UNVERIFIED: confirm at quote | UNVERIFIED: confirm at quote |
| Min drill | 0.6 mm (max 3.2 mm) | 0.20 mm ✓ | UNVERIFIED | UNVERIFIED |
| Black mask / white legend | yes | black LPI mask and white legend standard ✓ | UNVERIFIED | UNVERIFIED |
| LF-HASL or ENIG | LF-HASL in stackup (ENIG acceptable) | both offered ✓ | UNVERIFIED | UNVERIFIED |
| Electrical test | — | 100 % open/short ✓ | UNVERIFIED | UNVERIFIED |
| UK PTH lead time | — | 10 days standard / 5 days quick-turn | UNVERIFIED | UNVERIFIED |
| Board | 110 × 66 mm, R3 corners, no cut-outs, no slots, no NPTH | ✓ | — | — |

The KiCad rules (`pulse_carrier.kicad_dru`) are a conservative baseline that meets the strictest published limits seen (PCB Train: 0.2 mm track/gap, drills 0.5–6.5 mm, all holes plated, 2.0 mm router), so any of the three should accept the files unchanged. Minimum silkscreen text is 0.8 mm high with a 0.15 mm stroke; **confirm it against the chosen fab.**

---

## Order status

**28 Nov 2026: v0.2 ordered at JLCPCB by the owner (Luca Turea), with the items below still open** (record: `../manufacturing/ordered-2026-11-28-v0.2/ORDER-RECORD.md`). These items must be closed on the delivered boards before the demonstrator is finalised.

## Open items blocking fabrication

The project must not be marked fabrication-ready until all of these are closed **and** ERC/DRC pass on the final files. Nothing is to be ordered without explicit approval.

**Microcontroller (Diymore ESP32-S3-DevKitC-1 N16R8)**
1. **(critical) Pinout.** Compare every header label on the delivered board with the J1/J3 table in `hardware/kicad/README.md` §4.
2. **(critical) Orientation.** v0.2 puts the DevKit on the **back**, USB at the top edge. Lay the DevKit, component side up, on page 2 (back view) of `hardware/kicad/outputs/pulse_carrier_print_1to1.pdf`: the J1 row (3V3, 3V3, RST, GPIO4…) must land on the column labelled J1, with pin 1 (square pad) at the bottom and the USB end at the top edge.
3. **(critical) Row spacing.** Measure J1–J3 centre to centre: 22.86 mm → J3 socket in row A; 25.40 mm → row B. **MEASURED 27 Nov 2026: about 25 mm on board #1 → 25.40 mm spacing → fit the second socket in row B** (the outer row, silk "B"). The two candidates differ by 2.5 mm, and whichever edges were measured, 22.86 mm spacing could not read above about 23.5 mm, so the result is unambiguous. Data: `testing/data/2026-11-27_esp32_row_spacing.csv`. Status: **passed**. **v0.2 removed row A**: the footprint now has only the 25.40 mm row.
4. **(critical) 5 V pin output. MEASURED 27 Nov 2026: 0.14 V with USB connected → the pin does NOT output USB power.** This matches the known behaviour of DevKitC-1 copies: an open **IN-OUT** solder jumper leaves a diode between USB VBUS and the 5V pin [Y1], [Y2]. **Fix:** bridge the IN-OUT pads (only those; not USB-OTG or RGB), then re-measure, expecting about 4.7–5.1 V. After bridging, **never** feed external 5 V into the 5V pin while USB is connected [Y3]. v0.2 has no external power input. **Re-measured 27 Nov 2026 after bridging IN-OUT: 4.83 V** on the 5V pin (silk "5Vin") with USB connected, board #1 (data: `testing/data/2026-11-27_esp32_5v_pin.csv`). Status: **passed for board #1**. Board #2 (spare) is still unbridged and would need the same fix. Still to measure: the voltage under load, once the radars and display draw current (see the current items).
5. Module marking (N16R8), USB-C positions versus the carrier's top edge, outline.
6. ~~5 V-pin backfeed protection~~: not applicable in v0.2 (external input removed).

**Display (Hailege 2.8" ILI9341)**
7. **(critical) Header order.** Compare the 14-pin and 4-pin SD headers' silkscreen with J6/J7's labels. **14-pin: PASSED 27 Nov 2026**, the delivered module's silkscreen matches J6 pin for pin. **4-pin SD header: PASSED 27 Nov 2026**: order SD_CS (square pad), SD_MOSI, SD_MISO, SD_SCK matches J7. The SD pads are **unpopulated** (no pins fitted) on the delivered module, so v0.2 does not connect the SD card (J7 removed). Photo: `photos/2026-11-27_display_back_full.jpg`.
8. Backlight current (LED pin): needed before driving it from GPIO40 via JP5 2–3. The delivered board appears to switch the backlight through a transistor (Q1), which would make the LED-pin current small; measure it before using PWM.
9. Whether the display's SDO disturbs touch (JP6 stays open by default).

**Sensing modules**
10. **(critical) LD2450 connection.** *v0.2: closed.* J5 is a 2×4 socket for the module's own 2×4 header, wired 5V/RX/TX/GND to the verified labels (continuity, 27 Nov 2026). History: **Module labels read 27 Nov 2026: socket order 5V, RX, TX, GND.** A 4-wire lead was supplied (confirmed 27 Nov 2026); it is now the fallback, because v0.2 plugs the module straight in. The module's 2×4 2.54 mm header (5V, GND, RX, TX) can take Dupont leads directly, (header continuity to the socket verified 27 Nov 2026). Still check 5V–GND for a short with a meter on the assembled board before first power-up.
11. **(critical) LD2412 socket.** **28 Nov 2026:** J4 is now a 1×3 + 1×4 socket pair built from the seller's dimension drawing (`photos/2026-11-28_ld2412_dimension_drawing_listing.png`): 28 × 11 mm; 3-pin end OUT/GND/+5V, 0.90 mm from the edge, OUT 2.96 mm from the top; 4-pin end TX/RX/G/3V3, 0.90 mm from the edge, TX 1.69 mm from the top; 2.54 mm pitch. The drawing is self-consistent (26.20 + 2 × 0.90 = 28.00; 11 − 2 × 2.96 = 2 × 2.54; 11 − 2 × 1.69 = 3 × 2.54). Wired: OUT → GPIO8, GND, +5V → +5V_MEAS, TX → ESP RX (GPIO18), RX → ESP TX (GPIO17); **G and 3V3 left unconnected**. **Still to check on the delivered module (2 minutes, before ordering):** (a) the labels next to the pins match the drawing; (b) the pins stick out of the **non-antenna side**, otherwise the antenna would face the board; (c) a ruler check of 28 × 11 mm and the 26.2 mm pin-column spacing. Also check the UART baud rate (115200 reported).
12. Both sensing modules and their connector orientations checked against manufacturer documentation **and** the physical hardware before the authorised laboratory demonstrator is finalised.

**INA219**
13. Board actually used (address, on-board pull-ups, terminal labels VIN+/VIN−). **Identified 27 Nov 2026** (photos `photos/2026-11-27_ina219_*.jpg`): blue Adafruit-style "INA219 DC Current Sensor", 0.1 Ω shunt (R100), 1×6 header labelled **Vcc, Gnd, Scl, Sda, Vin−, Vin+**, with header pins already fitted. The **A0 address pads appear bridged with solder**, which would make the address **0x41** instead of 0x40: confirm with an I2C scan. v0.2 plugs it into a 1×6 socket (Vcc = +3V3, Vin+ = +5V, Vin− = +5V_MEAS), replacing the separate J2/J3 headers. On-board pull-up values are still unverified; the carrier's 4.7 kΩ pull-ups are in parallel, which is acceptable.

**Electrical and manufacturing**
14. Bench measurements: each radar, display, ESP32 and total USB current (plan a ≥ 1 A USB supply).
15. Bench test of this exact pin map on the breadboard: UARTs at 115200/256000, SPI display, XPT2046 touch, I2C INA219 on GPIO41/42 (scan for 0x40/0x41), buttons.
16. Manufacturer chosen; black mask, **white legend on both sides**, LF-HASL/ENIG and silkscreen limits confirmed by quote.
17. Human review of the generated route in KiCad.

**Added for v0.2 (plug-in):**
18. **(critical) 1:1 fit check.** Print `hardware/kicad/outputs/pulse_carrier_print_1to1.pdf` at 100 % and confirm the 50 mm scale bar. On page 1 (front), lay the display screen up over its outline: the yellow pins must sit on the 14 socket holes, and its 4 corner holes over the 4 large holes. On page 2 (back), place the ESP32, LD2450 (chip side down) and INA219 (components up) over their outlines, with pins on the marked holes. The display and LD2450 positions come from ruler measurements (±0.5 mm), so this check is what confirms them. **28 Nov 2026: first attempt.** The print could not be made at a confirmed 100 % scale; the parts "seemed about right". Status: **open** until the printed 50 mm scale bar has been measured and the fit is judged at a known scale.
19. **Socket height.** Measure the female sockets (expected 8.5 mm) to fix the display spacer stack: 10 mm spacer + washer for ≈ 11 mm.
20. **INA219 outline.** It is estimated from a photo (~26 × 23 mm, header ~3 mm from the edge). Confirm on the print that it clears the ESP32 (≥ 1 mm).
21. **Module clearances on the back.** The display's mounting screws/nuts at its header end sit under the LD2450, and at its far end under the ESP32 (both ≈ 8.5–11 mm above the board). Use spacers as rests, or check that nut + screw tail stay below 8 mm.

**Noted for a future revision (not blocking):** series resistors (about 100–330 Ω) on the radar UART lines would protect a radar's inputs if the board were powered while a module was half-inserted. With plug-in sockets, power and data now disconnect together, so this is low priority.

## Sources

1. Espressif, *ESP32-S3-DevKitC-1 v1.0 user guide*: https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.0.html
2. Espressif, *ESP32-S3-DevKitC-1 v1.1 user guide*: https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html
3. Espressif, *PCB_ESP32-S3-DevKitC-1_V1 drawing*: https://dl.espressif.com/dl/PCB_ESP32-S3-DevKitC-1_V1_20210312CB.pdf
4. KiCad forum, *Pin distance in ESP32 S3 DevkitC 1*: https://forum.kicad.info/t/pin-distance-in-esp32-s3-devkitc-1/71001
5. studiopieters.nl, *ESP32-S3-DevKitC-1 pinout*: https://www.studiopieters.nl/esp32-s3-devkitc-1-pinout/
6. electricalflux.com, *ESP32 dimensions guide*: https://electricalflux.com/mcu-general/esp32-dimensions-breadboard-enclosure-guide
7. speakcad.com, *ESP32 enclosure dimensions*: https://speakcad.com/blog/esp32-enclosure-3d-print
8. Espressif, *ESP32-S3-DevKitC-1 v1.1 schematic*: https://dl.espressif.com/dl/schematics/SCH_ESP32-S3-DevKitC-1_V1.1_20221130.pdf (not retrieved)
9. Hi-Link, *HLK-LD2412 user manual V1.01*: https://www.manualslib.com/manual/3599253/Hi-Link-Hlk-Ld2412.html
10. Hi-Link, *HLK-LD2412 product page*: https://www.hlktech.net/index.php?id=1199
11. OpenELAB, *HLK-LD2412*: https://openelab.io/products/ld2410-sensing-radar-module
12. espboards.dev, *LD2412*: https://www.espboards.dev/sensors/ld2412/
13. manuals.plus, *HLK-LD2412*: https://manuals.plus/ae/1005007273671377
14. Hi-Link, *HLK-LD2450 instruction manual* (mirror): https://www.elemon.com.ar/images/productos/hojas-de-datos/radar-modulos/hlk-ld2450.pdf
15. espboards.dev, *LD2450*: https://www.espboards.dev/sensors/ld2450/
16. Electropeak, *Hi-Link LD2450*: https://electropeak.com/hi-link-ld2450-human-presence-radar-module
17. SCREEK, *LD2450 wiring*: https://screek.notion.site/What-are-the-wiring-specifications-for-the-LD2450-module-How-should-I-buy-it-493540bf926844a2b7c88c9f4f77413f
18. manuals.plus, *JMT HLK-LD2450*: https://manuals.plus/asin/B0CGNMCTRC.pdf
19. LCDWiki, *MSP2807 2.8" SPI module manual* (Akizuki mirror, same red-module header standard): https://akizukidenshi.com/goodsaffix/msp2807.pdf
20. (unused)
21. ProtoSupplies, *2.8" ILI9341 TFT* (shared-bus note): https://protosupplies.com/product/tft-lcd-2-8-240x320-rgb-spi-display-with-touchscreen/
22. Adafruit, *INA219 Current Sensor Breakout guide*: https://learn.adafruit.com/adafruit-ina219-current-sensor-breakout
23. Adafruit, *INA219 product #904*: https://www.adafruit.com/products/904
- (superseded, not purchased) [K1] Kunkune, *ESP32-S3 development board … N16R8 44pin Type-C*: https://kunkune.co.uk/shop/esp32-esp8266/esp32-s3-development-board-2-4g-wifi-module-for-arduino-esp-idf-esp32-s3-wroom-1-n8r2-n16r8-44pin-type-c-8m-psram-esp32-s3/
- (superseded, not purchased) [A1] Adafruit, *Product 1770*: https://www.adafruit.com/product/1770
- [A2] Adafruit, *2.8" TFT Touchscreen Breakout v2 – Pinouts*: https://learn.adafruit.com/adafruit-2-dot-8-color-tft-touchscreen-breakout-v2/pinouts
- [A3] Adafruit, *… – Resistive Touchscreen*: https://learn.adafruit.com/adafruit-2-dot-8-color-tft-touchscreen-breakout-v2/resistive-touchscreen
- [A4] Adafruit, *… – SPI Wiring & Test*: https://learn.adafruit.com/adafruit-2-dot-8-color-tft-touchscreen-breakout-v2/spi-wiring-and-test
- [A5] Adafruit, *2.8-TFT-Breakout-PCB* (EagleCAD v2 board file, parsed for header order and outline): https://github.com/adafruit/2.8-TFT-Breakout-PCB
- [D1] Daleba, *PCB Capabilities*: https://www.daleba.co.uk/pages/128/PCB-Capabilities/
- [P2] PCB Train, *PCB Train Express*: https://www.pcbtrain.co.uk/products-and-services/pcbtrain-express/
- [H1] Generic 2.8" ILI9341 TFT touch display datasheet: https://cdn.shopify.com/s/files/1/1509/1638/files/2_8_TFTtouchDisplay_datasheet.pdf
- [H2] openHASP, *ILI9341 TFT Panel (red 240×320, ILI9341 + XPT2046)*: https://haswitchplate.github.io/openHASP-docs/0.6/displays/MSPxxxx/
- [H3] ProtoSupplies, *2.8" TFT LCD 240×320 with touchscreen*: https://protosupplies.com/product/tft-lcd-2-8-240x320-rgb-spi-display-with-touchscreen/
- [W1] Waveshare, *ESP32-S3-DEV-KIT (N16R8, DevKitC-1 compatible)*: https://docs.waveshare.com/ESP32-S3-DEV-KIT-N8R8
- [Y1] deepcoder, *YD-ESP32-23* (DevKitC-1 clone jumper notes): https://github.com/deepcoder/YD-ESP32-23
- [Y2] Arduino Forum, *Chinese ESP32-S3 5V pin WARNING*: https://forum.arduino.cc/t/chinese-esp32-s3-5v-pin-warning/1192758
- [Y3] Home Assistant Community, *How to enable output on 5v pin on knockoff ESP32-S3-DevKitC-1 boards*: https://community.home-assistant.io/t/how-to-enable-output-on-5v-pin-on-knockoff-esp32-s3-devkitc-1-boards/734727

## Assembly findings (4 Dec 2026)

- Boards received from JLCPCB. Visual inspection of both sides against the design: no defects found; silkscreen, polarity marks and plated holes as designed.
- Dry fit: ESP32 DevKit (J1/J3), display (J6 + 4 holes), INA219 (J2) and LD2412 (J4, 1x3 + 1x4) all fit.
- **LD2450 (J5) does not fit** the 2x4 2.54 mm footprint (exact mismatch to be recorded). Fallback used: pins soldered into J5 holes 1 (+5V_MEAS), 2 (ESP TX -> radar RX), 4 (ESP RX <- radar TX) and 7 (GND), radar connected with its supplied cable and fixed to the back with foam tape, antenna facing out. Firmware unchanged. v0.3: replace J5 with a footprint matching the measured LD2450 header, or a 1x4 2.54 mm cable header.
