"""S11. Repeat the frozen physiological fit and score fresh 14C reports."""
import argparse
from collections import defaultdict
import csv
from hashlib import sha256
import itertools
import json
import math
from pathlib import Path
import random
from statistics import median

HERE = Path(__file__).resolve().parent
OLD = HERE.parent / "regions"
PREVIOUS = json.loads((OLD / "observations-protocol.json").read_text())
PROTOCOL = json.loads((HERE / "protocol.json").read_text())
SAMPLE = HERE / "marine.csv"
TRAIN = set(PREVIOUS["groups"]["train"])


def check(test, why):
    if not test:
        raise ValueError(why)


def digest(s):
    return sha256(s.encode()).hexdigest()[:16]


def roles():
    with (OLD / "observation-sample.csv").open(newline="") as src:
        cells, train = set(), defaultdict(list)
        for row in csv.DictReader(src):
            cells.add((int(row["cell_lat"]), int(row["cell_lon"])))
            name = row["reportName"]
            if digest(name) in TRAIN:
                train[name].append((row["profile"], float(row["irradiance"]), float(row["rate"])))
    return cells, train


def reduce(raw, dest):
    check(sha256(raw.read_bytes()).hexdigest() == PREVIOUS["sha256"], "raw data hash")
    old_cells, frozen = roles()
    seen = set(itertools.chain.from_iterable(PREVIOUS["groups"].values()))
    train_ids = {row[0] for rows in frozen.values() for row in rows}
    with raw.open(newline="") as src, dest.open("w", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        writer.writerow("reportName,profile,cell_lat,cell_lon,site,depth,irradiance,rate".split(","))
        for r in csv.DictReader(src):
            name = r["reportName"]
            key = digest("|".join(r[k] for k in ("latitude", "longitude", "date", "depth")))
            if digest(name) in seen and (digest(name) not in TRAIN or key not in train_ids):
                continue
            try:
                lat, lon, z, x, y = (float(r[k]) for k in ("latitude", "longitude", "depth",
                                                          "irradiance", "photosynthesis_rate"))
            except ValueError:
                continue
            if not (-90 <= lat <= 90 and -180 <= lon <= 180 and name not in ("", "NA")
                    and min(z, x) >= 0 and all(map(math.isfinite, (x, y, z)))):
                continue
            cell = min(89, math.floor(lat)), math.floor(lon) if lon < 180 else -180
            check(digest(name) in TRAIN or cell not in old_cells, "reused S10 cell")
            writer.writerow([name, key, *cell, digest(f"{lat}|{lon}"), z, x, y])


def load():
    cells, frozen = roles()
    old = set(itertools.chain.from_iterable(PREVIOUS["groups"].values()))
    test = set(PROTOCOL["test"])
    check(old.isdisjoint(test), "reused report")
    train, new, locations, sites = (defaultdict(list) for _ in range(4))
    actual = defaultdict(list)
    with SAMPLE.open(newline="") as src:
        for r in csv.DictReader(src):
            name = r["reportName"]
            cell = int(r["cell_lat"]), int(r["cell_lon"])
            z, x, y = (float(r[k]) for k in ("depth", "irradiance", "rate"))
            check(min(z, x) >= 0 and all(map(math.isfinite, (x, y, z))), "bad trial")
            locations[name].append(cell)
            sites[name].append(r["site"])
            if digest(name) in TRAIN:
                train[name].append((x, z, y))
                actual[name].append((r["profile"], x, y))
            else:
                check(digest(name) in test and cell not in cells, "test leakage")
                new[name].append((x, z, y))
    check(set(map(digest, new)) == test, "missing held-out report")
    check(set(frozen) == set(actual) and all(sorted(frozen[n]) == sorted(actual[n]) for n in frozen),
          "changed training observations")
    return train, new, locations, sites


def mean(v):
    seq = list(v)
    return math.fsum(seq) / len(seq)


def response(x, z, p):
    c, a, b, d = p
    m = 4*c*math.exp(-d*max(z-5, 0))
    return m*math.tanh(.24678*a*x/m)*math.exp(-b*x)


def fit(train):
    check(set(map(digest, train)) == TRAIN, "unexpected training report")
    # Cache sufficient statistics by dose/depth. Each report has unit weight.
    batches = []
    for rows in train.values():
        groups = defaultdict(list)
        for x, z, y in rows:
            groups[x, z].append(y)
        batches.append([(x, z, len(ys)/len(rows), mean(ys)) for (x, z), ys in groups.items()])
    best, deleted = {}, {}
    grid = itertools.product(range(2, 21), range(1, 21), (0., .001, .003), (0., .01, .025, .05))
    for i, j, b, d in grid:
        p = i/20, j/20, b, d
        score, terms = 0., []
        for batch in batches:
            bias = mse = 0.
            for x, z, w, y in batch:
                error = response(x, z, p) - y
                bias += w*error
                mse += w*error*error
            terms.append(bias*bias + mse)  # within-dose variance is constant
            score += terms[-1]
        # Diagnostic only: leverage of each training report on the joint optimum.
        for name, term in zip(train, terms):
            if name not in deleted or score-term < deleted[name][0]:
                deleted[name] = score-term, p
        for model, ok in (("s11", True), ("fixed_slope", j == 20), ("no_depth", d == 0),
                          ("no_inhibition", b == 0)):
            if ok and (model not in best or score < best[model][0]):
                best[model] = score, p
    return {k: v[1] for k, v in best.items()}, {k: v[1] for k, v in deleted.items()}


def components(reports, locations):
    groups = []
    for name in sorted(reports):
        overlap, other = [], []
        for g in groups:
            (overlap if any(set(locations[name]).intersection(locations[n]) for n in g)
             else other).append(g)
        groups = other + [sorted({name}.union(*overlap))]
    return groups


def interval(differences, groups):
    rng = random.Random(1107)
    draws = sorted(mean(differences[n] for g in rng.choices(groups, k=len(groups)) for n in g)
                   for _ in range(5000))
    return [draws[125], draws[4874]]


def run(out):
    train, test, locations, sites = load()
    try:
        fit({**train, **test})
    except ValueError:
        pass
    else:
        raise ValueError("unapproved training accepted")
    params, deleted = fit(train)
    params["s10"] = (.61, 1, 0, 0)
    baseline = median(mean(y for _, _, y in rows) for rows in train.values())
    models = [*params, "median"]
    summary = dict(capacityScale=params["s11"][0], slopeScale=params["s11"][1],
                   parameters=params, median=baseline, trainingDropOne=deleted, partitions={})
    with (out / "observations.csv").open("w", newline="") as f, \
            (out / "diagnostics.csv").open("w", newline="") as detail:
        points = csv.writer(f, lineterminator="\n")
        stats = csv.writer(detail, lineterminator="\n")
        points.writerow(["partition", "reportName", "rows", "cells", "sites",
                         "median_light", "median_depth", "truth", *models])
        stats.writerow(["partition", "reportName", "model", "residual", "trial_mae", "trial_mse"])
        for part, reports in (("train", train), ("test", test)):
            groups = components(reports, locations)
            data = defaultdict(dict)
            for name in sorted(reports):
                rows = reports[name]
                truth = mean(y for _, _, y in rows)
                forecasts = []
                for key in models:
                    pred = [baseline if key == "median" else response(x, z, params[key])
                            for x, z, _ in rows]
                    errors = [y-p for (_, _, y), p in zip(rows, pred)]
                    forecasts.append(mean(pred))
                    vals = truth-forecasts[-1], mean(map(abs, errors)), mean(e*e for e in errors)
                    data[key][name] = vals
                    stats.writerow([part, name, key, *vals])
                points.writerow([part, name, len(rows), len(set(locations[name])), len(set(sites[name])),
                                 median(x for x, _, _ in rows), median(z for _, z, _ in rows),
                                 truth, *forecasts])
            light = [x for rows in reports.values() for x, _, _ in rows]
            results = {}
            for key, values in data.items():
                diff = {n: abs(data["s11"][n][0])-abs(v[0]) for n, v in values.items()}
                results[key] = dict(mae=mean(abs(v[0]) for v in values.values()),
                                    residual=mean(v[0] for v in values.values()),
                                    trialMae=mean(v[1] for v in values.values()),
                                    trialRmse=math.sqrt(mean(v[2] for v in values.values())),
                                    s11Wins=sum(d < 0 for d in diff.values()),
                                    s11MinusModel95=interval(diff, groups))
            summary["partitions"][part] = dict(rows=len(light), reports=len(reports),
                cells=len({c for n in reports for c in locations[n]}),
                sites=len({s for n in reports for s in sites[n]}),
                medianLight=median(light), meanLight=mean(light), clusters=groups, models=results)
    (out / "observations.json").write_text(json.dumps(summary, indent=2, allow_nan=False)+"\n")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--out", type=Path, required=True)
    cli.add_argument("--raw", type=Path)
    args = cli.parse_args()
    args.out.mkdir(exist_ok=True, parents=True)
    if args.raw:
        copy = args.out / "reduced.csv"
        reduce(args.raw, copy)
        check(copy.read_bytes() == SAMPLE.read_bytes(), "sample mismatch")
    run(args.out)
