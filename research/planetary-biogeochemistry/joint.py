"""One authoritative committed snapshot for a C3 → C2 → C4 window."""
from dataclasses import replace
from math import fsum
import json
import sys
import column as m
from biopump import exchange as e
import experiment as ex

STEP = 21600


def step(s,k,loop):
    layers = []
    for z,b in zip(e.DEPTHS,s.layers):
        # Mobile reactive allotments only. C2 mmol, C3 tracer packet mol.
        layers.append(dict(kg=z*1e4/9.81,dz=z,T=14.85,
                           **{key:b.pools[key]/1000 for key in "CWONPH"}))
    m.packets(layers,m.edges_for(layers,STEP,k,loop),"CWONPH")
    boxes = tuple(replace(b,pools=b.pools|{key:l[key]*1000 for key in "CWONPH"})
                  for b,l in zip(s.layers,layers))
    staged = replace(s,layers=boxes)
    owner = e.Owner(staged)
    journal = owner.confirm(e.propose(staged,STEP))
    closed = owner.state()
    e.residual(s,closed,journal["incoming"],journal["heat"],journal["unused"])
    return closed,journal


def run(case,k,loop):
    start = s = e.initial(case)
    journals = []
    for i in range(1461):
        try:
            s,j = step(s,k,loop)
        except Exception as exc:
            raise ArithmeticError((case,i,"joint",k,loop)) from exc
        journals.append(j)
    totals = [fsum(j[field] for j in journals) for field in ("incoming","heat","unused")]
    atom_err,energy_err = e.residual(start,s,*totals)
    mobile = s.layers[0].pools["P"]
    live = fsum(g.b for g in s.layers[0].groups.values())
    uptake = [fsum(g[field] for j in journals for g in j["groups"][0].values())
              for field in ("take_P","take_C","growth")]
    back = fsum(d["returned_P"] for j in journals for d in j["cells"])
    m.require(s.time_s==m.YEAR,"joint clock")
    return [case,k,loop,s.time_s,*uptake,live,back,mobile,atom_err,energy_err]


def c5():
    s = m.integrate("B10")
    b = s["layers"][-1]
    diagnostic = dict(source="C4 B10 bottom, ambient end state",time_s=s["time_s"],
                      modelYear=s["time_s"]/m.YEAR,regionId=47,reservoirId="ocean/4",
                      liquidSolutionKg=b["kg"],temperatureC=b["T"],salinity=35.,
                      seaPressureDbar=(b["top"]+b["bottom"])/2,phase="liquid",
                      aqueousMol={k:b[k] for k in m.MOBILE},
                      retainedMol={k:v for k,v in b.items() if k not in m.MOBILE and k not in m.META},
                      flags=s["flags"]+["conditionalSynthetic","noSpeciationInHotFluid"],
                      metabolicEnergyJ=None,uncertainty=None)
    ex.record("c5.json",json.dumps(diagnostic,indent=2,sort_keys=True,allow_nan=False)+"\n")


if __name__=="__main__":
    ex.write="--write" in sys.argv
    c5()
    ex.table("joint","case K_m2s loopPerYear time_s takeP takeC growthC liveC returnedP mobileSurfaceP errorMmol errorJ",
             (run(case,k,loop) for case in ("E10","E10off") for k in (0.,1e-5,1e-3) for loop in (0.,.02)))
