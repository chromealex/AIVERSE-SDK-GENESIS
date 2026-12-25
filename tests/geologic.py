"""Audit S12 protocols, leakage controls and geologic budgets in two modes."""
import hashlib
import math
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT/"tools"/"reproduce"/"geologic"
sys.path.insert(0,str(TOOLS))
import fit
import report
from fit import check


def audit(exes):
    for name,digest in [
        ("protocol.json","68bccc0fff82c14b8f0b00520056a8aefcbb73b3c72ecc6f3d9bb66a55a357a1"),
        ("protocol-climate.json","8cccbc5b3ea52c7854cc1ae1d818571dc0af1311683ff72faf7cc6d8e03cb49c"),
        ("protocol-generations.json","ab2ee0ca0925895bffef6dad1cf6f950f9b0236bc4ada387cfc84184e29323c6"),
        ("drift-addendum.json","a693390284f796413570bf699acc93bef8fef53cdb4c0f63aff91fe787e546c0")]:
        check(hashlib.sha256((TOOLS/name).read_text(encoding="utf-8").encode()).hexdigest()==digest,
              "changed protocol")
    data = report.reproduce(exes)
    archive = {name:(ROOT/"docs"/"geologic"/name).read_text(encoding="utf-8") for name in data}
    check(report.summarize(archive["series.csv"]) == archive["summary.csv"], "paired losses")
    check(report.render(archive) == archive["README.md"], "stale report")
    # Repeat selection under a deliberately corrupted held-out response. Fit and rank
    # must stay fixed even though validation errors change.
    sun, _ = fit.stellar()
    grid = fit.both(exes,"--grid",sun)
    original = fit.read
    def shifted(path):
        rows = original(path)
        for r in rows:
            if r.get("split")=="test":
                r["sst_c"] = "500"
        return rows
    fit.read = shifted
    try:
        _, _, altered = fit.calibrate(grid)
    finally:
        fit.read = original
    check(altered["grid.csv"] == data["grid.csv"] and
          altered["scores.csv"] != data["scores.csv"], "training contaminated")
    for name in ("scores.csv","grid.csv","residuals.csv","wind.csv","summary.csv","drift.csv"):
        saved = list(report.rows(archive[name]))
        actual = list(report.rows(data[name]))
        check(len(actual)==len(saved), "table size")
        for a,b in zip(actual,saved):
            check(a.keys()==b.keys(), "schema")
            for k,x in a.items():
                check(x==b[k] if isinstance(x,str) else math.isclose(x,b[k],rel_tol=1e-6,abs_tol=1e-8),
                      f"replay {name} {k}")
    results = report.reduction(data)
    for (e,d,n,v),r in results.items():
        if n==128:
            check(abs(results[e,d,64,v]["loss"]-r["loss"])<=.05, "time resolution")
    check(all(r["control"]>0 for r in results.values()), "empty background")
    check(max(r["maximum"]-r["minimum"] for r in results.values())>0,"seeds ignored")
    check(max(abs(r["difference"]) for r in report.rows(data["drift.csv"]))>0,"drift comparison")
    for exe in exes:
        for mode,raw in (("--grid", ""),("--grid", sun+"extra"),("--grid", "-1\n"+sun),
                         ("--scan",sun),("--scan",sun+sun+"1.5 0.9\n")):
            p = subprocess.run([exe,mode],input=raw,text=True,capture_output=True)
            check(p.returncode and not p.stdout, "accepted malformed forcing")


if __name__=="__main__":
    audit([Path(path) for path in sys.argv[1:]])
    print("S12 regional holdout, histories and paired losses agree.")
