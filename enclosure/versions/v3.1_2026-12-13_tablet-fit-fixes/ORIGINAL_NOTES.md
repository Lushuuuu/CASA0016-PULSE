# PULSE case v3: "tablet wedge" (Bambu Lab P2S, white PLA)

The power bank sits on the left under a sloped grip, and the screen sits in a raised head. The case has:
- bolt details and range ticks on the screen head;
- a guarded button bar labelled FAR / NEAR / PAGE / ACTION;
- PULSE, BY LUCA TUREA and a heartbeat line on the front;
- grip grooves on the slope, armour pieces and vents on the right;
- a radar window on the back;
- a kickstand.

The two halves snap together with no screws.

Outside size: about 196 × 107 × 48 mm. That's 52 mm including the visor, and the width includes the cable clips on the top edge.

## Files (folder `print_tablet/`)

| File | How it lies on the plate | Supports |
|---|---|---|
| `pulse_tablet_fit_test.stl` | as loaded (posts down) | **Tree, on build plate only** |
| `pulse_tablet_front_shell.stl` | as loaded (open side down) | **Tree, on build plate only** |
| `pulse_tablet_back_shell.stl` | as loaded (back face down) | **Off**; set **Bottom shell layers = 19** |
| `pulse_tablet_kickstand.stl` | as loaded (flat) | Off |
| `pulse_tablet_button_plungers_x4.stl` | as loaded (caps down) | Off |

**Don't rotate any part and don't use Auto-orient.** The files are already the right way up.

## Bambu Studio steps (each print)

1. **Printer:** **Bambu Lab P2S 0.4 nozzle**. **Plate:** Textured PEI. **Filament:** your white PLA (Bambu PLA Basic or Generic PLA).
2. **Process:** **0.20mm Standard @BBL P2S**.
3. Drag the file(s) in and press **A** to arrange.
4. **Strength** tab: **Wall loops = 3**, **Sparse infill density = 15%**, **Sparse infill pattern = Gyroid**.
5. **Support** tab, *only* for the front shell and the fit test:
   - **Enable support** = on
   - **Type** = **tree(auto)**
   - **On build plate only** = on
6. **Back shell only:** **Strength** tab, **Bottom shell layers = 19**. This makes the radar window solid.
7. **Slice plate**, check the preview, then **Print plate** and **Send**.

**Removing supports:** the front shell's supports are all inside. Let it cool, then pull them out with pliers, starting from the edges. Nothing inside needs to look nice. Just make sure no support is left in the 4 button holes or on the 4 posts.

## Order

1. **Fit test** (`pulse_tablet_fit_test.stl` + the 4 plungers). Put it on the board with the posts' pins in the corner holes. Check that:
   - the screen picture fits the window;
   - the frame doesn't touch the glass (paper test);
   - each button clicks.
2. **Back shell** (no supports, bottom shell layers 19).
3. **Front shell** (tree supports) and the **kickstand**.

## Assembly

1. **Kickstand.** Lay the leg in the recess on the back of the power bank side, hinge end at the top. Push a piece of 1.75 mm filament (about 65 mm) into the small hole in the **left edge**, near the top, through the leg until it stops. Cut it flush.
2. **LD2450.** Press it into its cradle behind the radar window, antenna side (no parts) facing the window and cable plug on the left. Run the cable between the guide pins to its pins on the board.
3. **Plungers.** Drop the 4 plungers into the button holes from inside the front shell, flange end last.
4. **Board.** Lay it screen-down into the front shell, with the post pins in the 4 corner holes.
5. **Close.** Press the back shell on until all 6 snaps on the top and bottom edges click.
6. **Power bank.**
   - Slide it **up into the left side from the opening in the bottom edge**, with its USB-C port at the top.
   - Plug the cable into the bank through the hole in the top edge.
   - Run the cable along the top edge through the 3 clips and into the ESP32's USB-C (the slot on the right of the top edge).
   - With the cable plugged in, the bank can't slide out.

**Opening the case:** push each snap in through its slot on the top or bottom edge with a small flat screwdriver, and lift the front off.

## Checked in CAD

- **No unintended collisions** between the case and a model of the board, screen, ESP32, both radars, the INA219, the LD2450 plugs, the front parts and the power bank. The bank and the ESP32 plug paths are clear.
- **Kickstand:** it opens to about 25°.
- **Radar spacing:** the window is 3.7 mm (half a wavelength in PLA). The LD2450 sits 6.25 mm behind it, and the power bank is beside the radars, not behind them.

## Measurements the design relies on

- Screen glass about 18 mm above the board.
- Switch tips 5 mm above the board.
- Deepest back part 20.4 mm below the board front.
- Power bank 97 × 64 × 10.5 mm, port in the middle of a short end.

All of these are named settings at the top of `cad/pulse_tablet.py`.
