# Research notes: options considered and not built

PULSE ended up as two 24 GHz radars, a screen and a phone viewer. Many other routes were looked at along the way. This page records them, why each was set aside, and what it taught, so the final design can be read against the alternatives. Figures here are from desk research at the time, not from measurements; check each source again before citing it in the report.

## Where the idea came from

The starting image was the heartbeat sensor in the *Call of Duty* games: a handheld screen that shows nearby people as dots without seeing them. PULSE asks how much of that a student can build honestly with off-the-shelf radio sensors, and says plainly where the fiction ends.

## Seeing through walls (28 to 30 Nov)

| Option | What it would give | Why it was set aside |
|---|---|---|
| Wi-Fi CSI, one link (built: prototypes P2 to P2.2, firmware v1 to v4) | Motion somewhere along the link, through walls | No position. Removed in v6.0 to make the software testable |
| Wi-Fi radio tomography with many ESP32s | Rough positions through walls | Published systems needed dozens of nodes (one used 34) for about 1 m accuracy; a few boards give only coarse zones |
| Several 24 GHz radars triangulating | Better coverage | 24 GHz barely gets through walls, so more radars do not solve the wall problem |
| Wideband radar built from a LiteVNA (1 to 6 GHz) | Distance through internal walls, in principle | Roughly £150–200 and a research project of its own; it transmits, so it would need UCL licensing and supervisor approval. Proposed at the crit as a next step, not pursued |
| A research-style through-wall radar (MIT Lincoln Laboratory design) | Real through-wall imaging | Estimated £1.5–4.5k in parts and far beyond the module's scope |
| Commercial UWB through-wall radar (e.g. Camero Xaver) | What PULSE imitates | Proprietary and restricted. Used only as a reference for the physics (low frequency plus wide bandwidth) and, later, for the case form |
| Locating people through their phones | Positions and identities | Rejected: it would identify people, which conflicts with the privacy aim |

The lesson carried into the design: getting through a wall needs a low frequency, measuring distance needs a wide bandwidth, and cheap sensors have one or the other.

## Other sensors considered

| Sensor | Why considered | Why not used |
|---|---|---|
| AMG8833 8×8 thermal array | Confirm that a radar target is a warm body | Not bought; a candidate for a later version |
| DFRobot SEN0521 (5.8 GHz) | Lower frequency, better through materials | Presence only, no position |
| RCWL-0516 (about 3.2 GHz Doppler) | Very cheap motion sensing | On/off output only |
| LD2450 Bluetooth antenna socket | Some projects fit an antenna to it | The u.FL socket is for the module's Bluetooth link to the phone app, not the radar. The radar antennas are printed on the board (1 transmit, 2 receive). PULSE reads the radar by wire, so no antenna is needed |
| LD2412 for position | It was in the kit | It has one transmit and one receive antenna, so it gives distance only, never direction. It is used for stillness, not position |

## Related projects compared

- **ESPectre** (Wi-Fi CSI motion), the **ESPHome** `ld2450`/`ld2412` components and an **LD2450 security** project were compared with PULSE's firmware to find improvements.
- Another student's **Attendance-o-meter** (CASA0014) was looked at because it also counts people. Nothing was taken from it.
- **RuView** was reviewed and not adopted ([review](references/2026-11-28-ruview-review.md)).

## Ideas noted for later

- A radar "mirror" (aiming the radar off a reflective surface to see round a corner).
- Doorway counting: PULSE across a door, counting in and out.
- Wi-Fi tripwires between two fixed boards.
- Footstep sensing through the floor.
- An accelerometer so PULSE pauses and clears itself while it is being moved.
- Switching off the LD2450's Bluetooth at start-up, to remove its 2.4 GHz transmissions next to the ESP32's Wi-Fi (offered, not implemented).

## Development notes

- The firmware was developed with arduino-esp32 core 4.0.0. If a newer or older core gives compile errors, core 3.3.x was the suggested fallback.
- The Arduino IDE adds a declaration for every function near the top of a sketch. Twice (v3.0 and v4.1) a type used in those declarations was defined further down, which failed to compile. Types used by functions now sit at the top of the file.
