"""Replay both S8 binaries and check window budgets and demographic events."""
import csv
import hashlib
import io
import math
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / "tools" / "reproduce" / "persistence"
sys.path.insert(0, str(TOOLS))
import report as p


def check_run(files, inputs):
    rows = {}
    for name in ("scan.csv", "refined.csv"):
        saved = (ROOT / "docs" / "persistence" / name).read_text(encoding="utf-8")
        extra = name == "refined.csv"
        now = p.parse(files[name], inputs, extra)
        ref = p.parse(saved, inputs, extra)
        for key in now:
            for field in p.HEADER[1:]:
                # Long sums and libm can differ in their last digits across platforms.
                p.require(math.isclose(now[key][field], ref[key][field], rel_tol=1e-6, abs_tol=1e-6),
                          f"archive mismatch {key} {field}")
        rows.update(now)
    p.require(len(rows) == 782, "incomplete run")
    for steps in (4,8,16,32,64):
        shock = rows["shock", steps, p.DAYS[-1]]
        p.require(shock["recovery_large"] == -2 and
                  0 < shock["recovery_algae"] < shock["recovery_small"], "pulse status")
        p.require(rows["solar",steps,p.DAYS[-1]]["small"] == 0
                  and rows["near",steps,p.DAYS[-1]]["small"] > 0, "survivor comparison")
        before = rows["shock",steps,365000]
        after = rows["shock",steps,365001]
        p.require(after["died_small"] >= before["died_small"] + .9 * before["small"] - 1e-10
                  and after["small"] < .11 * before["small"], "mortality pulse lost")
    p.require(rows["solar_shield",64,p.DAYS[-1]]["small"] > 0, "UV control")
    comparisons = list(csv.DictReader(io.StringIO(files["steps.csv"])))
    p.require(len(comparisons) == 33 and all(r["same_survivors"] == "1" for r in comparisons),
              "step comparisons")
    misses = {r["case"] for r in comparisons if r["coarse"] == "4" and r["within"] == "0"}
    p.require(misses == {"near","steady","single","no_exchange","shock"}, "missing coarse-grid flags")
    passed = {r["case"] for r in comparisons if r["fine"] == "64" and r["within"] == "1"}
    p.require(misses <= passed, "unresolved coarse-grid sensitivity")
    lines = files["scan.csv"].splitlines()
    for field in ("din", "oxygen", "born_small", "low_days", "par", "error_n"):
        changed = lines[1].split(",")
        changed[p.HEADER.index(field)] = "-1000"
        try:
            p.parse("\n".join([lines[0], ",".join(changed), *lines[2:]]), inputs)
        except ValueError:
            continue
        raise AssertionError("corrupt patch accepted")


if __name__ == "__main__":
    raw = (TOOLS / "protocol.json").read_text(encoding="utf-8")
    p.require(hashlib.sha256(raw.encode()).hexdigest() ==
              "68ad533bebf7d2afd84a81dcb318c10d509d3a038c9d835faeb3aee1b3e10a9a", "protocol changed")
    a,b = map(Path, sys.argv[1:])
    data = p.controls()
    for binary in (a,b):
        for bad in ("", p.encode(data) + "extra", p.encode(data).replace("1.0 ", "0.0 ", 1)):
            run = subprocess.run([binary, "--scan"], input=bad, capture_output=True, text=True)
            p.require(run.returncode and not run.stdout, "malformed forcing accepted")
    duplicate = subprocess.run([sys.executable, "-B", TOOLS / "report.py", a, b, "--out", TOOLS],
                               capture_output=True)
    p.require(duplicate.returncode == 2 and b"Choose a new report directory" in duplicate.stderr
              and str(TOOLS).encode() not in duplicate.stderr, "unsafe report path")
    check_run(p.reproduce(a,b,verify=False), data)
    print("Both SDK modes agree on the archived cycles, oxygen, stocks and recovery.")
