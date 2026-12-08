#!/usr/bin/env python3
"""Parse results/<kernel>__<variant>/stats.txt -> summary.csv (+ console table)."""
import csv, glob, os, re, sys

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
res = os.path.join(root, "results")

# (branches regex, mispredicts regex); first pair present in stats.txt wins.
# gem5 25.x names per-thread stats with a suffix (committed_0::total), and
# branchPred.condPredicted / bac.branches count *speculative* lookups (they
# include wrong-path ones), so they are only a last-resort fallback.
PAIRS = [(r"branchPred\.committed(?:_\d+)?::total", r"branchPred\.mispredicted(?:_\d+)?::total"),
         (r"commit\.branches", r"commit\.branchMispredicts"),
         (r"branchPred\.condPredicted", r"branchPred\.condIncorrect")]


def parse(path):
    txt = open(path).read()
    blocks = [b for b in txt.split("---------- Begin Simulation Statistics") if b.strip()]
    d = {}
    for line in blocks[-1].splitlines():
        m = re.match(r"^(\S+)\s+(\S+)", line)
        if m:
            try:
                d[m.group(1)] = float(m.group(2))
            except ValueError:
                pass
    return d


def find(d, pat):
    """value of the first stat whose name ends with the regex `pat`"""
    rx = re.compile(r"(^|\.)" + pat + "$")
    for k, v in d.items():
        if rx.search(k):
            return v
    return None


rows, warned = [], False
for dpath in sorted(glob.glob(os.path.join(res, "*__*"))):
    sf = os.path.join(dpath, "stats.txt")
    if not os.path.isfile(sf):
        continue
    kern, _, var = os.path.basename(dpath).partition("__")
    d = parse(sf)
    br = mp = None; src = ""
    for b, m in PAIRS:
        br, mp = find(d, b), find(d, m)
        if br is not None and mp is not None:
            src = ("committed/mispredicted" if "committed" in b else ("commit.*" if b.startswith("commit") else "SPECULATIVE lookups (do not trust rate%)")); break
    if br is None and not warned:
        warned = True
        print("[warn] branch stats not found. Candidates in", sf, ":")
        for k in d:
            if re.search(r"branch|Mispred|condIncorrect|condPredicted", k):
                print("   ", k)
    insts = d.get("simInsts")
    row = dict(kernel=kern, predictor=var, branches=br, mispredicts=mp,
               mispredict_rate_pct=(100 * mp / br if br else None),
               accuracy_pct=(100 * (1 - mp / br) if br else None),
               mpki=(1000 * mp / insts if (mp is not None and insts) else None),
               branch_density=(br / insts if (br and insts) else None),
               IPC=find(d, r"ipc"), CPI=find(d, r"cpi"),
               exec_time_s=d.get("simSeconds"), cycles=find(d, r"numCycles"),
               insts=insts, stat_source=src)
    for w in ("selLocal", "selShort", "selLong", "phaseHighWindows", "phaseMidWindows", "phaseLowWindows"):
        row["walp_" + w] = find(d, r"walp\." + w)
    rows.append(row)

if not rows:
    sys.exit("no results found in " + res)

base = {r["kernel"]: r for r in rows if r["predictor"] == "tournament"}
for r in rows:
    t = base.get(r["kernel"])
    r["speedup_vs_tournament"] = (r["IPC"] / t["IPC"] if t and t["IPC"] and r["IPC"] else None)
    r["miss_reduction_vs_tournament_pct"] = (
        100 * (1 - r["mispredicts"] / t["mispredicts"]) if t and t["mispredicts"] and r["mispredicts"] is not None else None)

out = os.path.join(root, "summary_new.csv")
with open(out, "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=list(rows[0].keys())); w.writeheader(); w.writerows(rows)


def fmt(x, p=4):
    return "-" if x is None else (f"{x:.{p}f}" if isinstance(x, float) else str(x))


print(f"\n{'kernel':9} {'predictor':15} {'miss':>9} {'rate%':>8} {'acc%':>9} {'MPKI':>7} {'IPC':>6} {'CPI':>6} {'time(ms)':>9} {'vs Tourn':>8}")
for r in rows:
    print(f"{r['kernel']:9} {r['predictor']:15} {fmt(r['mispredicts'],0):>9} {fmt(r['mispredict_rate_pct']):>8} "
          f"{fmt(r['accuracy_pct']):>9} {fmt(r['mpki'],2):>7} {fmt(r['IPC'],3):>6} {fmt(r['CPI'],3):>6} "
          f"{fmt(r['exec_time_s']*1000 if r['exec_time_s'] else None,3):>9} {fmt(r['speedup_vs_tournament'],3):>8}")
print("\nwrote", out)
