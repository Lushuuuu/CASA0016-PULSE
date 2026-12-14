# PULSE enclosure v7: Shield + tilting stand

<p align="center">
<img src="renders/v7_stand_operator.png" width="49%" alt="Operator side on the stand"> <img src="renders/v7_stand_radar.png" width="49%" alt="Radar side on the stand">
</p>

The **Shield** is the device: a two-handed body with the screen and buttons facing the operator and a white radar plate facing the room. It stands on its own two grips. The **stand** is optional. It holds the Shield by its grips, which act as pivots: the blue knobs lock the tilt (±25°) and the top of the stand turns on the base. To use the Shield on its own, take out the two knob screws and lift it out by the handles.

All parts are in [`print/`](print/), already lying the right way for printing. [`print/PULSE_v7_assembly.step`](print/PULSE_v7_assembly.step) is the whole assembly for any CAD program.

## Why it looks like this

- **Shape from field radars.** Through-wall radars are held in two hands and kept steady; ground-surveillance radars sit on tripods. PULSE only works while it is still (see the firmware), so it has the same two still modes: standing on its grips, or aimed from the stand.
- **A white radar plate.** A separate part, printed flat so its thickness is exact: 3.7 mm, half a wavelength of 24 GHz in PLA (λ₀ = 12.5 mm, εr ≈ 2.8), where the wave passes with the least reflection. It is white because black filament is usually coloured with carbon black, which can absorb some of the signal, and it is printed solid. The LD2450 antenna sits 6.25 mm behind its inside face.
- **Blue means "touch or moves".** Grips, buttons, tilt knobs, the turning puck and the ring you unscrew to open the body.
- **Screws only where they do a job.** Short M3 screws cut their own thread in the plastic. There are no inserts or nuts.

## Inside

<p align="center">
<img src="renders/v7_inside_section.png" width="49%" alt="Section through the body"> <img src="renders/v7_inside_open.png" width="49%" alt="Body opened, electronics labelled">
</p>

The PCB sits on four posts behind the screen window, with the buttons under the screen. The power bank lies on the floor of the body under the PCB; its cable leaves through an opening at the lower right and enters the ESP32 through a slot in the top edge, because the ESP32's USB-C ports are on the PCB's top edge. The LD2450 clips into a cradle on the inside of the radar plate. Both ends of the cradle are open, so its cable plug and pin header are free.

## Checked before printing

[`cad/check_shield.py`](cad/check_shield.py) models the electronics from the KiCad footprint positions and tests:

- every case part against every PCB component (display and glass, headers and capacitors on the front; ESP32, LD2412, INA219, J5 and tall capacitors on the back);
- the power bank, the USB-C plug, and the LD2450 with its cable plug and pin header at either end;
- every pair of case parts;
- the Shield in the stand through -25° to +25° of tilt.

Last result: **all clear**. [`cad/export_shield.py`](cad/export_shield.py) also checks every part for regions that would print floating in mid-air in its STL orientation: none.

## Print list

Bambu Lab P2S, 0.4 mm nozzle, 0.20 mm Standard, textured PEI plate, 3 walls, 15 % infill unless noted.

| File | Colour | Qty | Notes |
|---|---|---|---|
| `01_body_BLACK` | black | 1 | Operator face down, no supports |
| `02_radar_plate_WHITE` | **white** | 1 | **100 % infill.** Outside face down, no supports |
| `03_radar_ring_BLUE` | blue | 1 | Face down, no supports |
| `04_screen_hood_BLACK` | black | 1 | Flange down, no supports |
| `05` / `06_handle_left/right_BLACK` | black | 1 + 1 | Tree supports, on build plate only (needed only under the pivot stub) |
| `07` / `08_grip_sleeve_left/right_BLUE` | blue | 1 + 1 | Slides over the grip bar; a drop of glue if loose |
| `09_button_plunger_BLUE_x4` | blue | 4 | |
| `10_tilt_knob_BLUE_x2` | blue | 2 | |
| `11_stand_bracket_BLACK` | black | 1 | Lying flat, 234 mm long |
| `12_turn_puck_BLUE` | blue | 1 | |
| `13_stand_hub_BLACK` | black | 1 | 10 % infill is enough |
| `14_stand_leg_WHITE_x3` | white | 3 | |

**Filament (estimated by the exporter):** black about 400 g, white about 90 g, blue about 50 g. With 0.2 mm layers the slicer may make the plate 3.6 or 3.8 mm thick; that is fine.

## Screws: short M3 only

Every hole is designed for an M3 to cut its own thread: 2.5 mm pilot holes at least 10 mm deep, and no more than 3 mm of material under the screw head, so the screw always bites. **M3 × 8 everywhere is best**; M3 × 6 also holds where marked. Tighten until snug and stop: plastic threads strip if forced.

| Joint | Qty | Screw | Clamped | Thread in plastic |
|---|---|---|---|---|
| PCB onto its 4 posts (from the back of the PCB) | 4 | M3×8 (×6 ok) | 1.6 mm PCB | 6.4 mm |
| Hood onto the body (from inside) | 4 | M3×8 (×6 ok) | 2.5 mm wall | 5.5 mm |
| Handle arms onto the body (from inside) | 8 | M3×8 (×6 ok) | 2.5 mm wall | 5.5 mm |
| Blue ring + plate onto the body | 8 | M3×8 (×6 ok) | 2 mm ring | 6 mm |
| Tilt knobs onto the pivot stubs | 2 | M3×8 | 2.5 mm knob | 5.3 mm |
| Turn puck under the bracket | 2 | M3×8 | 3 mm | 5 mm |
| Legs into the hub (from underneath) | 6 | M3×8 | 3 mm | 5 mm |

Total: 34 screws, 24 without the stand. M3 × 4 is too short for every joint.

## Assembly

1. **Handles.** Screw both handles on from inside the body (4 screws each), using a long screwdriver across the empty body. Push the blue sleeves onto the grip bars, with the hole over the stub.
2. **Hood.** Screw it on from inside (4 screws).
3. **Plungers.** Drop the 4 blue plungers in from inside, cap first, through the button holes.
4. **PCB.** Lay it on its 4 posts, display towards the screen window, and screw it down through its corner holes from the back.
5. **Power bank.** Lay it on the floor of the body under the PCB, port at the right-hand end (the opening in the lower right corner).
6. **LD2450.** Push it between the two rails on the inside of the white plate, antennas facing the plate, until the clips snap over its back edges. The cable plug can be at either end. If people appear on the wrong side of the screen, set `MIRROR_LEFT_RIGHT` in the firmware. Connect its cable to J5.
7. **Plate and ring.** Put the plate on with its small TOP key upwards, the blue ring over it, and fit 8 screws.
8. **Power cable.** Plug the cable into the bank (lower right opening) and into the ESP32 through the slot in the top. A short right-angle USB-C cable looks tidiest.
9. **Stand.** Screw the legs into the hub and the puck under the bracket, then drop the puck into the hub.
10. **Shield onto the stand.** Lower the pivot stubs into the open notches of the bracket and screw the knobs on.

## Regenerating the files

The model is parametric [CadQuery](https://cadquery.readthedocs.io/) Python. Every size is a named constant at the top of `cad/pulse_shield.py`.

```bash
pip install cadquery trimesh shapely manifold3d pyvista
cd enclosure/cad
python3 check_shield.py      # fit check (prints RESULT: ALL CLEAR)
python3 export_shield.py     # print-oriented STLs + STEP into ../print, island check, filament estimate
python3 render_shield.py     # renders into ../renders
python3 render_inside.py     # section, plan and opened views
```

`pulse_case.py` (from case v1) provides the small `box` and `cyl` helpers.

## Earlier versions

![Case evolution](../docs/images/case_evolution.png)

[`versions/`](versions/README.md) has every case from v1 to v7 with its CAD scripts, renders, STL files where it was printed, and the reason it changed.
