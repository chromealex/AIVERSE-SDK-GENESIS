"""Find and verify a read-only checkout of the registered first C5 study."""
from pathlib import Path
import os
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
C5 = "486e126a4088ce10558da6db488ffb53b51f702c"


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True)


def locate():
    candidates = []
    if os.getenv("C5_ROOT"):
        candidates.append(Path(os.environ["C5_ROOT"]))
    for record in git("worktree", "list", "--porcelain").split("\n\n"):
        if f"HEAD {C5}\n" in record+"\n":
            candidates.append(Path(record.splitlines()[0][9:]))
    for root in candidates:
        path = root / "research/origin-of-life"
        if not path.is_dir():
            continue
        if git("-C", str(root), "rev-parse", "HEAD").strip() != C5:
            continue
        if git("-C", str(root), "status", "--porcelain", "--", "research/origin-of-life",
               "research/atmospheric-physics/results/cases.csv", "research/planetary/ice-albedo/history.csv"):
            raise RuntimeError("C5 inputs are not clean")
        return path
    raise RuntimeError("Set C5_ROOT to a clean checkout of " + C5)


BASE = locate()
sys.path.insert(0, str(BASE))


if __name__ == "__main__":
    subprocess.run(["bash", "verify.sh", *sys.argv[1:]], cwd=BASE, check=True)
