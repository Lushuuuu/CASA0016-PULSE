# Simulation 1: tracker check (4 Dec 2026)

The first computer simulation, written when firmware v3.0's tracker was glitchy on the device. It runs the LD2450 tracker (track matching, smoothing, confirmation, coasting, still/static labels) against a short scripted scene and prints each confirmed track plus a summary (lost frames, ID changes, ghost frames shown, tracks made).

```bash
g++ -O2 -std=c++17 tracker_sim.cpp -o tracker_sim && ./tracker_sim
```

The radar is replaced by scripted reports, so this checks the logic only. It was never committed in the working repository; it is kept here because it led to simulation 2.
