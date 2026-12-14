# Simulation 2: two-radar fusion for firmware v4.0 (4 Dec 2026)

The simulation committed with firmware v4.0. It runs `fusion.h` from [`firmware/versions/v4.0…`](../../../../firmware/versions/v4.0_2026-12-05_radar-fusion/) on pessimistic models of both radars, in nine scenes: a still person, an empty room with a reflection (with and without "learn the room"), two people crossing, a person already still at start-up, the device being moved, a still person for 3 minutes, and two comparisons (LD2450 alone, LD2412 without gate energies).

```bash
g++ -O2 -std=c++17 -I../../../../firmware/versions/v4.0_2026-12-05_radar-fusion/pulse_handheld fusion_sim.cpp -o fusion_sim && ./fusion_sim
```

`model_output_2026-12-04.txt` is the output saved on 4 Dec. Rebuilding the file above reproduces it exactly. It is **model output, not measurements**. In the model, fusion kept a still person "placed" 99% of the time against 21% for the LD2450 alone; on the real hardware the fusion did not deliver this (see firmware v5.0), because the LD2412's per-gate data on this module did not behave like the model.

The later revision for v5.0 is [`../../fusion_sim.cpp`](../../fusion_sim.cpp).
