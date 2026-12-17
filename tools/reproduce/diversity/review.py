"""Cross-check S11 diversity rows and compare with the original S10 residuals."""
from collections import defaultdict
import csv
from io import StringIO
import json
import math
from pathlib import Path
from statistics import mean

HERE = Path(__file__).resolve().parent
VARIANTS = ("full", "fixed", "common", "no_thermal", "no_oxygen", "no_darkness",
            "low_floor", "high_floor")


def check(ok, why):
    if not ok:
        raise ValueError(why)


def observed(files):
    info = json.loads(files["observations.json"])
    stats = info["partitions"]["test"]
    models = stats["models"]
    points = {}
    diagnostics = set()
    for r in csv.DictReader(StringIO(files["observations.csv"])):
        key = r["partition"], r["reportName"]
        check(key not in points, "duplicate report")
        points[key] = r
    for r in csv.DictReader(StringIO(files["diagnostics.csv"])):
        key = r["partition"], r["reportName"]
        model = r["model"]
        point = points[key]
        check(model in models and (key, model) not in diagnostics and
              abs(float(point["truth"])-float(point[model])-float(r["residual"])) < 1e-10,
              "observation residual")
        diagnostics.add((key, model))
    check(len(points) == 21 and len(diagnostics) == 21*len(models), "missing observations")
    test = [point for (part, _), point in points.items() if part == "test"]
    check(len(test) == stats["reports"] == 10 and sum(int(p["rows"]) for p in test) == stats["rows"],
          "wrong held-out sample")
    for model, result in models.items():
        mae = mean(abs(float(p["truth"])-float(p[model])) for p in test)
        check(abs(mae-result["mae"]) < 1e-10, "report MAE")
    s11, s10, baseline = (models[m]["mae"] for m in ("s11", "s10", "median"))
    verdict = "passed" if s11 < min(s10, baseline) else "missed"
    return (f"Across {stats['rows']:,} fresh trials in ten reports sharing "
            f"{len(stats['clusters'])} spatial groups, report-mean MAE was {s11:.3f} for "
            f"S11, {s10:.3f} for S10 and {baseline:.3f} for the training median. "
            f"The strict two-baseline improvement criterion was **{verdict}**.")


def endpoints(data, events):
    series = defaultdict(list)
    for row in csv.DictReader(StringIO(data)):
        event, variant, forced = row["event"], row["variant"], int(row["forced"])
        check(event in events and variant in VARIANTS and forced in (0, 1), "unknown scenario")
        path = series[event, variant, forced]
        alive = int(row["alive"])
        check(int(row["generation"]) == len(path)+1 and 0 <= alive <= (path[-1] if path else 256),
              "generation gap or resurrection")
        path.append(alive)
        f = {k: float(v) for k, v in row.items() if k not in ("event", "variant")}
        check(all(math.isfinite(x) and x >= 0 for x in f.values()), "invalid biomass or trait")
        check(f["biomass_c"] <= f["assimilated_c"]+1e-9 and
              f["assimilated_c"] <= min(f["requested_c"], .1*(.7*f["fresh_c"]+f["release_c"]))+1e-9,
              "food budget")
        check(all(f[k] <= alive+1e-9 for k in ("heat_sum", "hypoxia_sum", "diet_sum")),
              "invalid trait sum")
        if variant == "fixed":
            check(f["selection_change"] == 0, "selection in fixed control")
    check(len(series) == 2*len(events)*len(VARIANTS) and all(len(s) == 12 for s in series.values()),
          "incomplete biosphere")
    return {(e, v): (series[e, v, 0][-1]-series[e, v, 1][-1])/256 for e in events for v in VARIANTS}


def review(files: dict[str, str]) -> str:
    with (HERE.parents[2] / "docs/regions/residuals.csv").open(newline="") as src:
        old = {r["id"]: (float(r["target"]), float(r["prediction"])) for r in csv.DictReader(src)
               if r["domain"] == "global_32" and r["alternative"] == "no_light"}
    check(len(old) == 5, "S10 comparison absent")
    worlds = [endpoints(files[name+".csv"], old) for name in ("solar", "kepler16", "multi")]
    solar = worlds[0]
    lines = ["## Diversity and transfer", "", observed(files), "",
             "Paired consumer losses are background survivors minus forced survivors divided "
             "by 256. Residuals are target minus solar prediction. The solar comparison is "
             "descriptive. The other two worlds are transfer experiments.", "",
             "| Forcing | Fossil fraction | S10 | Solar | Residual | Kepler-16 | Multi |",
             "|---|---:|---:|---:|---:|---:|---:|"]
    for e, (target, previous) in old.items():
        a, b, c = (w[e, "full"] for w in worlds)
        lines.append(f"| {e} | {target:.2f} | {previous:.2f} | {a:.4f} | {target-a:+.4f} | "
                     f"{b:.4f} | {c:.4f} |")
    lines += ["", "| Solar control | Five-event MAE |", "|---|---:|",
              f"| S10 | {mean(abs(y-p) for y,p in old.values()):.4f} |"]
    for name in VARIANTS:
        error = mean(abs(y-solar[e, name]) for e, (y, _) in old.items())
        lines.append(f"| {name} | {error:.4f} |")
    lines += ["", "Each event is a one-year stress experiment. Species are synthetic, "
              "whereas the fossil fractions refer to marine genera. Event targets were "
              "known before design and were excluded from the simulation."]
    return "\n".join(lines)+"\n"
