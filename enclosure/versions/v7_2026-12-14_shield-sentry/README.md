# Case v7: Shield + tilting stand (current)

| | |
|---|---|
| Date | 13 to 14 Dec 2026 |
| Status | **Current design** |
| Files | The current files live one level up, in [`enclosure/`](../../): `cad/`, `print/`, `renders/`, and `print/PULSE_v7_assembly.step` |

**Why this version:** concept H turned into printable parts, sized around the exact PCB and component positions taken from the KiCad footprints, and joined with the short M3 screws available (4, 6 and 8 mm).

## What changed

- 14 printable parts in three colours: black body, hood, handles and stand; a white radar plate; blue parts for everything you touch or that moves.
- Screw holes that work with any M3 length: 2.5 mm pilot holes at least 10 mm deep, and never more than 3 mm of material under the head, so an M3x8 bites at least 5 mm.
- An automated fit check (`cad/check_shield.py`): every part against every PCB component, the power bank, the USB plug, the LD2450 with its cable plug and pin header, every other part, and the stand through -25 to +25 degrees of tilt.
- Every part checked for floating regions in its print orientation.
- 14 Dec: the LD2450 cradle on the radar plate was reopened at both ends so the cable plug and the pin header are free (found from a photo of the cabled module).

[All case versions](../README.md) · [Current case](../../README.md)
