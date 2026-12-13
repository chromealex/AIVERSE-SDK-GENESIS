"""Finite C4 chemistry on C3 tracer packets. See METHODS.md for scenario domains."""
import csv
import sys
from pathlib import Path
from math import expm1, fsum, isfinite
from collections import defaultdict

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE/"owners"), str(HERE.parent/"ocean-nutrients")]
import transport as c3
import adapter
import minerals
import redox
from biopump import pump

YEAR = c3.YEAR
GRID = (0, 50, 100, 1000, 3500, 6000)
MOBILE = ("P", "Si", "N.dissolved", "N.nh4", "N.no2", "N.no3", "Fe.II", "Fe.III",
          "S.sulfate", "S.sulfide", "O2.aq", "H2.aq")
META = {"kg", "dz", "T", "top", "bottom"}
FACTORS = ("runoff", "area", "rock", "dissolve", "sorb", "mixing", "export",
           "length", "bury", "vent", "oxygen", "initial")
B = [f"B{i:02}" for i in range(1,11)]
C = ["sterile", "anoxic", "ferruginous", "sulfidic", "stratified",
     "poor_P", "poor_N", "poor_Fe", "high_Si", "isolated"]


def require(test, *where):
    if not test:
        raise ValueError(where)


def fraction(k, dt):
    return -expm1(-k*dt)


def vent_limits():
    # Physical ceilings from C3. Combining independent forcings is conditional.
    with (HERE/"owners/shell.csv").open() as f:
        heat = next(float(r["total_W_m2"]) for r in csv.DictReader(f)
                    if r["case"] == "C5" and r["world"] == "Snowball")
    with (HERE/"owners/fluxes.csv").open() as f:
        throughput = fsum(float(r["water"])+float(r["salt"]) for r in csv.DictReader(f)
                          if r["channel"] == "pair" and r["src"] == "0")
    return heat, throughput/c3.DAY


HEAT, FLOW = vent_limits()


def setup(case, **scales):
    require(case in B+C and set(scales) <= set(FACTORS), "case or factors")
    require(all(type(v) in (float,int) and isfinite(v) and v >= 0 for v in scales.values()), "scales")
    f = dict.fromkeys(FACTORS, 1.) | scales
    edges = {"B01": (0,6000), "B02": (0,100,6000)}.get(case, GRID)
    layers = []
    for i, (a,b) in enumerate(zip(edges,edges[1:])):
        kg = (b-a)*1e4/9.81
        temp = (8.,6.,4.,3.,2.)[i]
        x = c3.ocean(kg, temp, 35)
        l = dict(kg=kg, dz=b-a, T=temp, top=a, bottom=b)
        for e in ("P","Si"):
            l[e] = x[e]*f["initial"] if case != "poor_"+e else 0.
            for tag in ("particle","deposit","rock","pore","buried"):
                l[e+"."+tag] = 0.
        l.update(dict.fromkeys(redox.pools(), 0.))
        oxic = case not in C[1:4] and (case != "stratified" or i == 0)
        l.update({"N.dissolved": kg*.0005, "N.rock": 0., "N.no3": 0. if case=="poor_N" else x["N"],
                  "O2.aq": x["O2"]*f["oxygen"] if oxic else 0.,
                  "S.sulfate": kg*.001, "S.sulfide": kg*.0001 if case=="sulfidic" else 0.,
                  "Fe.II": kg*(1e-4 if case=="ferruginous" else 0. if case=="poor_Fe" else 1e-7),
                  "Fe.oxide": 0. if case=="poor_Fe" else kg*1e-8})
        layers.append(l)
    air, bed = layers[0], layers[-1]
    air.update({"N.n2": 1e4, "O2.air": 1000.*f["oxygen"] if air["O2.aq"] else 0.,
                "P.rock": 0. if case=="poor_P" else 1., "Si.rock": 100.,
                "N.rock": 0. if case=="poor_N" else 1.})
    bed.update({"Si.vent": 100., "Fe.vent": 0. if case=="poor_Fe" else 1., "S.vent": 1.,
                "P.onFe": 0., "P.onAl": 0., "P.CaP": 0., "Si.clay": 0., "Si.opal": 0.})
    return dict(case=case, time_s=0, layers=layers, factors=f)


def stocks(layers):
    return {(i,k): v for i,l in enumerate(layers) for k,v in l.items() if k not in META}


def totals(layers):
    d = defaultdict(list)
    for (i,k),v in stocks(layers).items():
        require(isfinite(v) and v >= 0, "inventory", i,k,v)
        d[k.split(".")[0]].append(v)
    return {k:fsum(v) for k,v in d.items()}


def packets(layers, edges, keys=MOBILE):
    """Only tracer slots are mutable here. C3 owns any physical updates."""
    boxes = {i:{k:l[k] for k in keys} for i,l in enumerate(layers)}
    moves = []
    sent = defaultdict(list)
    for name,i,j,kg in edges:
        l = layers[i]
        sent[i].append(kg)
        require(fsum(sent[i]) <= l["kg"] and 0 < layers[j]["kg"], "C3 donor",i)
        st = dict(liquidSolutionKg=l["kg"], liquid_kg=l["kg"]*(1-35*c3.R), T=l["T"])
        batch = c3.parcel(boxes[i], st, kg)
        moves.append((name,i,j,{k:batch[k] for k in keys}))
    closed = c3.commit(boxes, moves)
    for i,d in closed.items():
        layers[i].update(d)
    return [(name,i,k,j,k,v) for name,i,j,d in moves for k,v in d.items() if v]


def edges_for(layers, seconds, diffusivity, loop):
    edges = []
    for i,(l,r) in enumerate(zip(layers,layers[1:])):
        frac = c3.mix_fraction(diffusivity, seconds, (l["dz"]+r["dz"])/2)
        q = frac*min(l["kg"],r["kg"])
        if q:
            edges.extend([("mix",i,i+1,q),("mix",i+1,i,q)])
    if loop and len(layers)>1:
        q = abs(loop)*min(l["kg"] for l in layers)*seconds/YEAR
        for i in range(len(layers)):
            edges.append(("loop",i,(i+(1 if loop>0 else -1))%len(layers),q))
    return edges


def advance(state, window, reverse=False, ph=8.):
    """Return a new state plus directed mol. Failed proposals leave the opening intact."""
    case, f = state["case"], state["factors"]
    require(window.run==case and window.start==state["time_s"] and window.sub==1
            and window.seconds_per_year==YEAR and window.epoch==0
            and window.source=="C3-Julian-365.25d", "clock mismatch")
    seconds = window.end-window.start
    dt = seconds/YEAR
    layers = [l.copy() for l in state["layers"]]
    end = len(layers)-1
    log = []
    flags = set(state.get("flags", ()))
    geo = case in ("B05","B10") or case in C

    def move(tag,i,src,j,dst,amount):
        require(isfinite(amount) and 0 <= amount <= layers[i][src]
                and src.split(".")[0]==dst.split(".")[0], window.start,tag,i,src,amount)
        if amount:
            layers[i][src] -= amount
            layers[j][dst] += amount
            log.append((tag,i,src,j,dst,amount))

    def physical():
        if case in ("B05","isolated"):
            return
        loop = .02 if case in ("B09","B10") or case in C else 0.
        log.extend(packets(layers,edges_for(layers,seconds,1e-5*f["mixing"],loop)))

    def particles():
        if case in C or case in ("B04","B05"):
            return
        entries = pump.export(layers,seconds,f["export"],(500*f["length"],1500*f["length"]),
                              case!="B06",case in ("B08","B09","B10"))
        log.extend(("particle",*row) for row in entries)

    def inputs():
        if not geo:
            return
        top, bottom = layers[0], layers[end]
        for e,annual in (("P",.0001),("Si",.02),("N",.0001)):
            dose = annual*f["runoff"]*f["area"]*f["rock"]*dt
            move("river",0,e+".rock",0,"N.no3" if e=="N" else e,min(top[e+".rock"],dose))
        # One shared water-throughput cap for the entire hydrothermal packet.
        fluid = seconds*min(FLOW, HEAT/(c3.CP*(100-bottom["T"])))
        for e,dst,load,capacity in (("Si","Si",.01,.01),("Fe","Fe.II",1e-5,1e-5),
                                    ("S","S.sulfide",1e-5,1e-5)):
            request = load*dt*f["vent"]*(10 if case=="high_Si" and e=="Si" else 1)
            move("vent",end,e+".vent",end,dst,min(bottom[e+".vent"],request,fluid*capacity))
        move("air",0,"O2.air",0,"O2.aq",min(top["O2.air"],.01*dt))
        for a,b,k in (("N.n2","N.dissolved",1e-6),("N.dissolved","N.n2",1e-4)):
            move("air",0,a,0,b,top[a]*fraction(k,dt))
        for i,l in enumerate(layers):
            cfg = redox.example()
            cfg["rates"].update(vent_fe=0.,vent_s=0.)
            if i or case=="poor_N":
                cfg["rates"].update(lightning=0.,photo=0.)
            flags.update(redox.step(l,l,dt,cfg,lambda a,b,n:move("redox",i,a,i,b,n)))

    def sediments():
        if not geo and case not in ("B08","B09"):
            return
        b = layers[end]
        def bed(a,d,q):
            move("bed",end,a,end,d,q)
        for e in ("P","Si"):
            q = b[e+".deposit"]*fraction(.2*f["dissolve"],dt)
            bed(e+".deposit",e+".pore",q)
            q = (100*b[e]/b["kg"]-b[e+".pore"])*fraction(.5,dt)
            if q>=0:
                bed(e,e+".pore",q)
            else:
                bed(e+".pore",e,-q)
            bed(e+".deposit",e+".buried",b[e+".deposit"]*fraction(.01*f["bury"],dt))
            move("uplift",end,e+".buried",0,e+".rock",b[e+".buried"]*fraction(1e-5,dt))
        cfg = minerals.example()
        cfg.update(feRate=.5*f["sorb"],opalRate=.2*f["dissolve"],burialRate=.02*f["bury"])
        rename = {"P.aq":"P.pore","Si.aq":"Si.pore","P.deepSolid":"P.buried","Si.deepSolid":"Si.buried"}
        local = {k:b[rename.get(k,k)] for k in (*minerals.pools(),"Fe.oxide")}
        def transfer(a,d,q):
            bed(rename.get(a,a),rename.get(d,d),q)
            local[a] -= q
            local[d] += q
        flags.update(minerals.step(local,dict(kg=100.,tempC=b["T"],pH=ph,dbar=b["bottom"],sp=35.,kgL=1.028),
                      dt,cfg,transfer))

    ops = [physical,inputs,particles,sediments]
    for op in (reversed(ops) if reverse else ops):
        op()
    before, after = totals(state["layers"]),totals(layers)
    for e,n in before.items():
        require(abs(after[e]-n)<=1e-10*max(1,n),window.start,e,"step closure")
    return state | dict(layers=layers,time_s=window.end,flags=sorted(flags)), log


def window(state, dt_s):
    t = state["time_s"]
    return c3.Window(state["case"],t,t+dt_s,1,0.,YEAR,"C3-Julian-365.25d")


def profile(state):
    return [(state["case"],i,l["top"],l["bottom"],l["P"]*1e6/l["kg"],l["Si"]*1e6/l["kg"])
            for i,l in enumerate(state["layers"])]


def integrate(name,years=100,sub=4,reverse=False,ph=8.,**scales):
    state = setup(name,**scales)
    require(YEAR%sub==0,"integer substeps")
    for step in range(years*sub):
        state,_ = advance(state,window(state,YEAR//sub),reverse,ph)
    return state


if __name__=="__main__":
    # Standard output only. The preregistered profiles stay immutable.
    writer=csv.writer(sys.stdout,lineterminator="\n")
    writer.writerow("model layer top_dbar bottom_dbar phosphateUmolKg silicateUmolKg".split())
    for case in B:
        writer.writerows(profile(integrate(case)))
