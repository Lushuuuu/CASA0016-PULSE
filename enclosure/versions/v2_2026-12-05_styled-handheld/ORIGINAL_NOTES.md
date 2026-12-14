# PULSE case v1 (Bambu Lab P2S, white PLA)

A handheld case with a waisted grip, a chamfered front, a recessed button deck with engraved labels (FAR, NEAR, PAGE, ACTION), a shadow line where the halves meet and a pulse trace above the logo. The power bank goes in the grip, the radars look out of a window in the back, the two halves snap together with no screws, and a kickstand folds out of the back.

Outside size: 133 × 155 × 48 mm (width includes the cable clips; the grip is 106 mm wide).

## Parts to print

| File | Print it | Settings that matter |
|---|---|---|
| `pulse_fit_test_frame.stl` | **first** | Screen face down. About 30–40 min. Checks the screen window, button positions and board posts before you print the big parts. |
| `pulse_front_shell.stl` | screen face down on the plate | No supports. |
| `pulse_back_shell.stl` | back (radar window) down on the plate | No supports. **Bottom shell layers: 19** (≈3.8 mm), so the radar window prints solid. |
| `pulse_button_plungers_x4.stl` | caps down | 0.12 mm layers for smooth caps. |
| `pulse_kickstand.stl` | flat | — |

General settings: white PLA, 0.2 mm layers, 3 walls, 15 % gyroid infill. Use the textured PEI plate if you want a matte texture on the front and back.

Two short bridges print without support: the top of the USB-C slot (33 mm) and the kickstand recess (44 mm). Any slight sag is hidden.

**Don't use silk, metallic, glitter or carbon-fibre filament for the back shell.** The particles in them block the radars.

You also need a piece of your 1.75 mm filament, about 85 mm long, as the kickstand hinge pin.

## Fit test (do this first)

1. Lay the board on the table, screen up.
2. Put the fit-test frame over it so the four posts land on the board's four corner holes. The small pins go into the holes.
3. Check these four things:
   - The screen picture is fully inside the window, with no black bar cut off on any side.
   - The frame sits flat on its posts and doesn't press on the screen glass. You should be able to see a small gap.
   - With the plungers dropped into their holes, each one clicks its button when pressed and pops back up.
   - Nothing on the front of the board hits the frame.
4. If any check fails, send a photo. The design is parametric, so a fix is quick.

## Assembly

1. **Kickstand.** Lay the leg in its recess on the back, with the hinge end at the top. Push the filament piece in through the small hole in the left side of the grip, through the leg, until it stops. Cut it flush. If it's stiff, open the hole in the leg with a 2 mm drill.
2. **LD2450.** Press it into the cradle inside the back shell (the low frame below the radar window). The side with no parts on it (the antenna side) faces the window. Put the cable plug on the left, so the cable runs up the left side between the guide pins to the board.
3. **Plungers.** Drop the four plungers into the button holes from inside the front shell, flange end last.
4. **Board.** Lay the board screen-down into the front shell. The small pins on the four posts go into the corner holes.
5. **Close.** Line up the back shell, plug the LD2450 cable onto its pins, and press the halves together all round until every snap clicks (9 snaps).
6. **Power bank.** Slide it up into the grip from the opening at the bottom, port end to the right. Plug the USB-C cable into the bank through the hole in the right side of the grip. Run the cable up the right side through the three clips and into the ESP32 at the top. With the cable plugged in, the bank can't slide out.

**Opening the case:** push each snap barb in through its slot in the side with a small flat screwdriver, and lift the front off.

**Firmware:** the screen is now drawn the right way up with the buttons below it (`setRotation(3)`), and the buttons match the engraved labels: FAR = 6 m range, NEAR = 3 m, PAGE = next page, ACTION = that page's action. Re-upload the sketch. If left and right on the radar page are swapped once the LD2450 is in its cradle, press BACK on the RADAR page.

## Radar notes

- The radar window in the back is a flat, solid area 3.7 mm thick. That's half a wavelength at 24 GHz in PLA, where the plastic is close to see-through for the radar. Don't paint or label that area; the small groove around it marks where it is.
- The LD2450 sits 6.25 mm behind the window (half a wavelength in air).
- The LD2412 is about 12 mm behind the window. That's set by the board stack.
- The power bank's metal case is more than 19 mm below the ESP32's Wi-Fi antenna, and nothing metal is behind the radars.

## Things that came from measurements

Check these with the fit test and on the first full print:
- screen glass about 18 mm above the board
- button tips 7 mm above the board
- deepest part on the back 20.4 mm below the board's front
- power bank 97 × 64 × 10.5 mm, with its USB-C in the middle of one short end

All of these are named settings at the top of `cad/pulse_case.py`.

## Files

- `cad/pulse_case.py`: parametric model (CadQuery). Run `python3 pulse_case.py`.
- `cad/check.py`: checks every case part against a model of the board, display, ESP32, radars and power bank. Last run: no unintended overlaps. The kickstand stops at about 25°.
- `cad/render.py`: exports STL/STEP to `print/` and renders the pictures in `renders/`.
- `print/`: STL files to print, plus STEP files for editing in other CAD tools.
