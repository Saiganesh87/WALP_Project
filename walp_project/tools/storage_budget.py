#!/usr/bin/env python3
"""Storage budget of WALP-BP for given parameters (for the fair-comparison table)."""
import sys
p = dict(localHistBits=10, localTableSize=1024, globalTableSize=8192, accTableSize=2048)
for kv in sys.argv[1:]:
    k, v = kv.split("="); p[k] = int(v)
parts = {
    "local history table": p["localTableSize"] * p["localHistBits"],
    "local counters (3-bit)": (1 << p["localHistBits"]) * 3,
    "global-short PHT (2-bit)": p["globalTableSize"] * 2,
    "global-long PHT (2-bit)": p["globalTableSize"] * 2,
    "accuracy tables (3 x 4-bit)": 3 * p["accTableSize"] * 4,
}
tot = sum(parts.values())
for k, v in parts.items():
    print(f"{k:32}{v:>9} bits")
print(f"{'TOTAL':32}{tot:>9} bits = {tot/8/1024:.2f} KiB (+ GHR, window counters, negligible)")
print("Baselines: read their default sizes from src/cpu/pred/BranchPredictor.py in YOUR gem5 version.")
