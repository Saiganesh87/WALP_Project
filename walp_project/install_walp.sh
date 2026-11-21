#!/usr/bin/env bash
# Run INSIDE your gem5 Docker container.
#   GEM5_DIR=/path/to/gem5 ./install_walp.sh        (auto-detects /gem5, $PWD, ~/gem5 ...)
#   GEM5_BUILD=build/X86/gem5.opt  target to build
#   NO_BUILD=1                     only patch, don't run scons
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
detect() {
  for d in "${GEM5_DIR:-}" /gem5 "$PWD" "$PWD/gem5" /workspace/gem5 /opt/gem5 "$HOME/gem5" /usr/local/gem5; do
    [ -n "$d" ] && [ -f "$d/src/cpu/pred/BranchPredictor.py" ] && { echo "$d"; return; }
  done
}
GEM5_DIR="$(detect)"
[ -z "$GEM5_DIR" ] && { echo "Could not find gem5 source. Set GEM5_DIR=/path/to/gem5"; exit 1; }
echo "gem5 source: $GEM5_DIR"
python3 "$HERE/tools/patch_gem5.py" "$GEM5_DIR"
make -C "$HERE/workloads"
if [ -z "$NO_BUILD" ]; then
  cd "$GEM5_DIR"
  scons "${GEM5_BUILD:-build/X86/gem5.opt}" -j"$(nproc)"
fi
echo "Installed. Next: GEM5_DIR=$GEM5_DIR ./scripts/run_all.sh"
