"""Audit S18 climate, carbon reservoirs, oceans and feeding roles."""
import argparse
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
import csv
import io
import json
import math
from pathlib import Path
import subprocess
import sys

import ecology
HERE = Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/"crises"))
from report import checked, check, csv_text, split, stellar

PLAN = json.loads((HERE/"protocol.json").read_text())
SECTIONS = ["benchmark","planets","moons","environments","web","pulse","isolated"]
PLANETS = ("earth","snowball","mars")
MOONS = ("europa","enceladus")
BODIES = PLANETS+MOONS
END = 1e8


def parsed(raw):
    for line in csv.DictReader(io.StringIO(raw)):
        check(None not in line and None not in line.values(),"CSV shape")
        r = {k:v if k in ("body","variant") else float(v) for k,v in line.items()}
        check(all(math.isfinite(x) for x in r.values() if isinstance(x,float)),"nonfinite output")
        yield r


def group(items,keys):
    out = defaultdict(list)
    for row in items:
        out[tuple(row[k] for k in keys.split())].append(row)
    return out


def audit(d):
    check(len(d["benchmark"])==12 and all(r["error"]<1e-8 for r in d["benchmark"]),"benchmarks")
    grids = group(d["planets"],"body variant n source sink ash")
    for (body,v,n,*_),rows in grids.items():
        check(body in PLANETS and sum(r["done"] for r in rows)==rows[-1]["done"]==1 and
              all(a["year"]<b["year"] for a,b in zip(rows,rows[1:])),"path coverage")
        age = 5e6 if v in ("high_strain","high_ash") and n>8 else END
        check(rows[-1]["year"]==age or rows[-1]["limit"],"unexplained censoring")
        for r in rows:
            check(r["error"]<1e-8 and r["budget"]<1e-8 and 0<=r["leads"]<=r["open"]+1e-15
                  and r["open"]<=1 and 0<=r["liquid"]<=1,"climate bounds")
            check(1<=r["pa"]<=1e5 and r["limit"]==(r["pa"] in (1,1e5))
                  and 0<=r["mild_years"]<=r["wet_years"]<=r["year"],"pressure or duration")
            initial = r["per_pa"]*(570 if body=="mars" else 28)
            rocks = 6480000*(.001*(3389500/6371000)**2 if body=="mars" else 1)
            land,sea = r["buried_land"],r["buried_floor"]
            scale = initial+2*rocks
            check(max(abs(r["atmosphere"]-initial-r["emitted"]+land+sea),
                      abs(r["crust"]-rocks-land-sea+r["recycled"]),
                      abs(r["mantle"]-rocks+r["emitted"]-r["recycled"]),
                      abs(r["atmosphere"]-r["per_pa"]*r["pa"]))<=1e-8*scale,"carbon transfer")
            check(abs(r["deposited"]-r["ash_lost"]-r["ash_stock"])<=
                  1e-8*max(1,r["deposited"]),"ash budget")
            if body=="mars":
                check(land==sea==r["liquid"]==r["leads"]==r["ice_m"]==0,"dry ground")
            if v in ("no_ash","no_ash_or_leads"):
                check(r["deposited"]==0,"ash disabled")
            if v in ("no_leads","no_ash_or_leads"):
                check(r["leads"]==0,"opening disabled")
            if v=="no_source":
                check(r["emitted"]==0,"source disabled")
            if v=="no_weather":
                check(land==sea==0,"weathering disabled")
            if v=="no_floor":
                check(sea==0,"seafloor disabled")
            if v=="no_recycle":
                check(r["recycled"]==0,"rock recycling disabled")
    check(len(d["moons"])==48*14,"moon coverage")
    for r in d["moons"]:
        check(r["error"]<1e-8 and 0<=r["wet_years"]<=r["year"] and
              abs(r["water_m"]+r["ice_m"]-r["depth_m"])<1e-8 and
              math.isclose(r["tidal_w"]+r["radio_w"],r["heat_w"]),"lunar water or power budget")
        if not r["tidal_factor"]:
            check(r["tidal_w"]==0,"tides disabled")
    check(len(d["isolated"])==4,"isolated moons")
    for r in d["isolated"]:
        check(max(r["heat_error"],r["orbit_error"])<1e-8 and
              abs(r["work_j"]+r["remaining_j"]-r["reservoir_j"])<1e-8*r["reservoir_j"] and
              math.isclose(r["initial_axis_m"]*(1-r["initial_e"]**2),
                           r["final_axis_m"]*(1-r["final_e"]**2),rel_tol=1e-8),"isolated orbit")
    pulses = group(d["pulse"],"variant n")
    check(len(pulses)==6 and all(rows[-1]["year"]==1000 and
          all(r["error"]<1e-8 for r in rows) for rows in pulses.values()),"short pulse")
    environments = d["environments"]
    check(tuple(r["body"] for r in environments)==BODIES,"body order")
    for e in environments:
        b = e["body"]
        if b in MOONS:
            x = next(r for r in d["moons"] if r["body"]==b and r["year"]==END and
                     r["tidal_factor"]==r["n"]==1 and r["initial_ice"]==.5)
            check(math.isclose(x["heat_w"]/x["area_m2"],e["geo_w_m2"]) and e["export_c"]==0,
                  "moon supply")
        else:
            x = grids[b,"full",1,1,1,1][-1]
            check(x["limit"]==e["censored"] and e["wet"]==(x["liquid"]>0),"habitat state")
        check(x["year"]==e["year"] and x["water_k"]==e["temp_k"],"habitat transfer")
        check(all(all(r[k]==e[k] for k in ("wet","temp_k","export_c","oxygen_mg_l","geo_w_m2"))
              for r in d["web"] if r["body"]==b and r["variant"]=="full"),"ecology boundary")


def comparisons(d):
    rows = []
    def test(b,n,field,units,value,lo,hi,baseline="",wet=True):
        rows.append((b,n,field,units,value,lo,hi,baseline,max(lo-value,value-hi,0),
                     int(lo<=value<=hi and wet)))
    for r in d["benchmark"]:
        if r["year"]!=10000:
            continue
        b,n = r["body"],int(r["n"])
        flux,err,kelvin = (239.7,3.3,288) if b=="earth" else (111.7,2.4,214)
        balance = r["solar"]*(1-r["albedo"])/4
        test(b,n,"OLR","W/m2",r["olr"],flux-err,flux+err,balance)
        test(b,n,"temperature","K",r["surface_k"],kelvin-5,kelvin+5,(balance/5.670374419e-8)**.25)
    for r in d["moons"]:
        if r["year"]!=END or r["initial_ice"]!=.5 or r["tidal_factor"]!=1:
            continue
        b,n = r["body"],int(r["n"])
        wet = r["water_m"]>0
        if b=="europa":
            test(b,n,"Juno","km",r["ice_m"]/1000,19,39,wet=wet)
        else:
            test(b,n,"libration","km",r["ice_m"]/1000,14,26,wet=wet)
            test(b,n,"north_pole_proxy","km",r["ice_m"]/1000,25,28,wet=wet)
            test(b,n,"upper_bound","GW",r["loss_w"]/1e9,0,54)
    return csv_text("body n test units value low high simple distance pass",rows)


def quantile(values,q):
    vals = sorted(values)
    i = q*(len(vals)-1)
    f = i-int(i)
    return vals[int(i)]*(1-f)+vals[math.ceil(i)]*f


def uncertainty(d):
    result = []
    for n in (1,2):
        for body in BODIES:
            moon = body in MOONS
            if moon:
                all_rows = [r for r in d["moons"] if r["body"]==body and r["n"]==n and
                            r["year"]==END and r["tidal_factor"]>0]
            else:
                all_rows = [r for r in d["planets"] if r["body"]==body and r["n"]==n and
                            r["variant"]=="ensemble" and r["done"]]
            total = len(all_rows)
            check(total==(9 if moon else 3 if body=="mars" else 27),"ensemble size")
            rows = [r for r in all_rows if r["year"]==END]
            missing = total-len(rows)
            persistent = sum(r["wet_years"]>.99*END for r in rows)
            possible = sum(r["wet_years"]+END-r["year"]>.99*END for r in all_rows if r["year"]<END)
            fields = ("ice_m","water_m","wet_years") if moon else (
                "surface_k","pa","open","ice_m","wet_years","mild_years")
            for key in fields:
                scale = END if key.endswith("_years") else 1
                values = [r[key]/scale for r in rows]
                result.append((body,n,key.replace("_years","_fraction"),total,missing,persistent,
                               persistent/total,(persistent+possible)/total,
                               *(quantile(values,q) for q in (.1,.5,.9))))
    return csv_text("body n field scenarios censored persistent lower upper p10 p50 p90",result)


def convergence(d):
    out = []
    for (body,v,q,s,a),rows in group([r for r in d["planets"] if r["done"] and r["n"]<=2],
                                     "body variant source sink ash").items():
        x,y = sorted(rows,key=lambda r:r["n"])
        delta = abs(x["year"]/y["year"]-1)
        frac = max(abs(x[k]/x["year"]-y[k]/y["year"]) for k in ("wet_years","mild_years"))
        same = x["limit"]==y["limit"] and (not x["limit"] or x["pa"]==y["pa"])
        good = same and (delta if x["limit"] else frac)<=.05
        out.append((body,v,q,s,a,x["year"],y["year"],delta,frac,x["thaw_start"],y["thaw_start"],int(good)))
    return csv_text("body variant source sink ash coarse_end fine_end relative_time fraction_delta "
                    "coarse_open fine_open pass",out)


def timing(d):
    out = []
    for r in d["planets"]:
        if not r["done"] or r["body"]=="mars":
            continue
        v = r["variant"]
        if v=="ensemble" and r["source"]==r["sink"]==1 and r["ash"]==10:
            v = "high_ash"
        if v=="no_source" or (r["body"]=="snowball" and v in ("high_ash","high_strain")):
            out.append((r["body"],v,50000/r["n"],r["year"],r["pa"],r["thaw_start"],r["open"]))
    for (v,n),rows in group(d["pulse"],"variant n").items():
        start = -1
        for r in rows:
            if r["open"]<=.5:
                start = -1
            elif start<0:
                start = r["year"]
        out.append(("snowball",v,1/n,1000,rows[-1]["pa"],start if 0<=start<=900 else -1,rows[-1]["open"]))
    return csv_text("body variant dt_years last_year final_pa open_start open",out)


def diagram(d):
    cells = {(r["body"],r["ash"],r["source"],r["sink"]):r for r in d["planets"]
             if r["done"] and r["variant"]=="ensemble" and r["n"]==1}
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="700" viewBox="0 0 1000 700">',
           '<title>Endpoint temperature and exposed ocean across 54 climate scenarios</title>',
           '<rect width="1000" height="700" fill="#f3f6f7"/>',
           '<g font-family="Helvetica,Arial,sans-serif">']
    def text(x,y,label,size=14,color="#16344a",center=False,bold=False):
        anchor = "middle" if center else "start"
        weight = 700 if bold else 400
        svg.append(f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-weight="{weight}" '
                   f'font-size="{size}" fill="{color}">{label}</text>')
    def box(x,y,w,h,fill):
        svg.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="5" fill="{fill}"/>')
    text(32,44,"How much ocean is exposed at 100 million years?",26,bold=True)
    text(32,74,"Numbers show global surface temperature in K. Columns vary the volcanic source and rows vary the sink.",16)
    for j,key in enumerate((.1,1,10)):
        x=182+267*j
        text(x+117,114,f"{key:g} g ash per m² per year",16,center=True,bold=True)
        for k,scale in enumerate((.5,1,2)):
            text(x+38+79*k,142,f"{scale:g}×",14,center=True)
    for i,b in enumerate(("earth","snowball")):
        y=157+i*203
        text(32,y+66,"Earth" if not i else "Snowball",17,bold=True)
        text(32,y+88,"1.00 Sun" if not i else "0.94 Sun")
        for j,sink in enumerate((.5,1,2)):
            text(157,y+32+j*55,f"{sink:g}×",15,center=True)
            for k,ash in enumerate((.1,1,10)):
                for l,q in enumerate((.5,1,2)):
                    r=cells[b,ash,q,sink]
                    x,t=182+k*267+l*79,y+j*55
                    color = ("#d5dde2" if r["limit"] else "#087c70" if r["open"]>.5 else "#3a548e")
                    box(x,t,75,51,color)
                    text(x+37,t+32,"limit" if r["limit"] else f'{r["surface_k"]:.1f}',
                         16,"#16344a" if r["limit"] else "white",True,True)
    for i,(color,label) in enumerate((("#087c70","Over half exposed"),("#3a548e","At most half exposed"),
                                      ("#d5dde2","Outside pressure range before end"))):
        x=(32,315,606)[i]
        box(x,568,24,24,color)
        text(x+33,586,label,15)
    text(32,630,"Open water can still be below 273.15 K because of salinity. All three groups start with the same strain rate.",16)
    text(32,660,"Each cell is one designed experiment. Grey cells stop at a pressure boundary and have no end temperature.",16)
    return "\n".join(svg+["</g>","</svg>",""])


def report(d,files,web):
    def read(name):
        return list(csv.DictReader(io.StringIO(files[name+".csv"])))
    stats = []
    for r in read("uncertainty"):
        if r["n"]=="1" and r["field"] in ("surface_k","water_m"):
            divisor = 1000 if r["field"]=="water_m" else 1
            quantity = "Liquid km" if divisor==1000 else "Surface K"
            spread = " | ".join(f"{float(r[k])/divisor:.2f}" for k in ("p10","p50","p90"))
            stats.append(f'| {r["body"]} | {r["scenarios"]} | {r["censored"]} | {r["persistent"]} | {quantity} | {spread} |')
    tests = []
    for r in read("holdouts"):
        if r["n"]=="1":
            simple = f'{float(r["simple"]):.2f}' if r["simple"] else "—"
            tests.append(f'| {r["body"]} | {r["test"]} ({r["units"]}) | {float(r["value"]):.3f} | '
                         f'{float(r["low"]):g}–{float(r["high"]):g} | {simple} | '
                         f'{"in" if int(r["pass"]) else "outside"} |')
    effects = []
    for r in d["planets"]:
        if r["body"]=="snowball" and r["n"]==1 and r["variant"]!="ensemble" and r["done"]:
            mark = " limit" if r["limit"] else ""
            effects.append(f'| {r["variant"]} | {r["year"]/1e6:.2f}{mark} | {r["pa"]:.1f} | '
                           f'{r["surface_k"]:.2f} | {r["ice_m"]:.2f} | {100*r["open"]:.4f} |')
    europa = []
    for r in d["moons"]:
        if (r["body"]=="europa" and r["n"]==r["tidal_factor"]==1 and
                r["initial_ice"]==.5 and r["year"] in (0,END)):
            tide,rock = r["tidal_w"],r["instant_radio_w"]
            europa.append(f'| {r["year"]/1e6:g} | {tide/1e9:,.3f} | {rock/1e9:.3f} | '
                          f'{(tide+rock)/1e9:,.3f} | {(tide+rock)/r["area_m2"]:.4f} |')
    return f"""# S18 · How long does liquid water persist?

**The assumed supply of orbital energy changes the answer.** With
maintained eccentricity both simulated moons have liquid at 100 Myr.
In the isolated two-body calculation their modeled water columns freeze
after about 30 Myr. The nominal ice thickness misses the observations for
both moons. [Methods, references and reproduction](../horizons.md)

## Climate scenarios

The 10th, 50th and 90th percentiles describe completed trajectories
at 100 Myr. They depend on the chosen input grid. Persistent means
liquid at the end of intervals covering more than 99% of the horizon.
The moon grid here assumes maintained forcing.

| World | Cases | Censored | Persistent | Endpoint | P10 | Median | P90 |
|---|---:|---:|---:|---|---:|---:|---:|
{chr(10).join(stats)}

Mars starts dry by construction. The experiment cannot address loss
of a martian ocean. Five snowball runs stop at 100 kPa CO₂. They bound
the number of persistent cases between 22 and 27. The open-water outcome
is more restrictive. At nominal strain, **9 of 27** snowball cases
finish with a majority of the ocean exposed, all at the largest ash flux.
The other 13 completed cases retain majority ice. No conclusions about
the final cover of the five censored cases follow.

![Effect of ash, outgassing and weathering](forcing.svg)

[All endpoints and trajectories](planets.csv) · [Ranges at both resolutions](uncertainty.csv)

## Carbon and ice

At nominal inputs the initially open Earth ends at 278.55 K and 104 Pa
CO₂. The snowball ends with 149 m of ice and only 0.045% exposed water.
It retains a large liquid reservoir below the ice. Conditioning the
silicate sink on open area assumes that exposure of land follows
exposure of water. The model has no map of continents.

| Snowball variant | End Myr | CO₂ Pa | Surface K | Ice m | Exposed % |
|---|---:|---:|---:|---:|---:|
{chr(10).join(effects)}

At 1/yr strain the opening of more than half the ocean persists from
about 2.50 Myr. The nominal strain is 0.1/yr. At 10 g ash/m²/yr with nominal
strain and carbon inputs the coarse grid first showed this opening at
its first 50 kyr output. An independent [1,000-year run](pulse.csv)
placed it at 17, 17 and 16.92 years on annual, quarterly and monthly
steps respectively. At year 1000 the open area was about 94%, but the
water was still near its saline freezing point. This rapid response
depends on continuous deposition and prescribed optical properties.

The first refinement from 50 to 25 kyr [missed the 5% timing test](convergence.csv)
in two source-off cases. The time to the 1 Pa calculation limit fell
from 39.44 to 34.73 kyr on Earth and 67.63 to 63.81 kyr on the snowball.
[Smaller steps](timing.csv) down to 12.21 yr gave 24.70 and 58.98 kyr.
The limit records the end of the model's pressure range.

## Tidal energy

| World | Nominal ice km | Liquid km | Maintained work / initial eccentricity energy | First frozen census without pumping, Myr |
|---|---:|---:|---:|---:|
| Europa | 3.94 | 63.92 | 36.53 | 29.825 |
| Enceladus | 30.59 | 59.56 | 244.00 | 31.100 |

These census times use 25 kyr steps. Both moons freeze completely in the
active column by 100 Myr without pumping. The prescribed eccentricity
requires external replenishment. The two limits omit resonant evolution.
The measured ice properties cannot tell us which future trajectory will
occur. [Maintained](moons.csv) · [Isolated](isolated.csv)

### Where does Europa's heat come from?

| Time, Myr | Tidal GW | Radioactive decay GW | Total GW | Global input W/m² |
|---|---:|---:|---:|---:|
{chr(10).join(europa)}

The table gives instantaneous inputs at the start and end. The energy
solver uses the mean radioactive power over each interval. Both inputs
share one budget. At the start the modeled shell loses about 1,157 GW,
less than the incoming power, so ice melts. By 100 Myr the loss nearly
balances the input. The large tidal term follows from the imposed
eccentricity and dissipation factor of 0.01. The thin shell compared
with Juno is a reason for caution about this estimate.

[NASA describes the 4:2:1 resonance](https://science.nasa.gov/jupiter/jupiter-moons/europa/europa-facts/)
of Io, Europa and Ganymede. Their interactions help maintain Europa's
eccentricity and periodic deformation. S18 does not calculate the power
supplied by the resonance. When isolated, the final 50 kyr interval has
only 0.00057 **watts** of tidal heating. Radioactive decay still supplies
about 163 **gigawatts**. This remaining power does not keep liquid in
the modeled column.

The heat budget gives no location or confirmation of hydrothermal vents.
The ecology model separately assumes an incoming chemical donor flux
scaled to interior power. That assumption supplies free energy for
chemosynthesis without extracting heat from the column a second time.

## Observational screens

| Body | Quantity | Model | Comparison interval | Simple model | Result |
|---|---|---:|---:|---:|---|
{chr(10).join(tests)}

The simple planet estimates use absorbed sunlight and blackbody
equilibrium. Earth's outgoing longwave radiation (OLR) differs from this
energy balance by the imposed 0.09 W/m² basal heating. Mars reproduces
the balance exactly to display precision. Both pass the flux screens
even with this simple estimate. Earth's surface temperature is **11.85 K
too cold** against the 288 K reference. These comparisons do little to
validate a high-CO₂ spectrum. The moon controls test global modeled
columns against conditional inversions. The Enceladus 54 GW upper limit
is a weak check. Neither a fresh measurement of globally averaged thickness
nor a detection of life follows from any of these screens.

[Planet snapshots](benchmark.csv) · [All comparisons](holdouts.csv)

{ecology.report(web)}

The [habitats](environments.csv) use the nominal endpoint, with tides
maintained for the moons. Oxygen, chemical donors and founders are external
assumptions on one square metre. Both moon patches have the same carbon
supply because the oxygen cap binds. The ecological clock runs for 1,200
years separately from the geological experiment. The frozen isolated
endpoints would not admit these aquatic patches. See [all controls and
lineage histories](web.csv).
"""


def enrich(files):
    d = {k:list(parsed(files[k+".csv"])) for k in SECTIONS}
    audit(d)
    web = list(csv.DictReader(io.StringIO(files["web.csv"])))
    files.update({"holdouts.csv":comparisons(d),"uncertainty.csv":uncertainty(d),
                  "convergence.csv":convergence(d),"timing.csv":timing(d),
                  "forcing.svg":diagram(d)})
    files["README.md"] = report(d,files,web)
    return files


def forcing():
    # S11 solar ratio of mean photons to bolometric flux, normalized to S18.
    fields = stellar()[0].splitlines()
    return str(1361/4*math.fsum(map(float,fields[2].split()))/
               math.fsum(map(float,fields[1].split())))+"\n"


def build(exes,environments=False):
    check(len(exes)==2,"need both builds")
    payload = forcing()
    def run(exe):
        p = subprocess.run([exe,"--environments" if environments else "--scan"],input=payload,text=True,capture_output=True)
        check(p.returncode==0,"native replay failed")
        return p.stdout
    with ThreadPoolExecutor(max_workers=2) as pool:
        a,b = pool.map(run,exes)
    check(a==b,"SDK modes disagree")
    files = split(a,SECTIONS)
    return {"environments.csv":files["environments.csv"]} if environments else enrich(files)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binaries",type=Path,nargs=2)
    parser.add_argument("--out",type=Path,required=True)
    parser.add_argument("--environments",action="store_true")
    args = parser.parse_args()
    if args.out.exists():
        parser.error("Choose a fresh output directory")
    try:
        files = build([path.resolve() for path in args.binaries],args.environments)
        args.out.mkdir(parents=True)
        for k,v in files.items():
            (args.out/k).write_bytes(v.encode("utf-8"))
    except (OSError,ValueError,subprocess.SubprocessError) as error:
        parser.error(str(error) if isinstance(error,ValueError) else "Cannot replay S18")
    print("Both numeric modes agree.")


if __name__=="__main__":
    main()
