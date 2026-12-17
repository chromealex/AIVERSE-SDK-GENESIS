"""Reproduce the finite scenario posterior. No fitting or external dependencies."""
import csv
import io
import math
from pathlib import Path
import subprocess
import sys

NAMES = ("io", "europa", "ganymede", "callisto", "enceladus")


def rows(data):
    return list(csv.DictReader(io.StringIO(data)))


def encode(header, data):
    text = io.StringIO()
    w = csv.writer(text, lineterminator="\n")
    w.writerow(header.split())
    for row in data:
        w.writerow([f"{v:.12g}" if isinstance(v, float) else v for v in row])
    return text.getvalue()


def quantile(xs, weights, q):
    acc = 0.
    for x, w in sorted(zip(xs, weights)):
        acc += w
        if acc >= q:
            return x
    return max(xs)


def normalize(logw):
    offset = max(logw)
    w = [math.exp(v-offset) for v in logw]
    total = math.fsum(w)
    return [v/total for v in w]


def posterior(raw):
    data = {(int(r["case"]), int(r["n"]), r["body"]): r for r in rows(raw)}
    assert len(data) == 430
    weights, summary, convergence = [], [], []
    for case in range(43):
        for moon in NAMES:
            a,b = (data[case,k,moon] for k in (1,2))
            x,y = (float(row["liquid_m"]) for row in (a,b))
            convergence.append((case,moon,abs(x-y),int((x>0)!=(y>0)),
                                abs(float(a["active_yr"])-float(b["active_yr"]))))
    for n in (1,2):
        def series(body, key="ice_m", scale=.001):
            return [float(data[i,n,body][key])*scale for i in range(36)]
        vals = dict(io_TW=series("io","start_w",1e-12), europa_km=series("europa"),
                    enceladus_km=series("enceladus"), callisto_km=series("callisto"),
                    ganymede_km=series("ganymede"), water_km=series("enceladus","liquid_m"),
                    europa_W=series("europa","metabolic_cap_w",1),
                    enceladus_W=series("enceladus","metabolic_cap_w",1))
        obs = {"io_TW": (105,12), "europa_km": (29,10),
               "enceladus_km": (20,6), "callisto_km": (65,55)}
        for fit, fields in (("prior",()), ("all_four",tuple(obs)),
                            ("hold_galileo",("io_TW","europa_km","enceladus_km")),
                            ("hold_cassini",("io_TW","europa_km","callisto_km"))):
            logs = [-.5*sum(((vals[f][i]-obs[f][0])/obs[f][1])**2 for f in fields)
                    for i in range(36)]
            w = normalize(logs)
            ess = 1/math.fsum(v*v for v in w)
            for i,prob in enumerate(w):
                weights.append((n,fit,i,logs[i],prob))
            for field,x in vals.items():
                target, width = obs.get(field,(0,0))
                mass = sum(p for v,p in zip(x,w) if abs(v-target)<=width) if width else ""
                summary.append((n,fit,field,ess,*[quantile(x,w,q) for q in (.1,.5,.9)],
                                sum(p*v for v,p in zip(x,w)),mass))
    return {"weights.csv": encode("n fit case log_relative_likelihood weight",weights),
            "summary.csv": encode("n fit field effective_cases p10 median p90 mean interval_mass",summary),
            "refinement.csv": encode("case body liquid_difference_m changed active_difference_yr", convergence)}


def run(exe):
    def invoke(*args):
        return subprocess.check_output([exe,*args], text=True, encoding="utf-8")
    grid = invoke()
    return {"endpoints.csv": grid,"flow.csv": invoke("--flow"),"volume.csv": invoke("--volume"), **posterior(grid)}


if __name__ == "__main__":
    root = Path(sys.argv[2])
    root.mkdir(exist_ok=True, parents=True)
    for name,data in run(sys.argv[1]).items():
        (root/name).write_bytes(data.encode("utf-8"))
