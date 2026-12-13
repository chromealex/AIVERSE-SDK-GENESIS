"""Reproduce the registered comparisons in docs/ocean-protocol.md."""
import argparse
import csv
import io
import math
from pathlib import Path
import subprocess
from check_a16n import extract, TABLE
from check_cold_ocean import CRM, verify_source
from check_coupled_ocean import check

ROOT = Path(__file__).resolve().parents[1]
AUX = ROOT / "data/a16n-nutrients.csv"
LAB = ROOT / "data/woosley-ph.csv"
OUT = ROOT / "docs/ocean-samples.csv"
METRICS = ROOT / "docs/ocean-metrics.csv"


def store(path, content, write):
    if write:
        path.write_bytes(content)
    check(path.read_bytes() == content, "table drift", path.name)


def table(path, fields, rows, write):
    out = io.StringIO()
    w = csv.writer(out, lineterminator="\n")
    w.writerow(fields.split())
    w.writerows(rows)
    store(path, out.getvalue().encode(), write)


def nutrients(source, write):
    check(extract(source) == TABLE.read_bytes(), "A16N extraction")
    selected = {r["sample_id"] for r in csv.DictReader(TABLE.read_text().splitlines())}
    stream = io.StringIO(source.read_text(encoding="utf-8-sig"))
    header = next(l for l in stream if l.startswith("EXPOCODE,")).strip().split(",")
    units = dict(zip(header, next(stream).strip().split(",")))
    fields = ("PHSPHT", "SILCAT")
    check(all(units[k].strip()=="UMOL/KG" for k in fields), "units")
    accepted = []
    for r in csv.DictReader(stream, fieldnames=header):
        if r["EXPOCODE"].strip()=="END_DATA":
            break
        key = "/".join(r[k].strip() for k in ("STNNBR","CASTNO","SAMPNO"))
        if key in selected and all(r[k+"_FLAG_W"].strip()=="2" for k in fields):
            values = [r[k].strip() for k in fields]
            check(all(v and 0 <= float(v) <= 10000 for v in values), "invalid accepted sample", key)
            accepted.append([key, *values])
    table(AUX, "sample_id phosphate silicate", accepted, write)


def read(path):
    with path.open() as f:
        return list(csv.DictReader(f))


def samples():
    # Table 1, Woosley (2021). Each certified batch is analysed separately.
    for r in read(LAB):
        batch = int(r["Batch"])
        _,s,ta,dic,*_ = next(a for a in CRM if a[0]==batch)
        t = float(r["Temperature"])
        yield "CRM_cold" if t<0 else "CRM_warm", f"{batch}/{t}", float(r["pH"]), 0, (
            ta,dic,s,t,.45,7.3 if batch==179 else 2.1)
    aux = {r["sample_id"]:r for r in read(AUX)}
    check(len(aux)==len(read(AUX)), "duplicate nutrient id")
    for r in read(TABLE):
        key = r["sample_id"]
        if key not in aux:
            continue
        n = aux.pop(key)
        yield "A16N", key, float(r["ph_sws"]), 1, (
            float(r["ta"]),float(r["dic"]),float(r["salinity"]),25.,
            float(n["phosphate"]),float(n["silicate"]))
    check(not aux, "unmatched samples")


def solve(exe, inputs):
    stream = "".join(" ".join(map(str,v))+"\n" for v in inputs)
    lines = subprocess.check_output([exe], input=stream, text=True).splitlines()
    check(len(lines)==3*len(inputs), "missing rows")
    return [None if s=="NA" else list(map(float,s.split())) for s in lines]


def compare_external(exe):
    import numpy as np
    import PyCO2SYS as py
    check(py.__version__=="1.8.3.4", "PyCO2SYS version")
    grid = [(2300,2100,s,t,p,si) for s in (33,35,40)
            for t in (-1.5,-.001,0,.001,5,12.5,20,24.999,25,30,39)
            for p,si in ((0,0),(.45,7.3),(2,150))]
    ta,dic,s,t,p,si = np.array(grid).T
    inputs = dict(par1=ta,par2=dic,par1_type=1,par2_type=2,salinity=s,temperature=t,
                  total_phosphate=p,total_silicate=si,opt_total_borate=2,opt_buffers_mode=0)
    # Both reference sets on TOTAL scale. Conversion commutes with log interpolation.
    warm, cold = (py.sys(**inputs,opt_k_carbonic=k) for k in (15,18))
    x = np.clip(t/25,0,1)
    w = x*x*(3-2*x)
    constants = {k: cold[k]**(1-w)*warm[k]**w for k in ("k_carbonic_1","k_carbonic_2")}
    ref = py.sys(**inputs,opt_k_carbonic=15,**constants)
    model = np.array(solve(exe,grid)[2::3])
    for i, key in enumerate(("pH_total","pH_sws","aqueous_CO2","alkalinity_phosphate","alkalinity_silicate")):
        error = np.max(np.abs(model[:,i]-ref[key]))
        print(len(grid), key, "max error", error)
        check(error < (1e-7 if i<2 else 1e-5), key, error)


def main(args):
    if args.a16n:
        nutrients(args.a16n,args.write)
    if args.woosley:
        verify_source(args.woosley)
        store(LAB,args.woosley.read_bytes(),args.write)
    verify_source(LAB)
    rows = list(samples())
    grid = [r[-1] for r in rows]
    signatures = []
    for mode in (0,1):
        exe = args.build.resolve()/f"samples{mode}"
        signatures.append(solve(exe,grid))
        if args.pyco2sys:
            compare_external(exe)
    check(signatures[0]==signatures[1], "numeric modes")
    allrows, metrics = [], []
    for i,(group,key,obs,col,params) in enumerate(rows):
        triple = signatures[0][3*i:3*i+3]
        if params[3]>39.85:
            check(triple==[None]*3,"domain")
            allrows.append([group,key,obs,None,None,None])
            continue
        check(all(triple),"missing solution",key)
        if params[3]<0 or params[3]>=25:
            check(triple[0]==triple[1],"unchanged endpoint",key)
        allrows.append([group,key,obs,*[f"{a[col]:.9f}" for a in triple]])
    for group in ("CRM_cold","CRM_warm","A16N"):
        current = [r for r in allrows if r[0]==group]
        for j,name in enumerate(("legacy","continuous","with_nutrients")):
            diff = [float(r[3+j])-r[2] for r in current if r[3+j] is not None]
            n = len(diff)
            total = len(read(TABLE)) if group=="A16N" else len(current)
            stats = (sum(diff)/n,sum(map(abs,diff))/n,math.sqrt(sum(v*v for v in diff)/n))
            metrics.append([group,name,total,n,*[f"{v:.9f}" for v in stats]])
    table(OUT,"group sample measured legacy continuous with_nutrients",allrows,args.write)
    table(METRICS,"group method total used bias mae rmse",metrics,args.write)
    print(METRICS.read_text())
    sweep = solve(exe,[(2300,2100,35,t,0,0) for t in (-.001,0,24.999,25)])
    for i in (0,6):
        print("pH total increments", [sweep[i+3+n][0]-sweep[i+n][0] for n in range(2)])
        check(abs(sweep[i+4][0]-sweep[i+1][0])<.0001, "boundary")


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build",type=Path)
    parser.add_argument("--a16n",type=Path)
    parser.add_argument("--woosley",type=Path)
    parser.add_argument("--write",action="store_true")
    parser.add_argument("--pyco2sys",action="store_true")
    main(parser.parse_args())
