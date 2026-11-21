# WALP-BP — Workload-Aware Branch Predictor for gem5 (Project 12)

A confidence-gated local / short-global / long-global hybrid predictor with a
workload phase monitor, plus everything needed to evaluate it in gem5:
benchmarks, experiment sweep, stats collection, plots, and a report template.

> **Status — read this first.** The predictor logic was compiled (g++ -Wall) against
> stub headers and exercised by `tests/run_sanity.sh`. The install scripts were tested
> on a fake gem5 tree. **None of it has been compiled or run inside real gem5** (I had
> no gem5 here). All gem5 results must come from your own runs. The code targets the
> gem5 **v25.x** `ConditionalPredictor` API (`lookup / branchPlaceholder /
> updateHistories / update / squash`), matching the tree in your container.

## Layout
```
src/walp_bp.hh, walp_bp.cc     predictor (new class WALPBP; your old WALP stays and runs as `--bp walp_old`)
src/WALPBP_params.py.txt       SimObject params, appended to BranchPredictor.py
install_walp.sh                patch gem5 + build (idempotent, keeps *.walp.bak backups)
tools/patch_gem5.py            the patcher;  tools/storage_budget.py  bit-budget calculator
workloads/bench.c, Makefile    8 kernels (branch-intensive / easy / branch-light)
scripts/run_bp.py              gem5 stdlib config: X86 O3, 32K L1s, 256K L2, DDR3
scripts/run_all.sh             sweep: 5 predictors + ablations x 8 kernels
scripts/collect.py             stats.txt -> summary.csv (accuracy, rate, count, MPKI, IPC, CPI, time)
scripts/plot.py                summary.csv -> plots/*.png
tests/run_sanity.sh            software-only logic test (no gem5)
report/                        REPORT_TEMPLATE.md, VIVA_QA.md
```

## Quick start (inside your gem5 Docker container)
1. Get the project into the container. If your gem5 folder is a bind mount, just unzip it on
   the host next to it. Otherwise (Windows PowerShell):
   `docker cp walp_project.zip <container>:/tmp/` then in the container
   `cd /tmp && python3 -m zipfile -e walp_project.zip . && cd walp_project`
2. Install + build (incremental if you already built gem5):
   `GEM5_DIR=/path/to/gem5 ./install_walp.sh`
   (`GEM5_BUILD=build/X86/gem5.opt` is the default target; set it if yours differs, `NO_BUILD=1` to only patch.)
3. Optional logic check without gem5: `bash tests/run_sanity.sh`
4. Smoke test one run, then the full sweep:
   ```
   $GEM5_DIR/build/X86/gem5.opt -d /tmp/t scripts/run_bp.py --bp walp --kernel loops --n 2000
   JOBS=4 ./scripts/run_all.sh          # QUICK=1 for just the 5 main predictors
   python3 scripts/collect.py && pip install matplotlib && python3 scripts/plot.py
   ```
5. If `collect.py` prints a `[warn]`, your gem5 names the stats differently:
   `grep -E "branch|ipc|cpi|walp" results/sort__walp/stats.txt` and edit `PAIRS` at the top of `collect.py`.

## Design in one paragraph
Three predictors run in parallel: a local-history predictor (loop/biased branches), a
short-global gshare (correlated branches, fast training) and a long-global gshare with
folded history (irregular, long-range correlation). A per-branch table of 4-bit
recent-accuracy counters (+1 right, ÷4 wrong) scores each component; the best score
(accuracy, counter strength, phase bias) provides the prediction, and all components
train on every branch. A phase monitor measures the misprediction rate over a window of
committed branches and biases selection toward local/long when it is high and toward
short when it is low. gem5 stats `walp.selLocal/selShort/selLong/phase*Windows` show
which component carried each workload.

## Honest expectations
TAGE is a much larger, more sophisticated predictor and will likely win on hard
branches; WALP is a ~8.6 KiB hybrid. The goal is to show *where* the hybrid helps
(e.g. mixed local/global behaviour) and whether the phase bias matters (the
`walp_noadapt` ablation answers that). Report whatever you measure. Do not claim
"better" on differences of a few mispredictions; compare MPKI and IPC, and
re-run with a second input/seed for the tiny gaps.
