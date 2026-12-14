"""Turn PULSE test runs into numbers and a chart for the presentation and report.

    pip install pandas matplotlib
    python analyse.py            (reads every runs/*_truth<N>.csv)

For each run: how often the number of people drawn was exactly right, too high (ghosts) or too low
(missed people), and the average number drawn. Writes results.csv and results.png.
"""
import glob, os, re
import pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

rows = []
for path in sorted(glob.glob("runs/*_truth*.csv")):
    m = re.search(r"(.+)_truth(\d+)\.csv$", os.path.basename(path))
    name, truth = m.group(1), int(m.group(2))
    d = pd.read_csv(path)
    d = d[d.raw50 >= 0]                                   # skip seconds where the LD2450 sent nothing
    if len(d) == 0:
        continue
    rows.append(dict(run=name, truth=truth, seconds=len(d),
                     exact=100 * (d.drawn == truth).mean(),
                     too_many=100 * (d.drawn > truth).mean(),
                     too_few=100 * (d.drawn < truth).mean(),
                     mean_drawn=d.drawn.mean(),
                     mean_raw=d.raw50.mean(),
                     ld12_presence=100 * (d.ld12 > 0).mean()))
if not rows:
    raise SystemExit("no runs found in runs/ - record some with log_test.py first")
r = pd.DataFrame(rows).sort_values(["truth", "run"])
r.round(1).to_csv("results.csv", index=False)
print(r.round(1).to_string(index=False))

# chart: people really there vs people PULSE drew (each run), plus the LD2450's 3-target ceiling
fig, ax = plt.subplots(1, 2, figsize=(11, 4.2))
ax[0].plot([0, 6], [0, 6], color="#999", lw=1, ls="--", label="perfect")
ax[0].axhline(3, color="#d55", lw=1, ls=":", label="LD2450 limit: 3 targets")
ax[0].scatter(r.truth, r.mean_drawn, s=60, color="#2a9d5c", zorder=3, label="PULSE (mean per run)")
ax[0].set_xlabel("people really in front"); ax[0].set_ylabel("people drawn by PULSE")
ax[0].set_xlim(-0.3, 6); ax[0].set_ylim(-0.3, 6); ax[0].legend(frameon=False, fontsize=9)
ax[0].set_title("Counting accuracy")
lab = [f"{a}\n({t})" for a, t in zip(r.run, r.truth)]
ax[1].bar(lab, r.exact, color="#2a9d5c", label="exactly right")
ax[1].bar(lab, r.too_many, bottom=r.exact, color="#e9a23b", label="too many (ghost)")
ax[1].bar(lab, r.too_few, bottom=r.exact + r.too_many, color="#d55", label="too few (missed)")
ax[1].set_ylabel("% of seconds"); ax[1].set_ylim(0, 100); ax[1].legend(frameon=False, fontsize=9, loc="lower left")
ax[1].set_title("Each run (true number of people in brackets)")
for s in ("top", "right"):
    ax[0].spines[s].set_visible(False); ax[1].spines[s].set_visible(False)
fig.tight_layout(); fig.savefig("results.png", dpi=200)
print("saved results.csv and results.png")
