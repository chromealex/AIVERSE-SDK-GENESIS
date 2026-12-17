"""S19. Audit global moon inventories and durations."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import io
import json
import math
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
DOCS = HERE.parents[2]/"docs"
sys.path.insert(0,str(HERE.parent/"crises"))
from report import checked, check, csv_text, split

PLAN = json.loads((HERE/"protocol.json").read_text(encoding="utf-8"))
BASE = PLAN["variants"] + ["low_surface","high_surface"]
EXTRA = ["stress_min","stress_max","strong_no_volcanism","strong_no_hydro","no_pressure_energy"]
BODIES = ("io","europa","ganymede","callisto","enceladus")
ORBITS = PLAN["variants"][:5]
SECTIONS = ["paths","orbits","transport","edge"]
END = 100000000
YEAR = 31557600


def parse(raw):
    for line in csv.DictReader(io.StringIO(raw)):
        check(None not in line and None not in line.values(),"CSV shape")
        r = {k:v if k in ("body","variant") else float(v) for k,v in line.items()}
        check(all(math.isfinite(x) for x in r.values() if isinstance(x,float)),"nonfinite data")
        yield r


def balance(a,b,what):
    check(abs(a-b)<=1e-8*max(1,abs(a),abs(b)),what)


def audit(d):
    by = {}
    for r in d["paths"]:
        body,v,n,m,t = (r[k] for k in ("body","variant","n","bins","year"))
        key = (body,v,n,m,t)
        check(key not in by,"duplicate state")
        by[key] = r
        q = by[body,v,n,m,0]
        balance(r["heat_j"]+q["energy_j"],r["loss_j"]+r["energy_j"],"thermal budget")
        balance(r["produced_kg"],sum(r[k] for k in ("lost_kg","reacted_kg","ice_o2_kg","ocean_o2_kg")),"oxygen")
        balance(r["generated_j"],r["used_j"]+r["lost_j"]+r["donor_j"],"reducing equivalents")
        balance(r["reacted_kg"]*237000/.016,r["used_j"],"reaction stoichiometry")
        balance(r["depth_m"],r["ice_m"]+r["deep_ice_m"]+r["liquid_m"],"water column")
        balance(r["salt_kg"],r["trapped_kg"]+r["liquid_kg"]*r["salinity_g_kg"]/1000,"salt")
        balance(r["tidal_w"],sum(r[k] for k in ("core_w","mantle_w","ocean_w","ice_w")),"partition")
        check(0<=r["salinity_g_kg"]<=35 and r["hydro_w"]+r["volcanic_w"]<=
              (r["core_w"]+r["mantle_w"]+r["radio_w"])*(1+1e-10),"inventory limits")
        check(0<=r["end_run_years"]<=r["longest_years"]<=r["powered_years"]<=r["contact_years"]
              <=r["wet_years"]<=t<=END and 0<=r["powered"]<=r["contact"]<=r["wet"]<=1,"durations")
        check(r["contact"]==(r["deep_ice_m"]==0 and r["liquid_m"]>0),"seafloor contact")
        check(max(r[k] for k in ("heat_error","salt_error","o2_error","donor_error"))<1e-8,"residual")
        if not r["contact"] or v in ("no_radiolysis","no_hydro","no_exchange","strong_no_hydro"):
            check(r["usable_w"]==0,"unsupported reaction")
        if "no_volcanism" in v:
            check(r["volcanic_w"]==0,"magmatic switch")
        if "no_pressure" in v:
            check(r["deep_ice_m"]==0,"pressure switch")
        if v=="no_pressure_energy" and not t:
            balance(r["energy_j"],by[body,"full",n,m,0]["energy_j"],"matched energy")
        if v in ("low_surface","high_surface","stress_min","stress_max"):
            ratio = dict(low_surface=.5,high_surface=1.5,stress_min=.1,stress_max=10)[v]
            balance(r["source_kg_yr"],by[body,"full",n,m,t]["source_kg_yr"]*ratio,"O2 scaling")
    times = [0,50000,100000,500000,1000000]+list(range(5000000,END+1,5000000))
    cases = [(v,n,1024) for v in BASE+EXTRA for n in (1,2)]+[("full",2,2048)]
    check(set(by)=={(b,v,n,m,t) for b in BODIES for v,n,m in cases for t in times},"state coverage")
    keys=set()
    for r in d["orbits"]:
        v,n,t = (r[k] for k in ("variant","n","year"))
        check((v,n,t) not in keys,"duplicate orbit")
        keys.add((v,n,t))
        rows = [by[b,v,n,1024,t] for b in BODIES]
        balance(r["moon_heat_j"],math.fsum(x["tidal_j"] for x in rows)+r["dione_tidal_j"],"six moons")
        balance(r["planet_heat_j"]+r["work_j"],r["spin_loss_j"],"planetary spin")
        balance(r["work_j"]-r["orbit_gain_j"],r["moon_heat_j"],"orbital work")
        check(max(r[k] for k in ("energy_error","angular_error","partition_error"))<1e-8,"orbit ledger")
        if v!="no_resonance":
            for a,b in [(rows[0]["axis_m"],rows[1]["axis_m"]),(rows[1]["axis_m"],rows[2]["axis_m"]),
                        (rows[4]["axis_m"],r["dione_axis_m"])]:
                check(abs((b/a)**1.5-2)<1e-10,"period ratio")
    check(keys=={(v,n,t) for v in ORBITS for n in (1,2) for t in times},"orbit coverage")
    for e in d["edge"]:
        check(e["min_liquid_m"]>0 and e["contact_years"]==END and e["heat_error"]<1e-8 and
              e["margin_j"]>0,"direct Enceladus column")
        if e["n"]<=2:
            for bins in ([1024,2048] if e["n"]==2 else [1024]):
                y=by["enceladus","full",e["n"],bins,END]
                check(abs(y["liquid_m"]-e["liquid_m"])<=10,"interpolation error")
    check([x["n"] for x in d["edge"]]==[1,2,4],"direct solve coverage")
    check(len(d["transport"])==22,"path diagnostic coverage")
    for x in d["transport"]:
        y=by[x["body"],"full",x["n"],1024,END]
        for k in ("hydro_w","chemical_w","ice_m"):
            balance(x[k],y[k],"constant donor test")
        rate=1/max(10000,x["path_m"]/.001)
        balance(x["delivery_kg_s"],x["source_kg_s"]*rate/(rate+1e-6),"analytic transport")
    return by


def pairs(by):
    out=[]
    for b in BODIES:
        for v in BASE+EXTRA+["thermal_grid"]:
            a = by[b,v,1,1024,END] if v!="thermal_grid" else by[b,"full",2,2048,END]
            c = by[b,a["variant"],2,1024,END]
            ok = all(a[k]==c[k] for k in ("wet","contact","powered"))
            change = [abs(a[k]-c[k])/END for k in ("wet_years","contact_years","powered_years","longest_years")]
            out.append([b,v,int(ok),*change,abs(a["liquid_m"]-c["liquid_m"]),
                        abs(a["used_j"]-c["used_j"])/max(1,c["used_j"]),int(ok and max(change)<=.05)])
    return csv_text("body variant same_end wet_change contact_change powered_change longest_change liquid_delta_m used_delta_rel pass",out)


def tests(by):
    out=[]
    for n in (1,2):
        def score(body,test,field,lo,hi,strict=False):
            def value(t):
                x = by[body,"full",n,1024,t]
                return x[field]/(1e12 if body=="io" else 1e3)
            year = 0 if body=="io" else END
            x = value(year)
            wet = body=="io" or by[body,"full",n,1024,year]["wet"]
            out.append([body,n,test,"TW" if body=="io" else "km",value(0),value(END),year,lo,hi,
                        max(0,lo-x,x-hi),int(wet and lo<=x and (x<hi if strict else x<=hi))])
        score("io","thermal","loss_w",93,117)
        score("europa","Juno","ice_m",19,39)
        score("ganymede","HST_depth","ice_m",0,330)
        score("callisto","Galileo_depth","ice_m",0,300,True)
        score("callisto","Galileo_reanalysis","ice_m",10,120)
        score("enceladus","libration","ice_m",14,26)
        score("enceladus","Cassini_shell","ice_m",25,29)
        score("enceladus","Cassini_water","liquid_m",26,30)
    return csv_text("body n test units initial final scored_year low high distance pass",out)


def endpoints(by):
    fields="wet_years contact_years powered_years longest_years magmatic_years ice_m liquid_m deep_ice_m salinity_g_kg hydro_w usable_w carbon_kg_yr"
    out=[]
    for b in BODIES:
        for v in BASE+EXTRA:
            for n in (1,2):
                r=by[b,v,n,1024,END]
                out.append([b,v,n,*[r[f] for f in fields.split()]])
    return csv_text("body variant n "+fields,out)


def reference(by):
    old=checked(DOCS/"horizons/moons.csv","a8f5943718cc8e6366d1c09c6905b4fc1c5e633a3e06ed7e8021e115129b3a53")
    out=[]
    for r in parse(old):
        if r["tidal_factor"]!=1 or r["initial_ice"]!=.5 or r["year"]!=END:
            continue
        x=by[r["body"],"full",r["n"],1024,END]
        out.append([r["body"],r["n"],r["heat_w"],x["tidal_w"]+x["radio_w"],r["tidal_w"]*YEAR*END,
                    x["tidal_j"],x["tidal_j"]/(r["tidal_w"]*YEAR*END),r["water_m"],x["liquid_m"]])
    return csv_text("body n s18_heat_w s19_heat_w s18_tidal_j s19_tidal_j work_ratio s18_water_m s19_water_m",out)

def diagram(by):
    svg=['<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="508" viewBox="0 0 1000 508" role="img" aria-labelledby="title description">',
         '<title id="title">Water columns and the effect of orbital coupling</title>',
         '<desc id="description">All four icy moons retain liquid in the nominal run. Deep ice isolates Ganymede and Callisto. Removing resonance cuts Europa and Enceladus contact to about thirty million years.</desc>',
         '<rect width="1000" height="508" rx="14" fill="#102535"/>',
         '<g font-family="sans-serif" fill="#f3f8fc">']
    def label(x,y,msg,size=15,color="#edf6fa",bold=400):
        svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{color}" font-weight="{bold}">{msg}</text>')
    def rect(x,y,width,height,color):
        svg.append(f'<rect x="{x:.2f}" y="{y}" width="{width:.2f}" height="{height}" fill="{color}"/>')
    label(30,40,"A liquid ocean can be isolated from rock",26,bold=700)
    label(30,69,"S19   /   Nominal column after 100 Myr   /   Each bar spans its own total water inventory",16,"#bad2e1")
    colors=("#e6f4f8","#25bcc2","#8590db")
    for x,c,s in zip((30,200,370),colors,("Upper ice","Liquid","Basal ice")):
        rect(x,96,19,14,c)
        label(x+30,109,s)
    label(604,109,"Depth, km",14)
    label(728,109,"Rock contact, Myr",15,bold=700)
    for x,t in ((728,"Locked"),(818,"Free"),(888,"No torque")):
        label(x,137,t,14,"#bad2e1")
    for j,b in enumerate(BODIES[1:]):
        y=157+68*j
        u=by[b,"full",1,1024,END]
        label(30,y+22,b.title(),17,bold=700)
        x=162
        for c,key in zip(colors,("ice_m","liquid_m","deep_ice_m")):
            width=400*u[key]/u["depth_m"]
            rect(x,y,width,28,c)
            x+=width
        label(612,y+21,f'{u["depth_m"]/1000:.1f}',16)
        for x,v in zip((728,818,888),("full","no_resonance","no_torque")):
            a=by[b,v,1,1024,END]["contact_years"]/1e6
            label(x,y+21,f"{a:.2f}",16,"#62e3da" if a else "#bad2e1")
    rect(30,430,940,1,"#466573")
    label(30,461,"Timing uses 50 kyr intervals. Free orbits retain the imposed planetary torque.",15,"#bad2e1")
    label(30,486,"Dry Io has no aquatic column. Rock contact alone cannot establish the presence of life.",15,"#bad2e1")
    return "\n".join(svg+['</g></svg>'])+"\n"

def report(by,files):
    def row(b,v="full",n=1): return by[b,v,n,1024,END]
    lines=["# S19 · Where can a dark ocean access chemical energy?", """
**The model keeps liquid on all four icy moons for 100 Myr.** Only
Europa and Enceladus retain direct contact with rock in the nominal
case. Neither modeled shell agrees with the independent thickness
checks. The remaining liquid on Enceladus is particularly sensitive
to the salt assumption. [Methods, sources and reproduction](../abyss.md)

![Water columns and rock contact](columns.svg)

## Conditions through time

All durations are in millions of years. Power is the final rate of
chemical energy release before any biological conversion. The test
requires liquid at rock, current hydrothermal and oxidant supply and
at least 10⁻¹⁰ W/m² averaged over the body.

| Body | Liquid | Contact | Above threshold | Longest continuous | Last power W | Carbon ceiling kg/yr |
|---|---:|---:|---:|---:|---:|---:|"""]
    for b in BODIES:
        x=row(b)
        lines.append(f'| {b.title()} | {x["wet_years"]/1e6:.2f} | {x["contact_years"]/1e6:.2f} | '
                     f'{x["powered_years"]/1e6:.2f} | {x["longest_years"]/1e6:.2f} | '
                     f'{x["usable_w"]:,.1f} | {x["carbon_kg_yr"]:,.1f} |')
    lines.append("""
The first Europa interval already meets the conditions on the 50 kyr
grid. Enceladus first qualifies at 100 kyr. The experiment ends while
both still qualify. A longer lifetime cannot be inferred. Carbon is
a hypothetical production ceiling. We do not simulate organisms here.

| Variant | Europa Myr | Enceladus Myr | Europa final MW | Enceladus final kW |
|---|---:|---:|---:|---:|""")
    for v in BASE:
        a,c=row("europa",v),row("enceladus",v)
        lines.append(f'| {v} | {a["powered_years"]/1e6:.2f} | {c["powered_years"]/1e6:.2f} | '
                     f'{a["usable_w"]/1e6:.3f} | {c["usable_w"]/1e3:.3f} |')
    lines.append("""
The intervals above the threshold span 0–100 Myr in these switches,
including deliberate interruptions of the reaction. They carry no probability
weights. [All endpoints](endpoints.csv) · [Time series](paths.csv)

## Energy and rock contact

At 100 Myr Europa receives 4,156.38 GW from tides and 162.92 GW from
radioactive decay, or **4,319.30 GW** in total. The [S18 comparison](s18.csv)
with fixed eccentricity gave 4,410.59 GW. Over the full horizon Europa's
tidal work is 100.29% of that S18 requirement. Enceladus receives only
45.22% of its previous tidal work. The imposed locks and torque model
permit a transfer of orbital energy but do not demonstrate permanent capture.
See the [six-body orbital budget](orbits.csv) and [equations](../abyss-orbits.md).

Europa allocates half of tidal heat to the core and mantle by assumption.
Together with decay, rock accounts for 2,241.11 GW or 51.9% of the final
power. The circulation estimate uses 224.11 GW of that same heat. Water
on rock does not establish active volcanism. None of the four nominal
wet cases crosses the magmatic threshold. With tenfold tidal dissipation,
the estimate allows an early seafloor magmatic interval on Europa of
100 or 75 kyr, depending on step, and 50 kyr on Enceladus. Removing
magmatism alone in that test leaves cumulative reaction energy unchanged
at the reported precision. Removing circulation stops the modeled pathway.

| World | Pressure at rock MPa | Upper ice km | Liquid km | Deep ice km | Salt g/kg water |
|---|---:|---:|---:|---:|---:|""")
    for b in BODIES[1:]:
        r=row(b)
        lines.append(f'| {b.title()} | {r["floor_mpa"]:.1f} | {r["ice_m"]/1e3:.3f} | '
                     f'{r["liquid_m"]/1e3:.3f} | {r["deep_ice_m"]/1e3:.3f} | {r["salinity_g_kg"]:.2f} |')
    lines.append("""
At about 1 GPa the modeled basal ice on Ganymede and Callisto
isolates the ocean from silicate. The model excludes transport through
that barrier. Suppressing pressure effects on melting removes it. Even
with matched initial stored energy the two then qualify for about
99.9 Myr each. This artificial comparison shows sensitivity to the phase
model. It cannot establish that the real moons lack chemical transport.

**Enceladus approaches the salt limit.** The 35 g/kg cap removes
83.0% of its salt from solution into an inactive reservoir. Keeping it
all dissolved at that same liquid mass would imply about 206 g/kg, well
outside the dilute approximation. With fresh water this moon loses
liquid at about 87.4 Myr. The nominal remnant is therefore conditional.
A [direct solve without interpolation](edge.csv) gives minimum liquid
depths of 2,500.09, 2,500.24 and 2,500.32 m at 50, 25 and 12.5 kyr.
All three retain contact. Spatially resolved phase chemistry remains
a larger uncertainty than table interpolation.

## Delivery through the upper ice

The Europa surface input of 12 kg O₂/s is prescribed. Of 3.787 × 10¹⁶ kg
formed in 100 Myr, 7.439 × 10¹⁵ kg reach its ocean (19.6%) and
6.756 × 10¹⁵ kg react. At the end 2.392 kg/s reach the water.
Donors could supply 126.46 MW, but restricted oxygen delivery and competing
losses limit the reaction to 32.21 MW. Both availability and chemistry
depend on the assumed circulation and turnover. [Supply model](../abyss-vents.md)

The [path-only test](transport.csv) freezes each final environment
and restarts the chemical stores empty for 100 Myr. Only the transport
distance changes. The first row per moon uses its modeled shell.

| Body | Path km | Delivered O₂ kg/s | Reaction W | Relative power |
|---|---:|---:|---:|---:|""")
    for r in parse(files["transport.csv"]):
        if r["n"]==1:
            lines.append(f'| {r["body"].title()} | {r["path_m"]/1000:.3f} | {r["delivery_kg_s"]:.6g} | '
                         f'{r["usable_w"]:,.1f} | {r["power_ratio"]:.3f} |')
    lines.append("""
These lengths diagnose the effect of uncertain transport. The study keeps
the original ice predictions and their discrepancies.

## Observational comparisons

The score uses the initial Io heat and the final ice or ocean thickness
on the other bodies. Both temporal grids give the same pass/fail results.

| Body and screen | Initial | Final | Reference | Units | Result |
|---|---:|---:|---:|---|---|""")
    for r in csv.DictReader(io.StringIO(files["holdouts.csv"])):
        if float(r["n"])==1:
            lines.append(f'| {r["body"].title()} · {r["test"]} | {float(r["initial"]):.3f} | '
                         f'{float(r["final"]):.3f} | {r["low"]}–{r["high"]} | {r["units"]} | '
                         f'{"inside" if r["pass"]=="1" else "outside"} |')
    lines.append("""
The two broad depth bounds are necessary geometric conditions under
conducting-ocean interpretations. They do not test conductivity. Callisto
misses the narrower 2026 estimate. Present-day measurements cannot validate
a 100 Myr forecast. The shell checks are comparisons of scale with
conditional inversions. [Scores and distances](holdouts.csv)

## Numerical checks

The [refinement table](convergence.csv) covers 26 variants on five bodies
and five additional thermal grid pairs. All endpoint classes agree.
The largest change in water, contact or qualifying duration is 25 kyr,
0.025% of the horizon. The largest change in cumulative reaction energy
is 0.147% or less. Neither resolution nor the duration criterion constrains
the accuracy of short magmatic episodes or the physical priors.
""")
    return "\n".join(lines)

def enrich(raw):
    d={k:list(parse(raw[k+".csv"])) for k in SECTIONS}
    by=audit(d)
    files=dict(raw)
    files.update({"endpoints.csv":endpoints(by),"holdouts.csv":tests(by),"s18.csv":reference(by),
                  "convergence.csv":pairs(by),"columns.svg":diagram(by)})
    files["README.md"]=report(by,files)
    return files


def build(exes,short=False):
    check(len(exes)==2,"need both builds")
    def run(exe):
        p=subprocess.run([exe,"--full" if short else "--scan"],capture_output=True,text=True)
        check(p.returncode==0,"native replay failed")
        return p.stdout
    with ThreadPoolExecutor(max_workers=2) as pool:
        a,b=pool.map(run,exes)
    check(a==b,"SDK modes disagree")
    raw=split(a,SECTIONS[:2] if short else SECTIONS)
    return raw if short else enrich(raw)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binaries",type=Path,nargs=2)
    parser.add_argument("--out",type=Path,required=True)
    parser.add_argument("--nominal",action="store_true")
    args=parser.parse_args()
    if args.out.exists():
        parser.error("Choose a fresh output directory")
    try:
        files=build([path.resolve() for path in args.binaries],args.nominal)
        args.out.mkdir(parents=True)
        for k,v in files.items():
            (args.out/k).write_bytes(v.encode("utf-8"))
    except (OSError,ValueError,subprocess.SubprocessError) as error:
        parser.error(str(error) if isinstance(error,ValueError) else "Cannot replay S19")
    print("Both numeric modes agree.")


if __name__=="__main__":
    main()
