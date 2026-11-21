#!/usr/bin/env python3
"""Install WALP-BP into a gem5 source tree (idempotent, makes .walp.bak backups)."""
import os, re, shutil, sys

here = os.path.dirname(os.path.abspath(__file__))
proj = os.path.dirname(here)
force = "--force" in sys.argv
args = [a for a in sys.argv[1:] if not a.startswith("--")]
if not args:
    sys.exit("usage: patch_gem5.py <gem5_dir> [--force]")
g5 = os.path.abspath(args[0])
pred = os.path.join(g5, "src", "cpu", "pred")
for f in ("BranchPredictor.py", "SConscript", "conditional.hh"):
    if not os.path.isfile(os.path.join(pred, f)):
        sys.exit(f"[error] {pred}/{f} not found - is '{g5}' a gem5 source tree?")

# --- API check: this code targets the gem5 v25.x ConditionalPredictor interface ---
hdr = open(os.path.join(pred, "conditional.hh")).read()
pyt = open(os.path.join(pred, "BranchPredictor.py")).read()
if ("updateHistories" not in hdr or "class ConditionalPredictor" not in pyt) and not force:
    sys.exit("[error] this gem5 does not have the ConditionalPredictor API (v25.x). "
             "Send me src/cpu/pred/conditional.hh and your WALP files. (--force to try anyway)")

def backup(path):
    bak = path + ".walp.bak"
    if not os.path.exists(bak):
        shutil.copy2(path, bak)

# 1) copy sources
for f in ("walp_bp.hh", "walp_bp.cc"):
    shutil.copy2(os.path.join(proj, "src", f), os.path.join(pred, f))
    print(f"[ok] copied {f}")

# 2) SimObject params
bp_py = os.path.join(pred, "BranchPredictor.py")
txt = open(bp_py).read()
if "class WALPBP(" in txt:
    print("[skip] WALPBP already in BranchPredictor.py")
else:
    backup(bp_py)
    snippet = open(os.path.join(proj, "src", "WALPBP_params.py.txt")).read()
    open(bp_py, "w").write(txt.rstrip("\n") + "\n" + snippet)
    print("[ok] appended WALPBP to BranchPredictor.py")

# 3) SConscript
sc = os.path.join(pred, "SConscript")
txt = open(sc).read()
m = re.search(r"SimObject\(\s*(['\"])BranchPredictor\.py\1", txt)
if not m:
    sys.exit("[error] could not find SimObject('BranchPredictor.py' ...) in SConscript; add 'WALPBP' to its sim_objects list manually.")
end = txt.find(")", m.end())
call = txt[m.start():end]
new = txt
if "WALPBP" in call:
    print("[skip] WALPBP already in SConscript sim_objects")
else:
    k = txt.find("[", txt.find("sim_objects", m.end()))
    if k < 0 or k > end + 400:
        sys.exit("[error] sim_objects list not found; add 'WALPBP' to it manually.")
    new = txt[:k + 1] + "'WALPBP', " + txt[k + 1:]
    print("[ok] added 'WALPBP' to sim_objects")
if "Source('walp_bp.cc')" not in new and 'Source("walp_bp.cc")' not in new:
    new = new.rstrip("\n") + "\nSource('walp_bp.cc')\n"
    print("[ok] added Source('walp_bp.cc')")
if new != txt:
    backup(sc)
    open(sc, "w").write(new)
print("[done] now build:  scons build/X86/gem5.opt -j$(nproc)")
