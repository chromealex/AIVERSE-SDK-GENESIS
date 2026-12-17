"""Replay seasonal S17 worlds and independently score deglacial records."""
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
sys.path.insert(0,str(HERE.parent/"cryosphere"))
from replay import map_svg
import study as old
from study import checked, check, csv_text, subset, avg, valid, SEEDS

PLAN = json.loads((HERE/"protocol.json").read_text())
DESIGNS = [(v,1) for v in PLAN["variants"]]+[("full",2),("no_feedback",2)]
SECTIONS = ["glacial","maps","physics","trials","paths","latitude","snow","seasons","transition","polar","meals"]


def archive(files):
    return {k:list(old.prior.rows(files[k+".csv"])) for k in SECTIONS}


def audit(d):
    trials = subset(d["trials"],"variant n forced seed")
    paths = subset(d["paths"],"variant n forced seed")
    physics = subset(d["physics"],"variant n forced")
    anchors = subset(d["latitude"],"variant n forced seed")
    count = len(DESIGNS)*2*len(SEEDS)
    check(len(trials)==len(paths)==len(anchors)==count and len(physics)==count//len(SEEDS),
          "scenario grid")
    times = (0,1,5,10,20,1e6)
    for v,n in DESIGNS:
        for forced in (0,1):
            k = v,n,forced
            p = physics[k]
            check(p and p[0]["year"]==0 and p[-1]["year"]==1e6,"physics horizon")
            for r in p:
                check(max(r[c+"_error"] for c in ("heat","mass","salt","ocean"))<1e-8,"budget")
                check(r["ice_m"]>=0 and 0<=r["cover"]<=1 and 4<=r["salinity"]<=40 and
                      0<=r["transmitted"]<=r["incident"]*(1+1e-12) and
                      0<=r["ice_gross"]<=r["gross"]*(1+1e-12) and
                      0<=r["export_rate"]<=.2*r["gross"]+1e-12,"ice and optical bounds")
                check(abs(r["energy_j_m2"]-p[0]["energy_j_m2"]-r["heat_j_m2"])<1e-8*max(1,abs(p[0]["energy_j_m2"])) and
                      abs(r["ice_m"]-p[0]["ice_m"]-r["frozen_m"]+r["melted_m"])<1e-8*max(1,r["frozen_m"]) and
                      abs(r["latent_j_m2"]-917*334000*(r["frozen_m"]-r["melted_m"]))<1e-8*917*334000*max(1,r["frozen_m"]) and
                      abs(r["carbon_g_m2"]-p[0]["carbon_g_m2"]-r["stable_gas_c"])<1e-8*max(1,r["organic_c"]),"integrated budget")
                check(r["quad_error"]<1e-8 and 0<r["light"]<=1 and 0<=r["alb"]<=1,"forcing")
                check(abs(r["heat_j_m2"]-r["absorbed_j"]+r["outgoing_j"]-r["basal_j"])<=
                      1e-8*max(1,r["absorbed_j"]+abs(r["outgoing_j"])),"radiative budget")
                if not forced:
                    check(r["light"]==1,"dust-free control")
                check(0<=r["cloud"]<=1 and 0<=r["seasonal"]<=1,"clouds and seasons")
                if v=="no_seasons":
                    check(r["seasonal"]==0,"annual only")
                if v=="no_clouds":
                    check(r["cloud_sw"]==r["cloud_lw"]==0,"cloud response disabled")
                if v=="no_gases":
                    check(r["co2_w"]==r["ch4_w"]==0,"gas response disabled")
                if v=="no_vapour":
                    check(r["vapour_w"]==0,"vapour response disabled")
            for seed in SEEDS:
                key = (*k,seed)
                trial,h = trials[key],paths[key]
                check(tuple(r["year"] for r in trial)==times and [r["row"] for r in anchors[key]]==list(range(16)),
                      "checkpoints")
                check(h[0]["year"]==0 and h[-1]["year"]==1e6 and all(
                    a["year"]<b["year"] and a["alive"]>=b["alive"] for a,b in zip(h,h[1:])),
                    "irreversible global losses")
                check(all(sum(q[t] for q in anchors[key])==trial[-1][t] for t in ("basal","mid","top")),
                      "latitude ledger")
                census = [z for z in h if z["year"] in times]
                check(len(census)==6 and all(all(q[c]==r[c] for c in q) for q,r in zip(census,trial)),
                      "trajectory agreement")
                for r in trial:
                    check(0<=r["active"]<=r["alive"]==r["basal"]+r["mid"]+r["top"]<=256 and
                          r["alive"]<=r["occupied"]<=2*r["alive"] and
                          r["dormant"]==r["hibernating"]+r["arrested"]+r["banked"]<=r["occupied"] and
                          0<=r["resting_c"]<=r["biomass"]+1e-9 and 0<=r["reserve_c"]<=.1*r["biomass"]+1e-9 and
                          r["viable"]==(r["alive"]>=128 and min(r["top_upper"],r["top_other"])>0),"population census")
                    check(math.isclose(r["thermal_c"]*32/12,r["thermal_o2"],abs_tol=1e-9) and
                          math.isclose(r["maintenance_c"]+r["thermal_c"],r["respiration_c"],abs_tol=1e-9) and
                          r["thermal_o2"]<=r["request_o2"]+1e-8 and
                          abs(r["moved_c"]-r["settled_c"]-r["lost_c"])<1e-8,"metabolism and dispersal")
                    check(r["active_local"]+r["dormant"]-r["partial"]==r["occupied"] and
                          0<=r["partial"]<=min(r["active_local"],r["dormant"]),"local cohort census")
                    check(math.isclose(r["decay"]*32/12,r["detritus_o2"],abs_tol=1e-8) and
                          math.isclose(r["debris"]+r["released"],trial[0]["debris"]+1.2*r["export_c"],abs_tol=1e-8) and
                          r["detritus"]+r["alternative"]+r["decay"]<=r["released"]*(1+1e-9)+1e-9,
                          "detritus budget")
                    source = 64*.1*365*86400*r["year"]
                    check(r["geo_heat_j"]<=.95*source+1e-8*max(1,source) and
                          r["donor_j"]<=.05*source+1e-8*max(1,source) and
                          math.isclose(r["chemo_c"],r["donor_j"]*.15/40000,abs_tol=1e-8) and
                          math.isclose(r["chemo_o2"],r["donor_j"]/12500,abs_tol=1e-8) and
                          0<=r["chemo_intake"]<=.5*r["chemo_c"]+1e-8*max(1,r["chemo_c"]),
                          "geothermal energy or producer budget")
                    check(0<=r["returning"]<=r["feeding"]<=r["links"] and r["extra"]>=0,"meal count")
                    if v.endswith(("no_vents","no_chemo")):
                        check(r["chemo_c"]==r["donor_j"]==r["chemo_o2"]==0,"donors disabled")
                    if v.endswith(("no_vents","no_heating")):
                        check(r["geo_heat_j"]==0,"local heat disabled")
                    if v.endswith("no_omnivory"):
                        check(r["omnivore_c"]==r["extra"]==0,"omnivory disabled")
                check(math.isclose(trial[-1]["export_c"]/256,p[-1]["organic_c"],rel_tol=1e-9),"organic transfer")
    meals = subset(d["meals"],"variant n forced seed")
    check(set(meals)=={(v,n,1,seed) for v in ("full","no_feedback") for n in (1,2) for seed in SEEDS},
          "feeding trace groups")
    for key,rows in meals.items():
        end = trials[key][-1]
        check(len(rows)==end["extra"] and all(
            0<r["gross_c_year"]<=r["apex_total_c_year"] and 0<r["stock_fraction"]<=1 and
            0<=r["first_year"]<=end["year"] for r in rows),"feeding records")
        check(math.isclose(math.fsum(r["gross_c_year"] for r in rows),end["bypass_rate"],abs_tol=1e-10)
              and end["bypass_rate"]<=end["apex_rate"]+1e-10,"apex intake")
        check(sum(end["year"]-r["first_year"]>=10 for r in rows)==end["persistent_extra"],
              "sustained diet")
    carbon = subset(d["snow"],"variant n")
    check(len(carbon)==26,"carbon pairs")
    for (v,n),rows in carbon.items():
        check(rows[-1]["year"]==60e6 or rows[-1]["censored"],"right censoring")
        for r in rows:
            check(280<=r["ppm"]<=10000 and max(r["heat_error"],r["carbon_error"])<1e-8 and
                  abs(r["emitted"]-r["air"]-r["sequestered"]-r["weathered"])<1e-8*max(1,r["emitted"]) and
                  math.isclose(r["air"],2.12*(r["ppm"]-280),abs_tol=1e-8),"carbon inventory")
            check(r["censored"]==(r["ppm"]==10000) and
                  r["thaw"]==(r["start"]>=0 and r["year"]-r["start"]>=1e5),"duration boundary")
    restart = subset(d["polar"],"variant n")
    check(len(restart)==12,"cold restarts")
    for group in restart.values():
        check([r["year"] for r in group]==list(range(1,101)) and
              all(0<=r["mean_open"]<=r["peak_open"]+1e-10 and r["peak_open"]<=r["local_open"]+1e-10
                  and r["local_open"]<=1 and r["error"]<1e-8 for r in group),"open water fractions")
    check(len(d["seasons"])==3*3*36*16 and len(d["transition"])==4*2*10*256,
          "seasonal or deglacial grid")
    check(all(0<=r["cover"]<=1 and r["error"]<1e-8 for r in d["transition"]),"transition balance")
    glacial = subset(d["glacial"],"n delta")
    maps = subset(d["maps"],"year")
    check(set(maps)=={(t,) for t in (*times,1/24,.25)} and set(glacial)=={(n,c) for n in (1,2) for c in (0,2,-6)},
          "climate snapshots")
    for group in [*glacial.values(),*maps.values()]:
        check([r["cell"] for r in group]==list(range(256)) and
              all(4<=r["salinity"]<=40 and r["ice_m"]>=0 and 0<=r["cover"]<=1 for r in group),
              "map bounds")
        check(abs(sum(r["salinity"]*(1025*500-917*r["ice_m"])/1000 for r in group)/256-35*512.5)<1e-7,
              "global salt inventory")

def scores(d,prism):
    if prism:
        raw = checked(HERE.parent/"winter"/"prism.csv","9bdc00c2b5c88a76f4df234a9d20cba67d24d37593b876edd38be8dbad04937d")
    else:
        raw = checked(HERE.parent/"cryosphere"/"margo.csv","3476ab4ad602b603d3e9979c522e3a0acfb528eb59b51a02b8a98c3cd7facd4e")
    fields = subset(d["glacial"],"n delta")
    residuals,metrics = [],[]
    for n in (1,2):
        rows = []
        for r in csv.DictReader(io.StringIO(raw)):
            k = int(r["cell"])
            lon,lat = float(r["lon_e"]),float(r["lat_n"])
            check(16*int(8*(1+math.sin(math.radians(lat))))+int(((lon+180)%360)/22.5)==k,"site mapping")
            a,b = fields[n,0][k],fields[n,2 if prism else -6][k]
            target = float(r["anomaly_k"]) if prism else float(r["modern_c"])-float(r["lgm_c"])
            sign = 1 if prism else -1
            water,legacy = (sign*(b[k]-a[k]) for k in ("water_c","legacy_c"))
            weight = 1. if prism else round(math.cos(math.radians(lat)),12)
            rows.append((k,lat,weight,b["cover"],target,water,legacy,0.,2. if prism else 6.))
            residuals.append((n,lon,lat,k,b["cover"],weight,target,water,legacy,water-target))
        for band in ("all","high","lower"):
            part = [r for r in rows if band=="all" or (abs(r[1])>=60)==(band=="high")]
            def average(fn):
                return math.fsum(r[2]*fn(r) for r in part)/math.fsum(r[2] for r in part)
            for i,model in enumerate(("liquid","legacy","zero","uniform"),5):
                metrics.append((n,band,model,len(part),len(set(r[0] for r in part)),sum(r[3]>0 for r in part),
                                average(lambda r:r[3]),average(lambda r:r[4]),average(lambda r:r[i]),
                                average(lambda r:r[i]-r[4]),average(lambda r:abs(r[i]-r[4])),
                                math.sqrt(average(lambda r:(r[i]-r[4])**2))))
    name = "prism" if prism else "margo"
    return {name+"-residuals.csv":csv_text("n lon_e lat_n cell cover weight observed_k liquid_k legacy_k residual_k",residuals),
            name+"-scores.csv":csv_text("n band model centers cells icy_centers cover target prediction bias mae rmse",metrics)}


def summarize(d):
    rows,times,returns = [],[],[]
    h = subset(d["paths"],"variant n forced seed")
    endpoints = subset(d["trials"],"variant n forced year")
    physics = subset(d["physics"],"variant n forced")
    for v,n in DESIGNS:
        a,b = endpoints[v,n,0,1e6],endpoints[v,n,1,1e6]
        rows.append((v,n,sum(r["viable"] for r in a),avg(a,"alive"),
                     avg(b,"alive"),old.loss((a,b)),*(avg(b,k) for k in
                     ("active","links","biomass","lost_c","thermal_c","maintenance_c","awakenings","rest_deaths","basal","mid","top","feeding","returning","extra","chemo_intake","omnivore_c"))))
        returns.append((v,n,0,"export_rate",*old.recovery(physics[v,n,0],physics[v,n,1],"export_rate")))
        for seed in SEEDS:
            x,y = h[v,n,0,seed],h[v,n,1,seed]
            zero = next((i for i,r in enumerate(y) if r["alive"]==0),None)
            times.append((v,n,seed,y[zero-1]["year"] if zero else "",y[zero]["year"] if zero else "",
                          max(r["dormant"] for r in y),min(r["active"] for r in y),y[-1]["alive"],
                          next((r["year"] for r in y if not r["active"]),""),
                          next((r["year"] for r in y if not r["links"]),"")))
            for field in ("feeding","biomass","links","top"):
                returns.append((v,n,seed,field,*(old.recovery(x[1:],y[1:],field) if field=='feeding' else old.recovery(x,y,field))))
    return {"contrasts.csv":csv_text("variant n valid_controls control forced loss active links "
                                     "biomass transit_c thermal_c upkeep_c awakenings rest_deaths basal mid top feeding returning extra chemo_intake omnivore_c",rows),
            "extinction.csv":csv_text("variant n seed last_nonzero first_zero peak_dormant min_active final_alive first_inactive first_unlinked",times),
            "recovery.csv":csv_text("variant n seed metric status minimum trough_year first_year lasting_start_year",returns)}


def seymour(d):
    # Reuse the archived S14 reduction, with identical bands and eligibility.
    trials = [dict(r,event="kpg") for r in d["trials"]]
    model = []
    for v,n in DESIGNS:
        a,b = old.pair(trials,"kpg",v,n)
        for group,tiers in (("benthos",("basal",)),("cephalopods",("mid","top"))):
            for band,indices in (("polar",(0,15)),("low",(6,7,8,9))):
                def count(forced):
                    return sum(int(r[t]) for r in d["latitude"] if
                               (r["variant"],r["n"],r["forced"])==(v,n,forced) and r["row"] in indices for t in tiers)
                x,y = count(0),count(1)
                model.append((v,n,group,band,x,y,1-y/x if x and valid(a) else ""))
    return csv_text("variant n proxy latitude control forced loss",model)



def transitions(d):
    source = checked(HERE/"syntrace.csv","f69668fdc1a79e91ee02de406296091285afe69da98e25b6eaf5ffef35a07b84")
    sites = {}
    for r in csv.DictReader(io.StringIO(source)):
        if r["status"]=="used":
            sites.setdefault(r["site"],{})[int(r["bin"])] = (int(r["cell"]),float(r["sst_c"]))
    states = {(r["variant"],r["n"],r["cell"],r["bin"]):r["water_c"] for r in d["transition"]}
    check(len(states)==len(d["transition"]),"duplicate transition entry")
    results,summary = [],[]
    for n in (1,2):
        for v in ("full","co2","ch4","constant","zero"):
            errors = []
            same = opposite = flat = both_zero = warmer = cooler = neutral = 0
            for name,bins in sites.items():
                absolute,bias = [],[]
                for k,(cell,t) in bins.items():
                    if not k:
                        continue
                    target = bins[0][1]-t
                    pred = 0. if v=="zero" else states[v,n,cell,0]-states[v,n,cell,k]
                    results.append((n,v,name,cell,k,target,pred,pred-target))
                    if abs(target)<=1e-8:
                        neutral += 1
                        both_zero += abs(pred)<=1e-8
                    else:
                        cooler += target>0
                        warmer += target<0
                        if abs(pred)<=1e-8:
                            flat += 1
                        elif pred*target>0:
                            same += 1
                        else:
                            opposite += 1
                    absolute.append(abs(pred-target))
                    bias.append(pred-target)
                errors.append((len(absolute),math.fsum(absolute)/len(absolute),math.fsum(bias)/len(bias)))
            summary.append((n,v,len(errors),sum(x[0] for x in errors),
                            math.fsum(x[1] for x in errors)/len(errors),
                            math.fsum(x[2] for x in errors)/len(errors),cooler,warmer,neutral,same,opposite,flat,both_zero))
    return {"core-errors.csv":csv_text("n variant site cell bin observed_k modeled_k error_k",results),
            "core-scores.csv":csv_text("n variant records pairs mae bias cooler warmer neutral same opposite flat both_zero",summary)}



def geology(d):
    # Durations enter only here, after the physical solver exits.
    out = []
    for (v,n),rows in subset(d["snow"],"variant n").items():
        last = rows[-1]
        for name,target in (("Sturtian",56.),("Marinoan",4.)):
            if last["thaw"]:
                elapsed = last["start"]/1e6
                status = "within" if abs(elapsed-target)<=.25*target else "outside"
            else:
                status = "limit" if last["censored"] else "no_exit"
                elapsed = ""
            out.append((v,n,name,target,elapsed,status,last["year"]/1e6,last["ppm"],last["cover"]))
    return csv_text("variant n episode target_myr thaw_myr status end_myr ppm cover",out)



def pictures(d,files):
    snapshots = {}
    groups = subset(d["seasons"],"variant n delta step")
    for label,v,i in (("Month 1","full",1),("Month 4","full",4),("Month 7","full",7),
                      ("Month 10","full",10),("4, no tilt","no_tilt",4),("4, annual","no_seasons",4)):
        rows = groups[v,1,0,i]
        check([r["row"] for r in rows]==list(range(16)),"latitude coverage")
        snapshots[label] = [dict(rows[k//16],cell=k,cloud_pct=100*rows[k//16]["cloud"]) for k in range(256)]
    seasons = map_svg("One solar year  /  Latitude bands",
                      "Monthly steps after adjustment. Month 1 starts at the March equinox. North at top. Each band shows the mean over longitudes.",
                      snapshots,[("Sunlight W m⁻²","sun_w",0,550,"light"),("Air °C","air_c",-20,30,"cool"),
                                 ("Liquid water °C","water_c",-2,30,"cool"),("Cloud %","cloud_pct",45,75,"ice")])
    matrix = {}
    for label,field in (("Data","observed_k"),("S17","liquid_k"),("S16","legacy_k"),("S17 − data","residual_k")):
        values = [dict(cell=i) for i in range(256)]
        for source in ("prism","margo"):
            sites = subset([r for r in old.prior.rows(files[source+"-residuals.csv"]) if r["n"]==1],"cell")
            for i,r in enumerate(values):
                sample = sites[i,]
                weight = math.fsum(s["weight"] for s in sample)
                r[source] = math.fsum(s[field]*s["weight"] for s in sample)/weight if weight else None
        matrix[label] = values
    cold = map_svg("Two climate screens  /  SST differences in K",
                   "PRISM3 uses warming and MARGO uses cooling. Grey cells lack observations. Each row has its own scale.",
                   matrix,[("PRISM3 warming","prism",-6,12,"cool"),("MARGO cooling","margo",-5,35,"cool")])
    return {"seasons.svg":seasons,"climate.svg":cold}



def report(d,files):
    def records(name):
        return list(csv.DictReader(io.StringIO(files[name+".csv"])))
    phenotypes = []
    for r in records("contrasts"):
        cells = [f"{float(r[k]):g}" for k in ("control","forced","basal","mid","top","feeding","extra")]
        phenotypes.append(f'| {r["variant"]} | {r["n"]} | '+" | ".join(cells)+f' | {float(r["loss"])*100:.2f} |')
    climate = []
    for r in records("core-scores"):
        climate.append(f'| {r["variant"]} | {100//int(r["n"])} | {float(r["mae"]):.4f} | {float(r["bias"]):+.4f} | '
                       f'{r["same"]} | {r["opposite"]} | {r["flat"]} |')
    budgets = [0.,0.]
    for rows in subset(d["physics"],"variant n forced").values():
        for r in rows:
            change = r["carbon_g_m2"]-rows[0]["carbon_g_m2"]
            for i,k in enumerate(("gas_c","stable_gas_c")):
                budgets[i] = max(budgets[i],abs(change-r[k])/max(1,r["organic_c"]))
    return f"""# S17 · Can volcanic carbon reopen an ice-covered ocean?

**No opening occurred before the greenhouse calculation reached its limit.**
The food-web experiment found a second route to survival. Six species persisted
under ice, including two apex predators. Neither the middle tier nor the
original feeding links returned. [Methods, inputs and commands](../thaw.md)

## A bound on the time covered

The [carbon ledger](snow.csv) starts under 25 m of ice and 94% of present
sunlight. At 5.4 trillion mol C per year, CO₂ rose from 280 to 10,000 ppm in
**318,000 years** on both grids. That is the end of the supported calculation.
The volcanic scenario gives no date for deglaciation. Neither the Sturtian
(56 Myr) nor the Marinoan (4 Myr) duration test could confirm the mechanism.

| Scenario | Last time, Myr | Ice at stop | Interpretation |
|---|---:|---:|---|
| Full or no weathering | 0.318 | 100% | CO₂ limit |
| Double or tenth of source | 0.159 or 3.18 | 100% | CO₂ limit |
| Retain half | 0.636 | 100% | CO₂ limit |
| Remove 95% or 99% at source | 6.36 or 31.8 | 100% | CO₂ limit |
| No source | 60 | 100% | Completed horizon |
| Fixed albedo | 60 | 0% | Below half cover from 10 kyr |
| Fixed albedo, no source | 60 | 12.5% | Below half from 20 or 10 kyr |

The final two experiments cross the threshold even without requiring a
volcanic source. Both miss the geological intervals by a wide margin. Dates
at the first few grid boundaries have poor resolution.
[All 13 variants at 10 and 5 kyr steps](durations.csv)

**Can seasonal peaks reverse the result?** From the same frozen endpoint,
holding CO₂ at 10,000 ppm for 100 more years, every cell stayed closed at
12, 24 and 48 steps per year. Annual sunlight and zero obliquity controls
also stayed frozen. With fixed albedo the global first-year maximum open
fraction was 42.9%, 43.5% and 43.8%. It reached 100% by the end.
The [annual means and maxima](polar.csv) describe a separate restart.
The [seasonal diagnostics](seasons.csv) also show how sunlight and water
temperature vary at today's gas levels. Local summer temperature maxima
remain sensitive to time resolution.

![Latitude bands through the year and month four controls](seasons.svg)

## Deglacial temperature test

[NOAA SYNTRACE](https://doi.org/10.25921/bsgp-3v40) supplied 59 files.
Five lacked calendar ages, three lacked an eligible SST field, twelve lacked
a youngest reference and four lacked a second bin. **35 records from 34
cores** in 27 model cells contributed 308 paired differences. MD97-2120
has two proxy records. Both carry the registered record weight.
The model reduced the mean absolute error from 1.219 to **0.976 K**, meeting
the 2 K and improvement tests. The prescribed gas history was external.
The score concerns temperatures conditional on that history.

| Gases | Step, yr | MAE, K | Bias, K | Same sign | Opposite | Model flat only |
|---|---:|---:|---:|---:|---:|---:|
{chr(10).join(climate)}

Positive means the older bin was cooler. Observations include 188 cooler,
118 warmer and two ties. Both ties are also flat in the model. The sign
diagnostic treats magnitudes ≤10⁻⁸ K as zero to suppress roundoff.
In the full run 119 nonzero differences were predicted flat, rising to
138 under refinement. The pooled error conceals this lack of temporal detail.
[Paired residuals](core-errors.csv) · [Scores](core-scores.csv) · [Grid](transition.csv)

## Repeated comparisons

| SST test | Centres | S17 MAE, K | S16 | Uniform | Zero | Criterion |
|---|---:|---:|---:|---:|---:|---|
| [PRISM3 warming](prism-scores.csv) | 83 | 1.824 | 1.823 | 1.823 | 2.530 | Pass, uniform slightly better |
| [MARGO cooling](margo-scores.csv) | 307 | 11.829 | 20.540 | 4.096 | 2.323 | Miss |

MARGO cooling averaged 13.79 K against 2.06 K in the data. Ice was present
at 99 of 307 centres. [MARGO sites](margo-residuals.csv) and [PRISM3 sites](prism-residuals.csv)
use the same matching rules as S16. See the high-latitude scores separately.

![Mapped anomalies on sampled cells](climate.svg)

At Seymour Island, 13 of 25 benthic taxa had terminal last occurrences
(52%, or 9/20 with at least five records). The model lost 40 of 48 polar
basal entries (83.33%, **+31.33 points**, outside ±15). The refined grid
retained 8 of 47. The original plan referenced 20 synthetic basal species
per seed in S16. **Only 12 per seed remained in the new controls** on the
primary grid. Four seed repetitions share species. S16 retained 0 of 80,
so the changed denominator prevents a direct interpretation of the apparent
gain. Local last occurrences can reflect preservation and sampling, and
global model losses in coarse polar bands have a different meaning.
[Fossil sensitivity](fossils.csv) · [Polar and low-latitude counts](seymour.csv)

## Who survived the impact winter?

All 76 controls retained at least 128 species with apex consumers in both
habitats. Means are over four seeds. Loss is the control minus the forced
count divided by the original 256. The last two link counts require actual
feeding. Grid 1 has 317 intervals and grid 2 has 634, with a common migration
calendar. Results are at one million years.

| Variant | Grid | Control | Forced | Basal | Middle | Apex | Original links | Direct links | Loss % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
{chr(10).join(phenotypes)}

In the full run, the four basal species drew their entire final food intake
from chemosynthesis (0.90745 g C/yr in total). The [meal trace](meals.csv)
shows prey 146 and 149 feeding predator 252 and prey 191 feeding 255.
These three links persisted from year 0.375 on grid 1. Their 0.0108465 g C/yr
supplied the entire apex ration before a 20% cost. The predators reached
43.43% and 44.99% of capacity. Disabling chemosynthesis lost all six species.
Disabling omnivory retained four basal species alone. S16 lost all species.

With fixed albedo the photosynthetic export returned to 90% of the paired
control by year 13.25 (first crossing 12.25 and lasting from 13.75 on grid 2).
The last block had no basal chemical intake. Three predators fed on
15 direct links, up from zero predators in S16. Original feeding links
remained absent. These are surviving alternative pathways. No claim of
full food-web recovery follows.

[Paired effects](contrasts.csv) · [Recovery](recovery.csv) · [Timing](extinction.csv) ·
[Trajectories](paths.csv) · [Censuses and energy](trials.csv) · [Latitude](latitude.csv)

## Numerical checks

Global loss changed by <0.1 percentage point between resolutions for full
and fixed albedo. Four seeds give limited sampling of uncertainty. The
raw integrated air–sea carbon check reached {budgets[0]:.4g} against 10⁻⁸.
Near equilibrium, subtracting nearly equal CO₂ concentrations lost precision.
A separate evaluation from the carbonate chord slope reached {budgets[1]:.4g}
at the same tolerance. Both [fluxes](physics.csv) are archived. The independent
check leaves the trajectory unchanged. [Cell snapshots](maps.csv) and
[climate endpoints](glacial.csv) retain local diagnostics.
"""



def enrich(files):
    d = archive(files)
    audit(d)
    files.update(scores(d,True))
    files.update(scores(d,False))
    files.update(summarize(d))
    files.update(transitions(d))
    files["fossils.csv"] = old.fossils()
    files["durations.csv"] = geology(d)
    files["seymour.csv"] = seymour(d)
    files.update(pictures(d,files))
    files["README.md"] = report(d,files)
    return files


def build(exes,controls=False):
    check(len(exes)==2,"need both builds")
    payload = old.prior.forcing()
    def run(exe):
        p = subprocess.run([exe,"--controls" if controls else "--scan"],input=payload,text=True,capture_output=True)
        check(p.returncode==0,"native replay failed")
        return p.stdout
    with ThreadPoolExecutor(max_workers=2) as pool:
        a,b = pool.map(run,exes)
    check(a==b,"SDK modes disagree")
    files = old.prior.split(a,SECTIONS)
    return files if controls else enrich(files)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binaries",type=Path,nargs=2)
    parser.add_argument("--out",type=Path,required=True)
    parser.add_argument("--controls",action="store_true")
    args = parser.parse_args()
    if args.out.exists():
        parser.error("Choose a fresh output directory")
    try:
        files = build([path.resolve() for path in args.binaries],args.controls)
        args.out.mkdir(parents=True)
        for k,v in files.items():
            (args.out/k).write_bytes(v.encode("utf-8"))
    except (OSError,ValueError,subprocess.SubprocessError) as error:
        parser.error(str(error) if isinstance(error,ValueError) else "Cannot replay S17")
    print("Both numeric modes agree.")


if __name__=="__main__":
    main()
