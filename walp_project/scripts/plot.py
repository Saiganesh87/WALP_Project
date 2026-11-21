#!/usr/bin/env python3
"""summary.csv -> plots/*.png (needs matplotlib: pip install matplotlib)."""
import csv, os, sys
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
rows = list(csv.DictReader(open(os.path.join(root, "summary.csv"))))
os.makedirs(os.path.join(root, "plots"), exist_ok=True)
MAIN = ["local", "bimode", "tournament", "tage", "walp"]
kernels = sorted({r["kernel"] for r in rows})


def val(k, p, m, scale=1.0):
    for r in rows:
        if r["kernel"] == k and r["predictor"] == p and r[m] not in ("", None):
            return float(r[m]) * scale
    return 0.0


def grouped(metric, ylabel, fname, preds, scale=1.0, log=False):
    fig, ax = plt.subplots(figsize=(max(8, 1.3 * len(kernels)), 4.5))
    w = 0.8 / len(preds)
    for i, p in enumerate(preds):
        ax.bar([x + i * w for x in range(len(kernels))],
               [val(k, p, metric, scale) for k in kernels], w, label=p)
    ax.set_xticks([x + 0.4 - w / 2 for x in range(len(kernels))]); ax.set_xticklabels(kernels)
    ax.set_ylabel(ylabel); ax.legend(fontsize=8)
    if log: ax.set_yscale("symlog", linthresh=0.001)
    fig.tight_layout(); fig.savefig(os.path.join(root, "plots", fname), dpi=150); plt.close(fig)


grouped("mispredict_rate_pct", "misprediction rate (%)", "mispredict_rate.png", MAIN, log=True)
grouped("mpki", "mispredictions per 1000 instructions", "mpki.png", MAIN, log=True)
grouped("accuracy_pct", "prediction accuracy (%)", "accuracy.png", MAIN)
grouped("IPC", "IPC", "ipc.png", MAIN)
grouped("CPI", "CPI", "cpi.png", MAIN)
grouped("exec_time_s", "execution time (ms)", "exec_time.png", MAIN, scale=1000)
abl = sorted({r["predictor"] for r in rows if r["predictor"].startswith("walp")})
if len(abl) > 1:
    grouped("mispredict_rate_pct", "misprediction rate (%)", "ablation_mispredict.png", abl, log=True)
    grouped("IPC", "IPC", "ablation_ipc.png", abl)
print("plots written to", os.path.join(root, "plots"))
