"""Exercise both S9 modes and audit the archived sensitivity results."""
import csv
import hashlib
import io
import math
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / "tools" / "reproduce" / "feedback"
OUT = ROOT / "docs" / "feedback"
sys.path.insert(0, str(TOOLS))
import report as p


def check_rejections(inputs, binary):
    for text in ("", p.encode(inputs) + "extra", p.encode(inputs).replace("solar ", "solar -1 ", 1)):
        proc = subprocess.run([binary, "--scan"], input=text, capture_output=True, text=True)
        p.require(proc.returncode and not proc.stdout, "bad forcing accepted")
    try:
        p.inputs("modified archive")
    except ValueError:
        pass
    else:
        raise AssertionError("unchecked S8 hash")
    lines = (OUT / "scan.csv").read_text(encoding="utf-8").splitlines()
    for field in ("algae", "air_oxygen_delta", "extinct", "mean_algae", "error_n"):
        changed = lines[1].split(",")
        changed[p.HEADER.index(field)] = "-1000"
        try:
            p.parse("\n".join([lines[0], ",".join(changed), *lines[2:]]), inputs)
        except ValueError:
            continue
        raise AssertionError("corrupt sample accepted")


def audit(inputs, a, b):
    # Both builds replay all 20 cases at the registered steps. The slower
    # diagnostic refinements are run explicitly by the reproduction CLI.
    raw = p.reproduce(a, b, verify=False, refine=False)["scan.csv"]
    live = p.parse(raw, inputs)
    read = lambda name: (OUT / name).read_text(encoding="utf-8")
    rows = p.parse(read("scan.csv"), inputs)
    for k in rows:
        for field in p.HEADER[1:]:
            p.require(math.isclose(rows[k][field], live[k][field], rel_tol=1e-6, abs_tol=1e-6),
                      f"archive mismatch {k} {field}")
    rows.update(p.parse(read("refined.csv"), inputs, True))
    checks = p.refinement(rows)
    p.require(len(live) == 280 and len(rows) == 840, "incomplete grid")
    p.require(checks == read("steps.csv") and p.report(rows, checks) == read("README.md"),
              "archive and report disagree")
    records = list(csv.DictReader(io.StringIO(checks)))
    p.require(len(records)==100 and all(r["same_founders"] == r["same_isolation"] == "1"
                                       for r in records), "different outcomes")
    p.require(sum(r["coarse"]=="4" and r["within"]=="0" for r in records) == 20,
              "hidden coarse-grid failures")
    p.require(all(r["within"]=="1" for r in records if int(r["coarse"])>=32),
              "fine-grid failure")
    for n in p.STEPS:
        p.require(p.scores(rows,n,"warm",False)==(0,1,2,2,.5) and
                  p.scores(rows,n,"warm",True)==(1,0,2,2,-.5), "control reversal")
        for flip in (False,True):
            p.require(p.scores(rows,n,"dark",flip)==(0,0,0,0,0), "darkness tie")
        c = rows["control",n,36500]
        p.require(279<c["ppm"]<280 and -.01<c["feedback_k"]<0 and c["air_oxygen_delta"]>0,
                  "atmospheric feedback lost")
        p.require(c["small_l"] != rows["fixed_air",n,36500]["small_l"], "inert climate")
        p.require(c["eaten"]>c["reward"]>0 and c["migrated"]>0 and
                  c["extinct"]==1 and rows["fixed_traits",n,36500]["extinct"]==2,
                  "coupling controls")


if __name__ == "__main__":
    for name, sha in [("protocol.json",p.A["protocol_sha256_lf"]),
                      ("addendum.json","fce7ce0e769ae121029d554f69f31154d14565897c11010b3e4ff725453efd72")]:
        p.require(hashlib.sha256((TOOLS / name).read_text(encoding="utf-8").encode()).hexdigest()==sha,
                  "changed protocol")
    a,b = map(Path, sys.argv[1:])
    data = p.inputs()
    for binary in (a,b):
        check_rejections(data, binary)
    audit(data, a, b)
    print("S9 parity, gas and nutrient budgets, selectivity and diagnostics checked.")
