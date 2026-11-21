#!/usr/bin/env bash
# Full experiment sweep. Run inside the gem5 container.
#   JOBS=4 ./scripts/run_all.sh          parallel jobs (default 2)
#   QUICK=1 ./scripts/run_all.sh         main 5 predictors only (no ablations)
#   GEM5_DIR / GEM5_BIN                  override locations
# Existing results/<kernel>__<variant>/stats.txt are skipped (safe to re-run).
set -e
PROJ="$(cd "$(dirname "$0")/.." && pwd)"
for d in "${GEM5_DIR:-}" /gem5 "$PWD" "$HOME/gem5"; do
  [ -n "$d" ] && [ -x "$d/${GEM5_BUILD:-build/X86/gem5.opt}" ] && { GEM5_DIR="$d"; break; }
done
GEM5_BIN="${GEM5_BIN:-$GEM5_DIR/${GEM5_BUILD:-build/X86/gem5.opt}}"
[ -x "$GEM5_BIN" ] || { echo "gem5 binary not found; set GEM5_BIN=..."; exit 1; }
[ -x "$PROJ/workloads/bench" ] || make -C "$PROJ/workloads"
OUT="$PROJ/results"; mkdir -p "$OUT"; JOBS="${JOBS:-2}"

# kernel:size  (tune sizes so a run takes minutes, not hours)
KERNELS="${KERNELS:-sort:2000 rand:300000 corr:300000 phased:200000 bsearch:8000 loops:50000 matmul:96 stream:50000}"

variants=("local:--bp local" "bimode:--bp bimode" "tournament:--bp tournament"
if [ -z "$QUICK" ]; then
  variants+=(
    "walp_noadapt:--bp walp --param useAdaptive=false"
    "walp_longonly:--bp walp --param fixedComponent=2"
    "walp_localonly:--bp walp --param fixedComponent=0"
    "walp_shortonly:--bp walp --param fixedComponent=1"
    "walp_h8:--bp walp --param longHistBits=8"
    "walp_h12:--bp walp --param longHistBits=12"
    "walp_h24:--bp walp --param longHistBits=24"
    "walp_win1k:--bp walp --param windowSize=1024"
    "walp_win16k:--bp walp --param windowSize=16384"
  )
fi

JOBFILE="$OUT/jobs.txt"; : > "$JOBFILE"
for ks in $KERNELS; do k="${ks%%:*}"; n="${ks##*:}"
  for v in "${variants[@]}"; do name="${v%%:*}"; args="${v#*:}"
    d="$OUT/${k}__${name}"
    [ -s "$d/stats.txt" ] && continue
    echo "\"$GEM5_BIN\" -d \"$d\" \"$PROJ/scripts/run_bp.py\" $args --kernel $k --n $n --binary \"$PROJ/workloads/bench\" > /dev/null 2> \"$OUT/${k}__${name}.err\" && echo finished ${k}__${name} || echo FAILED ${k}__${name} - see results/${k}__${name}.err" >> "$JOBFILE"
  done
done
echo "$(wc -l < "$JOBFILE") runs queued, $JOBS in parallel"
xargs -d '\n' -P "$JOBS" -I{} bash -c '{}' < "$JOBFILE"
echo "Now: python3 scripts/collect.py && python3 scripts/plot.py"
