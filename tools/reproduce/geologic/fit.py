"""Fit two climate parameters on a frozen geographic split and replay S11 forcing."""
from collections import defaultdict
import csv
import hashlib
import io
import math
from pathlib import Path
import statistics as stats
import subprocess

from ocean import TEST

HERE = Path(__file__).resolve().parent
DOCS = HERE.parents[2]/"docs"
FILES = {
    HERE/"ocean.csv": "2e007eedb2fc08f1a3875bc27fe4073fc0465afdd9fb407208ddff24e26556d7",
    DOCS/"systems/map.csv": "53af649ad1b891b28168b7e0542be857bde5f033616e92a574c0724478bff1a4",
    DOCS/"systems/series.csv": "78fd822672bc0a94ad33563eb0dd8a264dd92e940c98388d7cc75fec182f5f3e",
    DOCS/"systems/solar.csv": "25392ded6c95bab38a71e4ed3f9b2af545051fb29ba07ad946f89b6fced584b4",
    DOCS/"regions/residuals.csv": "5e47e02090b3aa8ef5b60ea4c77906a4509a104da06cc5b19a288c2a9db10873",
}


def check(condition, message):
    if not condition:
        raise ValueError(message)


def csv_text(keys, rows):
    stream = io.StringIO()
    table = csv.writer(stream, lineterminator="\n")
    table.writerow(keys.split())
    table.writerows(rows)
    return stream.getvalue()


def read(path):
    raw = path.read_text(encoding="utf-8")
    check(hashlib.sha256(raw.encode()).hexdigest() == FILES[path], "input changed")
    return list(csv.DictReader(io.StringIO(raw)))


def stellar():
    maps = read(DOCS/"systems/map.csv")
    tracks = read(DOCS/"systems/series.csv")
    result = []
    for case in ("solar", "kepler16"):
        cells = [r for r in maps if r["case"] == case and r["kind"] == "mean"
                 and r["steps_per_day"] == "192"]
        check([int(r["cell"]) for r in cells] == list(range(256)), "surface map")
        # S11 samples more densely during the pulse. Integrate in days,
        # extending the first pressure back to zero for one fine time step.
        t, integral, last = 0., 0., None
        for r in tracks:
            if r["case"] == case:
                day, p = float(r["day"]), float(r["ram_npa"])
                check(day > t and p > 0, "S11 sampling")
                integral += (day-t) * (p if last is None else .5*(p+last))
                t, last = day, p
        check(t == 365.25, "missing year")
        result.append(f"{integral*1e-9/t}\n" + "".join(
            " ".join(cell[k] for cell in cells)+"\n" for k in ("flux_w_m2", "par_m2_s")))
    return result


def both(exes, mode, text):
    results = []
    for exe in exes:
        proc = subprocess.run([exe, mode], input=text, capture_output=True, text=True)
        check(proc.returncode == 0, mode+" rejected")
        results.append(proc.stdout)
    check(len(results) == 2 and results[0] == results[1], "SDK modes disagree")
    return results[0]


def fit(train, predictions):
    center = stats.median(train.values())
    candidates = sorted((stats.fmean(abs(values[i]-obs) for i, obs in train.items()), t, a)
                        for (t,a), values in predictions.items())
    return center, candidates


def calibrate(raw):
    source = read(HERE/"ocean.csv")
    train, test = {}, {}
    for r in source:
        i = int(r["cell"])
        check(0 <= i < 256 and i not in train and i not in test and
              r["split"] == ("test" if i//16 in TEST else "train"), "split leakage")
        (test if i//16 in TEST else train)[i] = float(r["sst_c"])
    check(len(train) == 165 and len(test) == 77, "ocean cell count")
    models = defaultdict(list)
    for r in csv.DictReader(io.StringIO(raw)):
        key = float(r["transport"]), float(r["albedo"])
        values = models[key]
        check(int(r["cell"]) == len(values) and math.isfinite(float(r["temp_c"])), "grid")
        values.append(float(r["temp_c"]))
    check(set(models) == {(i/4,j/50) for i in range(2,9) for j in range(13,18)} and
          all(len(v) == 256 for v in models.values()), "incomplete temperature fields")
    median, candidates = fit(train, models)
    _, trans, albedo = candidates[0]
    scores, errors = [], []
    for split, truth in (("train", train), ("test", test)):
        for name, field in (("fitted", models[trans,albedo]), ("default", models[1,.3]),
                            ("median", [median]*256)):
            residual = []
            for cell, obs in truth.items():
                diff = field[cell]-obs
                residual.append(diff)
                errors.append((split, cell, name, obs, field[cell], diff))
            scores.append((split, name, len(residual), stats.fmean(map(abs, residual)),
                           math.sqrt(stats.fmean(e*e for e in residual)), stats.fmean(residual)))
    return trans, albedo, {
        "grid.csv": csv_text("train_mae transport albedo", candidates),
        "scores.csv": csv_text("split model n mae_c rmse_c bias_c", scores),
        "residuals.csv": csv_text("split cell model observed_c predicted_c difference_c", errors)}


def simulate(exes):
    sun, binary = stellar()
    trans, albedo, files = calibrate(both(exes, "--grid", sun))
    raw = both(exes, "--scan", sun+binary+f"{trans} {albedo}\n")
    check(raw.startswith("[wind]\n") and raw.count("[series]\n") == 1, "sections")
    files["wind.csv"], files["series.csv"] = raw[len("[wind]\n"):].split("[series]\n")
    return files
