# Design rationale

The decisions that shaped PULSE, and the reason for each.

## Sensing people without a camera

| Option | Sees | Problem for this project |
|---|---|---|
| Camera | Who, where, what they do | Records identities; depends on light |
| PIR sensor | "Something warm moved" | No position, no count, misses still people |
| Wi-Fi CSI (tried, P2 to firmware v5) | "Something moved" along a link, even through walls | Motion only; needs a still device and calibration; position would need many links |
| **24 GHz radar (chosen)** | Position and movement of people, in the dark, through thin plastic | Reflections; a limited number of targets; works only while the sensor is still |

Radar gives positions without identity, so it suits a privacy-preserving occupancy sensor. Wi-Fi CSI was built and tested, then removed in firmware v6, because it added a sensor that could not be checked reliably and could not say where anyone was.

## Two radars, each covering the other's gap

- **HLK-LD2450**: x and y on the floor and the speed of up to three targets, ten times a second. It finds people by movement, so a person who stands still fades from its reports.
- **HLK-LD2412**: only "nobody / moving / still" and a distance, but it is designed to sense the small movements of a still person.

The current firmware uses each for what it does reliably: positions from the LD2450, and from the LD2412 only its own built-in decision. Firmware v4 and v5 tried a deeper fusion using the LD2412's per-gate energies; it worked in simulation and failed on the device, because the energy data had never been verified on this module. See [the firmware versions](../firmware/versions/README.md).

## Why PULSE must be still, and what that changed

A radar separates people from the room by what changes between frames. When the radar itself moves, every wall and chair changes, and it reports them as targets. This was found with firmware v6.1, and it changed both the software and the hardware:

- **Software:** the CLEAR button restarts the LD2450 and waits for it to settle at a new spot; the HELP page tells the user to set PULSE down.
- **Hardware:** the final body is a field instrument with two still modes. It stands on its grips, or the grips become the pivots of a tilting, turning stand. The two-handed grip is borrowed from through-wall radars, and the stand from tripod-mounted ground-surveillance radars.

## A radar window designed for 24 GHz

Plastic in front of a radar reflects part of the signal. The reflection is smallest when the wall is a whole number of half wavelengths thick inside the material:

- free-space wavelength at 24 GHz: λ₀ = c / f ≈ 12.5 mm;
- PLA relative permittivity εr ≈ 2.8, so the wavelength inside it is λ = λ₀ / √εr ≈ 7.5 mm;
- half a wavelength: **≈ 3.7 mm**.

The white plate is printed flat, so its thickness comes from the layer count and not from wall settings, and printed at 100 % infill so the wave meets solid plastic. It is white because black filament is usually coloured with carbon black, which can absorb at microwave frequencies. The LD2450 antenna sits 6.25 mm behind the plate's inside face.

## A board with no cables

The carrier PCB was designed so every module plugs straight in: the screen on the front, facing the user; the ESP32, both radars and the INA219 on the back, the radars facing the room. Each footprint was drawn from measurements of the delivered module. The LD2450 header was checked for wiring (a beep test) but its fit was never checked physically: the 1:1 paper check was still open when the board was ordered. It was the one part that did not fit, and it is connected by its own cable.

## Nothing stored

From firmware v1.1 onwards PULSE has no log, no recording and no download. The live web viewer is served by PULSE on its own network. Evaluation data is recorded only on demand, on the laptop, during a test with volunteers who have agreed (`L` key and `tools/test_analysis`).

## Interface

- **Four buttons, one job each**, with the job printed on the screen right above each button: FAR, NEAR, PAGE and ACTION (CLEAR). Earlier firmware gave the buttons different jobs on different pages, and users got lost.
- **One main view**: people as standing figures on a 3D floor, which reads at a glance. The radars measure floor position only; the figures' height is drawn.
- **A TEST page** shows each radar's raw output, so anything odd can be traced to a sensor rather than to the rules.
- **Colour on the body**: blue only on the parts you touch or that move.

## Joints that work with any short M3 screw

Only short M3 screws (4, 6 and 8 mm) were available. Every joint is designed so 6 and 8 mm screws hold: 2.5 mm pilot holes at least 10 mm deep, and never more than 3 mm of material under the head, so an M3 × 8 always has at least 5 mm of thread in the plastic.
