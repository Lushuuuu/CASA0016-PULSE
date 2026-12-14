# Testing

| Folder | Holds |
|---|---|
| [`data/`](data/) | Measurements taken on the real parts during the hardware design: ESP32 5 V pin, row spacing, module dimensions, LD2450 header continuity, LD2450 first data. **Measured data only.** |
| [`protocols/`](protocols/) | How tests are wired and run (breadboard wiring for the v0.2 pin map) |
| [`results/`](results/) | Evaluation results from the test plan below, added once they have been measured |

Nothing in this folder is simulated or estimated. Simulated figures (for example from `tools/fusion_sim`) are always labelled as models and kept out of `data/` and `results/`.

## Evaluation plan: how well does PULSE count people?

**Question:** how often is the number of people PULSE draws the number really there, from 0 to 5 people?

**Setup for every run:** PULSE on its stand or grips, the same room, CLEAR pressed, 3 s wait, then on the laptop:

```bash
python tools/test_analysis/log_test.py --truth <people really there> --seconds 60 --name <run>
```

| Run | People | What they do | Range | Shows |
|---|---|---|---|---|
| empty1 | 0 | Nobody in front | FAR | Ghosts in an empty room |
| empty2 | 0 | Nobody; a door or chair moved once | FAR | Ghosts from objects |
| walk1 | 1 | Walks slowly around the area | NEAR | Basic tracking |
| still1 | 1 | Walks in, then stands still for 50 s | NEAR | Whether still people stay |
| walk2 | 2 | Both walk around | FAR | Two people |
| walk3 | 3 | All walk around | FAR | Up to the LD2450 limit |
| walk4 | 4 | All walk around | FAR | Past the limit |
| walk5 | 5 | All walk around | FAR | Past the limit |
| line3 | 3 | Stand one behind another | FAR | Occlusion |
| range1 | 1 | Walks straight away until the figure is lost | FAR | Maximum range (measured with a tape) |

Then `python tools/test_analysis/analyse.py` writes `results.csv` and `results.png`. Runs with 4 and 5 people are expected to show 3 at most, which is the LD2450's limit.

Also recorded by hand: how long the power bank runs PULSE from full, and whether the web viewer keeps updating at 5 m and 10 m from PULSE.

**Ethics:** every volunteer knows what is being tested and has agreed. Only counts and floor positions are logged, never names or images, and the logs stay on the laptop.
