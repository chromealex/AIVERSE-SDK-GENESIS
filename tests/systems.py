"""Audit S11 sampling and energy budgets, biological handoff and CLI rejection."""
import csv
import hashlib
import io
import math
from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[1]
TOOLS=ROOT/"tools"/"reproduce"/"systems"
OUT=ROOT/"docs"/"systems"
sys.path.insert(0,str(TOOLS))
import report as r


def rejection(exe,mode,bad):
    p=subprocess.run([exe,mode],input=bad,text=True,capture_output=True)
    r.require(p.returncode and not p.stdout,"invalid input accepted")


def audit(exes):
    data=r.reproduce(exes)
    live,maps=r.inspect(data)
    saved={k:(OUT/k).read_text(encoding="utf-8") for k in data}
    scan,reference=r.inspect(saved)
    r.require(r.render(saved,scan,reference)==saved["README.md"],"stale report")
    r.require(r.surface(reference)==saved["surface.svg"],"stale illustration")
    ET.fromstring(saved["surface.svg"])
    r.require(all(item[-1] for item in r.convergence(live,maps)),"step checks")
    for run,n in live:
        now=live[run,n]
        old=scan[run,n]
        for k in now:
            if k!="case":
                r.require(math.isclose(now[k],old[k],rel_tol=1e-5,abs_tol=1e-7),f"{run} {k} drift")
        if run=="solar":
            r.require(abs(now["flux_w_m2"]/now["reference_f4"]-1)<.01 and
                      now["eclipse_w_m2"]==0,"unocculted area mean")
        else:
            r.require(now["eclipse_w_m2"]>0,"missing eclipse")
        if n==192:
            r.require(any(c["flux_w_m2"]==0 for c in maps[run,n,"first"]),"no night")
    for key,cells in maps.items():
        for cell,archive in zip(cells,reference[key]):
            for k in ("flux_w_m2","uv_w_m2","par_m2_s","eclipse_w_m2"):
                r.require(math.isclose(cell[k],archive[k],rel_tol=2e-5,abs_tol=1e-5),"cell drift")
    r.require(max(c["eclipse_w_m2"] for c in maps["multi",192,"shadow"])>1000,
              "local shadow missing")
    for name in r.CASES:
        def rows(files):
            return list(csv.DictReader(io.StringIO(files[name+".csv"])))
        actual,original=rows(data),rows(saved)
        r.require(len(actual)==len(original)==960,"diversity grid")
        for a,b in zip(actual,original):
            r.require(all(a[k]==b[k] for k in ("event","variant","forced","generation","alive")),
                      "population drift")
    # Use the S10 controls as independent records, without feeding any
    # historical extinction values into the native simulations.
    r.require("**missed**" in r.bio.observed(data),"primary failure hidden")
    raw=(TOOLS/"example.txt").read_text()
    custom=r.split(r.pair(exes[:2],"--custom",raw))
    other,_=r.inspect(custom,True)
    now=live["multi",96]
    r.require(all(v==now[k] for k,v in next(iter(other.values())).items() if k!="case"),
              "preset and explicit system differ")
    for exe in exes[:2]:
        for bad in ("",raw+"extra",raw.replace("4 1\n","4 9\n"),
                    raw.replace("moon ","other "),raw.replace("35064 ","-1 "),
                    raw.replace("star 1 ","star 0 ")):
            rejection(exe,"--custom",bad)
    for exe in exes[2:]:
        for bad in ("","1 1\n-1","1 1\n"+"0 "*257):
            rejection(exe,"--scan",bad)


if __name__=="__main__":
    for name,digest in [
        ("protocol.json","6bec604490b989d6359466a78b3a0632366d45d5592ef4e5294827f731085224"),
        ("dynamics-protocol.json","9ef10f638e930a9790be0ecff54b6666f4aae9d65c9bab34148a4a0dad3cdf85"),
        ("../diversity/protocol.json","b6456fcacd1d1dcca013209e3c672eeaea861e3508c8095526c1c6cae21e4f41")]:
        r.require(hashlib.sha256((TOOLS/name).read_text(encoding="utf-8").encode()).hexdigest()==digest,
                  "changed protocol")
    audit(list(map(Path,sys.argv[1:])))
    print("Both SDK builds agree on orbital forcing, maps and consumer outcomes.")
