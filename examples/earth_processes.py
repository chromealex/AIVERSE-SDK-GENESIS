#!/usr/bin/env python3
"""Compare regional source choice, chemistry resolution and generation clocks."""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import csv
import io
import json
from pathlib import Path
import subprocess


OUT = Path(__file__).resolve().parents[1] / "docs" / "earth-processes.csv"


def trials():
    yield "default", {}
    for region in range(1, 65):
        yield "region", dict(sourceRegion=region)
    for name in ("chemistrySteps", "copySteps"):
        for n in (1, 2, 4, 8, 16):
            for region in (47, 63):
                yield name, dict(sourceRegion=region, **{name: n})
    for name, levels in dict(alkalinityMicroEqL=(0, 1000, 1800, 2000, 2500, 3500),
                             outletPermille=(0, 500, 1000), resourceMixPermille=(0, 1000),
                             conversionPermille=(0, 1, 1000), mobilityPermille=(0, 500, 1000),
                             carbonateEnabled=(0,), workLimitEnabled=(0,),
                             copyingPermille=(0,), transferToLife=(0,), waterPermille=(0,)).items():
        for level in levels:
            yield name, {name: level}
    for seed in (42, *range(1, 9)):
        for mobility in (500, 1000):
            for region in (47, 63):
                yield "paired", dict(seed=seed, mobilityPermille=mobility, sourceRegion=region)


def simulate(bridge, case):
    label, request = case
    raw = subprocess.check_output([bridge, json.dumps(dict(request, interval=1)), "--earth-processes"])
    d = json.loads(raw)
    cfg, rows = d["settings"], d["history"]
    assert d["schema"] == 20 and d["elementBalance"] and len(rows) == 513
    assert not d["energyResidualJ"] and not d["sinkResidualMilliJ"]
    assert all(cfg[k] == v for k, v in request.items())
    steps = [r["processes"] for r in rows]
    end = rows[-1]
    q = end["prebiotic"]
    first = q["firstPopulation"]
    lost = next((r["tick"] for r in rows if 0 < first < r["tick"] and not r["planet"]["population"]), -1)
    names = ("seed", "sourceRegion", "mobilityPermille", "copySteps", "chemistrySteps",
             "alkalinityMicroEqL", "outletPermille", "resourceMixPermille", "conversionPermille",
             "carbonateEnabled", "workLimitEnabled", "copyingPermille", "transferToLife", "waterPermille")
    row = dict(case=label, **{k: cfg[k] for k in names})
    row.update(firstAssembly=q["firstAssembly"], firstCopy=q["firstCopy"], depth=q["maxDepth"],
               firstPopulation=first, foundingRegion=q["foundingRegion"], lost=lost,
               firstPhoto=end["lines"][0]["bornAt"], firstOxygen=d["events"]["firstOxygen"],
               finalPopulation=end["planet"]["population"], oxygenPpm=end["oxygenPpm"],
               multicellular=d["events"]["multicellular"], criterion=int(d["criterionNow"]),
               localFixed=sum(r["sourceInputMmol"] for r in steps),
               darkFixed=sum(r["hydrothermal"]["fixedMmol"] for r in rows),
               usableJ=sum(r["usableJ"] for r in steps),
               unavailableJ=sum(r["unavailableJ"] for r in steps),
               copyingAndAssemblyJ=sum(r["prebiotic"]["workSpentJ"] for r in rows),
               covered=sum(r["validSites"] for r in steps), wet=sum(r["wetSites"] for r in steps))
    return row


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    with ThreadPoolExecutor(max_workers=3) as pool:
        rows = list(pool.map(lambda case: simulate(args.bridge.resolve(), case), trials()))
    buf = io.StringIO()
    writer = csv.DictWriter(buf, rows[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    content = buf.getvalue().encode()
    if args.write:
        OUT.write_bytes(content)
    elif OUT.read_bytes() != content:
        raise SystemExit("Earth processes scenarios differ")
    print(len(rows), "runs. Fixed regions grouped by assembly, population, survival")
    print(Counter((r["firstAssembly"] > 0, r["firstPopulation"] > 0, r["finalPopulation"] > 0)
                  for r in rows if r["case"] == "region"))
