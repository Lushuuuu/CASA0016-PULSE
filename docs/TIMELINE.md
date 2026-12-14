# Development timeline

How PULSE got from a first PCB layout to a working, enclosed device, in the order it happened. Each entry links to the version folder that holds the files as they were at the time.

## The idea

The starting image was the heartbeat sensor from the *Call of Duty* games: a handheld screen that shows nearby people without seeing them. PULSE set out to build an honest version of it with off-the-shelf radio sensors. → [`RESEARCH-NOTES.md`](RESEARCH-NOTES.md)

## 24 Nov: a first carrier board

- **PCB v0.1** generated with KiCad 9 from a Python design table. The ESP32 footprint followed Espressif's reference drawing, with a dual-row socket because the row spacing of a third-party board was unknown. Of two layouts, the one with the ESP32 turned 180° (USB at the top edge, antenna over a keep-out) routed every net first time. A small A* router was written for the project because the downloaded autorouter could not run. ERC 0, DRC 0. → [`hardware/pcb/versions/v0.1…`](../hardware/pcb/versions/v0.1_2026-11-24_first-layout/)
- The modules were chosen and UK manufacturers shortlisted. **PCB v0.1b** redrew the display header from Adafruit's own board file. → [`v0.1b`](../hardware/pcb/versions/v0.1b_2026-11-24_chosen-modules/)

## 25 Nov: the parts that actually arrived

- The parts bought differed from the plan: a Diymore copy of the DevKitC-1, a red Hailege ILI9341 module, an LD2450 with a cable, an LD2412. **PCB v0.1c** was redesigned around them, with pin headers for the radar cables, and enlarged to 120 × 80 mm with at least 1.5 mm between parts for hand soldering. → [`v0.1c`](../hardware/pcb/versions/v0.1c_2026-11-25_purchased-parts/)

## 27 Nov: measure everything, then "no cables"

- Bench checks on the real parts: the ESP32's 5 V pin was dead (0.14 V) until its IN-OUT jumper was bridged (4.83 V); the row spacing measured 25.40 mm; the display header order matched; the LD2450's 2×4 header was beep-tested against its socket. → [`testing/data/`](../testing/data/)
- New requirement: **no cables between the board and the modules.** Footprints for the display, LD2450 and INA219 were built from ruler and multimeter measurements, so every module plugs straight in. Two clashes between parts on opposite faces were caught by an automatic spacing check added to the build.

## 28 Nov: PCB ordered, first radar data, privacy decided

- **PCB v0.2** ordered from JLCPCB (5 boards). The LD2412 socket came from the seller's drawing. Open items were recorded at order time. → [`v0.2`](../hardware/pcb/versions/v0.2_2026-11-28_plug-in-ORDERED/)
- The LD2450 sent its first frames to the ESP32 on a breadboard. **P1** drew its targets on the screen and in a browser. → [`P1`](../firmware/versions/P1_2026-11-28_pulse-radar/)
- **P2, P2.1, P2.2** added Wi-Fi CSI motion sensing, first with a second ESP32 as a beacon, then by pinging the home router, then as a combined summary. → [`P2`](../firmware/versions/P2_2026-11-28_radar-csi-beacon/)
- Through-wall localisation was researched and rejected: one Wi-Fi link gives motion only, and locating people needs many links or specialised hardware. The claims of the RuView project could not be verified ([review](references/2026-11-28-ruview-review.md)). Locating people through their phones was rejected because it would identify them.
- A breadboard wiring protocol matching the v0.2 pin map was written so the modules could be tested before the boards arrived. → [`testing/protocols/`](../testing/protocols/breadboard-wiring-v0.2.md)
- **Firmware v1.0** combined all sensors for the PCB, including recording to flash. **v1.1**, the same day, removed every form of saving: nothing about the people sensed is stored. → [`v1.1`](../firmware/versions/v1.1_2026-11-28_no-saving/)

## 28 to 30 Nov: research and the interim crit

- Ways of seeing through walls were compared: Wi-Fi tomography with many boards, several radars, a wideband radar built from a LiteVNA, research and military through-wall radars. None fitted the module's scope; the physics lesson (low frequency to get through, wide bandwidth to measure distance) shaped what PULSE claims. Other sensors (thermal array, 5.8 GHz and 3 GHz modules) were set aside. → [`RESEARCH-NOTES.md`](RESEARCH-NOTES.md)
- **30 Nov: interim crit.** A 2-minute pitch of the three-sensor concept, with KiCad renders of the ordered board. → [`presentations/2026-11-30_crit-pitch/`](../presentations/2026-11-30_crit-pitch/)

## 30 Nov to 3 Dec: the second radar

- The project was compared with another student's people-counting project; nothing was taken from it. A risk review flagged the missing measured results and scope creep.
- The LD2412 arrived and was wired straight to the ESP32 for testing. It gives distance only (one receive antenna), so it was given the job of noticing still people rather than placing them.

## 3 to 4 Dec: the board arrives

- Bench test sketch for both radars, with an automatic LD2412 baud-rate search. → [`firmware/tests/`](../firmware/tests/)
- The PCBs arrived with no visible defects. Every module fitted except the LD2450, whose 2×4 header did not match the footprint; it was connected with its own cable to four of the J5 holes, with no firmware change. → [`verification`](../hardware/verification/hardware-verification.md)
- The board was soldered one part at a time from a photo guide; with no jumper cap available, JP5 got a wire link. → [`docs/assembly/`](assembly/README.md)
- **Firmware v2.0** drew a radar-style picture; **v3.0** added a tracker against flicker; **v4.0** fused the two radars so that still people stayed on screen, tested in a simulator first. → [`tools/fusion_sim/versions/`](../tools/fusion_sim/versions/) → [`firmware/versions/`](../firmware/versions/README.md)

## 5 Dec: the first cases

- **Case v1**, a snap-fit handheld with a 3.7 mm radar window tuned to 24 GHz. A printed fit-test frame checked the screen, posts and buttons, and the button plungers were lengthened once the switches turned out to be 5 mm tall, not 7 mm. **Case v2** added a chamfered front, a labelled button deck and a pulse trace. → [`enclosure/versions/`](../enclosure/versions/README.md)
- Five outside concepts (A to E) were rendered. The tablet wedge, with the power bank beside the board, was chosen and built as **case v3**, printed and assembled.

## 7 Dec: the software turning point

- **v4.1** introduced the 3D view. **v5.0** answered user testing ("too complicated", confusing buttons, misreads) with one screen, labelled buttons and a strict two-radar rule. On the device it was worse: ghosts when nobody was there, real people missed. The rule depended on LD2412 data that had never been checked on this module.
- **v6.0** rewrote the program around what had been proven to work: the LD2450 reader from the first test sketch and the LD2412's own built-in decision. Wi-Fi CSI, fusion and all radar configuration were removed.
- **v6.1** ran the LD2450 alone to isolate the remaining misreads, and revealed why they happened: **radar sees change, so when PULSE moves, the whole room looks like movement.** PULSE has to be set down to sense.
- **v6.2** followed from that: a CLEAR button to restart after moving, a live web viewer on PULSE's own Wi-Fi so it can be watched from a distance, and the LD2412 back on to hold still people.

## 13 Dec: ghosts, fit, and a new form

- The marking criteria were read and a plan for the final presentation was drawn up: a reliable demo, measured evidence with 0 to 5 people, and honest limits. → [`presentations/`](../presentations/README.md)
- **v6.3** added two small rules against reflections (edge of view, behind someone) and a test-log mode for the evaluation, with scripts to turn test runs into accuracy figures. → [`tools/test_analysis`](../tools/test_analysis/)
- **Case v3.1** fixed the printed case's tight fit in the CAD (0.2 mm clearances raised to 0.4 to 0.7 mm).
- The form was rethought around how PULSE has to be used. Three concept rounds (v4: Wedge Mk2, Sentinel; v5: Instrument, Field unit; v6: Shield, Sentry) moved from boxes to field-radar references. The combination of the two-handed Shield and the tilting Sentry mount, concept H, was chosen.
- **Case v7** built H as 14 printable parts in black, white and blue, around the exact component positions from the KiCad footprints, joined with short M3 screws, and checked automatically for collisions, stand tilt and printability.

## 14 Dec: the cable

- A photo of the cabled LD2450 showed its cradle on the radar plate would block the cable plug and pin header. The cradle was reopened at both ends and the fit check extended to model the plug and header. → [`enclosure/`](../enclosure/README.md)

## Next

- Firmware v6.4: show the INA219 power measurement in the web viewer.
- Run the evaluation plan with 0 to 5 volunteers ([`testing/`](../testing/README.md)).
- PCB v0.3: a correct LD2450 footprint, series resistors on the radar UART lines, more distance between the radars.
