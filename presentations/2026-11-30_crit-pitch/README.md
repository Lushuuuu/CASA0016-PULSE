# Interim crit, 30 Nov 2026: 2-minute pitch

At the crit, PULSE existed as an ordered PCB, a radar working on a breadboard and written but untested firmware. The concept then was **three kinds of radio sensing on one board**, each covering another's blind spot:

| Sensor | Job at that stage | What happened to it later |
|---|---|---|
| LD2450, 24 GHz | Where people are, up to three | Kept: the core of PULSE |
| LD2412, 24 GHz | People sitting still | Kept: holds still people on screen |
| Wi-Fi CSI from the home router | Movement behind walls, without position | Removed in firmware v6.0 when the software was simplified |

The screen was to sum it up in one sentence: *person in view*, *someone still nearby* or *movement out of view*.

## The argument made

- Seeing through walls needs a low frequency (to get through) **and** a wide bandwidth (to measure distance). 24 GHz radars measure distance but do not get through walls; Wi-Fi gets through but cannot place anyone. Military through-wall radars use ultra-wideband in the low GHz range to do both. That trade-off is why PULSE said "movement out of view" instead of drawing a dot.
- Privacy by design: no camera, no identification, nothing saved.
- Proposed next step at the time: test the principle with a LiteVNA (1–6 GHz) as a low-cost wideband radar. This was not pursued; see [`docs/RESEARCH-NOTES.md`](../../docs/RESEARCH-NOTES.md).

## Questions prepared for

Can it see through walls (partly: Wi-Fi motion only); why three sensors; how accurate (not measured yet); what CSI is; person versus object (movement rules, not recognition); privacy; why not a camera; cost; why a custom PCB; how it differs from ESPectre and RuView; why not many ESP32s for through-wall mapping; how military radars work; whether a LiteVNA may be used (only under UCL's licence with supervisor approval).

## Images shown

KiCad 3D renders of the ordered board (green solder mask, as ordered):

| 3D | Top | Bottom |
|---|---|---|
| ![](images/PULSE_pcb_3d.png) | ![](images/PULSE_pcb_top.png) | ![](images/PULSE_pcb_bottom.png) |
