"""Audit the S10 archives, recompute both modes on the registered grid."""
from pathlib import Path
import csv
import hashlib
import io
import json
import math
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[1]
TOOLS=ROOT/"tools"/"reproduce"/"regions"
OUT=ROOT/"docs"/"regions"
sys.path.insert(0,str(TOOLS))
import report as p

def read(name):
    return (OUT/name).read_text(encoding="utf-8")


def close(a,b):
    return math.isclose(float(a),float(b),rel_tol=1e-6,abs_tol=1e-6)


def check(a,b):
    pins={"protocol":"fb8d3c22fc6abd061f25a31eb6d8fdab8fc95f4418b091fd5afe67e3d3916f80",
          "addendum":"d8f8147632c92c818e16fe8e489a3b8cfee641f0d3362fbf111e570e7c452fd6",
          "geology-protocol":"e2fd0e96727f3cd8a9e2ea61425ce85263fdc9d320c85ca0f6e4c99e7293ce17",
          "observations-protocol":"ffa16640a7fe1addb01b5d670b9714897aea46b8b59dd6760f926fca3e61b817"}
    for k,v in pins.items():
        p.require(hashlib.sha256((TOOLS/(k+".json")).read_text().encode()).hexdigest()==v,
                  "changed protocol")
    for exe in (a,b):
        for bad in ("","solar -1",p.source(1.1)):
            run=subprocess.run([exe,"--scan"],input=bad,text=True,capture_output=True)
            p.require(run.returncode and not run.stdout,"invalid input accepted")
    data=p.reproduce(a,b,quick=True)
    reference=json.loads(read("observations.json"))
    modern=json.loads(data["observations.json"])
    p.require(modern["capacityScale"]==reference["capacityScale"]==.61,"unexpected calibration")
    for name in modern["models"]:
        for k in ("mae","rmse","mean_error","width","coverage","crps"):
            p.require(close(modern["models"][name][k],reference["models"][name][k]),"forecast scores")
    actual=list(csv.reader(io.StringIO(data["history.csv"])))
    saved=list(csv.reader(io.StringIO(read("history.csv"))))
    p.require(len(saved)==len(actual)==213 and saved[0]==actual[0],"history schema")
    for x,y in zip(actual[1:],saved[1:]):
        p.require(x[:2]==y[:2] and all(close(u,v) for u,v in zip(x[2:],y[2:])),"air history")
    archive=list(csv.DictReader(io.StringIO(read("summary.csv"))))
    p.require(len(archive)==180,"summary rows")
    saved={(r["event"],r["case"],int(r["steps"])):{k:float(v) for k,v in r.items()
            if k not in ("event","case","steps")} for r in archive}
    for key,cells in p.group(data["base"],False):
        for k,v in p.aggregate(cells).items():
            p.require(close(v,saved[key][k]),f"regional drift {key} {k}")
    maps=list(csv.DictReader(io.StringIO(read("cells.csv"))))
    p.require(len(maps)==2560,"refined maps")
    for i in range(0,len(maps),256):
        block=maps[i:i+256]
        key=(block[0]["event"],block[0]["case"],32)
        p.require([int(r["cell"]) for r in block]==list(range(256)),"regional ordering")
        cells=[{k:float(r[k]) for k in p.HEADER[4:]} for r in block]
        p.require(all(close(saved[key][k],v) for k,v in p.aggregate(cells).items()),"map averages")
    checks=list(p.differences(saved))
    p.require(len(checks)==135 and sum(r[2]==4 and not r[-1] for r in checks)==40 and
              all(r[-1] for r in checks if r[2]==16),"step audit")
    for event in p.EVENTS:
        p.require(p.score(saved,event,"full",32)[0]==0,"global loss comparison")
    p.require(p.spearman([1,1],[1,2]) is None and p.spearman([1,2],[2,1])==-1,"rank edge cases")
    held=[r for r in csv.DictReader(io.StringIO(read("observations.csv"))) if r["split"]=="test"]
    results=p.diagnose(saved,held)
    p.require(len(results)==227 and p.render(saved,reference,results,checks)==read("README.md"),
              "diagnostic report")
    p.require(len(list(csv.DictReader(io.StringIO(read("residuals.csv")))))==len(results),"residual count")
    print("Both regional modes, independent reports and Earth controls agree with archive.")


if __name__=="__main__":
    check(*map(Path,sys.argv[1:]))
