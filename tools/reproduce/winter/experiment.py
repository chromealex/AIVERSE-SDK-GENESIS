"""Replay coupled S16 impact winter and score PRISM3, MARGO and Seymour."""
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
BASE = [(v,1) for v in PLAN["variants"]]+[("full",2),("full",4)]
EXTRA = [("no_feedback",2),("no_feedback",4)]+[(v,1) for v in ("legacy_exit","fixed_legacy_exit","fixed_no_stagger","fixed_no_detritus","fixed_no_alternative")]
DESIGNS = BASE+EXTRA
SECTIONS = ["glacial","maps","physics","trials","paths","latitude","restart"]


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
                check(r["quad_error"]<1e-8 and 0<r["light"]<=1 and 0<=r["alb"]<=1,"forcing")
                check(abs(r["heat_j_m2"]-r["absorbed_j"]+r["outgoing_j"]-r["basal_j"])<=
                      1e-8*max(1,r["absorbed_j"]+abs(r["outgoing_j"])),"radiative budget")
                if not forced:
                    check(r["light"]==1,"dust-free control")
                if v=="no_coupling":
                    check(r["exchange_wm2"]==0,"air-sea exchange disabled")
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
                          math.isclose(r["debris"]+r["released"],0 if v.endswith("no_detritus") else
                                       trial[0]["debris"]+1.2*r["export_c"],abs_tol=1e-8) and
                          r["detritus"]+r["alternative"]+r["decay"]<=r["released"]*(1+1e-9)+1e-9,
                          "detritus budget")
                    if v.endswith(("no_alternative","no_detritus")):
                        check(r["alternative"]==0,"alternate food disabled")
                    if v=="no_regulation":
                        check(r["thermal_c"]==0,"thermal charge disabled")
                    if v =="no_rest":
                        check(r["dormant"]==r["maintenance_c"]==0,"dormancy disabled")
                    if v=="no_migration":
                        check(r["arrivals"]==r["moved_c"]==0,"dispersal disabled")
                check(math.isclose(trial[-1]["export_c"]/256,p[-1]["organic_c"],rel_tol=1e-9),"organic transfer")
    history = subset(d["restart"],"n feedback phase")
    check(set(history)=={(n,f,p) for n in (1,2) for f in (0,1) for p in (0,1,2)},"restart grid")
    for (n,f,p),records in history.items():
        check(len(records)==100*n and records[-1]["year"]==10000,"restart length")
        for r in records:
            check(r["error"]<1e-8 and abs(r["absorbed_wm2"]+r["basal_wm2"]-
                  r["outgoing_wm2"]-r["net_wm2"])<1e-8,"restart radiative budget")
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
        raw = checked(HERE/"prism.csv","9bdc00c2b5c88a76f4df234a9d20cba67d24d37593b876edd38be8dbad04937d")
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
            water,legacy,clipped = (sign*(b[k]-a[k]) for k in ("water_c","legacy_c","clipped_c"))
            weight = 1. if prism else round(math.cos(math.radians(lat)),12)
            rows.append((k,lat,weight,b["cover"],target,water,legacy,clipped,0.,2. if prism else 6.))
            residuals.append((n,lon,lat,k,b["cover"],weight,target,water,legacy,clipped,water-target))
        for band in ("all","high","lower"):
            part = [r for r in rows if band=="all" or (abs(r[1])>=60)==(band=="high")]
            def average(fn):
                return math.fsum(r[2]*fn(r) for r in part)/math.fsum(r[2] for r in part)
            for i,model in enumerate(("liquid","legacy","clipped","zero","uniform"),5):
                metrics.append((n,band,model,len(part),len(set(r[0] for r in part)),sum(r[3]>0 for r in part),
                                average(lambda r:r[3]),average(lambda r:r[4]),average(lambda r:r[i]),
                                average(lambda r:r[i]-r[4]),average(lambda r:abs(r[i]-r[4])),
                                math.sqrt(average(lambda r:(r[i]-r[4])**2))))
    name = "prism" if prism else "margo"
    return {name+"-residuals.csv":csv_text("n lon_e lat_n cell cover weight observed_k liquid_k legacy_k clipped_k residual_k",residuals),
            name+"-scores.csv":csv_text("n band model centers cells icy_centers cover target prediction bias mae rmse",metrics)}


def summarize(d):
    rows,times,returns = [],[],[]
    h = subset(d["paths"],"variant n forced seed")
    endpoints = subset(d["trials"],"variant n forced year")
    physics = subset(d["physics"],"variant n forced")
    for v,n in DESIGNS:
        a,b = endpoints[v,n,0,1e6],endpoints[v,n,1,1e6]
        rows.append((v,n,int((v,n) in EXTRA),sum(r["viable"] for r in a),avg(a,"alive"),
                     avg(b,"alive"),old.loss((a,b)),*(avg(b,k) for k in
                     ("active","links","biomass","lost_c","thermal_c","maintenance_c","awakenings","rest_deaths"))))
        returns.append((v,n,0,"export_rate",*old.recovery(physics[v,n,0],physics[v,n,1],"export_rate")))
        for seed in SEEDS:
            x,y = h[v,n,0,seed],h[v,n,1,seed]
            zero = next((i for i,r in enumerate(y) if r["alive"]==0),None)
            times.append((v,n,seed,y[zero-1]["year"] if zero else "",y[zero]["year"] if zero else "",
                          max(r["dormant"] for r in y),min(r["active"] for r in y),y[-1]["alive"],
                          next((r["year"] for r in y if not r["active"]),""),
                          next((r["year"] for r in y if not r["links"]),"")))
            for field in ("biomass","links"):
                returns.append((v,n,seed,field,*old.recovery(x,y,field)))
    return {"contrasts.csv":csv_text("variant n additional valid_controls control forced loss active links "
                                     "biomass transit_c thermal_c upkeep_c awakenings rest_deaths",rows),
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


def pictures(d,files):
    snapshots = {}
    for year in (1/24,.25,1,5,20,1e6):
        label = "15 days" if year<.1 else "3 months" if year<1 else "1 Myr" if year==1e6 else f"Year {year}"
        snapshots[label] = [dict(r,loglight=math.log10(r["light"]),cover_pct=100*r["cover"])
                            for r in d["maps"] if r["year"]==year]
    dust = map_svg("Impact winter  /  Where food disappears",
                   "North at top. Optical depth at each endpoint, log transmission over the preceding interval. Export is 20% of usable production.",
                   snapshots,[("Optical depth","tau",0,22,"cool"),("log₁₀ transmission","loglight",-9,0,"light"),
                              ("Liquid water °C","water_c",-2,30,"cool"),("Ice cover %","cover_pct",0,100,"ice"),
                              ("Export g C m⁻² yr⁻¹","export_rate",0,54,"light")])
    matrix = {}
    for label,field in (("Data","observed_k"),("S16","liquid_k"),("S15","legacy_k"),("S16 − data","residual_k")):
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
    return {"dust.svg":dust,"climate.svg":cold}


def report(d,files):
    def records(key):
        return list(csv.DictReader(io.StringIO(files[key+".csv"])))
    p = subset(d["physics"],"variant n forced")
    results = records("contrasts")
    refs = records("fossils")
    polar = records("seymour")[0]
    lines = [
        "# S16 · Regional dust, sea ice and survival",
        "",
        "[Methods and CLI](../winter.md) · [Heat exchange](../winter-physics.md) · [Dormancy and food](../winter-web.md)",
        "",
        "**The Pliocene screen passed, matching the constant +2 K baseline.** The new physics adds no predictive gain there. The repeated glacial and fossil screens both failed. The complete simulated freeze and the subsequent loss of every consumer conflict with the record.",
        "",
        "## A new comparison and two repeats",
        "",
        "The new PRISM3 holdout uses Pliocene warming. The repeated MARGO check uses glacial cooling. Both differences are positive in the expected direction. Bias is simulated minus reconstructed. Each mean absolute error (MAE) must be at most 2 K and below zero change.",
        "",
        "![Model and reconstructed sea surface temperature differences](climate.svg)",
        "",
        "| Sample | Region | Bins / cells | Bins with ice | Target K | S16 K | Bias K | S16 MAE | S15 MAE | Zero MAE | Constant MAE |",
        "|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for source in ("prism","margo"):
        for region in ("all","high","lower"):
            models = {r["model"]:r for r in records(source+"-scores") if r["n"]=="1" and r["band"]==region}
            r = models["liquid"]
            summary = [float(r[k]) for k in ("target","prediction","bias")]
            summary.extend(float(models[m]["mae"]) for m in ("liquid","legacy","zero","uniform"))
            lines.append(f'| {source.upper()} | {region} | {r["centers"]} / {r["cells"]} | {r["icy_centers"]} | '+
                         " | ".join(f"{x:.3f}" for x in summary)+" |")
    lines += [
        "",
        "At |latitude| ≥60° the Pliocene warming is underestimated by 2.32 K. Neither the modern nor +2 K solution forms ice. Uniformly raising the input by 2 K shifts every liquid temperature by 2 K in the resulting linear system. The constant control therefore ties the model to rounding accuracy. The whole-grid freeze at −6 K raises the repeated glacial MAE from 3.99 to 20.54 K.",
        "",
        "[PRISM3 sites](prism-residuals.csv) · [Scores](prism-scores.csv) · [MARGO sites](margo-residuals.csv) · [Scores](margo-scores.csv)",
        "",
        "### Seymour Island · repeated check",
        "",
        f'The polar comparison pools 20 synthetic basal species × 4 runs. Of {float(polar["control"]):.0f} reference occurrences, {float(polar["forced"]):.0f} remain after forcing. The predicted loss is {float(polar["loss"]):.0%}. The local benthic record has {refs[0]["last_appearances"]}/{refs[0]["denominator"]} last appearances (52%). The signed discrepancy is +48 percentage points, outside ±15. Restricting to at least five records gives {refs[3]["last_appearances"]}/{refs[3]["denominator"]} and +55 points.',
        "",
        "S14 gave −52 points and S15 gave +48. The runs repeat species and forcing. Synthetic area-wide loss cannot distinguish local disappearance, fossil preservation and true extinction at one Antarctic section.",
        "",
        "[Observed ranges](fossils.csv) · [Denominators by latitude](seymour.csv) · [Model rows](latitude.csv)",
        "",
        "## Impact response",
        "",
        "![Local dust, transmission, water, ice and food export](dust.svg)",
        "",
        "The first interval spans 1/24 year. Patchiness preserves global mean optical depth but increases average transmission through the less obscured cells. Reversing the pattern shifts which cells receive this light.",
        "",
        "| Dust | Mean first transmission | First export g C m⁻² yr⁻¹ | Final export |",
        "|---|---:|---:|---:|"]
    for v in ("full","opposite","uniform"):
        h = p[v,1,1]
        lines.append(f'| {v} | {h[1]["light"]:.8f} | {h[1]["export_rate"]:.5f} | {h[-1]["export_rate"]:.5f} |')
    lines += [
        "",
        "All 88 reference networks retained at least 128 species and top consumers in both habitats at 1 Myr. The table gives means of four seeds. Loss divides the difference in counts by 256 initial species. A weaker background can lower this contrast even when no forced species survives.",
        "",
        "| Variant | Grid | Control | Forced | Loss | Active | Links | Live g C |",
        "|---|---:|---:|---:|---:|---:|---:|---:|"]
    for r in results:
        lines.append(f'| {r["variant"]} | {r["n"]}× | '+" | ".join(
            f"{float(r[k]):.4g}" for k in ("control","forced","loss","active","links","biomass"))+" |")
    lines += [
        "",
        "The full simulation loses explicit feeding links at year 10. Removing all detrital food advances this to 6.5 years. Removing only its microbial route gives 7 years. Dormant reserves delay the first census without survivors from 44.44 to 219.47 years on the main grid. S15 lost all species by 38.91 years. Longer retention of reserves offers little protection under persistent ice.",
        "",
        "With fixed albedo (no_feedback), surface food returns. Only basal consumers survive. Staggered release preserves 64, simultaneous release at the median threshold 58–60 and the old S15 cue none. These fixed_* combinations are diagnostics. Detritus increases biomass here. Its oxygen cost is tracked outside the ocean balance.",
        "",
        "## Timing and resolution",
        "",
        "First observed zeroes and lasting food return in years. A dash means not observed. Food must remain at ≥90% of concurrent control through the endpoint for at least 10 further observed years. Biomass and links miss this threshold in both regimes.",
        "",
        "| Albedo | Grid | Active zero | Last positive | Living zero | Food return | Final ice % |",
        "|---|---:|---:|---:|---:|---:|---:|"]
    for v in ("full","no_feedback"):
        for n in (1,2,4):
            ext = [r for r in records("extinction") if r["variant"]==v and int(r["n"])==n]
            def span(k):
                vals = [float(r[k]) for r in ext if r[k]]
                if not vals:
                    return "—"
                return f"{min(vals):.2f}" if min(vals)==max(vals) else f"{min(vals):.2f}–{max(vals):.2f}"
            food = next(r["lasting_start_year"] for r in records("recovery")
                        if r["variant"]==v and int(r["n"])==n and r["metric"]=="export_rate")
            lines.append(f'| {v} | {n}× | {span("first_inactive")} | {span("last_nonzero")} | {span("first_zero")} | {food or "—"} | {p[v,n,1][-1]["cover"]*100:.0f} |')
    lines += [
        "",
        "After year 40 the 4× run resumes the original calendar at the next boundary. Final loss is unchanged across resolutions, passing the 0.05 test. Last detection dates stay interval-censored and the 4× series adds no late-time precision. For instance, four awakenings occur on the fine early grid in the full simulation versus zero on the base grid.",
        "",
        "## Diagnostic · persistence of ice",
        "",
        "Starting at age zero, cool by 6 K for 10,000 years then restore modern forcing for 10,000 years. A separate modern control starts without cooling. Both 100-year and 50-year steps give the displayed outcomes. Mean fluxes are W/m² in the last interval.",
        "",
        "| Feedback | Phase | Water °C | Ice m | Cover % | Albedo | Absorbed | Outgoing | Basal |",
        "|---|---|---:|---:|---:|---:|---:|---:|---:|"]
    for r in d["restart"]:
        if r["n"]==1 and r["year"]==10000:
            phase = ("modern","cooled","restored")[int(r["phase"])]
            lines.append(f'| {int(r["feedback"])} | {phase} | {r["water_c"]:.2f} | {r["ice_m"]:.2f} | {100*r["cover"]:.1f} | {r["albedo"]:.2f} | {r["absorbed_wm2"]:.2f} | {r["outgoing_wm2"]:.2f} | {r["basal_wm2"]:.2f} |')
    lines += [
        "",
        "An ice-covered surface reflects an extra 85.11 W/m² compared with the ice-free control. This exceeds the imposed cooling term of 6 × 2.09 = 12.54 W/m². Restoring the forcing alone leaves the system on a cold branch. Fixing albedo removes this persistence. This result depends on the specified reflectivity, heat transport and linear cooling law. It provides no evidence of a globally frozen Earth at the impact.",
        "",
        "The first background test missed the 10⁻⁸ local gas-exchange tolerance. After chemistry subdivision the largest recorded normalized errors are "+
        ", ".join(f'{name} {max(r[k+"_error"] for r in d["physics"]):.3g}' for k,name in
                  (("heat","energy"),("salt","salt"),("mass","ice"),("ocean","ocean"),("quad","light quadrature")))+".",
        "",
        "[Restart](restart.csv) · [Maps](maps.csv) · [Climate](glacial.csv) · [Physics](physics.csv) · [Census](trials.csv) · [Paths](paths.csv) · [Contrasts](contrasts.csv) · [Extinction](extinction.csv) · [Recovery](recovery.csv)",
        ""]
    return "\n".join(lines)


def enrich(files):
    d = archive(files)
    audit(d)
    files.update(scores(d,True))
    files.update(scores(d,False))
    files.update(summarize(d))
    files["fossils.csv"] = old.fossils()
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
        parser.error(str(error) if isinstance(error,ValueError) else "Cannot replay S16")
    print("Both numeric modes agree.")


if __name__=="__main__":
    main()
