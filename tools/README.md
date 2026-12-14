# Tools

## test_analysis: measure how well PULSE counts people

PULSE stores nothing itself. For an evaluation session, the laptop records what PULSE reports while you note how many people were really there.

```bash
pip install pyserial pandas matplotlib
cd tools/test_analysis
# PULSE on USB, Arduino Serial Monitor closed. Count the people yourself and pass the number:
python log_test.py --truth 2 --seconds 60 --name walk2
# after all runs:
python analyse.py
```

- `log_test.py` sends `L` to PULSE (test-log mode), saves `runs/<name>_truth<N>.csv` on the laptop, then switches the log off again. Each line holds the time, people drawn, raw LD2450 points, LD2412 state and distances, the range, and up to three positions. There are no names and no images.
- `analyse.py` reads every run and writes `results.csv` and `results.png`: for each run, how often the number drawn was exactly right, too high (ghosts) or too low (missed), and the average drawn, with a line at the LD2450's 3-target limit.

The test plan is in [`../testing/README.md`](../testing/README.md).

## fusion_sim: logic check for the v4/v5 fusion

`fusion_sim.cpp` runs the two-radar fusion of firmware v4.0 to v5.0 (`fusion.h`) on deliberately pessimistic models of the radars: reports that thin out when someone stands still, duplicate targets, a noisy LD2412 disturbed by the LD2450.

```bash
cd tools/fusion_sim
g++ -O2 -std=c++17 -I../../firmware/versions/v5.0_2026-12-07_guided-scan/pulse_handheld fusion_sim.cpp -o fusion_sim && ./fusion_sim
```

It is kept as part of the project's history. Its numbers came from models, not radars, and the fusion it tested made results worse on the real hardware (firmware v5.0). That gap between simulation and hardware is why v6 was rewritten around behaviour checked on the device.

Earlier simulations are in [`fusion_sim/versions/`](fusion_sim/versions/): `1_tracker_sim_2026-12-04` (the v3.0 tracker on its own) and `2_fusion_sim_v4.0_2026-12-04` (the fusion as first committed with v4.0, with its saved output, which a rebuild reproduces exactly).
