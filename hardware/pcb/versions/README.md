# PCB versions

Each folder is a complete KiCad 9 project as it stood at that version, with its outputs. The board went from a reference-drawing guess (v0.1) to a design built from measurements of the real parts (v0.2), and the requirement changed on the way from cables to plug-in modules.

| Version | Date | What it is | Status |
|---|---|---|---|
| [v0.1](v0.1_2026-11-24_first-layout/) | 24 Nov 2026 | First carrier layout (preliminary) | Never ordered |
| [v0.1b](v0.1b_2026-11-24_chosen-modules/) | 24 Nov 2026 | Chosen modules | Never ordered |
| [v0.1c](v0.1c_2026-11-25_purchased-parts/) | 25 Nov 2026 | Redesigned around the purchased parts | Never ordered (Git tag `v0.1c` in the working repository) |
| [v0.2](v0.2_2026-11-28_plug-in-ORDERED/) | 27 to 28 Nov 2026 | Plug-in carrier (ordered and built) | Manufactured: JLCPCB, 28 Nov 2026, 5 boards, green mask, lead-free HASL |

**v0.3 (planned, not drawn):** replace J5 with a footprint that matches the measured LD2450 header, or a 1x4 cable header; series resistors (100 to 330 ohm) on the radar UART lines; a bigger gap between the two 24 GHz radars. See `../../verification/hardware-verification.md`.
