# Firmware versions

Every firmware version is kept here as it was when it was current, so any of them can be flashed again. The prototypes (P) ran on a breadboard; v1.0 onwards target the carrier PCB v0.2 pin map.

The software story in one line: features were added until the program could not be tested on the hardware (v4, v5), then it was rewritten around the parts that had been proven to work (v6), and only then extended again, one testable rule at a time (v6.2, v6.3).

| Version | Date | What it is | Key lesson |
|---|---|---|---|
| [P1](P1_2026-11-28_pulse-radar/) | 28 Nov 2026 | pulse_radar: first LD2450 picture | The LD2450 does not report people who stand still. |
| [P2](P2_2026-11-28_radar-csi-beacon/) | 28 Nov 2026 | pulse_radar_csi: radar + Wi-Fi CSI (beacon mode) | One Wi-Fi link senses motion, not position. |
| [P2.1](P2.1_2026-11-28_radar-csi-one-device/) | 28 Nov 2026 | pulse_radar_csi v2: one-device mode | Through-wall localisation needs far more hardware; phone-based identification rejected. |
| [P2.2](P2.2_2026-11-28_radar-csi-team-mode/) | 28 Nov 2026 | pulse_radar_csi: team mode | One summary line reads better than two raw views. |
| [v1.0](v1.0_2026-11-28_all-sensors/) | 28 Nov 2026 | Handheld firmware: all sensors in one program | On-device recording conflicts with the privacy aim. |
| [v1.1](v1.1_2026-11-28_no-saving/) | 28 Nov 2026 | Nothing is saved | Nothing is stored on the device. |
| [v2.0](v2.0_2026-12-04_radar-page/) | 4 Dec 2026 | Radar-style display | Raw targets flicker and jump. |
| [v3.0](v3.0_2026-12-04_tracker/) | 4 Dec 2026 | Target tracker | Still people vanish. |
| [v4.0](v4.0_2026-12-05_radar-fusion/) | 4 to 5 Dec 2026 | Two-radar fusion | Built on LD2412 data never checked on this module. |
| [v4.1](v4.1_2026-12-07_3d-view/) | 7 Dec 2026 | 3D view and screen flip | Height on screen is drawn, not measured. |
| [v5.0](v5.0_2026-12-07_guided-scan/) | 7 Dec 2026 | One screen, clear buttons, strict rule | Worse on the hardware: untestable complexity is a liability. |
| [v6.0](v6.0_2026-12-07_simple-rewrite/) | 7 Dec 2026 | Simple rewrite | Small, testable rules beat clever ones. |
| [v6.1](v6.1_2026-12-07_ld2450-only/) | 7 Dec 2026 | LD2450 only | PULSE must be set down: when it moves, the whole room looks like movement. |
| [v6.2](v6.2_2026-12-07_web-viewer/) | 7 Dec 2026 | Live web viewer and CLEAR | Ghosts come from the edges of the view and from behind people. |
| [v6.3](v6.3_2026-12-13_ghost-rules/) | 13 Dec 2026 | Ghost rules and test log (current) | Hiding reflections behind a person also hides a real person there. |

Planned next: **v6.4** shows the INA219 power measurement (voltage, current, power) in the web viewer, because it cannot be seen on the device.
