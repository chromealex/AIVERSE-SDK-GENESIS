"""Run S11 in both SDK modes and connect spatial PAR to the diversity experiment."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import hashlib
import io
import json
import math
from pathlib import Path
import statistics
import subprocess
import sys
import tempfile

from maps import surface

HERE=Path(__file__).resolve().parent
DIV=HERE.parent/"diversity"
sys.path.insert(0,str(DIV))
import review as bio

P=json.loads((HERE/"protocol.json").read_text())
D=json.loads((HERE/"dynamics-protocol.json").read_text())
CASES=P["cases"]
STEPS=P["steps_per_day"]
SECTIONS=("scan","map","series","ages","stars")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def split(raw):
    parts={}
    active=None
    for line in raw.splitlines(keepends=True):
        if line.startswith("["):
            key=line.strip()[1:-1]
            require(key in SECTIONS and key not in parts,"invalid section")
            parts[key]=active=[]
        else:
            require(active is not None,"missing header")
            active.append(line)
    require(tuple(parts)==SECTIONS,"missing section")
    return {k+".csv":"".join(v) for k,v in parts.items()}


def load(files,key):
    for r in csv.DictReader(io.StringIO(files[key+".csv"])):
        require(None not in r and None not in r.values(),"invalid row")
        v={}
        for k,x in r.items():
            if k in ("case","kind"):
                v[k]=x
            elif x or k!="gough_ratio":
                v[k]=float(x)
                require(math.isfinite(v[k]),"non-finite sample")
        yield v


def inspect(files,custom=False):
    scan={}
    for r in load(files,"scan"):
        key=r["case"],r["steps_per_day"]
        require(key not in scan and r["mean_pulse_j"]>=0 and r["total_heat_j"]>=0 and
                0<=r["target_heat_j"]<=r["total_heat_j"] and
                0<r["min_weak_r"]<r["min_magnetopause_r"],"atmospheric or tide budget")
        scan[key]=r
    if not custom:
        require(list(scan)==[(k,n) for k in CASES for n in STEPS],"scenario ordering")
    else:
        require(len(scan)==1 and next(iter(scan))[0]=="custom","custom run absent")
    maps={}
    for r in load(files,"map"):
        name,n=r["case"],r["steps_per_day"]
        cells=maps.setdefault((name,n,r["kind"]),[])
        require((name,n) in scan and r["cell"]==len(cells),"grid ordering")
        require(r["flux_w_m2"]>=r["uv_w_m2"]>=r["flare_uv_w_m2"]>=0 and
                r["eclipse_w_m2"]>=0 and r["par_m2_s"]>=0 and 0<=r["day_fraction"]<=1,
                "invalid irradiance")
        cells.append(r)
    require(all(len(cells)==256 for cells in maps.values()),"incomplete map")
    for (name,n),r in scan.items():
        cells=maps[name,n,"mean"]
        for k in ("flux_w_m2","uv_w_m2","par_m2_s","flare_w_m2","eclipse_w_m2"):
            require(math.isclose(statistics.fmean(cell[k] for cell in cells),r[k],
                                 rel_tol=1e-10,abs_tol=1e-10),"map aggregation")
        if custom or n==192:
            first=maps[name,n,"first"]
            require(max(cell["day_fraction"] for cell in first)<=1,"daylight")
            if r["eclipse_day"]:
                shadow=maps[name,n,"shadow"]
                require(max(c["eclipse_w_m2"] for c in shadow)>0,"missing shadow")
    last={}
    for r in load(files,"series"):
        name=r["case"]
        require(r["day"]>last.get(name,0) and r["ram_npa"]>=r["quiet_npa"]>0,
                "invalid time or pressure")
        require(math.isclose(r["weak_r"]/r["magnetopause_r"],.1**(1/3),rel_tol=1e-12),
                "dipole sensitivity")
        last[name]=r["day"]
    for (name,n),r in scan.items():
        require(last[name]==r["days"],"series truncated")
    for r in load(files,"stars"):
        require(r["distance_au"]>0 and 0<=r["visibility"]<=1 and r["wind_npa"]>0,
                "invalid stellar geometry")
    previous={}
    for r in load(files,"ages"):
        key=r["case"],r["star"]
        require(previous.get(key,0)<=r["ratio"] and r["age_gyr"]<=r["main_sequence_gyr"],
                "invalid main sequence")
        previous[key]=r["ratio"]
        if r["age_gyr"]==4.57:
            require(r["ratio"]==1,"reference luminosity")
    return scan,maps


def convergence(scan,maps):
    for name in CASES:
        a,b=[scan[name,n] for n in STEPS]
        def norm(keys):
            return math.sqrt(sum((a[k]-b[k])**2 for k in keys))
        par=max(abs(c["par_m2_s"]-d["par_m2_s"]) for c,d in
                zip(maps[name,96,"mean"],maps[name,192,"mean"]))/b["par_m2_s"]
        relative=abs(a["flux_w_m2"]/b["flux_w_m2"]-1)
        xyz,spin=norm(("x","y","z")),norm(("wx","wy","wz"))
        heat=abs(a["total_heat_j"]/b["total_heat_j"]-1)
        energy=max(a["energy_error"],b["energy_error"])
        angular=max(a["momentum_error"],b["momentum_error"])
        pulse=max(abs(v["mean_pulse_j"]/1e26-1) for v in (a,b))
        agreement=all((par<=.02,relative<=.005,xyz<=.001,spin<=1e-5,
                       heat<=.01,energy<=1e-5,angular<=1e-8,pulse<=.005))
        yield name,xyz,spin,heat,energy,angular,relative,par,pulse,agreement


def render(files,scan,maps):
    reference=HERE.parents[2]/"docs"/"multiple"/"scan.csv"
    raw=reference.read_text(encoding="utf-8")
    require(hashlib.sha256(raw.encode()).hexdigest()==
            "6a8bbe81c4ea8b5531d000df917269f9c971676319f9669fd6ecb9bbf8ecf013","S10b archive")
    previous={v["case"]:float(v["mean_flux"])/4 for v in csv.DictReader(io.StringIO(raw))
              if v["steps"]=="192"}
    lines=["# S11 · From stellar forcing to local light","",
           "[Methods and CLI](../systems.md) · [Grid cells](map.csv) · [Time series](series.csv) · "
           "[Stars](stars.csv) · [Ages](ages.csv) · [Diagnostics](scan.csv)","",
           "![Annual illumination, UV, PAR and peak shadow for all three cases](surface.svg)","",
           "## Spatial and tidal forcing","",
           "Top-of-atmosphere means in W/m². S10b averages ten years with a massless target. "
           "S11 integrates a massive rotating target for one year. Its F/4 reference uses quiet "
           "stars seen from the center, with eclipses. Tidal power is target heat divided by duration.","",
           "| System | S10b F/4 | Quiet F/4 | Surface | UV | Eclipse loss | Tidal TW |",
           "|---|---:|---:|---:|---:|---:|---:|"]
    for name,old in zip(CASES,("solar","P_Kepler16",None)):
        b=scan[name,192]
        prev=f"{previous[old]:.3f}" if old else "—"
        lines.append(f"| {name} | {prev} | {b['reference_f4']:.3f} | {b['flux_w_m2']:.3f} | "
                     f"{b['uv_w_m2']:.3f} | {b['eclipse_w_m2']:.4f} | "
                     f"{b['target_heat_j']/(86400*b['days']*1e12):.3f} |")
    lines+=["","## Separate weather probes","",
            "The wind pulse is delayed. Neither its presence nor the assumed dipole follows "
            "from a particular flare observation. Standoff distances use target radii.","",
            "| System | Annual extra UV, J/m² | Peak ram pressure, nPa | 31 µT minimum | 3.1 µT minimum |",
            "|---|---:|---:|---:|"]
    for name in CASES:
        b=scan[name,192]
        lines.append(f"| {name} | {b['flare_uv_w_m2']*86400*b['days']:.3f} | {b['max_pressure_npa']:.3f} | "
                     f"{b['min_magnetopause_r']:.3f} | {b['min_weak_r']:.3f} |")
    lines+=["","## 96 versus 192 steps per day","",
            "Δposition in AU, Δspin in radians per day. All other differences are fractions. "
            "PAR uses the largest cell difference divided by the finer map mean. "
            "Energy includes dissipated heat. The last error checks emitted flare energy.","",
            "| System | Δposition | Δspin | Δheat | Energy drift | Angular drift | Δflux | ΔPAR | Flare | Within |",
            "|---|---:|---:|---:|---:|---:|---:|---:|---:|---|"]
    for name,*values,ok in convergence(scan,maps):
        lines.append("| "+name+" | "+" | ".join(f"{v:.3g}" for v in values)+f" | {ok} |")
    models=json.loads(files["observations.json"])["partitions"]["test"]["models"]
    errors=[models[m]["trialRmse"] for m in ("s11","s10","median")]
    lines+=["",bio.review(files),
            f"Secondary trial RMSE was {errors[0]:.3f} versus {errors[1]:.3f} for S10 and "
            f"{errors[2]:.3f} for the median. The report-mean criterion remains primary.", "","[Production holdout](observations.csv) · [Model scores](observations.json) · "
            "[Residuals](diagnostics.csv) · [Solar](solar.csv) · [Kepler-16](kepler16.csv) · "
            "[Moon and giant](multi.csv)",""]
    return "\n".join(lines)


def pair(binaries,mode,raw=""):
    def run(binary):
        return subprocess.check_output([binary,mode],input=raw,text=True,stderr=subprocess.PIPE)
    with ThreadPoolExecutor(max_workers=2) as pool:
        a,b=pool.map(run,binaries)
    require(a==b,"numeric modes disagree")
    return a


def reproduce(exes,custom=None):
    raw=pair(exes[:2],"--custom" if custom is not None else "--scan",custom or "")
    files=split(raw)
    scan,maps=inspect(files,custom is not None)
    with tempfile.TemporaryDirectory(dir=exes[0].resolve().parent) as work:
        subprocess.run([sys.executable,"-B",DIV/"observations.py","--out",work],
                       check=True,capture_output=True)
        for k in ("observations.json","observations.csv","diagnostics.csv"):
            files[k]=(Path(work)/k).read_text(encoding="utf-8")
    settings=json.loads(files["observations.json"])
    for name in CASES if custom is None else ["custom"]:
        n=192 if custom is None else next(iter(scan))[1]
        par=[str(row["par_m2_s"]) for row in maps[name,n,"mean"]]
        forcing=f"{settings['capacityScale']} {settings['slopeScale']}\n"+" ".join(par)+"\n"
        files[name+".csv"]=pair(exes[2:],"--scan",forcing)
    if custom is None:
        files["README.md"]=render(files,scan,maps)
        files["surface.svg"]=surface(maps)
    else:
        bio.endpoints(files["custom.csv"],("ordovician","devonian","permian","triassic","kpg"))
    return files


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binaries",type=Path,nargs=4,help="systems0 systems1 diversity0 diversity1")
    parser.add_argument("--system",type=Path,help="custom dynamics input replacing the three presets")
    parser.add_argument("--out",type=Path,required=True)
    args=parser.parse_args()
    if args.out.exists():
        parser.error("Choose a new report directory")
    try:
        custom=args.system.read_text(encoding="utf-8") if args.system else None
        files=reproduce([p.resolve() for p in args.binaries],custom)
        args.out.mkdir(parents=True)
        for name,value in files.items():
            (args.out/name).write_bytes(value.encode("utf-8"))
    except (OSError,ValueError,subprocess.SubprocessError):
        parser.error("Systems replay failed or cannot write a new report")
    print("Both numeric modes agree.")


if __name__=="__main__":
    main()
