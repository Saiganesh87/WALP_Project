"""gem5 config (stdlib): X86 O3 core, caches, DDR3; only the branch predictor changes.
Run:  build/X86/gem5.opt -d <outdir> scripts/run_bp.py --bp walp --kernel sort --n 2000
"""
import argparse
from gem5.components.boards.simple_board import SimpleBoard
from gem5.components.cachehierarchies.classic.private_l1_private_l2_cache_hierarchy import (
    PrivateL1PrivateL2CacheHierarchy,
)
from gem5.components.memory import SingleChannelDDR3_1600
from gem5.components.processors.simple_processor import SimpleProcessor
from gem5.components.processors.cpu_types import CPUTypes
from gem5.isas import ISA
from gem5.resources.resource import BinaryResource
from gem5.simulate.simulator import Simulator
import m5.objects as o

ap = argparse.ArgumentParser()
ap.add_argument("--bp", default="walp",
                choices=["local", "bimode", "tournament", "tage", "perceptron", "walp", "walp_old"])
ap.add_argument("--kernel", default="sort")
ap.add_argument("--n", default="2000")
ap.add_argument("--binary", default="workloads/bench")
ap.add_argument("--param", action="append", default=[],
                help="WALP parameter override, e.g. --param longHistBits=24")
a = ap.parse_args()


def conv(v):
    if v.lower() in ("true", "false"):
        return v.lower() == "true"
    try:
        return int(v)
    except ValueError:
        return v


factories = {
    "local": lambda: o.LocalBP(),
    "bimode": lambda: o.BiModeBP(),
    "tournament": lambda: o.TournamentBP(),
    "tage": lambda: o.TAGE(),
    "perceptron": lambda: o.MultiperspectivePerceptron8KB(),
    "walp": lambda: o.WALPBP(),          # new predictor (this project)
    "walp_old": lambda: o.WALP(),        # your original WALP, for comparison
}
bp = factories[a.bp]()
for kv in a.param:
    k, v = kv.split("=", 1)
    setattr(bp, k, conv(v))

cache = PrivateL1PrivateL2CacheHierarchy(l1d_size="32KiB", l1i_size="32KiB", l2_size="256KiB")
proc = SimpleProcessor(cpu_type=CPUTypes.O3, isa=ISA.X86, num_cores=1)
board = SimpleBoard(clk_freq="3GHz", processor=proc,
                    memory=SingleChannelDDR3_1600(size="512MiB"), cache_hierarchy=cache)

cores = proc.get_cores() if hasattr(proc, "get_cores") else proc.cores
c0 = cores[0]
cpu = c0.core if hasattr(c0, "core") else c0.get_simobject()
# gem5 25.x: BranchPredictor (BPredUnit) holds a pluggable ConditionalPredictor
bpu = cpu.branchPred
names = [k for k in bpu._params.keys() if "cond" in k.lower()]
if len(names) != 1:
    raise SystemExit("Cannot find the conditional-predictor param on BranchPredictor; "
                     "candidates: %s. Paste: sed -n 199,257p src/cpu/pred/BranchPredictor.py"
                     % list(bpu._params.keys()))
setattr(bpu, names[0], bp)               # identical CPU/BTB/RAS for every predictor
print("conditional predictor param:", names[0], "->", a.bp)

board.set_se_binary_workload(BinaryResource(local_path=a.binary),
                             arguments=[a.kernel, a.n])
sim = Simulator(board=board)
sim.run()
print(f"done: bp={a.bp} kernel={a.kernel} n={a.n} params={a.param}")
