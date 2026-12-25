"""Reproduce the two-mode regional and independent observation study."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import hashlib
import importlib.util
import io
import json
import math
from pathlib import Path
import statistics
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
P = json.loads((HERE / "protocol.json").read_text())
A = json.loads((HERE / "addendum.json").read_text())
G = json.loads((HERE / "geology-protocol.json").read_text())
CASES = P["grid"]["cases"] + A["extra_backgrounds"]
EVENTS = [e[0] for e in G["forcing"]]
TARGETS = dict(zip(EVENTS,G["targets"]["marineGenera"]))
STEPS = (4,8,16,32)
STOCKS = "algae detritus reducers small large".split()
ERRORS = "error_c error_n error_p error_o".split()
HEADER = ("event case steps cell temp_delta_k oxygen_target light algae detritus reducers "
          "small large min_o2 oxygen gross respired feedback_k moved returns clipped "
          "error_c error_n error_p error_o").split()


def require(ok, message):
    if not ok:
        raise ValueError(message)


def table(header, rows):
    out = io.StringIO()
    write = csv.writer(out, lineterminator="\n").writerow
    write(header)
    for row in rows:
        write(row)
    return out.getvalue()


def source(scale):
    spec = importlib.util.spec_from_file_location("s9", HERE.parent / "feedback" / "report.py")
    s9 = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(s9)
    require(s9.P["sha256_lf"] == P["sources"]["s8_sha256_lf"], "S8 provenance")
    return s9.encode(s9.inputs()).splitlines()[0]+"\n"+str(scale)+"\n"


def group(raw, extra):
    reader = csv.reader(io.StringIO(raw))
    require(next(reader,[]) == HEADER, "regional schema")
    for event in EVENTS:
        for case in CASES:
            for n in STEPS[2:] if extra else STEPS[:2]:
                cells = []
                for i in range(256):
                    row = next(reader,[])
                    require(len(row)==len(HEADER) and row[:4]==[event,case,str(n),str(i)],
                            "missing or reordered region")
                    v = dict(zip(HEADER[4:],map(float,row[4:])))
                    require(all(math.isfinite(x) for x in v.values()), "invalid region")
                    require(all(v[k]>=0 for k in HEADER[5:16]+HEADER[17:20]),"negative pool")
                    require(max(abs(v[k]) for k in ERRORS)<1e-6 and v["min_o2"]<=v["oxygen"],
                            "budget or minimum")
                    if cells:
                        require(all(v[k]==cells[0][k] for k in ERRORS+["moved","returns","feedback_k"]),
                                "shared ledger")
                    cells.append(v)
                yield (event,case,n), cells
    require(next(reader,None) is None,"trailing records")


def aggregate(cells):
    means = {k:statistics.fmean(r[k] for r in cells)
             for k in STOCKS+["oxygen","gross","respired","light","oxygen_target"]}
    lost = [sum(r[k]==0 for r in cells) for k in ("small","large")]
    first = cells[0]
    return dict(means, lost_small=lost[0], lost_large=lost[1],
                local=sum(lost)/512, worldwide=lost.count(256)/2,
                biomass=means["small"]+means["large"], clipped=sum(r["clipped"] for r in cells),
                min_o2=min(r["min_o2"] for r in cells),
                **{k:first[k] for k in ERRORS+["moved","returns","feedback_k"]})


def score(rows, event, case, n):
    base = "background" + ("_"+case if case in ("no_migration","no_scaling") else "")
    a, b = rows[event,case,n], rows[event,base,n]
    return (a["worldwide"]-b["worldwide"], a["local"]-b["local"],
            1-a["biomass"]/b["biomass"] if b["biomass"] else None)


def rank(values):
    return [1+sum(y<x for y in values)+(values.count(x)-1)/2 for x in values]


def spearman(x,y):
    def centered(v):
        return [r-(len(v)+1)/2 for r in rank(v)]
    a,b = centered(x),centered(y)
    norm = math.sqrt(sum(u*u for u in a)*sum(u*u for u in b))
    return sum(u*v for u,v in zip(a,b))/norm if norm else None


def differences(rows):
    for (event,case,lo), a in rows.items():
        hi = 2*lo
        if (event,case,hi) not in rows:
            continue
        b = rows[event,case,hi]
        same = all((a[k]==256)==(b[k]==256) for k in ("lost_small","lost_large"))
        shift = abs(a["local"]-b["local"])
        stock = max(abs(a[k]-b[k]) for k in STOCKS)
        yield event,case,lo,hi,stock,shift,int(same),int(same and shift<=.02 and stock<=.02)


def diagnose(rows, held):
    # Compare one exclusion at a time without refitting on any held-out groups.
    results = []
    def add(domain, key, target, predictions):
        base = predictions["full"]
        gain = {k:abs(target-base)-abs(target-v) for k,v in predictions.items() if k!="full"}
        for k,d in gain.items():
            results.append([domain,key,k,target,base,target-base,predictions[k],d,
                            int(d>0 and d==max(gain.values()))])
    for r in held:
        add("production",r["reportName"],float(r["truth"]),
            {k:float(r[k]) for k in ("full","median","no_scaling","no_light")})
    for event in EVENTS:
        for n in STEPS:
            for i,channel in enumerate(["global","local_proxy"]):
                add(channel+"_"+str(n),event,TARGETS[event],
                    {case:score(rows,event,case,n)[i] for case in CASES[1:7]})
    return results


def render(rows, modern, diagnostics, checks):
    text = ["# S10 · 256 linked regions", "",
            "[Methods](../regions.md) · [Observations](observations.csv) · [Forecast scores](observations.json) · "
            "[Geological series](history.csv) · [Regional summaries](summary.csv) · [Map data](cells.csv) · "
            "[Paired residuals](residuals.csv) · [Step checks](steps.csv)", "",
            "## Modern production on nine held-out reports", "",
            "Each report has equal weight. Errors and interval widths are in mg C per mg chlorophyll a per hour. "
            "Lower CRPS indicates a better distributional forecast.", "",
            "| Forecast | MAE | RMSE | 90% interval coverage | Mean width | CRPS |",
            "|---|---:|---:|---:|---:|---:|"]
    for k,m in modern["models"].items():
        text.append(f"| {k} | {m['mae']:.4f} | {m['rmse']:.4f} | {m['coverage']:.1%} | "
                    f"{m['width']:.4f} | {m['crps']:.4f} |")
    text += ["", "## Marine loss contrasts at 32 steps per day", "",
             "Observed losses refer to fossil marine genera. Each modeled global fraction has only three "
             "possible raw values, 0, 0.5 or 1. Local occupancy and proportional grazer carbon changes "
             "are separate stress diagnostics. Negative losses indicate improvement relative to background.", "",
             "| Event | Fossil | Global excess | Residual | Empty / 512 background | Empty / 512 event | Local excess | Biomass loss |",
             "|---|---:|---:|---:|---:|---:|---:|---:|"]
    for e in EVENTS:
        x,y,z = score(rows,e,"full",32)
        a,b = (int(512*rows[e,k,32]["local"]) for k in ("background","full"))
        biomass = f"{z:.1%}" if z is not None else "undefined"
        text.append(f"| {e} | {TARGETS[e]:.0%} | {x:.1%} | {TARGETS[e]-x:+.1%} | {a} | {b} | {y:+.1%} | {biomass} |")
    text += ["","| Excess loss | MAE against fossil fractions | Spearman ρ |",
             "|---|---:|---:|"]
    for i,k in enumerate(("Two founders","Local proxy only")):
        x=[score(rows,e,"full",32)[i] for e in EVENTS]
        y=list(TARGETS.values())
        rho=spearman(x,y)
        rank_score="undefined (tied)" if rho is None else f"{rho:.3f}"
        text.append(f"| {k} | {statistics.fmean(abs(a-b) for a,b in zip(x,y)):.3f} | {rank_score} |")
    text += ["","## Paired diagnostic checks","",
             "Positive gains reduce the absolute residual. Counts include every improvement, "
             "including ties for the largest reduction. Event counts require improvement at both "
             "4 and 8 steps. The comparisons are descriptive and do not identify causes.", "",
             "| Target | Alternative | Improvements | Mean gain at original resolution |", "|---|---|---:|---:|"]
    lookup = {(r[0],r[1],r[2]):r[7] for r in diagnostics}
    for domain in ("production","global_8","local_proxy_8"):
        for alt in sorted({k for d,_,k in lookup if d==domain}):
            values = [v for (d,e,k),v in lookup.items() if d==domain and k==alt]
            count = sum(v>0 and (domain=="production" or lookup[domain[:-1]+"4",e,k]>0)
                        for (d,e,k),v in lookup.items() if d==domain and k==alt)
            text.append(f"| {domain} | {alt} | {count}/{len(values)} | {statistics.fmean(values):+.5f} |")
    text += ["", "## Numerical sensitivity", "",
             "| Daily steps | Misses / 45 | Max mean stock shift, g C/m² | Max occupancy shift |",
             "|---|---:|---:|---:|"]
    for lo in STEPS[:-1]:
        subset=[k for k in checks if k[2]==lo]
        text.append(f"| {lo} → {2*lo} | {sum(1-r[-1] for r in subset)} | "
                    f"{max(r[4] for r in subset):.6g} | {max(r[5] for r in subset):.6g} |")
    peak=max(abs(r[k]) for r in rows.values() for k in ERRORS)
    text += ["",f"Maximum network mean budget residual {peak:.3g} g/m². "
             "Both numeric modes produced identical regional output locally.", ""]
    return "\n".join(text)


def assemble(files):
    modern = json.loads(files["observations.json"])
    held = [r for r in csv.DictReader(io.StringIO(files["observations.csv"])) if r["split"]=="test"]
    require(len(held)==9, "test group split")
    rows, maps = {}, []
    for extra in (False,True):
        for key,cells in group(files.pop("fine" if extra else "base"),extra):
            rows[key]=aggregate(cells)
            if key[2]==32 and key[1] in ("full","background"):
                maps.extend([*key,i,*cell.values()] for i,cell in enumerate(cells))
    checks = list(differences(rows))
    results = diagnose(rows, held)
    files["summary.csv"] = table(["event","case","steps",*next(iter(rows.values()))],
                                  ([*k,*v.values()] for k,v in rows.items()))
    files["cells.csv"] = table(HEADER,maps)
    files["steps.csv"] = table("event case coarse fine max_stock_change local_shift same_founders within".split(),checks)
    files["residuals.csv"] = table("domain id alternative target prediction residual alternative_prediction gain best_improvement".split(),results)
    files["README.md"] = render(rows,modern,results,checks)
    return files


def reproduce(a,b,quick=False):
    with tempfile.TemporaryDirectory(dir=Path(a).resolve().parent) as work:
        subprocess.run([sys.executable,"-B",HERE/"observations.py","--out",work],
                       check=True,capture_output=True)
        files = {k:(Path(work)/k).read_text(encoding="utf-8")
                 for k in ("observations.json","observations.csv")}
    data = source(json.loads(files["observations.json"])["capacityScale"])
    for mode,key in (("--history","history.csv"),("--scan","base"),("--refine","fine")):
        if quick and key=="fine":
            return files
        def run(binary):
            return subprocess.check_output([binary,mode],input=data,text=True,stderr=subprocess.PIPE)
        with ThreadPoolExecutor(max_workers=2) as pool:
            result,other = pool.map(run,(a,b))
        require(result==other, "numeric modes differ")
        files[key]=result
    return assemble(files)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode0",type=Path)
    parser.add_argument("mode1",type=Path)
    parser.add_argument("--out",type=Path,required=True)
    args=parser.parse_args()
    if args.out.exists():
        parser.error("Choose a new report directory")
    try:
        files=reproduce(args.mode0.resolve(),args.mode1.resolve())
        args.out.mkdir(parents=True)
        for k,v in files.items():
            (args.out/k).write_bytes(v.encode("utf-8"))
    except (OSError,ValueError,subprocess.SubprocessError):
        parser.error("Regional replay failed or cannot write a new report")
    print("Both numeric modes agree.")


if __name__=="__main__":
    main()
