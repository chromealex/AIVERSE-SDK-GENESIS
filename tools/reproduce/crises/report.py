"""S13. Reproduce the registered failure and separately labelled diagnostics."""
import argparse
from collections import Counter
import csv
from concurrent.futures import ThreadPoolExecutor
import hashlib
import io
import json
import math
from pathlib import Path
import statistics as stats
import subprocess
import sys

HERE = Path(__file__).resolve().parent
DOCS = HERE.parents[2]/"docs"
sys.path.insert(0,str(HERE.parent/"geologic"))
from fit import check, csv_text, stellar

P = json.loads((HERE/"protocol.json").read_text())
EVENTS = [e[0] for e in P["cases"]]
SHARES = (0,.10,.25,.50,1)


def checked(path, digest):
    text = path.read_text(encoding="utf-8")
    check(hashlib.sha256(text.encode()).hexdigest()==digest,"changed input")
    return text


def forcing():
    grid = checked(DOCS/"geologic/grid.csv","512b5c1231b1eecb52943ed9d4640aa333fdbddd67f2f51a5d2333d7a4e5a886")
    r = next(csv.DictReader(io.StringIO(grid)))
    return stellar()[0]+f"{r['transport']} {r['albedo']}\n"


def observed():
    raw = checked(HERE/"guilds.csv","37b5cc73b72d86238b2f0775816307cb9d4f7906ef628b018695a61b7096e67d")
    groups = Counter()
    for r in csv.DictReader(io.StringIO(raw)):
        check(int(r["occurrences"])>0,"unquantified guild")
        groups[int(r["assemblage"]),r["group"]] += 1
    return groups


def rows(raw):
    for record in csv.DictReader(io.StringIO(raw)):
        check(None not in record and None not in record.values(),"bad shape")
        r = {}
        for k,v in record.items():
            r[k] = v if k in ("event","variant") else float(v)
            if isinstance(r[k],float):
                check(math.isfinite(r[k]),"nonfinite output")
        yield r


def split(text,names):
    parts = {}
    for line in text.splitlines(keepends=True):
        if line.startswith("["):
            name = line.strip()[1:-1]
            check(name in names and name not in parts,"section header")
            parts[name] = []
        else:
            parts[name].append(line)
    check(list(parts)==names,"missing section")
    return {k+".csv":"".join(v) for k,v in parts.items()}


def load(files):
    return {k:list(rows(files[("lagged-" if k in ("pairs","profiles","paths") else "")+k+".csv"])) for k in ("profiles","pairs","paths","winter","retention")}


def values(data,event,share=None,n=1,variant="full"):
    section = "pairs" if share is None else "retention"
    result = [r for r in data[section] if r["event"]==event and r["variant"]==variant and
              r["refinement"]==n and r.get("retention")==share]
    check([r["seed"] for r in result] == P["seeds"],"paired seeds")
    return result


def avg(v,key):
    return stats.fmean(r[key] for r in v)


def loss(v):
    return (avg(v,"base_alive")-avg(v,"alive"))/256


def profile(data,e,n=1):
    return [r for r in data["profiles"] if r["event"]==e and r["refinement"]==n]


def audit(data):
    for e,_,amount,years,dust in P["cases"]:
        for n in (1,2):
            h = profile(data,e,n)
            check(len(h)==317*n+1 and h[0]["year"]==0 and h[-1]["year"]==1e6,"time grid")
            for r in h:
                cumulative = amount*min(r["year"]/years,1) if amount else 0
                check(abs(r["input_pg_c"]-cumulative)<1e-6 and
                      abs(cumulative-r["air_pg_c"]-r["sink_pg_c"])<1e-6,"carbon forcing")
                check(r["heat_residual_w_m2"]<1e-8 and r["residual"]<1e-8 and
                      (dust or r["light"]==1) and (amount or r["greenhouse_w_m2"]==0),
                      "physical budget")
                check(0<=r["bounded"]<=1 and 0<=r["anoxia"]<=1 and
                      min(r[k] for k in ("oxygen_mg_l","h2s_um","sulfide_mg_s_l","omega"))>=0,"ocean")
            if dust:
                check(min(r["forced_c"]-r["control_c"] for r in h)<0,"no winter")
            if amount:
                check(max(r["forced_c"]-r["control_c"] for r in h)>0,"no greenhouse")
        for v in P["variants"]:
            trials = values(data,e,variant=v)
            if (not amount and v=="no_dust") or (not dust and v=="no_carbon"):
                check(all(r["base_alive"]==r["alive"] and r["base_g_c"]==r["g_c"] and
                          r["peak_secondary"]>=0 for r in trials),"disabled intervention")
    check(len(data["pairs"])==160 and len(data["retention"])==352,"missing comparisons")
    for section in ("pairs","retention","paths"):
        for r in data[section]:
            check(r["alive"]==r["grazers"]+r["mid"]+r["top"] and
                  r["alive"]+r["primary"]+r["secondary"]==256,"trophic ledger")
            if section=="retention":
                total = r["supply_g_c"]
                check(r["max_step_error"]<1e-9 and
                      math.isclose(r["applied_g_c"]+r["deeper_g_c"],total,rel_tol=1e-9) and
                      math.isclose(r["applied_g_c"],r["retention"]*total,rel_tol=1e-9),
                      "organic budget")
    for n in (384,768):
        h = [r for r in data["winter"] if r["steps_per_year"]==n]
        check(len(h)==2401 and max(abs(r["residual_j_m2"]) for r in h)<.01,"heat storage")
        for r in h:
            check(-1.8<=r["water_c"] and r["surface_c"]<=r["water_c"] and
                  abs(210e6*(r["water_c"]+1.8)-917*334000*r["ice_m"]-r["enthalpy_j_m2"])<.01,
                  "ice enthalpy")


def contrasts(d):
    output = []
    for e in EVENTS:
        for share in SHARES:
            v = values(d,e,share)
            change = loss(values(d,e,share,2))-loss(v)
            for variant in ["full"]+(["no_acid","no_sulfide","no_anoxia","no_cascades","no_dust","no_carbon"]
                                    if share in (.1,.25) else []):
                t = values(d,e,share,variant=variant)
                output.append((e,share,variant,avg(t,"base_alive"),avg(t,"alive"),
                               int(all(r["base_alive"]>0 for r in t)),loss(t),loss(t)-loss(v),change if variant=="full" else "",
                               avg(t,"primary"),avg(t,"secondary"),avg(t,"bottlenecks"),
                               avg(t,"mass_recovered"),avg(t,"marker_recovered")))
    return csv_text("event retention variant control forced scorable loss change_vs_full fine_shift primary "
                    "secondary bottlenecks mass_recovered marker_recovered",output)


def guild_test(group):
    # Signed changes in two synthetic tiers against the matched control
    # at emission shutoff. Empty reference tiers are unscorable.
    losses = []
    for kind in ("bottom_300k","predator_300k"):
        baseline = avg(group,"base_"+kind)
        if not baseline:
            return None
        losses.append(1-avg(group,kind)/baseline)
    return losses[1]-losses[0]


def when(v,key):
    field = key+("_return_year" if key in ("mass","h") else "_return")
    dates = [-4 if key in ("mass","h") and not r["alive"] and r[field]!=-3 else r[field] for r in v]
    if min(dates)>=0:
        return f"{stats.median(dates):,.1f}"
    if len(set(dates))==1:
        return {-4:"extinct",-3:"no baseline",-2:"absent",-1:"no dip"}[dates[0]]
    return f"{sum(x>=0 for x in dates)}/4 returned"

def render(d):
    lines = ["# S13 · Volcanic carbon, impact winter and marine losses","",
             "[Methods and CLI](../crises.md) · [Ocean](../crises-ocean.md) · [Food webs](../crises-cascades.md)","",
             "**The registered comparison failed.** The background lost all 256 lines before "
             "a fair comparison was possible. The synchronized sensitivity below retains every "
             "setting, including the failed one. It cannot replace the original tests.","",
             "## Synchronized organic supply","",
             "[All pairs](retention.csv) · [Mechanism contrasts](contrasts.csv) · [Ice energy budget](winter.csv)","",
             "Each row uses four seeds. Counts refer to one million years. The signed difference "
             "in survivor counts is divided by the original 256. Empty reference communities are unscorable. "
             "O₂ is initial mean concentration in mg/L. Retained material is a fraction of exported "
             "surplus. The remaining export sinks below the receiving layer.","",
             "| Event | Retained | O₂ | Control | Forced | Loss | Fine-grid shift |",
             "|---|---:|---:|---:|---:|---:|---:|"]
    changes = []
    for e in EVENTS:
        for share in SHARES:
            v,w = values(d,e,share),values(d,e,share,2)
            a,b = avg(v,"base_alive"),avg(v,"alive")
            f = loss(v)
            scorable = all(r["base_alive"]>0 for r in v+w)
            if scorable:
                changes.append(abs(loss(w)-f))
            q = f"{f:.4f} | {loss(w)-f:+.4f}" if scorable else "— | —"
            lines.append(f"| {e} | {share:.0%} | {avg(v,'initial_oxygen'):.2f} | {a:.2f} | {b:.2f} | {q} |")
    lines += ["",f"Of {len(changes)} comparisons with surviving controls, {sum(x>.05 for x in changes)} "
              f"exceeded the 0.05 refinement threshold. Maximum shift {max(changes):.5f}. Maximum relative "
              f"organic transfer residual {max(r['max_step_error'] for r in d['retention']):.2e}.","",
              "## External evidence used only for scoring","",
              "The [Toarcian estimate](https://doi.org/10.1038/s41467-024-53000-2) is about 26% of "
              "marine genera. The [PETM](https://doi.org/10.1146/annurev-earth-040610-133431) "
              "is a qualitative check for smaller broad losses, with substantial deep benthic exceptions. "
              "K–Pg had already been used. The combined case is synthetic.",""]
    g = observed()
    fossil = g[2,"basal"]/g[1,"basal"]-g[2,"predator"]/g[1,"predator"]
    lines += ["Quantified guilds in the [Cleveland Basin archive](https://doi.org/10.5281/zenodo.11400588) "
              "give this independent regional comparison. Geographic extent, sampling effort and "
              "taxonomy differ from the 256 synthetic lines.","",
              "| Guilds | Before | After | Early recovery | Late recovery |","|---|---:|---:|---:|---:|"]
    for k in ("basal","predator"):
        lines.append("| "+k+" | "+" | ".join(str(g[i,k]) for i in range(1,5))+" |")
    lines += ["",f"Observed predator loss minus basal loss is {fossil:+.4f}. "
              "The model comparison uses matched controls at 300 kyr. Each row below is post hoc.","",
              "| Retained | Toarcian within ±0.10 | Toarcian > PETM | Predator − basal loss | Same direction |",
              "|---|---|---|---:|---|"]
    for share in SHARES:
        a,b = values(d,"toarcian",share),values(d,"petm",share)
        valid = all(r["base_alive"]>0 for r in a+b)
        val = guild_test(a)
        rating = lambda ok: ("yes" if ok else "no") if valid else "—"
        sign = "—" if val is None else f"{val:+.4f}"
        same = "—" if not val else rating(val*fossil>0)
        lines.append(f"| {share:.0%} | {rating(abs(loss(a)-.26)<=.1)} | "
                     f"{rating(loss(a)>loss(b))} | {sign} | {same} |")
    lines += ["","The ranking fails across all surviving backgrounds. Agreement with the "
              "Toarcian range in individual rows is sensitive to organic retention.","",
              "## Trophic mechanisms and recovery","",
              "For the two prespecified diagnostic fractions, the ecological comparison holds direct "
              "stress fixed and supplies predators in the control without requiring surviving prey. "
              "Primary and secondary are forced-run counts. The no-cascade column reports survivors.","",
              "| Event | Retained | Control | Forced | Primary | Secondary | No cascade | Bottlenecks | Mass back | Marker back |",
              "|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for e in EVENTS:
        for share in (.1,.25):
            v = values(d,e,share)
            alt = values(d,e,share,variant="no_cascades")
            numbers = [avg(v,k) for k in ("base_alive","alive","primary","secondary")]
            numbers += [avg(alt,"alive")]+[avg(v,k) for k in ("bottlenecks","mass_recovered","marker_recovered")]
            lines.append(f"| {e} | {share:.0%} | "+" | ".join(f"{n:.2f}" for n in numbers)+" |")
    lines += ["","The last two columns count living bottlenecked lines meeting their respective "
              "individual recovery criteria. The next table instead compares total biomass and "
              "founder-weighted marker diversity with a concurrent positive control. Entries are "
              "median elapsed years to the first 90% return after the trough. Mixed cases report "
              "the number of returns, excluding extinct groups and missing controls. "
              "A first crossing need not persist.","",
              "| Event | Retained | Biomass | Founder marker | Basal | Middle | Top |",
              "|---|---:|---:|---:|---:|---:|---:|"]
    for e in EVENTS:
        for share in SHARES:
            v = values(d,e,share)
            results = [when(v,k) for k in ("mass","h","bottom","mid","top")]
            lines.append(f"| {e} | {share:.0%} | "+" | ".join(results)+" |")
    lines += ["","### Combined scenario · forcing removed one component at a time","",
              "These extra diagnostic controls retain the same 66 Ma background. The entries are "
              "mean survivor counts. They were added after the retention analysis.","",
              "| Retained | Background | Carbon only | Dust only | Both |","|---|---:|---:|---:|---:|"]
    for share in (.1,.25):
        x,y,z = [values(d,"combined",share,variant=k) for k in ("no_dust","no_carbon","full")]
        lines.append(f"| {share:.0%} | {avg(z,'base_alive'):.2f} | {avg(x,'alive'):.2f} | "
                     f"{avg(y,'alive'):.2f} | {avg(z,'alive'):.2f} |")
    lines += ["","## Impact winter · separate enthalpy test","",
              "| Steps/year | Minimum surface °C | Minimum water °C | Peak ice m | Max residual J/m² |",
              "|---|---:|---:|---:|---:|"]
    for n in (384,768):
        h = [r for r in d["winter"] if r["steps_per_year"]==n]
        lines.append(f"| {n} | {min(r['surface_c'] for r in h):.4f} | {min(r['water_c'] for r in h):.2f} | "
                     f"{max(r['ice_m'] for r in h):.6f} | {max(abs(r['residual_j_m2']) for r in h):.2e} |")
    lines += ["","The simplified radiative law is extrapolated far outside its calibration. "
              "Mixed water stays at freezing beneath the ice. This energy check does not change "
              "the biological trajectories.","","## Original lagged study · failed controls","",
              "[Forcing and ocean](lagged-profiles.csv) · [All original pairs](lagged-pairs.csv) · "
              "[Food-web checkpoints](lagged-paths.csv)","",
              "The 50 m receiver initially consumes the entire export using five-year ventilation. "
              "Oxygen reaches zero in every cell. Each subsequent step applies the preceding organic "
              "rate over a new duration, breaking exact transfer for changing light. Equal-time "
              "integration at 100% retention also fails. The zero contrasts cannot measure extinction, "
              "guild selectivity or recovery. Raw temperature below freezing is a radiative extrapolation.","",
              "| Event | Control | Forced | Peak CO₂ ppm | Min ΔT K | Max ΔT K | Min mean pH | Peak total sulfide mg S/L |",
              "|---|---:|---:|---:|---:|---:|---:|---:|"]
    for e in EVENTS:
        v = values(d,e)
        p = profile(d,e)
        temp = [r["forced_c"]-r["control_c"] for r in p]
        lines.append(f"| {e} | {avg(v,'base_alive'):.0f} | {avg(v,'alive'):.0f} | "
                     f"{max(r['co2_ppm'] for r in p):.1f} | {min(temp):.2f} | {max(temp):.2f} | "
                     f"{min(r['ph'] for r in p):.3f} | {max(r['sulfide_mg_s_l'] for r in p):.3f} |")
    lines += ["",f"For both impact cases transmission remains below 1% for "
              f"{1.5*math.log(12/-math.log(.01)):.3f} years and below 10% for "
              f"{1.5*math.log(12/-math.log(.1)):.3f} years. Those durations follow directly from the prescribed opacity."]
    return "\n".join(lines)+"\n"

def build(exes, mode):
    data = forcing()
    files = {}
    def run(exe):
        proc = subprocess.run([exe,flag],input=data,text=True,capture_output=True)
        check(proc.returncode==0,"native run failed")
        return proc.stdout
    for flag in (("--sync","--lagged") if mode=="both" else (mode,)):
        with ThreadPoolExecutor(max_workers=2) as pool:
            left,right = pool.map(run,exes)
        check(left==right,"SDK modes disagree")
        if flag=="--sync":
            files.update(split(left,["winter","retention"]))
            files["contrasts.csv"] = contrasts({"retention":list(rows(files["retention.csv"]))})
        else:
            tables = split(left,["profiles","pairs","paths"])
            files.update({"lagged-"+k:v for k,v in tables.items()})
    if mode=="both":
        archive = load(files)
        audit(archive)
        files["README.md"] = render(archive)
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binaries",type=Path,nargs=2)
    parser.add_argument("--out",type=Path,required=True)
    choice = parser.add_mutually_exclusive_group()
    for flag in ("--sync","--lagged"):
        choice.add_argument(flag,dest="mode",action="store_const",const=flag,default="both")
    args = parser.parse_args()
    if args.out.exists():
        parser.error("Choose a fresh output directory")
    try:
        files = build([path.resolve() for path in args.binaries],args.mode)
        args.out.mkdir(parents=True)
        for k,v in files.items():
            (args.out/k).write_bytes(v.encode("utf-8"))
    except (OSError,ValueError,subprocess.SubprocessError) as error:
        parser.error(str(error) if isinstance(error,ValueError) else "Cannot replay S13")
    print("Both numeric modes agree.")


if __name__=="__main__":
    main()
