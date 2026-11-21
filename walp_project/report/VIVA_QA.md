# Likely viva questions (answer from YOUR measured data)

1. **Why a hybrid?** Different branches need different history; one structure can't be best everywhere.
2. **What is "workload-aware" here?** Two things: per-branch recent-accuracy selection, and a window-based phase monitor that biases components. The `walp_noadapt` ablation shows how much the monitor matters.
3. **Does it beat TAGE?** Almost certainly not on hard branches (TAGE has tagged tables and geometric histories, and is larger). Say what your data shows.
4. **Why is it close to Tournament on some workloads?** A tournament is also local+global+chooser; WALP differs by the long-history component and accuracy-based selection. Differences of a handful of mispredictions are noise.
5. **Why are all predictors equal on matmul/stream?** Branches are loop back-edges, trivially predictable; misprediction cost is negligible, so IPC differences are ~0.
6. **Why does the accuracy counter divide by 4 on a miss?** Saturating counters with -1 can't separate a 100% component from an 87.5% one (found with the logic test).
7. **What happens on a mispredict?** GHR repaired with the true outcome via update(squashed=true); younger branch histories freed in squash(); tables trained only at commit.
8. **Hardware cost?** About 8.6 KiB (tools/storage_budget.py); selector is a 3-way compare per branch, similar to a tournament chooser plus one extra table lookup.
9. **Threats to validity?** Few small kernels, one input, one core configuration, tiny effect sizes; mitigate with more workloads/seeds.
