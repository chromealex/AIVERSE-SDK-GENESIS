"""A stock/flow null model. Fit forests first. Score disjoint aggregates offline."""
import argparse
import csv
from dataclasses import dataclass
from io import StringIO
from math import isfinite, sqrt
from pathlib import Path
from statistics import mean

HERE = Path(__file__).resolve().parent
TRAIN = {"tropical_forest", "temperate_forest", "boreal_forest"}
TEST = {"other_nonforest_noncrop", "cropland", "marine_producers", "open_ocean_phytoplankton"}


@dataclass(frozen=True)
class Aggregate:
    name: str
    area: float | None
    stock: float
    npp: float | None


def read(name, expected):
    with (HERE / name).open(encoding="utf-8", newline="") as stream:
        rows = [Aggregate(r["domain"], float(r["area_Mha"]) if r["area_Mha"] else None,
                          float(r["stock_PgC"]), float(r["npp_PgC_yr"]) if r["npp_PgC_yr"] else None)
                for r in csv.DictReader(stream)]
    if {r.name for r in rows} != expected or len(rows) != len(expected):
        raise ValueError("Unexpected or duplicate ecosystem")
    for r in rows:
        if ((r.area is None) != (r.name in {"marine_producers", "open_ocean_phytoplankton"}) or
                (r.npp is None) != (r.name == "open_ocean_phytoplankton") or
                any(not isfinite(x) or x <= 0 for x in (r.stock, r.area, r.npp) if x is not None)):
            raise ValueError(r.name)
    return rows


@dataclass(frozen=True)
class Fit:
    years: float
    stock_per_mha: float
    npp_per_mha: float


def fit(rows):
    if any(r.name not in TRAIN for r in rows):
        raise ValueError("Control in calibration")
    area = sum(r.area for r in rows)
    stock = sum(r.stock for r in rows)
    npp = sum(r.npp for r in rows)
    return Fit(stock/npp, stock/area, npp/area)


def predict(model, target, predictor):
    # The target observation is deliberately absent from the model interface.
    if target == "stock":
        return predictor * model.years
    if target == "npp":
        return predictor / model.years
    raise ValueError(target)


def evaluate(train, control):
    full = fit(train)
    reduced = [fit([r for r in train if r.name != omitted]) for omitted in sorted(TRAIN)]
    rows = []
    for r in control:
        if r.npp is None:  # reference only, different spatial mask
            continue
        marine = r.area is None
        scope = "transfer" if marine else "land"
        for target, x, y in (("stock",r.npp,r.stock), ("npp",r.stock,r.npp)):
            for kind in (("ratio",) if marine else ("ratio","area")):
                def apply(m):
                    if kind == "ratio":
                        return predict(m,target,x)
                    return r.area * (m.stock_per_mha if target == "stock" else m.npp_per_mha)
                p = apply(full)
                variants = [apply(m) for m in reduced]
                rows.append((r.name,scope,target,kind,y,p,p-y,p/y,min(variants),max(variants)))
    return rows


def metrics(rows):
    for target in ("stock","npp"):
        for kind in ("ratio","area"):
            errors = [r[6] for r in rows if r[1:4] == ("land",target,kind)]
            yield target, kind, len(errors), mean(errors), mean(map(abs,errors)), sqrt(mean(x*x for x in errors))


def table(name, header, rows, write):
    buf = StringIO()
    out = csv.writer(buf, lineterminator="\n")
    out.writerow(header.split(","))
    for row in rows:
        out.writerow([f"{v:.8f}" if isinstance(v,float) else v for v in row])
    content = buf.getvalue().encode()
    file = HERE / name
    if write:
        file.write_bytes(content)
    if content != file.read_bytes():
        raise ValueError("Regenerated data differ in " + name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    write = parser.parse_args().write
    train = read("calibration.csv", TRAIN)
    rows = evaluate(train, read("control.csv", TEST))
    table("predictions.csv", "domain,scope,target,model,reference,prediction,error,factor,omit_min,omit_max",
          rows, write)
    table("errors.csv", "target,model,n,bias,mae,rmse", metrics(rows), write)
    print(f"Forest B/NPP = {fit(train).years:.6f} yr. Verified {len(rows)} predictions.")
