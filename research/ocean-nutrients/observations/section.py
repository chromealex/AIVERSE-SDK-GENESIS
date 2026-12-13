"""Reproduce the A13.5 nutrient contrasts and paired lab pH check."""
import argparse
from collections import Counter, defaultdict
import csv
from hashlib import sha256
import io
import math
from pathlib import Path
from statistics import median, mean
import subprocess

HERE = Path(__file__).parent
CRUISE = "33H320240201"
DIGEST = "c2de6bf24581f6991b68fd64cb551f7f30cbb0d595e55073b5803ca0e547b0ea"
PAIR = ("PHSPHT", "SILCAT")
CHEM = ("ALKALI", "TCARBN", "SALNTY", "PH_TOT")
MEASURED = ("CTDPRS", *PAIR, *CHEM)
FLAGS = [k + "_FLAG_W" for k in ("BTLNBR", *MEASURED)]
FIELDS = ["STNNBR", "CASTNO", "SAMPNO", *MEASURED, "PH_TMP", *FLAGS]


def extract(path):
    raw = path.read_bytes()
    if sha256(raw).hexdigest() != DIGEST:
        raise ValueError("unexpected source checksum")
    lines = iter(raw.decode("utf-8-sig").splitlines())
    header = next(s for s in lines if s.startswith("EXPOCODE,")).split(",")
    units = dict(zip(header, next(lines).split(",")))
    for k, unit in {"CTDPRS": "DBAR", "SALNTY": "PSS-78", "PH_TMP": "DEG C",
                    **dict.fromkeys((*PAIR, "ALKALI", "TCARBN"), "UMOL/KG")}.items():
        if units[k].strip() != unit:
            raise ValueError("unexpected units for " + k)
    for r in csv.DictReader(lines, fieldnames=header):
        if r["EXPOCODE"] == "END_DATA":
            return
        if r["EXPOCODE"].strip() != CRUISE:
            raise ValueError("foreign row")
        yield [r[k].strip() for k in FIELDS]
    raise ValueError("missing END_DATA")


def check_file(name, header, rows, write):
    stream = io.StringIO()
    table = csv.writer(stream, lineterminator="\n")
    table.writerow(header)
    for row in rows:
        table.writerow([f"{v:.10f}" if isinstance(v, float) else v for v in row])
    content = stream.getvalue().encode()
    file = HERE / name
    if write:
        file.write_bytes(content)
    if file.read_bytes() != content:
        raise ValueError("table mismatch: " + name)


def number(r, k):
    try:
        return float(r[k])
    except (ValueError, TypeError):
        return math.nan


def exclusion(r):
    if any(r[k] != "2" for k in FLAGS[:4]):
        return "bottle_pressure_pair_flag"
    pressure = number(r, "CTDPRS")
    if not (math.isfinite(pressure) and pressure >= 0 and
            all(0 <= number(r, k) <= 10000 for k in PAIR)):
        return "pressure_or_pair_range"
    if any(r[k] != "2" for k in FLAGS[4:]):
        return "chemistry_flag"
    ta, dic, sp, ph = (number(r, k) for k in CHEM)
    if not (0 < ta <= 10000 and 0 < dic <= 10000 and 33 <= sp <= 40 and
            0 < ph < 14 and number(r, "PH_TMP") == 25):
        return "chemistry_range_or_temperature"
    return "retained"


def band(p):
    return "shallow" if p <= 100 else "deep" if p >= 1000 else "middle"


def errors(delta):
    return mean(delta), mean(map(abs, delta)), math.sqrt(mean(e*e for e in delta))


def profiles(pairs, write):
    groups = defaultdict(list)
    for r in pairs:
        groups[band(float(r["CTDPRS"]))].append(r)
    stations = {}
    bulk = []
    for label in ("shallow", "deep"):
        rows = groups[label]
        by_station = defaultdict(list)
        for r in rows:
            by_station[r["STNNBR"]].append(r)
        stations[label] = {s: [median(float(r[k]) for r in obs) for k in PAIR]
                           for s, obs in by_station.items()}
        bulk.append([label, len(rows), len(by_station),
                     *(mean(float(r[k]) for r in rows) for k in PAIR)])
    check_file("bands.csv", ["band", "n", "stations", "phosphateUmolKg", "silicateUmolKg"], bulk, write)
    matched = sorted(stations["shallow"].keys() & stations["deep"].keys())
    tests = []
    for i, analyte in enumerate(PAIR):
        d = [stations["deep"][s][i] - stations["shallow"][s][i] for s in matched]
        tests.append([analyte, len(d), sum(v > 0 for v in d), d.count(0),
                      sum(v < 0 for v in d), min(d), median(d), max(d),
                      *errors([-v for v in d])])
    check_file("contrast.csv", "analyte stations positive zero negative min median max bias mae rmse".split(),
               tests, write)


def lab(rows, exe, write):
    data = "".join(" ".join(r[k] for k in (*CHEM[:3], "PH_TMP", *PAIR)) + "\n" for r in rows)
    out = subprocess.check_output([exe], text=True, input=data).splitlines()
    if not rows or len(out) != 3 * len(rows) or "NA" in out:
        raise ValueError("invalid batch")
    values = [float(line.split()[0]) for line in out]
    if not all(math.isfinite(v) for v in values):
        raise ValueError("nonfinite pH")
    deltas = [[v - float(r["PH_TOT"]) for v, r in zip(values[i::3], rows)] for i in (1, 2)]
    changes = [abs(a) - abs(b) for a, b in zip(*deltas)]
    check_file("lab.csv", "input n bias mae rmse improved tied worse".split(),
               [["no_terms", len(rows), *errors(deltas[0]), "", "", ""],
                ["measured_pair", len(rows), *errors(deltas[1]), sum(v > 0 for v in changes),
                 changes.count(0), sum(v < 0 for v in changes)]], write)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("samples", type=Path, help="compiled tests/OceanSamples.cpp")
    parser.add_argument("--source", type=Path, help="original CCHDO Exchange file")
    parser.add_argument("--write", action="store_true", help="regenerate with verified source")
    args = parser.parse_args()
    if args.write and not args.source:
        parser.error("--write requires --source")
    if args.source:
        check_file("bottles.csv", FIELDS, extract(args.source), args.write)
    with (HERE / "bottles.csv").open() as f:
        rows = list(csv.DictReader(f))
    if len({tuple(r[k] for k in FIELDS[:3]) for r in rows}) != len(rows):
        raise ValueError("duplicate key")
    reasons = Counter(map(exclusion, rows))
    check_file("coverage.csv", ["first_reason", "n"], sorted(reasons.items()), args.write)
    pairs = [r for r in rows if exclusion(r) in {"retained", "chemistry_flag",
                                                "chemistry_range_or_temperature"}]
    profiles(pairs, args.write)
    lab([r for r in pairs if exclusion(r) == "retained"], args.samples.resolve(), args.write)
    print("A13.5 bottles / pairs / pH comparisons", len(rows), len(pairs), reasons["retained"])


if __name__ == "__main__":
    main()
