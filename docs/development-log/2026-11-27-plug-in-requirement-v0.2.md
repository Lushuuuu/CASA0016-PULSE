# 27 Nov 2026: bench checks, and new requirement "no cables" (v0.2)

## Checks completed today (measured or read from the delivered parts)

- ESP32 #1 5V pin: 0.14 V as delivered → IN-OUT jumper bridged → **4.83 V**. 5V–GND continuity: no beep (no short).
- ESP32 row spacing: about 25 mm → 25.40 mm spacing → carrier row B.
- Display (Hailege, red, "…X320 V1.2"): 14-pin header order matches J6 pin for pin.
- LD2450 (delivered board "V1.1"): socket labels 5V, RX, TX, GND. It also has a 2×4 2.54 mm male header (5V, 3.3V, PA9, GND / RX, TX, DP, DM). A 4-wire lead was supplied.

Data: `testing/data/2026-11-27_*.csv`. Photos: `hardware/verification/photos/`.

## New requirement from the user

The user does not want any cables between the carrier and the modules: every module should plug directly into the PCB. v0.1c used Dupont leads because the radars must face the scene while the display faces the user, and because the module pin positions were unknown before the parts arrived. Now that the parts are in hand, this can be redesigned.

## Plan for v0.2 (as planned before the layout)

- **Front (user side):** the display plugs into a 1×14 female socket and is held by standoffs through its four corner holes. Buttons sit below the screen. Parts under the screen are kept low.
- **Back (scene side):** the ESP32 (in its sockets), the LD2450 (via its 2×4 header, if its RX/TX are confirmed to be the radar UART), the LD2412 (via its own pins, once it arrives) and the INA219 plug in. The radars face away from the user, like a motion tracker.
- The LD2450's 4-wire lead becomes a fallback.

**Measurements needed before layout:**
- Display: outline, corner-hole centres and diameter, VCC pin position, header pin length, back-side component height. The LCDwiki MSP2807 drawing (https://www.lcdwiki.com/res/MSP2807/MSP2807_Size.pdf) is a reference only, until it is confirmed on the Hailege board.
- LD2450: position of the 2×4 header relative to the board edges, and confirmation that its RX/TX carry the radar UART (USB-TTL test).
- INA219 board actually used; LD2412 when it arrives.

v0.1c files are **superseded for ordering**. Nothing is to be ordered until v0.2 has passed ERC/DRC and the user has approved the verified files.

## Measurements taken for v0.2 (all ruler/meter, `testing/data/2026-11-27_module_dimensions.csv`)

- Display: 86 × 50 mm; holes ~3 mm (drawing says 3.2 mm), 76 × 44 mm pattern; VCC pin ~5 mm along and ~6 mm across from the header-end hole (5.49 mm used, assuming the header is centred); pins 8.5 mm. SD header order matches, but its pads are unpopulated.
- LD2450: 2×4 header 5V pin ~5 mm from the header-end edge and ~4 mm from the long edge. Header 5V/GND/RX/TX beep through to the socket.
- INA219: 1×6 header Vcc, Gnd, Scl, Sda, Vin−, Vin+; outline ~26 × 23 mm from a ruler photo; A0 pads appear bridged.
- Spacers from class: 10 mm, unthreaded.

## v0.2 built (27 Nov 2026)

- New footprints in `hardware/libraries/PULSE.pretty`: `ESP32-S3-DevKitC-1_Socket_25.4mm` (row A removed), `Hailege_TFT2.8_ILI9341_Socket` (1×14 socket + 4 × 3.5 mm holes), `HLK-LD2450_Socket_2x4`, `INA219_Breakout_Socket_1x6`.
- Front: display, buttons, display decoupling, JP5/JP6, pull-ups, J8, test points. Back: DevKit (USB up, antenna keep-out), LD2450, INA219 with C1/C2/JP1, LD2412 placeholder J4 with C4/C5, LD2450 decoupling C6/C7.
- Removed: J1/SW1/D1 (external power), J3, JP2–JP4, J7, TP5–TP8, and the SW1 DRC exception.
- `check_spacing.py` now also checks pads of different parts across both faces (≥ 1.0 mm). The first v0.2 placement put the LD2412 placeholder's pins on the display socket's pin column; DRC caught it, and the new check now stops the build before routing.
- Results: ERC 0/0, netlist 140 pins 0 errors, DRC 0 violations / 0 unconnected / 0 parity, 63 signal vias, power 0.6 mm, GND/3V3 0.5 mm.
- 27 Nov 2026 (later): JLCPCB chosen. Silkscreen raised to ≥ 1.0 mm text and ≥ 0.16 mm strokes, Gerbers exported with Protel extensions, "Designed by Luca Turea" added on the back under the logo. Re-routed: ERC 0, DRC 0/0/0.
- Outputs: 1:1 fit-check print (front page + mirrored back page with 50 mm scale bars), assembly drawings for both faces, renders, PRELIMINARY v0.2 gerber zip (the v0.1 zip is deleted).

Still open before any order: the LD2412 socket, the 1:1 fit check with the real parts, socket height, bench tests and current measurements, route review, the fab quote, and explicit approval.

## 28 Nov 2026: LD2412 socket from the seller's dimension drawing

- The placeholder J4 was replaced by `HLK-LD2412_Socket_1x3_1x4` (28 × 11 mm, 3-pin end OUT/GND/+5V, 4-pin end TX/RX/G/3V3, from the drawing). G and 3V3 are not connected. The socket sits on the back below the LD2450, antenna side out.
- First placement put C4 (22 µF, back) over JP6's pin tails (front) and the LD2412 pins under the display pin labels; DRC caught both as silk-over-copper. `check_spacing.py` now also rejects any pin tail under a low part on the other face. C4 was removed (the LD2412 shares C6, about 10 mm away), and C5 sits next to its 5 V pin.
- ERC 0, netlist 140 pins 0 errors, DRC 0 / 0 / 0, all spacing checks pass.
- The first 1:1 print was not at a confirmed 100 %: the fit check (item 18) stays open until the scale bar is measured.

## 28 Nov 2026: ordered

Luca ordered v0.2 at JLCPCB (qty 5, green mask for speed, lead-free HASL). The file was checked at order time, and the open items are recorded in `hardware/manufacturing/ordered-2026-11-28-v0.2/ORDER-RECORD.md`.

## 28 Nov 2026: sensing scope decided

- LD2450 working on the breadboard (UART data at 256000 baud). Web radar view works; `pulse_radar.ino` adds the TFT view and movement-based labels; `pulse_radar_csi.ino` + `csi_tx.ino` add Wi-Fi CSI motion, using the spare ESP32 as transmitter.
- Through-wall localisation was discussed. One ESP32 link gives motion/presence only (one antenna, 20 MHz bandwidth, so ~7.5 m range resolution). Locating people needs many links (radio tomography, 6–8+ nodes), multi-antenna/wideband hardware, or per-room ML training. RuView's claims are unverified.
- Phone-based identification was dropped: it would locate identifiable people, and is only acceptable opt-in.
- **Decision: the project uses Wi-Fi CSI and the two radars only.** Next steps: fix the display, add a radar + CSI "team mode", then maybe a breathing-rate experiment.
