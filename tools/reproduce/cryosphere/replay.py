"""Replay S15 sea ice, optical supply, consumer response and external checks."""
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
sys.path.insert(0,str(HERE.parent/"refugia"))
import study as old
from study import checked, check, csv_text, subset, avg, valid, SEEDS

PLAN = json.loads((HERE/"protocol.json").read_text())
DIAGNOSTIC = json.loads((HERE/"protocol-diagnostic.json").read_text())
BASE = [(v,1) for v in PLAN["variants"]]+[("full",2),("every_step",2)]
EXTRA = [("full",4),("full",8)]+[(v,1) for v in DIAGNOSTIC["sensitivities"]]
DESIGNS = BASE+EXTRA
SECTIONS = ["glacial","maps","physics","trials","paths","latitude"]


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
                      abs(r["carbon_g_m2"]-p[0]["carbon_g_m2"]-r["gas_c"])<1e-8*max(1,r["organic_c"]),"integrated budget")
                if v=="no_drift":
                    check(r["moved_m3"]==0,"drift disabled")
                if v=="transparent":
                    check(math.isclose(r["incident"],r["transmitted"]),"transparent control")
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
                    if v in ("no_regulation","no_adaptation"):
                        check(r["thermal_c"]==0,"thermal charge disabled")
                    if v in ("no_rest","no_adaptation"):
                        check(r["dormant"]==r["maintenance_c"]==0,"dormancy disabled")
                    if v=="no_migration":
                        check(r["arrivals"]==r["moved_c"]==0,"dispersal disabled")
                check(math.isclose(trial[-1]["export_c"]/256,p[-1]["organic_c"],rel_tol=1e-9),"organic transfer")
    glacial = subset(d["glacial"],"n cooling")
    maps = subset(d["maps"],"year")
    check(set(maps)=={(t,) for t in times} and set(glacial)=={(n,c) for n in (1,2) for c in (0,6)},
          "climate snapshots")
    for group in [*glacial.values(),*maps.values()]:
        check([r["cell"] for r in group]==list(range(256)) and
              all(4<=r["salinity"]<=40 and r["ice_m"]>=0 and 0<=r["cover"]<=1 for r in group),
              "map bounds")
        check(abs(sum(r["salinity"]*(1025*500-917*r["ice_m"])/1000 for r in group)/256-35*512.5)<1e-7,
              "global salt inventory")
    for n in (1,2):
        for a,b in zip(glacial[n,0],glacial[n,6]):
            check(max(a["error"],b["error"])<1e-8 and abs(a["reservoir_c"]-b["reservoir_c"]-6)<1e-8,
                  "prescribed thermal offset")


def glacial_comparison(d):
    raw = checked(HERE/"margo.csv","3476ab4ad602b603d3e9979c522e3a0acfb528eb59b51a02b8a98c3cd7facd4e")
    fields = subset(d["glacial"],"n cooling")
    residuals,metrics = [],[]
    for n in (1,2):
        rows = []
        for r in csv.DictReader(io.StringIO(raw)):
            k = int(r["cell"])
            lon,lat = float(r["lon_e"]),float(r["lat_n"])
            check(16*int(8*(1+math.sin(math.radians(lat))))+int(((lon+180)%360)/22.5)==k,"site mapping")
            a,b = fields[n,0][k],fields[n,6][k]
            target = float(r["modern_c"])-float(r["lgm_c"])
            water = a["water_c"]-b["water_c"]
            clipped = a["clipped_c"]-b["clipped_c"]
            # Keep area weights reproducible across libm implementations.
            weight = round(math.cos(math.radians(lat)),12)
            rows.append((k,lat,weight,b["cover"],target,water,clipped,0.,6.))
            residuals.append((n,lon,lat,k,b["cover"],weight,target,water,clipped,water-target))
        for band in ("all","high","lower"):
            part = [r for r in rows if band=="all" or (abs(r[1])>=60)==(band=="high")]
            def average(fn):
                return math.fsum(r[2]*fn(r) for r in part)/math.fsum(r[2] for r in part)
            for i,model in enumerate(("liquid","clipped","zero","uniform"),5):
                metrics.append((n,band,model,len(part),len(set(r[0] for r in part)),sum(r[3]>0 for r in part),
                                average(lambda r:r[3]),average(lambda r:r[4]),average(lambda r:r[i]),
                                average(lambda r:r[i]-r[4]),average(lambda r:abs(r[i]-r[4])),
                                math.sqrt(average(lambda r:(r[i]-r[4])**2))))
    return {
        "margo-residuals.csv":csv_text("n lon_e lat_n cell cover weight observed_k liquid_k clipped_k residual_k",residuals),
        "scores.csv":csv_text("n band model centers cells icy_centers cover target prediction bias mae rmse",metrics)}


def summarize(d):
    rows,times,returns = [],[],[]
    h = subset(d["paths"],"variant n forced seed")
    endpoints = subset(d["trials"],"variant n forced year")
    for v,n in DESIGNS:
        a,b = endpoints[v,n,0,1e6],endpoints[v,n,1,1e6]
        rows.append((v,n,int((v,n) in EXTRA),sum(r["viable"] for r in a),avg(a,"alive"),
                     avg(b,"alive"),old.loss((a,b)),*(avg(b,k) for k in
                     ("active","links","biomass","lost_c","thermal_c","maintenance_c","awakenings","rest_deaths"))))
        for seed in SEEDS:
            x,y = h[v,n,0,seed],h[v,n,1,seed]
            zero = next((i for i,r in enumerate(y) if r["alive"]==0),None)
            times.append((v,n,seed,y[zero-1]["year"] if zero else "",y[zero]["year"] if zero else "",
                          max(r["dormant"] for r in y),min(r["active"] for r in y),y[-1]["alive"]))
            for field in ("biomass","links"):
                returns.append((v,n,seed,field,*old.recovery(x,y,field)))
    return {"contrasts.csv":csv_text("variant n additional valid_controls control forced loss active links "
                                     "biomass transit_c thermal_c upkeep_c awakenings rest_deaths",rows),
            "extinction.csv":csv_text("variant n seed last_nonzero first_zero peak_dormant min_active final_alive",times),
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


def map_svg(title,subtitle,snapshots,layers):
    # Vector tiles group equal shades. Rows use equal increments in sine
    # latitude, with the northernmost at the top and the seam at 180°.
    width,height = 238+190*len(snapshots),142+196*len(layers)
    content = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}" role="img">',
               f'<title>{title}</title><rect width="{width}" height="{height}" fill="#f3f6f7"/>',
               '<g font-family="Helvetica,Arial,sans-serif" fill="#123046">']
    def label(x,y,t,size=16,bold=400):
        content.append(f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{bold}">{t}</text>')
    label(26,38,title,25,700)
    label(26,68,subtitle,15)
    for col,name in enumerate(snapshots):
        label(230+190*col,102,name,18,700)
    for row,(name,field,start,end,color) in enumerate(layers):
        y = 116+196*row
        label(26,y+54,name,17,700)
        def shade(t):
            t = min(1,max(0,t))
            colors = {"cool":((12,47,83),(185,229,234),(208,103,44)),
                      "light":((18,42,63),(38,147,143),(255,237,164)),
                      "ice":((19,61,95),(95,178,201),(250,252,255))}
            a,b,c = colors[color]
            if t>.5:
                a,b,t = b,c,t-.5
            return "#"+"".join(f"{round(lo+(hi-lo)*2*t):02x}" for lo,hi in zip(a,b))
        for i in range(32):
            content.append(f'<rect x="{26+5*i}" y="{y+74}" width="5" height="13" fill="{shade(i/31)}"/>')
        label(26,y+108,str(start),15)
        label(145,y+108,str(end),15)
        for col,data in enumerate(snapshots.values()):
            x = 228+190*col
            groups = {}
            for r in data:
                cell = int(r["cell"])
                val = r[field]
                fill = "#d6dee1" if val is None else shade(round(48*(val-start)/(end-start))/48)
                groups.setdefault(fill,[]).append(f"M{x+11*(cell%16)} {y+11*(15-cell//16)}h11v11h-11z")
            for fill,points in groups.items():
                content.append(f'<path fill="{fill}" d="{"".join(points)}"/>')
            content.append(f'<rect x="{x}" y="{y}" width="176" height="176" fill="none" stroke="#7193a3"/>')
    content.append("</g></svg>")
    return "\n".join(content)+"\n"


def pictures(d,files):
    snapshots = {}
    for year in (0,1,5,10,20):
        rows = [r for r in d["maps"] if r["year"]==year]
        snapshots[f"Year {year}"] = [dict(r,cover_pct=100*r["cover"],
                                          par_pct=100*r["transmitted"]/r["incident"]) for r in rows]
    winter = map_svg("Impact winter  /  Sea ice and food supply",
                     "Equal-area cells, north at top. PAR shows the percentage of incoming light transmitted through the ice and open water.",
                     snapshots,[("Liquid water °C","water_c",-2,30,"cool"),("Ice cover %","cover_pct",0,100,"ice"),
                                ("PAR passed %","par_pct",0,100,"light"),("Export g C m⁻² yr⁻¹","export_rate",0,54,"light")])
    sites = subset([r for r in old.prior.rows(files["margo-residuals.csv"]) if r["n"]==1],"cell")
    matrix = {}
    for label,field in (("MARGO","observed_k"),("S15","liquid_k"),("S14","clipped_k"),("S15 − MARGO","residual_k")):
        values = []
        for i in range(256):
            sample = sites[i,]
            total = math.fsum(r["weight"] for r in sample)
            k = math.fsum(r[field]*r["weight"] for r in sample)/total if total else None
            values.append(dict(cell=i,value=k))
        matrix[label] = values
    cold = map_svg("Last Glacial Maximum  /  Cooling at sampled cells",
                   "Modern minus glacial SST, weighted by area within each model cell. Grey denotes unsampled cells.",
                   matrix,[("Cooling or bias K","value",-5,10,"cool")])
    return {"winter.svg":winter,"glacial.svg":cold}


def report(d,files):
    def records(key):
        return list(csv.DictReader(io.StringIO(files[key+".csv"])))
    def previous(key,digest):
        text = checked(old.prior.DOCS/"refugia"/(key+".csv"),digest)
        return list(csv.DictReader(io.StringIO(text)))
    old_spatial = previous("spatial","00e9469575979da91667a96b4149e70017aac0f5bd5e79824b18f561696da426")
    old_contrasts = previous("contrasts","aad598e0c2c0f56624f0471bebdcebc99746043430ed151a19a72cdcbd204393")
    earlier = next(r for r in old_contrasts if r["event"]=="kpg" and r["variant"]=="full" and r["n"]=="1")
    original = list(old.prior.rows(checked(HERE/"initial.csv","093c29bad01b063e0b1a48ba4c9df6ff773adc9b1aa7d5ae26c7082dc82bcdda")))
    contrasts = records("contrasts")
    scores = records("scores")
    ext = records("extinction")
    polar = records("seymour")
    primary = next(csv.DictReader(io.StringIO(old.fossils())))
    score = float(primary["fraction"])
    mae = float(scores[0]["mae"])
    passes = mae<=2 and mae<float(scores[2]["mae"])
    current = polar[0]["loss"]
    error = float(current)-score if current else None
    outcome = "unscorable" if error is None else "passed" if abs(error)<=.15 else "failed"
    ok = [sum(int(float(r["valid_controls"])) for r in contrasts if r["additional"]==flag) for flag in ("0","1")]
    result = [
        "# S15 · Sea ice, light and survival during impact winter",
        "",
        "[Methods and CLI](../cryosphere.md) · [Ice physics](../cryosphere-ice.md) · [Consumer responses](../cryosphere-response.md)",
        "",
        f"**The new glacial test {'passed' if passes else 'failed'}. The repeated Seymour comparison {outcome}.** "
        "All synthetic consumers disappear in the main K–Pg scenario. The model overstates the polar loss. "
        "This is a failure of this experiment to reproduce the record. It does not imply a globally frozen ocean after the impact.",
        "",
        f"Before forcing, {ok[0]}/48 registered and {ok[1]}/32 additional reference networks retained "
        "at least 128 species with top consumers in both habitats at 1 Myr. Four seeds share the same physical forcing.",
        "",
        "## New Last Glacial Maximum comparison",
        "",
        "[MARGO S9](https://doi.org/10.25921/p03w-tf08) covers 23–19 thousand years before present. "
        "Cooling is modern minus glacial SST. Positive bias means too much cooling. "
        "A model must have area-weighted MAE ≤2 K and beat zero change. The imposed −6 K offset "
        "is external. The liquid comparison tests its translation into water temperature.",
        "",
        "![Cooling and residuals at sampled cells](glacial.svg)",
        "",
        "| Sample | Model | Mean measured K | Mean modeled K | Bias K | MAE K | RMSE K |",
        "|---|---|---:|---:|---:|---:|---:|"]
    for row in scores:
        if row["n"]=="1" and row["band"]!="lower":
            metrics = " | ".join(f"{float(row[k]):.4f}" for k in ("target","prediction","bias","mae","rmse"))
            result.append(f'| {row["band"]} | {row["model"]} | {metrics} |')
    result += [
        "",
        "The 307 paired grid centers fall in 124 model cells. All 32 centers at |latitude| ≥60° fall in only "
        "five cells. These 32 centers lie under modeled glacial ice, a cosine-weighted fraction of 4.09% "
        "of the sample. Ice covers 12.5% of the entire synthetic sphere. In the primary comparison the mandated −6 K offset overpredicts cooling by 3.70 K on average. The high-latitude comparison improves "
        "slightly over the old liquid floor. Overall, neither liquid model beats zero change. "
        "The 0.0004 K MAE difference between the two liquid models is negligible here.",
        "",
        "[All scores and split steps](scores.csv) · [Individual residuals](margo-residuals.csv) · [Full climate grids](glacial.csv)",
        "",
        "## Repeated Antarctic screen",
        "",
        "The same [Seymour Island data and selection rule](../refugia.md) give "
        f'{primary["last_appearances"]}/{primary["denominator"]} local benthic last appearances ({score:.0%}). '
        "The primary model proxy is 20 synthetic basal species in polar anchor rows × four repeats. "
        "The 80 repeated exposures are dependent. Local last occurrences in stratigraphic bins differ from global absence "
        "at 1 Myr. Neither event nor fossil series is a new validation set here.",
        "",
        "| Model | Polar basal control | Forced | Loss | Model minus observed |",
        "|---|---:|---:|---:|---:|"]
    for code,r in (("S14",old_spatial[0]),("S15",polar[0])):
        diff = f'{100*(float(r["loss"])-score):+.1f} pp' if r["loss"] else "—"
        val = f'{float(r["loss"]):.1%}' if r["loss"] else "—"
        result.append(f'| {code} | {r["control"]} | {r["forced"]} | {val} | {diff} |')
    result += [
        "",
        f'The ±15 pp threshold is missed in both directions. S14 retained {float(earlier["forced"]):.2f} '
        "species of all guilds on average. S15 replaces the artificial 0 °C liquid floor with salt-dependent "
        "freezing, latent heat and ice transport. It also changes ecology and light, so this comparison alone "
        "cannot attribute the reversal to ice. [Both latitude bands and proxy groups](seymour.csv).",
        "",
        "## Light and food supply",
        "",
        "![Winter evolution, 16 by 16 equal-area cells](winter.svg)",
        "",
        "These are global area means. PAR is photosynthetically active radiation in 400–700 nm photons. "
        "Sub-ice gross fixation is the ice-covered contribution per unit total area. The export can fall "
        "to zero before gross production does because respiration and replacement are paid first.",
        "",
        "| Year | Liquid °C | Ice m | Cover | PAR in /m²/s | PAR out /m²/s | Gross g C/m²/yr | Sub-ice gross | Export g C/m²/yr |",
        "|---:|---:|---:|---:|---:|---:|---:|---:|---:|"]
    physics = subset(d["physics"],"variant n forced")
    paths = subset(d["paths"],"variant n forced year")
    for r in physics["full",1,1]:
        if r["year"] in (0,1,2,5,10,20,1e6):
            result.append(f'| {r["year"]:.0f} | {r["water_c"]:.2f} | {r["ice_m"]:.3f} | {r["cover"]:.1%} | '
                          f'{r["incident"]:.3g} | {r["transmitted"]:.3g} | {r["gross"]:.3f} | '
                          f'{r["ice_gross"]:.3f} | {r["export_rate"]:.3f} |')
    result += [
        "",
        "## Survival, recovery and step sensitivity",
        "",
        "Population counts are unique living species, including resting species. The active count requires at least "
        "one feeding population. Dormant counts are local populations out of 512. Figures are four-seed means.",
        "",
        "| Year | Alive | Active | Dormant | Links | Live g C | Fuel g C | Cumulative wakes |",
        "|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for y in (0,1,2,5,10,20,1e6):
        group = paths["full",1,1,y]
        result.append(f'| {y:.0f} | '+" | ".join(f"{avg(group,k):.4f}" for k in
                      ("alive","active","dormant","links","biomass","reserve_c","awakenings"))+" |")
    result += [
        "",
        "In the first seed, year 20 has four basal species and seven top predators but no intermediate prey. "
        "The remaining basal ranges still receive too little food at low temperatures for replacement. "
        "Top populations exhaust their remaining biomass without prey. The extinction floor is 0.1% of carrying "
        "capacity. Returning light cannot recreate globally absent species. Neither total biomass nor links "
        "sustained 90% of the matched control. [Per-seed recovery](recovery.csv).",
        "",
        "### Transient numerical check",
        "",
        "At the ten-year fuel boundary, a positive roundoff residue delayed some deaths. "
        "The [initial 576 checkpoints](../../tools/reproduce/cryosphere/initial.csv) retain that failure. "
        "The corrected test consumes fuel to numerical zero. The first run's year-10 values are shown separately "
        "for the two original grids. Refinements 4 and 8 subdivide the original intervals through the first "
        "endpoint past 40 years. Transfers stay on the original schedule.",
        "",
        "| Refinement | Initial year 10 | Corrected year 10 | Year 20 | Year 20 g C | Peak ice m | Peak year | Last nonzero yr | First zero yr, seeds 1–4 |",
        "|---|---:|---:|---:|---:|---:|---:|---:|---|"]
    for n in (1,2,4,8):
        prior = [r for r in original if r["variant"]=="full" and r["n"]==n and r["forced"] and r["year"]==10]
        start = f'{avg(prior,"alive"):.2f}' if prior else "—"
        stop = [r for r in ext if r["variant"]=="full" and int(r["n"])==n]
        peak = max(physics["full",n,1],key=lambda r:r["ice_m"])
        year20 = paths["full",n,1,20]
        last = min(float(r["last_nonzero"]) for r in stop)
        zero = ", ".join(f'{float(r["first_zero"]):.3f}' for r in stop)
        result.append(f'| {n} | {start} | {avg(paths["full",n,1,10],"alive"):.2f} | {avg(year20,"alive"):.2f} | '
                      f'{avg(year20,"biomass"):.5f} | {peak["ice_m"]:.3f} | {peak["year"]:.3f} | {last:.3f} | {zero} |')
    result += [
        "",
        "The corrected first seed has 64, 63, 63 and 64 species at year 10 on these grids. The paired loss fraction is unchanged under bisection, within the 0.05 screen. The coarse year-20 biomass "
        "is less than half the finest value, so endpoint agreement alone overstates convergence. "
        "First-zero times are census bounds. The four equal values do not quantify uncertainty in the driver or rates.",
        "",
        "## Paired model variants",
        "",
        "Terminal outcomes refer to one million years. The timing column lists the earliest to latest "
        "first empty census across seeds. Empty timing means the run retains living species. "
        "The additional tests follow the observed collapse and cannot replace the registered comparison.",
        "",
        "| Variant | Grid | Series | Control | Forced | Links | First zero yr | Transit g C | Thermal g C | Upkeep g C | Wakes |",
        "|---|---:|---|---:|---:|---:|---|---:|---:|---:|---:|"]
    for r in contrasts:
        years = [float(q["first_zero"]) for q in ext if q["variant"]==r["variant"] and q["n"]==r["n"] and q["first_zero"]]
        timing = "–".join(dict.fromkeys(f"{x:.3f}" for x in (min(years),max(years)))) if years else "—"
        result.append(f'| {r["variant"]} | {r["n"]} | {"extra" if int(r["additional"]) else "original"} | '
                      f'{float(r["control"]):.0f} | {float(r["forced"]):.2f} | {float(r["links"]):.2f} | {timing} | '
                      f'{float(r["transit_c"]):.5f} | {float(r["thermal_c"]):.4f} | {float(r["upkeep_c"]):.4f} | '
                      f'{float(r["awakenings"]):.2f} |')
    result += [
        "",
        "Making ice optically transparent permits 38.5 survivors on average. Freezing direct consumer temperatures "
        "at initial values yields 81.25 but no active feeding links. The latter intervention changes both thermal performance "
        "and metabolic oxygen demand. Halving or doubling dust optical depth, dust decay time or the ice attenuation "
        "coefficient one at a time leaves zero terminal survivors. These factors are perturbations, outside any fitted uncertainty model.",
        "",
        "Each extra migration date creates a potential transfer after demography has changed the donor surplus. "
        "With the same 317 exchange dates, refining demography changes the unforced cost from 0.806392 to 0.806854 g C. Allowing all 634 exchanges increases that cost to 1.532292 g C. The fixed calendar stabilizes this comparison while the choice of dates remains influential.",
        "",
        "| Demographic steps | Migration dates | Control transit g C | Forced transit g C |",
        "|---:|---:|---:|---:|"]
    for v,n in (("full",1),("full",2),("every_step",2)):
        a,b = [[r for r in d["trials"] if (r["variant"],r["n"],r["forced"],r["year"])==(v,n,f,1e6)] for f in (0,1)]
        result.append(f'| {317*n} | {634 if v=="every_step" else 317} | {avg(a,"lost_c"):.6f} | {avg(b,"lost_c"):.6f} |')
    maxima = [max(r[k+"_error"] for r in d["physics"]) for k in ("heat","salt","mass","ocean")]
    result += [
        "",
        f"Maximum scaled residuals were {maxima[0]:.3g} for ice energy, {maxima[1]:.3g} for salt, "
        f"{maxima[2]:.3g} for ice mass and {maxima[3]:.3g} for ocean and organic transfer. "
        "The prescribed reservoir supplies or removes energy. There is no global coupled atmosphere–ocean energy closure.",
        "",
        "[Physical budgets](physics.csv) · [Maps](maps.csv) · [Paths](paths.csv) · "
        "[Survival intervals](extinction.csv) · [Endpoints](trials.csv) · [Paired means](contrasts.csv).",
        ""]
    return "\n".join(result)


def enrich(files):
    d = archive(files)
    audit(d)
    files.update(glacial_comparison(d))
    files.update(summarize(d))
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
        parser.error(str(error) if isinstance(error,ValueError) else "Cannot replay S15")
    print("Both numeric modes agree.")


if __name__=="__main__":
    main()
