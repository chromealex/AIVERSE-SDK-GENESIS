"""Reproduce the S10 marine holdout from its fixed, CC BY 4.0 sample."""
import argparse
from collections import defaultdict
import csv
import hashlib
import json
import math
from pathlib import Path
import random
from statistics import median

HERE = Path(__file__).resolve().parent
PROTOCOL = json.loads((HERE / "observations-protocol.json").read_text())
SAMPLE = HERE / "observation-sample.csv"
MODELS = ("full", "median", "no_light", "no_scaling")


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def digest(s):
    return hashlib.sha256(s.encode()).hexdigest()[:16]


def prepare(raw, destination):
    """Use metadata alone to reserve cells and select one profile in each."""
    require(hashlib.sha256(raw.read_bytes()).hexdigest() == PROTOCOL["sha256"], "raw data hash")
    occupants = defaultdict(set)
    selected = {}
    with raw.open(encoding="utf-8", newline="") as src:
        for row in csv.DictReader(src):
            try:
                lat, lon = float(row["latitude"]), float(row["longitude"])
            except ValueError:
                continue
            if not (-90 <= lat <= 90 and -180 <= lon <= 180 and row["reportName"] not in ("", "NA")):
                continue
            cell = min(89, math.floor(lat)), math.floor(lon) if lon < 180 else -180
            occupants[cell].add(row["reportName"])
            key = "|".join(row[k] for k in ("latitude", "longitude", "date", "depth"))
            rank = hashlib.sha256(key.encode()).hexdigest()
            if cell not in selected or rank < selected[cell][0]:
                selected[cell] = (rank, [])
            if rank == selected[cell][0]:
                selected[cell][1].append(row)
    with destination.open("w", encoding="utf-8", newline="") as out:
        writer = csv.writer(out, lineterminator="\n")
        writer.writerow(["reportName", "cell_lat", "cell_lon", "profile", "irradiance", "rate"])
        for cell, (rank, series) in sorted(selected.items()):
            if len(occupants[cell]) != 1:
                continue
            for row in series:
                try:
                    x, y = float(row["irradiance"]), float(row["photosynthesis_rate"])
                except ValueError:
                    continue
                if x >= 0 and math.isfinite(x) and math.isfinite(y):
                    writer.writerow([row["reportName"], *cell, rank[:16], x, y])


def load(path=SAMPLE):
    parts = {k: defaultdict(list) for k in PROTOCOL["groups"]}
    ids = {v: k for k, values in PROTOCOL["groups"].items() for v in values}
    require(len(ids) == 29, "overlap in frozen report split")
    cells = {}
    with path.open(encoding="utf-8", newline="") as f:
        for r in csv.DictReader(f):
            report = r["reportName"]
            split = ids[digest(report)]
            cell = int(r["cell_lat"]), int(r["cell_lon"])
            profile = (report, r["profile"])
            require(cells.setdefault(cell, profile) == profile, "shared observation cell")
            x, y = float(r["irradiance"]), float(r["rate"])
            require(x >= 0 and math.isfinite(x) and math.isfinite(y), "invalid observation")
            parts[split][report].append((x, y))
    for k, reports in parts.items():
        require(sorted(map(digest, reports)) == PROTOCOL["groups"][k], "incomplete report split")
    return parts


def avg(values):
    seq = list(values)
    return math.fsum(seq) / len(seq)


def response(x, scale):
    # S7 per chlorophyll hour. One g C per m² corresponds here to 20 mg Chl.
    maximum = 4 * scale
    return maximum * math.tanh(.24678 * x / maximum)


def fit(train):
    """Only labelled training reports enter this optimisation."""
    allowed = PROTOCOL["groups"]["train"]
    require(sorted(map(digest, train)) == allowed, "unauthorised observations in fit")

    def loss(scale):
        return avg(avg((response(x, scale) - y)**2 for x, y in rows) for rows in train.values())

    return min((j / 100 for j in range(5, 301)), key=loss)


def crps(draws, truth):
    # Score the empirical forecast distribution, smaller is better.
    return avg(abs(z - truth) for z in draws) - .5 * avg(abs(a - b) for a in draws for b in draws)


def bootstrap(values):
    rng = random.Random(10)
    means = sorted(avg(rng.choices(values, k=len(values))) for _ in range(5000))
    return [means[math.floor(q * (len(means)-1))] for q in (.025, .975)]


def analyse(parts):
    train = parts["train"]
    scale = fit(train)
    fixed = median(avg(y for x, y in values) for values in train.values())
    constant = response(median(x for values in train.values() for x, y in values), scale)
    runs = {"full": lambda x: response(x, scale), "median": lambda x: fixed,
            "no_light": lambda x: constant, "no_scaling": lambda x: response(x, 1)}
    records = []
    for split in ("train", "calibration", "test"):
        for name, rows in sorted(parts[split].items()):
            item = dict(reportName=name, split=split, n=len(rows), truth=avg(y for _, y in rows))
            for model, predict in runs.items():
                errors = [y-predict(x) for x, y in rows]
                item[model] = avg(predict(x) for x, _ in rows)
                item[model+"_error"] = item["truth"]-item[model]
                item[model+"_row_mae"] = avg(abs(e) for e in errors)
                item[model+"_row_mse"] = avg(e*e for e in errors)
            records.append(item)

    held = [r for r in records if r["split"] == "test"]
    summary = {"capacityScale": scale, "target": PROTOCOL["target"], "unit": "one report mean",
               "models": {}, "paired": {}}
    for model in MODELS:
        calibration = [r[model+"_error"] for r in records if r["split"] == "calibration"]
        rank = math.ceil(.9*(len(calibration)+1))
        require(rank <= len(calibration), "insufficient calibration groups")
        radius = sorted(map(abs, calibration))[rank-1]
        for r in records:
            r[model+"_low"] = r[model]-radius
            r[model+"_high"] = r[model]+radius
            r[model+"_crps"] = crps([r[model]+v for v in calibration], r["truth"])
        errors = [r[model+"_error"] for r in held]
        summary["models"][model] = dict(
            mae=avg(map(abs, errors)), rmse=math.sqrt(avg(e*e for e in errors)),
            mean_error=avg(errors), mean_error_ci95=bootstrap(errors),
            coverage=avg(abs(e) <= radius for e in errors), width=2*radius,
            crps=avg(r[model+"_crps"] for r in held), calibration_errors=calibration,
            row_mae=avg(r[model+"_row_mae"] for r in held),
            row_rmse=math.sqrt(avg(r[model+"_row_mse"] for r in held)))
        if model != "full":
            key = "absolute_full_minus_" + model
            for r in records:
                r[key] = abs(r["full_error"])-abs(r[model+"_error"])
            deltas = [r[key] for r in held]
            summary["paired"][model] = dict(mean=avg(deltas), ci95=bootstrap(deltas),
                                              full_wins=sum(d < 0 for d in deltas),
                                              ties=deltas.count(0))
    return summary, records


def verify(parts, summary, rows):
    require(len(rows) == 29 and len(parts["test"]) == 9, "unexpected group count")
    require(response(0, 1) == 0 and abs(response(1000, 1)-4) < 1e-12, "S7 scale")
    require(abs(.24678-4.57e-6*3600*.25*12/10*50) < 1e-14, "quantum conversion")
    require(crps([1, 1], 0) == 1 and crps([0, 2], 1) == .5, "forecast score")
    try:
        fit(parts["test"])
    except ValueError:
        pass
    else:
        raise ValueError("test groups reached training")
    # Change every test label. Neither predictions nor their widths may change.
    altered = {k: [(x, y+1) for x, y in obs] for k, obs in parts["test"].items()}
    again, replay = analyse(dict(parts, test=altered))
    require(summary["capacityScale"] == again["capacityScale"], "test leakage into scale")
    for a, b in zip(rows, replay):
        for m in MODELS:
            for field in (m, m+"_low", m+"_high"):
                require(a[field] == b[field], "test leakage into intervals or forecasts")
    for m in MODELS:
        test = [r for r in rows if r["split"] == "test"]
        covered = sum(r[m+"_low"] <= r["truth"] <= r[m+"_high"] for r in test)
        require(covered/len(test) == summary["models"][m]["coverage"], "coverage mismatch")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--raw", type=Path, help="optionally reproduce and compare the raw file reduction")
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    sample = SAMPLE.read_bytes().replace(b"\r\n", b"\n")
    require(hashlib.sha256(sample).hexdigest() ==
            "7464d00dfec42956f50b18644cac33e5812d94690e705c8c7e55725485effb87", "sample hash")
    if args.raw:
        copy = args.out / SAMPLE.name
        require(copy.resolve() != SAMPLE.resolve(), "use a separate output directory")
        prepare(args.raw, copy)
        require(copy.read_bytes() == sample, "sample derivation mismatch")
    parts = load()
    summary, rows = analyse(parts)
    verify(parts, summary, rows)
    with (args.out / "observations.csv").open("w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]), lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    with (args.out / "observations.json").open("w", encoding="utf-8", newline="") as stream:
        json.dump(summary, stream, indent=2, allow_nan=False)
        stream.write("\n")


if __name__ == "__main__":
    main()
