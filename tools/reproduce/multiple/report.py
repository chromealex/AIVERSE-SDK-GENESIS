"""Audit per-star spectra, eclipse histories and thermal storage."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import io
import itertools
import json
import math
from pathlib import Path
import subprocess

HERE=Path(__file__).resolve().parent
P=json.loads((HERE/"protocol.json").read_text())
FIELDS=("case steps stars days critical_au min_r max_r end_r energy_error momentum_error "
        "mean_flux min_flux max_flux star1 star2 star3 eclipsed episodes hz mean_par "
        "mean_gross gross_at_mean instant_min instant_max fixed_k low1 high1 mean1 end1 "
        "residual1 low2 high2 mean2 end2 residual2").split()
SERIES=("case day x_au y_au z_au r_au star distance_au visible flux_w_m2 uv_w_m2 "
        "par_m2_s inner outer instant_k mean_flux_k shallow_k deep_k gross_c_day").split()


def require(ok, message):
    if not ok:
        raise ValueError(message)


def parse(text):
    reader=csv.reader(io.StringIO(text))
    require(next(reader,[])==FIELDS,"summary schema")
    rows={}
    for i,name in enumerate(P["cases"]):
        for n in P["steps_per_day"]:
            values=next(reader,[])
            require(len(values)==len(FIELDS) and values[0]==name,"wrong orbit")
            r={k:float(v) for k,v in zip(FIELDS[1:],values[1:]) if k!="critical_au" or v}
            require(len(r)==len(FIELDS)-1-int(i in (0,3)) and
                    all(math.isfinite(x) and x>=0 for x in r.values()),"invalid summary")
            require((r["steps"],r["days"],r["stars"])==(n,P["days"],(1,2,2,3)[i]),"grid")
            require(r["hz"]<=1 and r["eclipsed"]<=1 and r["min_flux"]<=r["mean_flux"]<=r["max_flux"],
                    "irradiance range")
            require(math.isclose(sum(r[k] for k in ("star1","star2","star3")),r["mean_flux"],
                                 rel_tol=1e-12),"per-star sum")
            require(r["mean_gross"]<=r["gross_at_mean"]+1e-12,"saturating response")
            for k in ("1","2"):
                require(r["low"+k]<=r["fixed_k"]<=r["high"+k] and
                        r["low"+k]-1e-9<=r["mean"+k]<=r["high"+k]+1e-9,"thermal range")
            require(math.isclose(.61*5.670374419e-8*r["fixed_k"]**4,.7*r["mean_flux"]/4,
                                 rel_tol=1e-12),"radiative equilibrium")
            rows[name,n]=r
    require(next(reader,None) is None,"trailing orbit")
    return rows


def series(text,custom=False):
    reader=csv.DictReader(io.StringIO(text))
    require(reader.fieldnames==SERIES,"sample schema")
    last={}
    for (name,t),group in itertools.groupby(reader,key=lambda r:(r["case"],float(r["day"]))):
        rows=list(group)
        expected=2 if custom else (1,2,2,3)[P["cases"].index(name)]
        require([int(r["star"]) for r in rows]==[*range(1,expected+1),0],"missing beam or total")
        require(t>last.get(name,-1) and (name in last or t==0),"sample order")
        last[name]=t
        for r in rows:
            require(None not in r and all(math.isfinite(float(v)) for k,v in r.items() if k!="case" and v),
                    "nonfinite sample")
        for r in rows[:-1]:
            require(0<=float(r["visible"])<=1 and float(r["distance_au"])>0,"eclipse geometry")
        for k in ("flux_w_m2","uv_w_m2","par_m2_s","inner","outer"):
            require(math.isclose(sum(float(r[k]) for r in rows[:-1]),float(rows[-1][k]),
                                 rel_tol=1e-12),"time series sum")
        require(all(float(rows[-1][k])>0 for k in SERIES[-5:]),"missing thermal state")
    require(last==({"custom":10} if custom else {k:P["days"] for k in P["cases"]}),"series length")


def checks(rows):
    limits=P["checks"]
    for name in P["cases"]:
        a,b=[rows[name,n] for n in P["steps_per_day"]]
        values=[max(a["energy_error"],b["energy_error"]),max(a["momentum_error"],b["momentum_error"]),
                abs(a["end_r"]-b["end_r"]),abs(a["mean_flux"]/b["mean_flux"]-1),
                max(abs(a[k]-b[k]) for k in ("low1","high1","low2","high2")),
                max(r[k] for k in ("residual1","residual2") for r in (a,b)),abs(a["hz"]-b["hz"])]
        keys=("fractional_energy","fractional_angular_momentum","end_radius_diff_au",
              "relative_mean_flux_difference","temperature_extremum_difference_k",
              "integrated_heat_relative_residual","hz_fraction_absolute_difference")
        yield name,values,all(v<=limits[k] for k,v in zip(keys,values))


def render(rows):
    lines=["# S10b · Four stellar configurations over ten Julian years","",
           "[Methods and custom systems](../multiple.md) · [Both time steps](scan.csv) · "
           "[Per-star samples](series.csv) · [Custom example](custom.csv)","",
           "Fine grid at 192 steps per day. Stellar columns are mean visible bolometric fluxes "
           "in W/m² normal to each source. A missing star contributes zero. "
           "The weighted radiation test is only one possible climate screen.","",
           "| System | Star 1 | Star 2 | Star 3 | Sum | Eclipse episodes | In radiation band |",
           "|---|---:|---:|---:|---:|---:|---:|"]
    for name in P["cases"]:
        r=rows[name,192]
        lines.append(f"| {name} | {r['star1']:.4f} | {r['star2']:.4f} | {r['star3']:.4f} | "
                     f"{r['mean_flux']:.4f} | {r['episodes']:.0f} | {r['hz']:.3%} |")
    lines+=["","## Thermal and production comparisons","",
            "Temperatures in K. The two capacities are in J m⁻² K⁻¹. Production is potential gross "
            "carbon fixation in g C m⁻² per local day using unfiltered PAR divided by four.","",
            "| System | Instantaneous equilibrium | Mean flux control | C = 10⁷ | C = 2×10⁸ | Mean production | At mean PAR |",
            "|---|---:|---:|---:|---:|---:|---:|"]
    for name in P["cases"]:
        r=rows[name,192]
        lines.append(f"| {name} | {r['instant_min']:.3f}–{r['instant_max']:.3f} | "
                     f"{r['fixed_k']:.3f} | {r['low1']:.3f}–{r['high1']:.3f} | "
                     f"{r['low2']:.3f}–{r['high2']:.3f} | {r['mean_gross']:.7f} | {r['gross_at_mean']:.7f} |")
    lines+=["","## 96 versus 192 steps per day","",
            "Energy and angular momentum are maximum relative drifts for massive stars. "
            "For a single star both internal invariants vanish and zeros are placeholders. "
            "Δr is the final radial difference in AU. Heat measures relative energy imbalance.","",
            "| System | Energy | Momentum | Δr | ΔF/F | Max ΔK | Heat | Band fraction shift | Within limits |",
            "|---|---:|---:|---:|---:|---:|---:|---:|---|"]
    for name,values,ok in checks(rows):
        lines.append("| "+name+" | "+" | ".join(f"{v:.3g}" for v in values)+f" | {ok} |")
    return "\n".join(lines)+"\n"


def reproduce(a,b):
    files={}
    for name in ("scan","series","custom"):
        def run(exe):
            data=(HERE/"binary.txt").read_text() if name=="custom" else ""
            return subprocess.check_output([exe,"--"+name],input=data,text=True,stderr=subprocess.PIPE)
        with ThreadPoolExecutor(max_workers=2) as pool:
            result,other=pool.map(run,(a,b))
        require(result==other,"numeric modes differ")
        files[name+".csv"]=result
    rows=parse(files["scan.csv"])
    series(files["series.csv"])
    series(files["custom.csv"],True)
    files["README.md"]=render(rows)
    return files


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
        parser.error("Stellar replay failed or cannot write a new report")
    print("Both numeric modes agree.")


if __name__=="__main__":
    main()
