# PULSE handheld firmware: v6.2

**v6.2 adds:**
- **Live web viewer:** join the Wi-Fi `PULSE-radar` (password `pulse1234`) and open http://192.168.4.1, or http://pulse.local. It shows the same 3D view, updated 10 times a second, and has a "show raw radar points" button. Nothing is recorded.
- **ACTION = CLEAR:** use it after moving PULSE. It wipes the screen, restarts the LD2450 and waits 2.5 s.
- **PAGE now cycles:** VIEW, then HELP, then TEST, then back to VIEW.
- **The LD2412 is back on.**

The radars only work while PULSE is not moving. Put it down, press CLEAR, then watch.

## v6 (simple)

**v6 is a fresh, short program.** It replaces v4 and v5. Wi-Fi/CSI, the web page, the power monitor and the fusion layer are all removed. Only `pulse_handheld.ino` is needed; `fusion.h` is no longer used.

- **LD2450:** its targets are drawn as people on the 3D floor, using the same reading code as the first test sketch, which worked. A point needs 3 frames before it is drawn and disappears 0.5 s after its last report.
- **LD2412:** only its own built-in decision (nobody / moving / still + distance) is used.
  - Someone standing still, whom the LD2450 loses, stays on screen while the LD2412 sees someone at the same distance.
  - If the LD2412 has said "nobody" for 3 s, LD2450 points are hidden. Set `LD2412_CAN_HIDE = false` to switch this off.
- **No commands are sent to the radars** unless you type one in the Serial Monitor: `1` / `3` set LD2450 single/multi-target mode, `Z` `Z` resets both radars to factory settings.
- **Buttons:** FAR (5 m), NEAR (2.5 m), HELP, TEST. TEST shows each radar's raw output, unfiltered.

v4 and v5 sent settings to the radars, which the radars keep: LD2450 multi-target mode with the zone filter off; LD2412 0.5 m gates and engineering mode. `Z` `Z` undoes all of them.

---
# PULSE handheld firmware v4 (radar fusion)

One program for the whole device: LD2450 + LD2412 radars, Wi-Fi CSI, INA219, display, buttons. Nothing is saved.

Files: `pulse_handheld.ino` (device, display, Wi-Fi) and `fusion.h` (how the two radars are combined). Keep both in this folder.

## Why v4

In v3, a person standing still in front of the device disappeared. The LD2450 stops reporting people who stand still (a well-known limit of this radar), and v3 deleted a track 0.7 s after the last report. v3 also labelled anyone who had been still for 30 s as "static?" and stopped counting them.

v4 uses the LD2412 to fill that gap. The LD2412 measures energy in 14 distance gates and picks up the tiny movements of a still person (breathing, posture).

## How the two radars are combined

1. **Where (LD2450).** Reports go into a tracker. It predicts where each person will be, matches each report to the nearest track, and needs 3 reports before showing a track. Older tracks win close calls. A second report right next to a tracked person is treated as the radar splitting one person in two, and is ignored.
2. **Still there? (LD2412).** For each track, the firmware checks the LD2412 gates at the track's distance (one gate either side). Energy above the learned background counts as *support*.
3. **Kept tracks.** Sometimes the LD2450 stops reporting a track. If that track was slow and not at the edge of the view, it is **kept at its last position** for as long as the LD2412 supports it. On screen it is shown as a pulsing ring labelled `still*`.
4. **Reflections.** A track is marked `static?` and not counted in two cases:
   - It has not moved for 20 s and the LD2412 saw nothing at its distance for 20 s.
   - The LD2450 reported it steadily for 20 s without the small wobble a person has.
5. **The LD2412 sees someone the LD2450 can't place.** This is energy at a distance where there is no track, lasting 1 s. It is drawn as a dashed arc reading "someone ~1.8 m, no position", and the bottom line says SOMEONE STILL NEAR or MOVEMENT NEARBY.
6. **Interference.** Two 24 GHz radars side by side disturb each other; the LD2412 reads higher while the LD2450 runs. So the LD2412 isn't judged against fixed thresholds. It learns each gate with nobody there, **with the LD2450 running**:
   - **At start-up:** 6 s, carefully. Gates louder than the factory level are skipped, in case someone is standing there.
   - **While running:** quiet gates keep adjusting.
   - **Gates next to a track are never learned**, so a person can't be learned away.
7. **Device moving.** When energy rises in most gates at once, the device itself is moving (hand-held). The screen shows HOLD THE DEVICE STILL and nothing new is reported.

The idea of using the LD2450 for position and an LD24xx for stillness comes from published designs (Apollo R PRO-1, atomic14, SHS-Z2M-Presence). The per-gate "learn the room" idea comes from CYD-Human-Detector. The code here is written for PULSE.

## Radar settings sent at start (once each power-up)

| Radar | Setting | Why |
|---|---|---|
| LD2450 | multi-target mode | Tracks up to 3 people. |
| LD2450 | zone filter off (only if one was saved with the HLK app) | A saved zone can hide people. |
| LD2412 | 0.5 m gates instead of 0.75 m | It then sees from 0.5 m (not 0.75 m) and measures distance more finely, up to 7 m. Set `LD2412_HALF_METRE_GATES = false` to skip. |
| LD2412 | nearest gate = 1 (only if it was higher) | A higher setting would make the radar ignore people close to the device. |
| LD2412 | engineering mode (energy per gate) | Needed for the fusion. |

The LD2412 stores the gate size and the nearest gate in its own memory, so these are written once. These are radar settings; no sensed data is stored. The STATUS page shows what each radar answered.

## What the screen means

| Bottom line | Meaning | From |
|---|---|---|
| PERSON IN VIEW / 2 PEOPLE IN VIEW | Tracked people, including still ones kept by the LD2412. | LD2450 + LD2412 |
| SOMEONE STILL NEAR / MOVEMENT NEARBY | LD2412 energy at a distance where there is no track. | LD2412 |
| MOVEMENT OUT OF VIEW | Wi-Fi motion while neither radar has seen anyone for 2 s. | Wi-Fi CSI |
| HOLD THE DEVICE STILL | The device itself is moving. | LD2412 |
| ALL QUIET | Nothing detected. | all |

**Dot styles:**
- Filled: moving.
- Ring with a hole: still.
- Pulsing ring (`still*`): kept by the LD2412.
- Grey ring: `static?` or `object?` (too fast for a person).

**FUSION page:** each LD2412 gate has two bars, still energy (blue) and moving energy (orange).
- The white tick is the learned threshold.
- A dark column means a track is there.
- A triangle marks each track's gate.
- A box marks an LD2412-only detection.
- A yellow dot means the gate hasn't been learned yet.

## Buttons

| Screen | UP / DOWN | BACK |
|---|---|---|
| RADAR | range 3 m / 6 m | mirror left/right |
| FUSION | — | **learn the room**: everyone out of view for 10 s |
| WI-FI | — | recalibrate (room still for 10 s) |
| STATUS | — | restart the tracker |

SELECT (or a tap on the screen) goes to the next page.

Serial keys (115200 baud):
- `s`: next page
- `r`: range
- `m`: mirror
- `l`: learn the room
- `c`: Wi-Fi recalibrate
- `d`: debug line once a second (tracks, LD2412 support, LD2412-only)
- `g`: gate line (energy minus threshold per gate)

These lines are shown only, never saved.

## First test

1. Upload. Watch the Serial Monitor for `# LD2450: …` and `# LD2412: …`. They show what each radar accepted.
2. Stay out of view for the first 6 s, if you can.
3. Open FUSION. With nobody in front, every bar should sit below its white tick. If some don't, press BACK, step out of view and wait 10 s.
4. Walk in, stop 1 m in front and stand still for a minute. On RADAR you should stay on screen. When the LD2450 drops you, the ring changes to `still*`.
5. If you are lost anyway, type `d` and `g` and send the lines. They show whether the LD2412 had energy at your distance.

## Simulation (logic check, not a measurement)

`tools/fusion_sim/fusion_sim.cpp` runs the same `fusion.h` on simple radar models. They are deliberately pessimistic:
- The LD2450 thins out its reports 2.5 s after someone stops and stops reporting them after 8 s.
- It sometimes reports one person twice.
- The LD2412 has a noise floor raised by the LD2450, plus random spikes.

| Scenario | People placed on screen |
|---|---|
| Standing still 1.2 m in front for 60 s, LD2450 alone (= v3) | 21 % of the time |
| Same, v4 fusion | 99 % |
| Same, v4 when the LD2412 gives no gate energies (fallback) | 99 % |
| Still 3 min at 2.5 m | 99 % |
| Two people walking and crossing | 98 %, 1 identity change in 53 s |
| Still person already there at start, LD2450 never reports them | not placed, but "someone still ~1.8 m" 100 % |
| Empty room, a reflection the LD2450 keeps reporting | shown as "still" for 20 s, then `static?` |

These numbers come from models, not from the real radars. The real test is step 4 above.

Build: `g++ -O2 -std=c++17 -I../../firmware/pulse_handheld fusion_sim.cpp -o fusion_sim && ./fusion_sim`.

## Limits (say these honestly)

- The LD2412 gives distance only. A still person the LD2450 never tracked has a distance but no direction.
- A still person that only the LD2412 sees fades after a few minutes as the background slowly adjusts. People with a track are never learned away.
- If someone is in view while you press "learn the room", they are learned as background.
- Wi-Fi sensing needs the device to stay still.

## Setup

1. Install **Adafruit ILI9341** and **Adafruit GFX Library**.
2. Board settings:
   - Board: **ESP32S3 Dev Module**
   - PSRAM: **OPI PSRAM**
   - Flash size: **16MB**
   - Partition scheme: default
3. Set `WIFI_SSID` / `WIFI_PASS` (2.4 GHz). Leave them empty for beacon mode with `csi_tx`.
4. Upload. Keep the room still for 10 s while the Wi-Fi calibrates.

## Status

- Passed a syntax check against stand-in headers and the logic simulation. It has not yet been compiled with the real ESP32 toolchain or run on the device.
- LD2412 engineering-frame byte positions and command codes follow the ESPHome `ld2412` driver. LD2450 commands follow the ESPHome `ld2450` driver.

## v4.1: screen flip and 3D page
- **Hold PAGE for 1 second** (or send `f` over Serial) to turn the picture 180 degrees. This is kept in RAM only, so it resets on reboot. To change the default, edit `bool screenRot3 = true;`.
- **3D page** (after RADAR): the same tracked people, shown standing on a perspective floor seen from behind and above. FAR, NEAR and ACTION (mirror) work as they do on RADAR. A dashed "curtain" shows a person the LD2412 can range but the LD2450 has no position for.
- The LD2450 measures position on the floor only (X/Y). The height of the figures is drawn, not measured.

## v5: one 3D screen, clear buttons, fewer misreads
**Using it**
- Switch it on, point it at the room and keep the area in front empty while it says GETTING READY (about 15 s). It is learning what the empty room looks like.
- The bottom of the screen shows what each button does, right above it:
  - FAR: look up to 5 m.
  - NEAR: look up to 2.5 m. Best for a demo.
  - HELP: what the picture means and a check of every sensor. Press again to go back.
  - SCAN: learn the empty room again. Do this when you move to a new place.
- Every button press shows a short message saying what happened.

**Why it misreads less.** A person is only drawn when all of these are true:
- the LD2450 has followed them steadily for 1 second;
- the LD2412 has energy at the same distance;
- they are inside the chosen range and not at the very edge of the view;
- they are not directly behind someone already shown (that is a reflection).

Someone standing still with no sign of life for 8 s is removed. In the simulator (`tools/fusion_sim`), with many ghosts, extra people on screen dropped from 82 s to 3 s per 90 s run, while real people were still shown 94–99% of the time. These are models, so test it in the demo room.

**If someone real is not shown:** send `d` over Serial at 115200. Every second, each radar point is printed with the reason it is hidden (for example "LD2412 does not agree"). Send me that line.

**Settings at the top of the .ino:** `SCREEN_UPSIDE_DOWN`, `MIRROR_LEFT_RIGHT`, `RANGE_FAR_MM` / `RANGE_NEAR_MM`, `KEY_X` (moves the on-screen labels if they don't sit exactly above the buttons).
