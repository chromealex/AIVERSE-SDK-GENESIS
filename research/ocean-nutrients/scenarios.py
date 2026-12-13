"""Prescribed diagnostic forcings, all stocks in mol. No fitted inputs."""
import csv
from collections import defaultdict
from math import fsum
from pathlib import Path
import c2
import minerals
import model
import redox

CASES = ("modern", "early_anoxic", "ferruginous", "oxygenation", "sterile",
         "ocean_world", "frozen", "subglacial", "volcanic", "stagnant",
         "low_P", "excess", "closed", "drying", "thaw", "euxinic", "N_poor",
         "brine", "trace", "competition")


def setup(name):
    if name not in CASES:
        raise ValueError(name)
    env = dict(kg=1000., tempC=15., sp=35., dbar=0., pH=8., region=47,
               reservoir="surface", phase="liquid", source="C4 synthetic/" + name)
    # Dimensioned test rates. Scale designed to exercise active constraints.
    g = dict(landM2=1., rainMyr=1., runoffMyr=.5, ageYr=1e5, renewalYr=.01,
             erosionYr=.01, volcanicYr=.001, co2Pa=40., bioticFactor=1.,
             glacier=0., tempC=15., pH=7., flushPerM=4., ventSiYr=.02)
    box = redox.pools() | minerals.pools() | {"Si.vent": .1}
    for e, capacity in (("P", .001), ("Si", .1)):
        g[e] = dict(molM3=capacity, ageScaleYr=1e6, eaJmol=40000., order=.25, co2Order=.2)
        box.update({e+".rock": 10., e+".regolith": .2, e+".river": 0.})
    cfg = dict(geology=g, redox=redox.example(), minerals=minerals.example(),
               oxygenMolYr=0., trace={}, c2={})
    r = cfg["redox"]
    if name in ("early_anoxic", "ferruginous", "euxinic", "oxygenation"):
        box.update({"O2.aq": 0., "O2.air": 0., "Fe.oxide": 0.})
        env["pH"] = 7.
    if name == "early_anoxic":
        g.update(co2Pa=1000., landM2=.1)
    if name in ("ferruginous", "oxygenation"):
        box["Fe.II"] = .1
    if name == "oxygenation":
        box["O2.air"] = .5
        cfg["oxygenMolYr"] = .03
    if name == "euxinic":
        box.update({"S.sulfide": .1, "Fe.oxide": .001})
        r["metabolism"] = ["sulfate_reduction"]
    if name in ("ocean_world", "subglacial", "closed"):
        g["landM2"] = 0.
    if name == "subglacial":
        env.update(tempC=1., dbar=300., reservoir="deep")
    if name == "volcanic":
        env.update(reservoir="vent", dbar=2000., tempC=30.)
        g.update(volcanicYr=.3, ventSiYr=.4, pH=5., tempC=30.)
        r["rates"].update(vent_fe=1e-6, vent_s=1e-6)
    if name == "stagnant":
        g.update(renewalYr=0., volcanicYr=0., ageYr=1e8)
    if name == "low_P":
        g["P"]["molM3"] = 1e-12
    if name == "excess":
        box.update({"P.aq": .05, "Si.aq": 3.})
    if name in ("frozen", "closed", "drying", "thaw", "brine"):
        box.update({"P.aq": .001, "Si.aq": .05})
    if name == "closed":
        g["ventSiYr"] = 0.
        r["rates"].update(lightning=0., photo=0., vent_fe=0., vent_s=0.)
    if name == "N_poor":
        for key in box:
            if key.startswith("N."):
                box[key] = 100. if key == "N.n2" else 0.
        r["rates"].update(lightning=0., photo=0.)
    if name == "brine":
        env.update(kg=100., sp=95., phase="brine", tempC=-4., reservoir="icePore")
        g.update(glacier=1.)
    if name == "trace":
        for e in model.trace_catalog():
            box.update({e+".rock": .01, e+".aq": 0., e+".sediment": 0., e+".buried": 0.})
            cfg["trace"][e] = dict(inputYr=.01, lossYr=.1, burialYr=.01)
    if name in ("modern", "competition", "low_P"):
        r["metabolism"] = ["mineralization", "ammonia_oxidation", "nitrite_oxidation"]
        cfg["c2"] = c2.example()
        if name == "competition":
            g["P"]["molM3"] = .00001
            env["reservoir"] = "coastal"
        box.update(c2.pools(cfg["c2"]))
    for key in model.mobile(box):
        box[key + "_retained"] = 0.
    return dict(year=0., box=box), env, cfg


def simulate(name, steps=64, uniform=False, sensitivity=None):
    state, env, cfg = setup(name)
    cfg["geology"]["uniformInput"] = uniform
    if sensitivity:
        key, factor = sensitivity
        node = cfg
        *parents, field = key.split(".")
        for p in parents:
            node = node[p]
        node[field] *= factor
    initial = state["box"]
    flows, growth, flags, schedule = defaultdict(list), defaultdict(list), set(), []
    if name == "drying":
        phases = [(.5, {}), (.25, dict(kg=500., sp=70., phase="brine")),
                  (.25, dict(kg=0., phase="dry"))]
    elif name in ("frozen", "thaw"):
        phases = [(100., dict(kg=0., phase="ice", tempC=-25.))]
        if name == "thaw":
            phases.append((1., {}))
    else:
        phases = [(1., {})]
    for duration, overrides in phases:
        current = env | overrides
        dt = duration / steps
        for _ in range(steps):
            state, log, notes, grants = model.advance(state, current, dt, cfg)
            for src, dst, n in log:
                flows[src, dst].append(n)
            flags.update(notes)
            for key, n in grants.items():
                growth[key].append(n)
        sample = model.sample(state["box"], current, state["year"], flags)
        schedule.append(dict(env=current, steps=steps, dtYr=dt, sample=sample))
    final = state["box"]
    return dict(initial=initial, final=final, cfg=cfg, schedule=schedule, sample=sample,
                flows=[[a, b, fsum(q)] for (a, b), q in sorted(flows.items())],
                grantedMolC={k: fsum(v) for k, v in growth.items()},
                residual=model.mass_error(initial, final))


def water():
    path = Path(__file__).parent.parent / "column-scaling" / "water.csv"
    with path.open() as f:
        for i, row in enumerate(csv.DictReader(f)):
            mass = int(row["H2O_mg"]) + int(row["salt_mg"])
            end = mass - int(row["evaporated_mg"])
            env = dict(kg=end/1e6, phase="liquid", sp=float(row["SP"])*mass/end,
                       reservoir="lake", region=1, tempC=16.85 + float(row["delta_K"]),
                       dbar=0, source="C3 water.csv row " + str(i+1))
            s = model.sample({"P.aq": mass*1e-12, "Si.aq": mass*3e-12}, env, 0)
            err = max(abs(s[k+"UmolKg"] - scale*mass/end)
                      for k, scale in (("phosphate", 1), ("silicate", 3)))
            if err > 1e-11:
                raise ArithmeticError("C3 evaporation")
            yield [i+1, mass, end, s["phosphateUmolKg"], s["silicateUmolKg"], err]
