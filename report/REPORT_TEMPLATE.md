# Design and Implementation of a Workload-Aware Branch Predictor in gem5

## 1. Introduction and architectural motivation
Branch mispredictions flush the pipeline and waste cycles (O3 core: ~15–20 cycle penalty).
No single predictor structure suits every branch:
- loop / strongly biased branches -> per-branch **local history**
- correlated if/else chains -> **global history**
- irregular code -> **long** global history; but long history trains slowly and aliases,
  so it hurts easy code
- branch-light, regular code (matmul, streaming) is dominated by easy branches.

Hypothesis: a hybrid that (a) holds components with different history lengths, (b) picks
per branch using *recent accuracy* and counter confidence, and (c) nudges selection
based on a workload phase monitor, can match the best single component per workload.

## 2. Background: gem5 BPredUnit flow
lookup() at fetch -> updateHistories() (speculative GHR shift) -> on mispredict
update(squashed=true) repairs history, younger branches squash() -> commit update(squashed=false) trains tables.

## 3. WALP-BP design
(Insert diagram.) Components, indexing, counters, selector score
`2*acc + strong + bias`, accuracy counter policy (+1 / ÷4) and *why* (explain the saturation
problem: with -1 decay a 7/8-correct component looks as good as a perfect one), phase
monitor thresholds (2% / 8%), storage budget (`python3 tools/storage_budget.py`).

## 4. Implementation details and limitations
- files: walp_bp.hh/.cc, params in BranchPredictor.py, SConscript registration
- local history updated at commit (not speculatively); GHR repaired on squash
- phase monitor is global, not per-thread; windows count committed conditional branches
- tables are untagged (aliasing); no loop predictor, no statistical corrector

## 5. Methodology
Same X86 O3 core, caches, memory, BTB/RAS for every run; only the predictor changes.
Baselines: LocalBP, BiModeBP, TournamentBP, TAGE. Table of storage budgets (fill in from
your gem5 defaults). Workloads: sort, rand, corr, phased, bsearch (branch-intensive);
loops (regular); matmul, stream (branch-light). Report branch density = branches/insts per kernel.
Metrics: accuracy, misprediction rate, mispredictions, MPKI, IPC, CPI, execution time (simSeconds).
Ablations: `walp_noadapt`, `walp_{local,short,long}only`, long history 8/12/24, window 1k/16k.

## 6. Results  (paste summary.csv tables / plots here — your own runs only)
6.1 Prediction quality  6.2 Performance (IPC/CPI/time, speedup vs Tournament)  6.3 Ablations
6.4 Component usage (walp.sel*) and phase windows per workload

## 7. Discussion
Where WALP wins/loses and why; relation to branch density and baseline miss rate;
differences of only a few mispredictions are noise, not wins; compare to TAGE honestly
(size, tagging, geometric history lengths).

## 8. Conclusion and future work
Tagged tables, geometric history lengths, loop predictor, statistical corrector,
per-thread phase monitor, perceptron component.
