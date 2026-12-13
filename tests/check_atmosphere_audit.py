"""Cross-check C1 and C3 without changing either reference experiment."""
import csv
import math
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1] / "research"


def read(name):
    with (ROOT / name).open() as f:
        return list(csv.DictReader(f))


def near(a, b, tol=1e-7):
    if not math.isclose(a, b, rel_tol=0, abs_tol=tol):
        raise ValueError((a, b))


def compare_area(build):
    ref = read("planetary-validation/scale.csv")
    if len(ref) != 2:
        raise ValueError("Missing planetary scale control")
    a,b = ref
    for key in ("area_m2", "CO2_mmol", "other_mmol"):
        near(10*float(a[key]), float(b[key]))
    for key in ("CO2_ppm", "pressure_Pa", "emission_K"):
        near(float(a[key]), float(b[key]))
    for key in ("T_K", "greenhouse_K"):
        near(float(b[key])-float(a[key]), 7.395)
    keys = ("area_m2", "CO2_mmol", "other_mmol")
    inputs = "".join(" ".join(row[k] for k in keys)+"\n" for row in ref)
    results = []
    for mode in (0, 1):
        output = subprocess.check_output([build/f"columnScale{mode}"], text=True, input=inputs)
        rows = [list(map(float, s.split())) for s in output.splitlines()]
        for cfg, (pressure, ppm, mass, *_) in zip(ref, rows, strict=True):
            near(pressure, float(cfg["pressure_Pa"]))
            near(ppm, float(cfg["CO2_ppm"]))
            near(mass, pressure*float(cfg["area_m2"])/10, 1e-9)
        near(rows[0][2]*10, rows[1][2], 1e-9)
        for i in (3, 4, 5):
            near(rows[0][i], rows[1][i], 1e-9)
        results.append(rows)
        print("mode", mode, "C1 temperature, SW and LW differences", [rows[1][i]-rows[0][i] for i in (3,4,5)])
    for a,b in zip(*results, strict=True):
        for x,y in zip(a,b, strict=True):
            near(x,y,1e-9)


def seasonal():
    ref = next(r for r in read("radiative-benchmark/ceres.csv")
               if r["edition"]=="4.1" and r["sky"]=="all")
    src = read("atmospheric-physics/results/seasonal.csv")
    for case, n in (("zones6",6), ("zones12",12), ("zones24",24), ("zones12_ice",12)):
        rows = [r for r in src if r["test"]==case]
        keys = {(int(r["month"]),int(r["zone"])) for r in rows}
        if len(rows)!=12*n or keys!={(m,z) for m in range(1,13) for z in range(n)}:
            raise ValueError("Bad coverage")
        near(sum(int(r["days"]) for r in rows), n*365)
        def mean(field):
            return math.fsum(float(r[field])*int(r["days"]) for r in rows)/(365*n)
        solar,sw,lw,net,cs,cl = map(mean, ("S_W_m2","R_W_m2","L_W_m2","N_W_m2","CREsw","CRElw"))
        near(solar, float(ref["SWdown"]))
        near(solar-sw-lw, net)
        near(mean("lateral_W_m2"),0)
        # Clear flux is inferred at fixed profile, not a separate clear-sky climatology.
        for band,up,cre in (("SW",sw,cs),("LW",lw,cl)):
            bias = up-float(ref[band+"up"])
            cloud = float(ref["CRE_"+band])-cre
            clear = up+cre-(float(ref[band+"up"])+float(ref["CRE_"+band]))
            near(bias, clear+cloud)
            print(case, band, "clear, cloud, total outgoing biases W/m2",
                  *(round(v,5) for v in (clear,cloud,bias)))
        print(case, "net W/m2", round(net,7))


if __name__ == "__main__":
    compare_area(Path(sys.argv[1]).resolve())
    seasonal()
