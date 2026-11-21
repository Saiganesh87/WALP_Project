#!/usr/bin/env python3
import csv, os, sys
f = "summary_new.csv" if os.path.exists("summary_new.csv") else "summary.csv"
rows = list(csv.DictReader(open(f)))
M = {"miss": ("mispredicts", "mispredictions (count)", 0, 1), "rate": ("mispredict_rate_pct", "misprediction rate (%)", 3, 1),
     "acc": ("accuracy_pct", "accuracy (%)", 3, 1), "mpki": ("mpki", "MPKI", 2, 1), "ipc": ("IPC", "IPC", 3, 1),
     "cpi": ("CPI", "CPI", 3, 1), "time": ("exec_time_s", "execution time (ms)", 3, 1000)}
want = [a for a in sys.argv[1:] if a in M] or list(M)
main = ["local", "bimode", "tournament", "tage", "walp_old", "walp"]
allp = {r["predictor"] for r in rows}
abl = [p for p in ["walp_noadapt", "walp_nospec", "walp_localonly", "walp_shortonly", "walp_longonly",
                   "walp_h8", "walp_h12", "walp_h24", "walp_win1k", "walp_win16k"] if p in allp]
kernels = [k for k in ["compute", "matmul", "stream", "loops", "nested", "sort", "bsearch", "rand", "corr", "lcorr", "phased"]
           if any(r["kernel"] == k for r in rows)]
V = {(r["kernel"], r["predictor"]): r for r in rows}
def table(title, preds, key, label, d, sc):
    print(f"\n=== {label}  -  {title} ===")
    print(f"{'kernel':9}" + "".join(f"{p.replace('walp_','w_'):>12}" for p in preds))
    for k in kernels:
        cells = []
        for p in preds:
            try: cells.append(f"{float(V[(k,p)][key])*sc:>12,.{d}f}")
            except Exception: cells.append(f"{'-':>12}")
        print(f"{k:9}" + "".join(cells))
print("source:", f)
for m in want:
    key, label, d, sc = M[m]
    table("main predictors", [p for p in main if p in allp], key, label, d, sc)
    if abl: table("WALP-BP ablations", ["walp"] + abl, key, label, d, sc)
