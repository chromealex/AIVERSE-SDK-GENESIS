"""Reproduce the two-layer S14 study and score the withheld Antarctic ranges."""
import argparse
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
import csv
import io
import json
import math
from pathlib import Path
from statistics import mean
import subprocess
import sys

import antarctic

HERE = Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/"crises"))
import report as prior
from report import checked, check, csv_text

PLAN = json.loads((HERE/"protocol.json").read_text())
EVENTS = ("toarcian","petm","kpg")
SEEDS = PLAN["seeds"]
DESIGNS = [(v,1) for v in PLAN["variants"]] + [("full",2),("fixed_calendar",2)]
SECTIONS = ["trials","ocean","latitude","trajectory","winter"]


def designs(event):
    return DESIGNS+([("fixed_temperature",1)] if event=="kpg" else [])


def archive(files):
    return {name:list(prior.rows(files[name+".csv"])) for name in SECTIONS}


def subset(table,key):
    result = defaultdict(list)
    for r in table:
        result[tuple(r[k] for k in key.split())].append(r)
    return result


def audit(data):
    trials = subset(data["trials"],"event variant n forced seed")
    paths = subset(data["trajectory"],"event variant n forced seed")
    oceans = subset(data["ocean"],"event variant n forced")
    anchors = subset(data["latitude"],"event variant n forced seed year")
    check(len(trials)==sum(len(designs(e)) for e in EVENTS)*len(SEEDS)*2 and len(oceans)==len(trials)//4
          and len(paths)==len(EVENTS)*3*len(SEEDS)*2 and len(anchors)==len(designs("kpg"))*len(SEEDS)*4,
          "unexpected scenario count")
    winter = subset(data["winter"],"forced polar")
    for f in (0,1):
        for p in (0,1):
            t = winter[f,p]
            check(len(t)==181 and t[0]["year"]==0 and t[-1]["year"]==20 and
                  all(r["water_c"]>=0 and r["deep_c"]>=0 for r in t),"winter grid")
    for f in (0,1):
        a,b = [oceans["kpg",v,1,f] for v in ("full","fixed_temperature")]
        check(len(a)==len(b) and all(dict(r,variant="full")==s for r,s in zip(b,a)),
              "direct temperature diagnostic changed the ocean")
    for e in EVENTS:
        for v,n in designs(e):
            for forced in (0,1):
                key = e,v,n,forced
                water = oceans[key]
                check(water and water[0]["year"]==0 and water[-1]["year"]==1e6,"ocean history")
                for q in water:
                    delta = q["total_carbon"]-water[0]["total_carbon"]
                    redox = q["redox"]-water[0]["redox"]
                    burial = q["buried_c"]+q["sediment_c"]-water[0]["sediment_c"]
                    check(q["max_error"]<1e-8 and max(abs(delta-q["gas_c"]),
                          abs(redox-q["gas_o"]-(q["organic_c"]-q["recycled_c"])*32/12),
                          abs(burial-q["organic_c"]+q["recycled_c"]))<=1e-8*max(1,q["organic_c"]),
                          "column budget")
                    check(all(q[f"{level}_o2"]>=0 and 0<=q[f"{level}_anoxic"]<=256 and
                              q[f"{level}_s"]>=0 for level in ("surface","deep")),"water bounds")
                for seed in SEEDS:
                    k = (*key,seed)
                    rows = trials[k]
                    check([r["year"] for r in rows]==[0,1,300000,1e6],"checkpoints")
                    check(rows[0]["alive"]==256 and rows[0]["links"]==960 and
                          math.isclose(rows[0]["biomass"],14.4),"initial state")
                    check(math.isclose(rows[-1]["export_c"]/256,water[-1]["organic_c"],rel_tol=1e-9),
                          "same supply in both models")
                    for r in rows:
                        check(0<=r["alive"]==r["basal"]+r["mid"]+r["top"]<=256 and
                              r["alive"]<=r["occupied"]==r["upper"]+r["other"]<=2*r["alive"] and
                              0<=r["links"]==r["upper_links"]+r["other_links"]<=960 and
                              0<=r["restored"]<=r["links"] and 0<=r["established"]<=r["arrivals"] and
                              r["viable"]==(r["alive"]>=128 and min(r["top_upper"],r["top_other"])>0),
                              "community accounting")
                        check(abs(r["moved_c"]-r["settled_c"]-r["lost_c"])<1e-8 and
                              (v!="no_migration" or r["arrivals"]==r["moved_c"]==0) and
                              (v!="no_switch" or r["switch_steps"]==0),"movement and switching controls")
                        if e=="kpg" and r["year"] in (0,1e6):
                            bands = anchors[(*k,r["year"])]
                            check([b["row"] for b in bands]==list(range(16)) and
                                  all(sum(b[t] for b in bands)==r[t] for t in ("basal","mid","top")),
                                  "spatial attribution")
                    if v in ("full","fixed_calendar"):
                        hist = paths[k]
                        check(len(hist)==317*n+1 and hist[0]["year"]==0 and hist[-1]["year"]==1e6 and
                              all(a["year"]<b["year"] and a["alive"]>=b["alive"] for a,b in zip(hist,hist[1:])),
                              "global losses must be irreversible")
                        subset_rows = [p for p in hist if p["year"] in (0,1,300000,1e6)]
                        check(len(subset_rows)==4 and all(all(r[k]==p[k] for k in p)
                              for r,p in zip(rows,subset_rows)),"trajectory checkpoints")


def pair(table,event,variant="full",n=1,year=1e6):
    def take(forced):
        rows = [r for r in table if (r["event"],r["variant"],r["n"],r["forced"],r["year"])
                ==(event,variant,n,forced,year)]
        check([r["seed"] for r in rows]==SEEDS,"incomplete pair")
        return rows
    return take(0),take(1)


def avg(rows,key):
    return mean(r[key] for r in rows)


def valid(control):
    return all(r["viable"] for r in control)


def loss(pair):
    return (avg(pair[0],"alive")-avg(pair[1],"alive"))/256


def contrasts(d):
    rows = []
    for e in EVENTS:
        base = pair(d["trials"],e)
        for v,n in designs(e):
            a,b = pair(d["trials"],e,v,n)
            rows.append((e,v,n,sum(r["viable"] for r in a),avg(a,"alive"),avg(b,"alive"),
                         loss((a,b)),loss((a,b))-loss(base),avg(a,"links"),avg(b,"links"),
                         *(avg(b,k) for k in "occupied biomass arrivals transient established restored lost_c".split())))
    return csv_text("event variant n valid_controls control forced loss loss_minus_full control_links forced_links "
                    "occupied biomass arrivals transient established restored lost_c",rows)


def recovery(control,forced,field):
    # Return only after a measured dip. Lasting recovery must remain above
    # threshold through the endpoint and include ten observed years.
    check(len(control)==len(forced) and all(a["year"]==b["year"] for a,b in zip(control,forced)),
          "unpaired timelines")
    if any(a[field]<=0 for a in control):
        return "missing","","","",""
    ratios = [b[field]/a[field] for a,b in zip(control,forced)]
    low = ratios.index(min(ratios))
    trough = ratios[low],control[low]["year"]
    if ratios[low]>=.9:
        return "no_dip",*trough,"",""
    first = start = None
    for i in range(low+1,len(control)):
        if ratios[i]<.9:
            start = None
            continue
        if start is None:
            start = control[i]["year"]
        if first is None:
            first = start
    if first is None:
        return "absent",*trough,"",""
    if start is None:
        return "relapsed",*trough,first,""
    if control[-1]["year"]-start<10:
        return "censored",*trough,first,""
    return "sustained",*trough,first,start


def returns(d):
    paths = subset(d["trajectory"],"event variant n forced seed")
    rows = []
    for e in EVENTS:
        for v,n in (("full",1),("full",2),("fixed_calendar",2)):
            for seed in SEEDS:
                for k in ("biomass","links"):
                    a,b = [paths[e,v,n,f,seed] for f in (0,1)]
                    rows.append((e,v,n,seed,k,*recovery(a,b,k)))
    return csv_text("event variant n seed metric status minimum trough_year first_year lasting_start_year",rows)


def fossils():
    raw = checked(HERE/"antarctic.csv","f86671b2f7c66378fc737f0967603dc3b4738763e0b94a261e04d8f323686bb9")
    data = list(csv.DictReader(io.StringIO(raw)))
    check([int(r["row"]) for r in data]==list(range(2,68)),"incomplete worksheet")
    counts = []
    for lower in (1000,995,990):
        for minimum in (0,2,3,5):
            lost,total = antarctic.count(data,"benthos",lower,minimum)
            counts.append(("benthos",lower,minimum,0,lost,total,lost/total))
    for strict in (0,1):
        kept = [r for r in data if not strict or r["straddles"]=="0"]
        lost,total = antarctic.count(kept,"cephalopods")
        counts.append(("cephalopods",1000,0,strict,lost,total,lost/total))
    return csv_text("group lower_m min_records exclude_straddlers last_appearances denominator fraction",counts)


def spatial(d):
    rows = []
    for v,n in designs("kpg"):
        control,_ = pair(d["trials"],"kpg",v,n)
        for group,tiers in (("benthos",("basal",)),("cephalopods",("mid","top"))):
            for label,bands in (("polar",(0,15)),("low",(6,7,8,9))):
                def survivors(forced):
                    return sum(int(r[t]) for r in d["latitude"] for t in tiers
                               if r["variant"]==v and r["n"]==n and r["forced"]==forced and
                               r["row"] in bands and r["year"]==1e6)
                a,b = survivors(0),survivors(1)
                rows.append((v,n,group,label,a,b,1-b/a if a and valid(control) else ""))
    return csv_text("variant n proxy latitude control forced loss",rows)


def legacy(d):
    # Reuse the S13 denominator for global scores. Its targeted guild
    # diagnostic used the corresponding control guild at 300 kyr instead.
    retained = checked(prior.DOCS/"crises/retention.csv","e73326eb4b722d9c030643b46c6362f363fe704ba9702c982c0b303376710cb4")
    lagged = checked(prior.DOCS/"crises/lagged-pairs.csv","d798df47f416da85e6cd20d97455e3a7877cdf87d70bfd45aaa4980a9b84dc65")
    source = {"pairs":list(prior.rows(lagged)),"retention":list(prior.rows(retained))}
    check(len(source["pairs"])==160 and all(r["base_alive"]==0 for r in source["pairs"]),"S13 first failure")
    g = prior.observed()
    reference = g[2,"basal"]/g[1,"basal"]-g[2,"predator"]/g[1,"predator"]
    rows = []
    for share in [None]+list(prior.SHARES):
        a,b = [prior.values(source,e,share) for e in EVENTS[:2]]
        ok = all(r["base_alive"] for r in a+b)
        rows.append(("S13 lagged" if share is None else f"S13 {share:.0%}",ok,
                     prior.loss(a),prior.loss(b),prior.guild_test(a) if ok else None))
    a,b = [pair(d["trials"],e) for e in EVENTS[:2]]
    x,y = pair(d["trials"],EVENTS[0],year=300000)
    def predators(r):
        return avg(r,"mid")+avg(r,"top")
    score = (avg(y,"basal")/avg(x,"basal")-predators(y)/predators(x)
             if predators(x) and avg(x,"basal") else None)
    rows.append(("S14",valid(a[0]) and valid(b[0]),loss(a),loss(b),score))
    return rows,reference


def figure(d,comparisons):
    out = ['<svg xmlns="http://www.w3.org/2000/svg" width="1040" height="600" viewBox="0 0 1040 600" role="img">',
           '<title>Refuge geometry and K–Pg outcomes</title>',
           '<rect width="1040" height="600" fill="#f3f6f7"/>',
           '<g font-family="Helvetica,Arial,sans-serif" fill="#123046">']
    def label(x,y,t,size=16,bold=400):
        out.append(f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{bold}">{t}</text>')
    def box(x,y,w,h,c):
        out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{c}"/>')
    label(32,42,"K–Pg  /  Survivors after one million years",27,700)
    label(32,74,"Two synthetic maps, each with 64 accessible and ventilated cells out of 256. Four runs per case.")
    for name,x in (("Corridors",32),("Cluster",280)):
        label(x,121,name,19,700)
        for row in range(16):
            path = ""
            for col in range(16):
                inside = (col-row//2)%4==0 if name=="Corridors" else 6<=col<=9
                box(x+14*col,139+14*(15-row),13,13,"#007c76" if inside else "#cadae1")
    label(540,121,"Mean species left",19,700)
    for i,(name,tag) in enumerate([("full","Corridors"),("cluster","Cluster"),("no_access","Vent only"),
                                   ("no_vent","Access only"),("neither","Neither")]):
        r = next(r for r in comparisons if r["event"]=="kpg" and r["variant"]==name and r["n"]==1)
        y = 145+45*i
        label(540,y+14,tag)
        box(671,y,260,18,"#dae3e8")
        box(671,y,round(r["forced"]*5.2,2),18,"#17608a")
        label(945,y+15,f'{r["forced"]:.2f}',16,700)
    label(671,385,"0",14)
    label(792,385,"25",14)
    label(918,385,"50",14)
    label(32,421,"Basal species by home latitude  /  corridor scenario",19,700)
    for row in range(16):
        by = [sum(r["basal"] for r in d["latitude"] if r["variant"]=="full" and r["n"]==1
                  and r["row"]==row and r["year"]==1e6 and r["forced"]==f) for f in (0,1)]
        x = 33+61*row
        box(x,443,55,80,"#cadae1")
        if by[0]:
            h = round(80*by[1]/by[0],2)
            box(x,523-h,55,h,"#007c76")
            label(x+7,548,f"{100*by[1]/by[0]:.0f}%",15)
    label(32,578,"South     •     Percentage of a matched living control by equal-area band. No geography inferred.",15)
    label(950,578,"North",15)
    out.append("</g></svg>")
    return "\n".join(out)+"\n"


def describe(d,files):
    def records(key):
        return list(csv.DictReader(io.StringIO(files[key+".csv"])))
    comp = list(prior.rows(files["contrasts.csv"]))
    primary = records("fossils")[0]
    observed = float(primary["fraction"])
    spatial_rows = records("spatial")
    polar = spatial_rows[0]
    error = float(polar["loss"])-observed if polar["loss"] else None
    status = "unscorable" if error is None else "passed" if abs(error)<=.15 else "failed"
    signed = "missing" if error is None else f"{100*error:+.1f} percentage points"
    total = sum(r["valid_controls"] for r in comp if r["variant"] not in ("fixed_calendar","fixed_temperature"))
    result = [
        "# S14 · Spatial refuges and marine food webs",
        "",
        "[Methods and CLI](../refugia.md) · [Ocean budgets](../refugia-ocean.md) · [Food webs](../refugia-web.md)",
        "",
        f"**The external Antarctic comparison {status}.** The model minus observed loss is {signed}. "
        "The prespecified tolerance is 15 percentage points. The comparison uses the same K–Pg event as S13 "
        "and a new fossil series. No fossil measurements enter the simulator.",
        "",
        f"Before imposing a crisis, {total:.0f}/144 original controls retained at least 128 species, "
        "with living top consumers in both habitats at 1 Myr. The additional 12 pairs use a fixed migration calendar. Four more K–Pg pairs isolate the direct consumer temperature response.",
        "",
        "![Two refuge masks, paired survivor means and K–Pg basal survival by anchor latitude](refuges.svg)",
        "",
        "## Seymour Island and model latitude bands",
        "",
        "### 20 synthetic basal species × four repeats",
        "",
        "The primary comparison pools both polar bands. "
        "The repeated counts are dependent. Basal species have a four-cell range classified by the initial anchor. "
        "The low-latitude comparison uses rows 6–9. The secondary predator comparison combines middle and top tiers.",
        "",
        "| Proxy | Band | Control survivors | Forced survivors | Loss |",
        "|---|---|---:|---:|---:|"]
    for r in spatial_rows[:4]:
        value = f"{float(r['loss']):.1%}" if r["loss"] else "—"
        result.append(f'| {r["proxy"]} | {r["latitude"]} | {r["control"]} | {r["forced"]} | {value} |')
    result += [
        "",
        "[Witts et al. (2016)](https://doi.org/10.1038/ncomms11738) provide composite last appearances, "
        "a local proxy affected by sampling, preservation, bin widths and range shifts. "
        "Model losses count global absence at 1 Myr. No conversion between stratigraphic height and model year is assumed.",
        "",
        "| Fossil cohort | Minimum records | Ambiguous bins excluded | Last appearances / at risk | Fraction |",
        "|---|---:|---|---:|---:|"]
    for r in records("fossils"):
        if r["lower_m"]=="1000":
            result.append(f'| {r["group"]} | {r["min_records"]} | {"yes" if int(r["exclude_straddlers"]) else "no"} | '
                          f'{r["last_appearances"]}/{r["denominator"]} | {float(r["fraction"]):.1%} |')
    result += [
        "",
        "The primary 1,000–1,007.5 m screen includes rare taxa. Requiring at least five occurrences "
        "changes the apparent benthic loss from 52% to 45%. Two flagged cephalopod bins cross the boundary. "
        "[All cuts](fossils.csv) · [Model denominators](spatial.csv) · [Anchor rows](latitude.csv).",
        "",
        "### Why the latitude contrast needs caution",
        "",
        "These [post-run diagnostics](winter.csv) cover the first 20 years. Surface is the unconstrained S12 "
        "temperature. Upper and lower water are the thermal inputs to the two habitats. Values are band means.",
        "",
        "| Band | Surface initial → min °C | Upper water initial → min °C | Lower water initial → min °C | Minimum export g C m⁻² yr⁻¹ |",
        "|---|---:|---:|---:|---:|"]
    for p in (1,0):
        w = [r for r in d["winter"] if r["forced"] and r["polar"]==p]
        def span(k):
            return f'{w[0][k]:.2f} → {min(r[k] for r in w):.2f}'
        result.append(f'| {"polar" if p else "low"} | {span("surface_c")} | {span("water_c")} | {span("deep_c")} | '
                      f'{min(r["export_rate"] for r in w):.2f} |')
    result += [
        "",
        "The inherited water floor of 0 °C hides polar cooling from consumers adapted to the local initial water. "
        "Low-latitude animals experience a much larger thermal departure. This is a plausible contributor to an "
        "exaggerated contrast. The design does not isolate it from physiology, food supply or dispersal. "
        "No ice cover shuts off light separately. The [global bivalve study](https://pubmed.ncbi.nlm.nih.gov/11537491/) "
        "found no simple gradient outside rudists, while a [network analysis](https://doi.org/10.1038/srep01790) "
        "identified conditional spatial selectivity. Neither supplies a numeric target here.",
        "",
        "### Additional test after observing the contrast",
        "",
        "Only the temperatures supplied directly to consumers are held at their local initial values. "
        "This removes direct thermal selection and temperature-dependent oxygen demand. "
        "Light, gas exchange, oxygen supply and chemistry follow their original histories. "
        "The predeclared Antarctic score above remains unchanged.",
        "",
        "| Consumer temperatures | Polar basal loss | Low-latitude basal loss | Low minus polar |",
        "|---|---:|---:|---:|"]
    for variant in ("full","fixed_temperature"):
        subset_rows = [r for r in spatial_rows if r["proxy"]=="benthos" and r["variant"]==variant and r["n"]=="1"]
        if all(r["loss"] for r in subset_rows):
            a,b = [float(r["loss"]) for r in subset_rows]
            result.append(f"| {variant} | {a:.2%} | {b:.2%} | {100*(b-a):+.2f} pp |")
        else:
            result.append(f"| {variant} | — | — | — |")
    result += [
        "",
        "Holding consumer temperatures fixed removes the entire measured latitude contrast in this model. "
        "All 256 species survive that diagnostic. It combines thermal tolerance and oxygen demand, "
        "so it cannot identify their separate contributions or validate the polar temperature floor.",
        "",
        "## Paired effects at one million years",
        "",
        "Rows give four-seed means in [registered variants](contrasts.csv). Loss is the difference in species "
        "counts divided by the original 256. Δ is the signed change from full in percentage points. "
        "The two masks preserve area and latitude coverage. Only the second habitat has access to deeper water.",
        "",
        "| Event | Variant | Controls alive¹ | Control | Forced | Loss | Δ pp | Links | Established | Restored links |",
        "|---|---|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for r in comp:
        if r["n"]==1 and r["variant"]!="fixed_temperature":
            result.append(f'| {r["event"]} | {r["variant"]} | {r["valid_controls"]:.0f}/4 | {r["control"]:.2f} | '
                          f'{r["forced"]:.2f} | {r["loss"]:.2%} | {100*r["loss_minus_full"]:+.2f} | '
                          f'{r["forced_links"]:.2f} | {r["established"]:.2f} | {r["restored"]:.2f} |')
    result += [
        "",
        "¹ Controls passing the species and predator thresholds. Dispersal can restore local populations "
        "and links without saving additional global species. Links measure active trophic connections, "
        "including the two replicated habitats. Establishment and restoration require ten observed years.",
        "",
        "Under K–Pg forcing, access and extra ventilation together leave 41.25 species on average, "
        "compared with 27 when both are disabled. Clustering leaves 43. The unforced counterparts "
        "retain 256 species. The same combined access and ventilation comparison leaves global counts "
        "unchanged for the Toarcian and PETM, despite shifts in the numbers of local establishments and restored links.",
        "",
        "## Timing and numerical limits",
        "",
        "Paired loss should shift by at most 5 percentage points under interval bisection. The extra 634/317 run "
        "keeps the original migration opportunities. It diagnoses the cost of allowing more transfers.",
        "",
        "| Event | Biology / transfers | Loss | Δ pp | Transit cost g C | Arrivals | Established | Transient | Restored links | Live g C |",
        "|---|---|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for r in comp:
        if r["variant"] in ("full","fixed_calendar"):
            steps = int(r["n"])*317
            transfers = 317 if r["variant"]=="fixed_calendar" else steps
            result.append(f'| {r["event"]} | {steps}/{transfers} | {r["loss"]:.2%} | {100*r["loss_minus_full"]:+.2f} | '
                          f'{r["lost_c"]:.3f} | {r["arrivals"]:.2f} | {r["established"]:.2f} | {r["transient"]:.2f} | '
                          f'{r["restored"]:.2f} | {r["biomass"]:.3f} |')
    result += [
        "",
        "Global losses are less sensitive than aggregate movement costs. Repeated relocation of regenerated biomass "
        "charges additional transit losses at shorter census intervals. Integrated costs have not converged.",
        "",
        "The following ranges use the original block schedule. A return requires 90% of a positive contemporary control "
        "after a dip. A sustained return lasts through 1 Myr, with at least ten elapsed years of observations. "
        "Dates are right endpoints of blocks. A dash means no qualifying observation. [All schedules](recovery.csv).",
        "",
        "| Event | Metric | Minimum ratio | Trough year | First year back | Lasting start year | Sustained |",
        "|---|---|---:|---:|---:|---:|---:|"]
    for e in EVENTS:
        for k in ("biomass","links"):
            subset_rows = [r for r in records("recovery") if r["event"]==e and r["metric"]==k and r["n"]=="1"]
            def limits(key):
                vals = [float(r[key]) for r in subset_rows if r[key]]
                return "–".join(dict.fromkeys(f"{x:.4f}".rstrip("0").rstrip(".") for x in (min(vals),max(vals)))) if vals else "—"
            count = sum(r["status"]=="sustained" for r in subset_rows)
            result.append(f'| {e} | {k} | {limits("minimum")} | {limits("trough_year")} | '
                          f'{limits("first_year")} | {limits("lasting_start_year")} | {count}/4 |')
    old,reference = legacy(d)
    result += [
        "",
        "## Repeat of S13 comparisons",
        "",
        "The [original S13 background](../crises/README.md) collapsed in all 160 cases. Its lagged organic flux "
        "was also inconsistent at variable step sizes. S13 rows show every synchronous retention setting. "
        "S14 transports the simultaneous export through both layers. These historical comparisons were already seen.",
        "",
        "The [Toarcian estimate](https://doi.org/10.1038/s41467-024-53000-2) is 26% ±10 pp for this screen. "
        "The [PETM](https://doi.org/10.1146/annurev-earth-040610-133431) should have smaller broad losses. "
        "The [Cleveland Basin](https://doi.org/10.5281/zenodo.11400588) gives predator loss minus basal loss "
        f"{reference:+.4f} based on 8→6 and 29→11 taxa. Guild loss uses the respective 300 kyr control.",
        "",
        "| Model | Toarcian | PETM | Within range | Correct order | Predator − basal | Correct sign |",
        "|---|---:|---:|---|---|---:|---|"]
    for label,ok,a,b,g in old:
        if not ok:
            result.append(f"| {label} | — | — | — | — | — | — |")
        else:
            contrast = "— | —" if g is None else f"{g:+.4f} | {'yes' if g*reference>0 else 'no'}"
            result.append(f"| {label} | {a:.2%} | {b:.2%} | {'yes' if abs(a-.26)<=.1 else 'no'} | "
                          f"{'yes' if a>b else 'no'} | {contrast} |")
    residual = max(r["max_error"] for r in d["ocean"])
    result += [
        "",
        f"Maximum scaled carbon, oxygen-equivalent or transfer residual {residual:.3g}. "
        "[Water and sediment budgets](ocean.csv) · [Endpoint checks](trials.csv) · [Full time series](trajectory.csv).",
        ""]
    return "\n".join(result)


def enrich(files):
    d = archive(files)
    audit(d)
    files.update({"fossils.csv":fossils(),"spatial.csv":spatial(d),"recovery.csv":returns(d),"contrasts.csv":contrasts(d)})
    files["refuges.svg"] = figure(d,list(prior.rows(files["contrasts.csv"])))
    files["README.md"] = describe(d,files)
    return files


def build(exes,controls=False):
    check(len(exes)==2,"need both builds")
    payload = prior.forcing()
    def run(exe):
        p = subprocess.run([exe,"--controls" if controls else "--scan"],input=payload,text=True,capture_output=True)
        check(p.returncode==0,"native replay failed")
        return p.stdout
    with ThreadPoolExecutor(max_workers=2) as pool:
        a,b = pool.map(run,exes)
    check(a==b,"SDK modes disagree")
    files = prior.split(a,SECTIONS)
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
        parser.error(str(error) if isinstance(error,ValueError) else "Cannot replay S14")
    print("Both numeric modes agree.")


if __name__=="__main__":
    main()
