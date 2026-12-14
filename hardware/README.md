# PULSE hardware

The electronics are off-the-shelf modules on a custom carrier PCB. The carrier was designed so that every module plugs straight in, with no cables between them: the screen and buttons on the front, the microcontroller and both radars on the back, facing the room.

<p align="center">
<img src="../docs/images/pulse_carrier_top.png" width="45%" alt="Carrier PCB, front"> <img src="../docs/images/pulse_carrier_bottom.png" width="45%" alt="Carrier PCB, back">
</p>

## Schematic

**Simplified schematic** (every connection on the board as built, one wire per signal; also as [PDF](../docs/images/schematic/pulse_simplified_schematic.pdf) and [SVG](../docs/images/schematic/pulse_simplified_schematic.svg)):

[![Simplified PULSE schematic: ESP32-S3 with the display, buttons, LD2450, LD2412 and INA219, and the power path](../docs/images/schematic/pulse_simplified_schematic.png)](../docs/images/schematic/pulse_simplified_schematic.png)

<sub>Drawn by [`make_simplified_schematic.py`](../docs/images/schematic/make_simplified_schematic.py) from the KiCad netlist and the build notes.</sub>

**Full KiCad schematic:**

[![Carrier PCB v0.2 schematic: ESP32-S3, both radars, INA219, display and buttons](../docs/images/schematic/pulse_carrier_v0.2_schematic.png)](../docs/images/schematic/pulse_carrier_v0.2_schematic.png)

<sub>The schematic of the board as ordered (KiCad 9, exported 28 Nov 2026; click to enlarge, or open the [PDF](pcb/kicad/outputs/pulse_carrier_schematic.pdf)). Two notes printed on the sheet were not updated before ordering: the title block still says "preliminary", and design note 5 still calls J4 a placeholder, although J4 had been redrawn from the LD2412 seller's drawing.</sub>

| Block | Connects |
|---|---|
| [ESP32-S3 DevKitC-1](../docs/images/schematic/mcu_esp32.png) | Plugs in on the back; powers everything from its USB 5 V pin |
| [LD2450 and LD2412 radars](../docs/images/schematic/radars_ld2450_ld2412.png) | LD2450 on J5: 5 V, GND, UART to GPIO15/16. LD2412 on J4: 5 V, GND, UART to GPIO17/18, OUT to GPIO8 |
| [INA219 and I²C](../docs/images/schematic/ina219_i2c.png) | In series between +5V and +5V_MEAS, so it measures both radars and the display; I²C on GPIO41/42 |
| [ILI9341 display](../docs/images/schematic/display_ili9341.png) | SPI on GPIO9 to 14, touch CS on GPIO47; JP5 selects the backlight, JP6 the shared MISO |
| [5 V rail](../docs/images/schematic/power_5v_rail.png) | Bulk and decoupling capacitors |
| [Buttons](../docs/images/schematic/buttons.png) | GPIO4 to 7, active low |

## The current board: carrier v0.2

| | |
|---|---|
| Size | 120 × 80 mm, 2 layers, FR-4 1.6 mm, 1 oz copper |
| Parts | 39 footprints, all through-hole, on both faces, spaced at least 1.5 mm apart for hand soldering |
| Checks | ERC 0 errors; DRC 0 violations, 0 unconnected, 0 schematic-parity issues |
| Made by | JLCPCB, ordered 28 Nov 2026 (5 boards, green mask, lead-free HASL); arrived 4 Dec 2026 |
| Files | [`pcb/kicad/`](pcb/kicad/) KiCad 9 project · [`pcb/libraries/`](pcb/libraries/) footprints and symbols · [`pcb/kicad/outputs/`](pcb/kicad/outputs/) schematic and assembly PDFs · [`pcb/manufacturing/`](pcb/manufacturing/) the Gerber zip as ordered, with the order record |

Open `pcb/kicad/pulse_carrier/pulse_carrier.kicad_pro` in KiCad 9 or newer. The schematic is one A3 sheet: [`pulse_carrier_schematic.pdf`](pcb/kicad/outputs/pulse_carrier_schematic.pdf).

### Power

```
USB-C (power bank) ─► ESP32 DevKit ─ 5V ─► INA219 shunt ─► 5V_MEAS ─┬─► LD2450
                           │                                          ├─► LD2412
                           └─ 3V3 ─► INA219 logic, pull-ups, buttons  └─► display
```

The INA219 sits in series with everything the ESP32 powers, so it measures the radars and the display together. Fit a link on JP1 only when the INA219 is not plugged in.

### Assembly notes

- Polarised capacitors C1, C6 and C8: the long leg goes in the square pad.
- JP5: a jumper on pins 1–2 turns the backlight on. JP6: leave open. On the built board there was no jumper cap, so JP5 is a short wire link from the square pad (pin 1) to the middle pad (pin 2), which does the same job.
- The display module is fed 5 V from the carrier and uses its own regulator, so the **J1 pads on the display module stay open** (bridging J1 is only for running it from 3.3 V).
- **What was fitted:** C1 (47 µF), C6 and C8 (22 µF) hold the 5 V rail steady when the radars and the backlight draw current; the 100 nF capacitors C2, C5, C7, C9 and C14 sit next to the modules' supply pins. R1–R6 and C10–C13 were left unfitted on the built board and it works without them; the firmware uses the ESP32's internal pull-ups for the buttons (`INPUT_PULLUP`). The order used is in the [soldering guide](../docs/assembly/README.md).
- The ESP32's 5 V pin on the Diymore board is dead until its IN-OUT solder jumper is bridged (measured: 0.14 V before, 4.83 V after; `testing/data/2026-11-27_esp32_5v_pin.csv`).
- **LD2450:** its 2×4 header does not match the J5 footprint. Solder pins into J5 holes 1 (5 V), 2 (ESP TX → radar RX), 4 (ESP RX ← radar TX) and 7 (GND), and connect the module with its own cable. In the v7 case the module sits in a cradle on the radar plate.

## Generated, not drawn

The whole KiCad project (library, schematic, placement, routing) is produced by Python scripts in [`pcb/generator/`](pcb/generator/) from one design table (`design.py`). Every pin assignment in it is traced to a source in the verification record. The scripts include a small A* router and a spacing checker that stops the build when parts on opposite faces clash. Once the board is edited by hand in KiCad, the KiCad files become the master.

## Verified against the real parts

[`verification/hardware-verification.md`](verification/hardware-verification.md) lists every pin, dimension and electrical assumption, where it came from (datasheet, seller drawing, measurement), and whether it was confirmed on the real part. The measurements are in [`../testing/data/`](../testing/data/), and the photos in [`verification/photos/`](verification/photos/).

## Bill of materials

**Carrier PCB:** [`bom/pulse_carrier_bom.csv`](bom/pulse_carrier_bom.csv).

**Whole device:**

| Item | Qty | Notes |
|---|---|---|
| Carrier PCB v0.2 | 1 | Gerbers in `pcb/manufacturing/` |
| ESP32-S3 DevKitC-1 N16R8 (Diymore, two USB-C) | 1 | Bridge the IN-OUT jumper |
| Hi-Link HLK-LD2450 | 1 | With its 4-wire cable |
| Hi-Link HLK-LD2412 | 1 | |
| 2.8" ILI9341 SPI TFT, red module with XPT2046 touch (Hailege) | 1 | Touch is not used |
| INA219 breakout | 1 | |
| 6 mm tactile switches | 4 | |
| Capacitors, resistors, headers, jumpers | — | Listed in the PCB BOM |
| USB power bank, about 97 × 64 × 10.5 mm, USB-C | 1 | Fits the v7 body floor |
| Short USB-C to USB-C cable (right-angle is tidiest) | 1 | Power bank to ESP32 |
| M3 screws, 8 mm (6 mm works where noted) | 34 | 24 without the stand |
| PLA: black about 400 g, white about 90 g, blue about 50 g | — | See `../enclosure/README.md` |

## Earlier boards

[`pcb/versions/`](pcb/versions/README.md) has every board revision (v0.1, v0.1b, v0.1c, v0.2) as a complete KiCad project, with the reason for each change. Planned fixes for a v0.3 are listed there.
