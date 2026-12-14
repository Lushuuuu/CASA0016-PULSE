<div align="center">

# PULSE

**A camera-free people sensor: two 24 GHz radars, a live 3D view, and a field-radar body that stands, tilts and turns.**

UCL CASA0016 · Making, Designing & Building Connected Sensor Systems · Luca Turea · December 2026

![PULSE on its tilting stand (CAD render of case v7)](docs/images/hero_stand_operator.png)

<sub>CAD render of case v7. Photos of the printed build go in <code>docs/images/photos/</code>.</sub>

</div>

PULSE senses where people are in a space without a camera and without recording anything. Two millimetre-wave radars look at the room: one finds up to three people and where they stand, the other notices someone who has stopped moving. An ESP32-S3 draws them as figures on a 3D floor, on its own screen and live on any phone that joins its Wi-Fi. Nothing is stored. The positions exist for a tenth of a second and are then replaced.

Everything in this repository was designed for the project: the carrier PCB, the firmware, and the 3D-printed enclosure. Every version of each is kept, with the reason it was made and what it taught.

## Contents

- [What it does](#what-it-does)
- [How it works](#how-it-works)
- [The hardware](#the-hardware)
- [The design](#the-design)
- [Build your own](#build-your-own)
- [Every version](#every-version)
- [Testing](#testing)
- [Limitations](#limitations)
- [Privacy and ethics](#privacy-and-ethics)
- [Repository map](#repository-map)
- [Sources, credits and AI use](#sources-credits-and-ai-use)

## What it does

| | |
|---|---|
| **Senses** | Up to 3 people, with their position on the floor (x, y) to 5 m, and whether a person is still or moving |
| **Shows** | A 3D floor with a standing figure per person on the 2.8" screen, and the same scene live in a phone browser |
| **Records** | Nothing. No camera, no images, no identities, no storage on the device |
| **Controls** | Four buttons: FAR (5 m), NEAR (2.5 m), PAGE (view, help, raw radar data), ACTION = CLEAR (restart after moving) |
| **Runs on** | A USB power bank inside the body |
| **Stands** | On its own two grips, or on a stand that tilts ±25° and turns on its base |

| On the device | On a phone (Wi-Fi `PULSE-radar`, http://192.168.4.1) |
|---|---|
| ![Layout mock-up of the 3D view on the device screen](docs/images/screen_3d_view.png) | ![The live web viewer running in a browser with test data](docs/images/web_viewer.png) |

<sub>Both images show the layout, not real readings. The device image is a mock-up drawn with example people; the web viewer is the real page, run in a headless browser against made-up radar data. Neither is a measurement.</sub>

## How it works

```mermaid
flowchart LR
    subgraph Room
      P1((person)):::p
      P2((person)):::p
    end
    subgraph PULSE
      L50["HLK-LD2450<br/>24 GHz tracking radar<br/>x, y of up to 3 targets, 10 Hz"]
      L12["HLK-LD2412<br/>24 GHz presence radar<br/>nobody / moving / still + distance"]
      ESP["ESP32-S3<br/>clean-up rules<br/>3D renderer<br/>web server"]
      INA["INA219<br/>radar + display power"]
      TFT["2.8in ILI9341<br/>3D view"]
      BTN["4 buttons"]
    end
    PHONE["Phone or laptop<br/>live 3D viewer"]
    P1 -. echo .-> L50
    P2 -. echo .-> L50
    P1 -. echo .-> L12
    L50 -- "UART 256000" --> ESP
    L12 -- "UART" --> ESP
    INA -- I2C --> ESP
    BTN --> ESP
    ESP -- SPI --> TFT
    ESP -- "own Wi-Fi AP<br/>JSON every 100 ms" --> PHONE
    classDef p fill:#1f3f8a,color:#fff,stroke:#1f3f8a
```

**Why two radars.** The LD2450 measures *where* people are, but like most radars it finds them by what changes, so it stops reporting someone who stands still. The LD2412 measures only distance, but it is built to sense the tiny movements of a still person (breathing, posture). PULSE keeps a still person on screen while the LD2412 still senses someone at that distance, and hides LD2450 points when the LD2412 has said "nobody" for 3 seconds.

**The clean-up rules**, all small enough to test on the device:
1. A point must appear in 3 frames before it is drawn, and disappears 0.5 s after its last report.
2. Points more than 57° off-axis are not drawn: the edge of the view is where reflections appear.
3. A point within 10° of a person and at least 0.5 m behind them is treated as a reflection of that person.
4. ACTION = CLEAR restarts the LD2450 and waits 2.5 s for it to settle after PULSE is moved.

**Why it must be still.** Radar sees movement relative to itself. Carried in the hand, every wall and chair moves relative to PULSE, and both radars report ghosts. This finding (firmware v6.1) shaped both the software (the CLEAR button) and the body (it stands on its grips or sits on a stand).

Full detail: [firmware/README.md](firmware/README.md) and [docs/DESIGN.md](docs/DESIGN.md).

## The hardware

| Part | Role |
|---|---|
| ESP32-S3 DevKitC-1 N16R8 (Diymore) | Microcontroller, Wi-Fi access point and web server |
| Hi-Link HLK-LD2450 | 24 GHz tracking radar: x, y, speed of up to 3 targets |
| Hi-Link HLK-LD2412 | 24 GHz presence radar: moving / still and distance |
| 2.8" ILI9341 TFT (Hailege, XPT2046 touch) | Operator screen |
| INA219 breakout | Measures the current drawn by the radars and the display (on-screen readout planned for v6.4) |
| Custom carrier PCB v0.2, 120 × 80 mm | Every module plugs straight in, with no cables between them; four buttons on the front |
| USB power bank, 97 × 64 × 10.5 mm | Power, inside the body |

<p align="center">
<img src="docs/images/pulse_carrier_top.png" width="45%" alt="Carrier PCB, front"> <img src="docs/images/pulse_carrier_bottom.png" width="45%" alt="Carrier PCB, back">
</p>

The carrier PCB was generated entirely from a Python design table with KiCad 9, checked with ERC and DRC (0 errors), and manufactured by JLCPCB. Its footprints were drawn from ruler and multimeter measurements of the real modules. Details: [hardware/README.md](hardware/README.md).

### Schematic

**Simplified schematic** (every connection on the board as built, one wire per signal; also as [PDF](docs/images/schematic/pulse_simplified_schematic.pdf) and [SVG](docs/images/schematic/pulse_simplified_schematic.svg)):

[![Simplified PULSE schematic: ESP32-S3 with the display, buttons, LD2450, LD2412 and INA219, and the power path](docs/images/schematic/pulse_simplified_schematic.png)](docs/images/schematic/pulse_simplified_schematic.png)

<sub>Drawn by [`make_simplified_schematic.py`](docs/images/schematic/make_simplified_schematic.py) from the KiCad netlist and the build notes.</sub>

**Full KiCad schematic:**

[![Carrier PCB v0.2 schematic: ESP32-S3, both radars, INA219, display and buttons](docs/images/schematic/pulse_carrier_v0.2_schematic.png)](docs/images/schematic/pulse_carrier_v0.2_schematic.png)

<sub>The schematic of the board as ordered (KiCad 9, exported 28 Nov 2026; click to enlarge, or open the [PDF](hardware/pcb/kicad/outputs/pulse_carrier_schematic.pdf)). Two notes printed on the sheet were not updated before ordering: the title block still says "preliminary", and design note 5 still calls J4 a placeholder, although J4 had been redrawn from the LD2412 seller's drawing.</sub>

| Block | Connects |
|---|---|
| [ESP32-S3 DevKitC-1](docs/images/schematic/mcu_esp32.png) | Plugs in on the back; powers everything from its USB 5 V pin |
| [LD2450 and LD2412 radars](docs/images/schematic/radars_ld2450_ld2412.png) | LD2450 on J5: 5 V, GND, UART to GPIO15/16. LD2412 on J4: 5 V, GND, UART to GPIO17/18, OUT to GPIO8 |
| [INA219 and I²C](docs/images/schematic/ina219_i2c.png) | In series between +5V and +5V_MEAS, so it measures both radars and the display; I²C on GPIO41/42 |
| [ILI9341 display](docs/images/schematic/display_ili9341.png) | SPI on GPIO9 to 14, touch CS on GPIO47; JP5 selects the backlight, JP6 the shared MISO |
| [5 V rail](docs/images/schematic/power_5v_rail.png) | Bulk and decoupling capacitors |
| [Buttons](docs/images/schematic/buttons.png) | GPIO4 to 7, active low |

## The design

![Inside: section through the body](docs/images/v7_inside_section.png)

The body takes its form from field radars. Through-wall radars are held in two hands and kept steady; ground-surveillance radars sit on tripods. PULSE only works while it is still, so it has the same two still modes: it stands on its two grips, or the grips drop into a stand as pivots, so it can be tilted and locked with the blue knobs, and turned on the base.

- **A radar window designed for 24 GHz.** The white front plate is a separate part, printed flat at 3.7 mm: half a wavelength of 24 GHz in PLA, the thickness at which the wave passes with the least reflection. It is printed solid (100 % infill) and in white, because black filament is usually coloured with carbon black, which can absorb some of the signal.
- **Colour has a meaning.** Blue marks only what you touch or what moves: grips, buttons, tilt knobs, the turning puck and the ring that opens the body.
- **Short screws only.** Every joint is designed so the same short M3 screws (6 or 8 mm) cut their own thread in 2.5 mm pilot holes at least 10 mm deep. There are no inserts or nuts.
- **Checked before printing.** A script tests every part against every PCB component (positions taken from the KiCad footprints), the power bank, the USB plug, the LD2450 with its cable, every other part, and the full tilt range of the stand.

![Case evolution, v1 to v7](docs/images/case_evolution.png)

It took seven versions to get here: three boxes around the electronics, three rounds of concepts, and the final design. See [enclosure/versions](enclosure/versions/README.md).

## Build your own

1. **PCB.** Order `hardware/pcb/manufacturing/PULSE_carrier_v0.2_PRELIMINARY_gerbers.zip` (2 layers, 1.6 mm, any colour) and solder the parts in [hardware/bom](hardware/bom/pulse_carrier_bom.csv), in the order of the [soldering guide](docs/assembly/README.md). Connect the LD2450 with its own cable to J5 holes 1, 2, 4 and 7 (the v0.2 header footprint does not match the module).
2. **Firmware.** Arduino IDE with the Espressif ESP32 core (developed with 4.0.0), board *ESP32S3 Dev Module*, PSRAM *OPI*, flash *16MB*, libraries *Adafruit ILI9341* and *Adafruit GFX*. Upload [firmware/pulse_handheld](firmware/pulse_handheld/). Step by step: [firmware/README.md](firmware/README.md).
3. **Case.** Print the 14 parts in [enclosure/print](enclosure/print/) (black about 400 g, white about 90 g, blue about 50 g); the radar plate at 100 % infill. Assemble with 34 M3 × 8 screws. Guide: [enclosure/README.md](enclosure/README.md).
4. **Use.** Set PULSE down, press CLEAR, choose NEAR or FAR. To watch from a phone, join `PULSE-radar` (password `pulse1234`) and open http://192.168.4.1.

## Every version

Each version is a complete, runnable folder with a README saying why it was made, what changed and what it taught.

| Area | Versions | Current |
|---|---|---|
| [Firmware](firmware/versions/README.md) | P1, P2, P2.1, P2.2 (breadboard prototypes), v1.0, v1.1, v2.0, v3.0, v4.0, v4.1, v5.0, v6.0, v6.1, v6.2, v6.3 | **v6.3** |
| [PCB](hardware/pcb/versions/README.md) | v0.1, v0.1b, v0.1c, v0.2 | **v0.2** (manufactured) |
| [Case](enclosure/versions/README.md) | v1, v2, concepts A to E, v3, v3.1, v4, v5, v6, v7 | **v7** |

The full dated story, decision by decision, is in [docs/TIMELINE.md](docs/TIMELINE.md); the routes that were researched and not built are in [docs/RESEARCH-NOTES.md](docs/RESEARCH-NOTES.md). The most important lesson came from firmware v5: a strict fusion rule built on radar data that had never been checked on this hardware made results worse. v6 rewrote the program around the parts that had been proven to work, and every rule added after that was small enough to test on the device.

## Testing

PULSE has a test mode for evaluation. Type `L` in the Serial Monitor and it prints one CSV line per second (people drawn, raw radar points, LD2412 state, positions). The scripts in [tools/test_analysis](tools/test_analysis/) record a run with the true number of people and turn a set of runs into accuracy figures and a chart.

The test plan (10 runs of 60 s, with 0 to 5 consenting volunteers, plus range and occlusion) is in [testing/README.md](testing/README.md). Results go in `testing/results/` once they have been measured. No result in this repository is simulated or estimated unless it is labelled as such.

## Limitations

These are shown openly, because they are part of understanding the device ([docs/LIMITATIONS.md](docs/LIMITATIONS.md)):

- It tracks **at most 3 people**: a limit of the LD2450.
- It **must be still** to sense.
- **Reflections** from walls, metal and furniture can appear as people. The rules above reduce them but cannot remove all of them.
- A **person directly behind another** is hidden, because a body blocks 24 GHz.
- The two radars **share the 24 GHz band** about 2 cm apart and can disturb each other.

## Privacy and ethics

- **Nothing is stored** on the device: no log, no recording, no download (a rule since firmware v1.1).
- There is **no camera** and **no identity**: a person is a point on the floor.
- The web viewer runs on PULSE's own Wi-Fi network and is not connected to the internet.
- Identifying or locating people through their phones was considered and **rejected**.
- Use it only with people who **know they are being sensed** and have agreed. Test sessions log positions only, with no names.

## Repository map

```
PULSE/
├── firmware/
│   ├── pulse_handheld/        current firmware (v6.3)
│   ├── versions/              every firmware version, P1 to v6.3, each with a README
│   └── tests/                 bench test sketches (each radar, the screen, the INA219)
├── hardware/
│   ├── pcb/                   current carrier PCB (v0.2): KiCad project, libraries, outputs, Gerbers
│   │   ├── generator/         Python scripts that generate the KiCad project
│   │   └── versions/          v0.1, v0.1b, v0.1c, v0.2
│   ├── bom/                   bill of materials
│   └── verification/          every pin and dimension checked against datasheets and the real parts, with photos
├── enclosure/
│   ├── cad/                   parametric CadQuery model of the v7 case, fit check, renders, exporter
│   ├── print/                 14 print-ready STL files + assembled STEP
│   ├── renders/
│   └── versions/              every case version, v1 to v7
├── tools/
│   ├── test_analysis/         record test runs and compute accuracy
│   └── fusion_sim/            simulators for the v3 tracker and the v4/v5 fusion (models, not measurements)
├── testing/                   protocols (incl. breadboard wiring), measured data, results
├── presentations/             interim crit (30 Nov) and final presentation (16 Dec)
└── docs/                      timeline, design rationale, research notes, limitations, references, AI use
    ├── assembly/              step-by-step soldering guide with photos of the real board
    └── images/
```

## Sources, credits and AI use

- Radar protocols: Hi-Link HLK-LD2450 and HLK-LD2412 user manuals and serial protocol documents.
- Libraries: Adafruit ILI9341 and Adafruit GFX; Espressif arduino-esp32 (WiFi, WebServer, ESPmDNS).
- Radome thickness: the half-wavelength window rule, e.g. Kozakoff, D.J. (2010) *Analysis of Radome-Enclosed Antennas*, 2nd edn. Artech House.
- Form references: hand-held through-wall radars and tripod ground-surveillance radars.

Full list: [docs/REFERENCES.md](docs/REFERENCES.md). How generative AI was used in this project is declared in [docs/AI_USE.md](docs/AI_USE.md).

## Licence

Software (firmware, tools, CAD and generator scripts): [MIT](LICENSE). Hardware design files, case models, images and documentation: [CC BY 4.0](LICENSE-hardware.md).

## Author

**Luca Turea**, UCL Centre for Advanced Spatial Analysis (CASA), 2026.
