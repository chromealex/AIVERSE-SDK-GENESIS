#!/usr/bin/env python3
"""Compare finite CO2 exchange and simultaneous origins under shared budgets."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import io
import json
from pathlib import Path
import subprocess

OUT = Path(__file__).resolve().parents[1] / "docs" / "earth-ocean.csv"


def trials():
    yield "auto", {}
    for region in range(1, 65):
        yield "region", dict(sourceRegion=region)
    for seed in (42, *range(1, 9)):
        for capacity in (20, 80):
            for sites in ((47,), (53,), (47, 53), (40, 47, 53, 56)):
                r = dict(seed=seed, chemicalCapacity=capacity, sourceRegion=sites[0])
                r.update({f"sourceRegion{i}": k for i, k in enumerate(sites[1:], 2)})
                yield "shared", r
    for salinity in (0, 5000, 15000, 25000, 35000, 40000):
        for exchange in (0, 250, 1000):
            yield "salt", dict(sourceRegion=47, salinityMilli=salinity, exchangePermille=exchange)
    for air in (0, 100, 250, 500, 750, 1000):
        yield "air", dict(sourceRegion=47, initialAirPermille=air)


def run(bridge, case):
    label, request = case
    p = subprocess.check_output([bridge, json.dumps(dict(request, interval=1)), "--earth-ocean"])
    data = json.loads(p)
    rows, cfg = data["history"], data["settings"]
    assert len(rows) == 513 and data["schema"] == 21 and data["elementBalance"]
    assert not data["energyResidualJ"] and not data["sinkResidualMilliJ"]
    assert all(cfg[k] == v for k, v in request.items())
    sea = [r["marine"] for r in rows]
    sites = sea[-1]["sources"]
    counts = [r["planet"]["population"] for r in rows]
    times = [s["firstPopulation"] for s in sites if s["firstPopulation"] > 0]
    assert all(s["airMmol"]+s["aqueousMmol"] == r["co2Mmol"] for s, r in zip(sea, rows))
    result = dict(case=label, seed=cfg["seed"], capacity=cfg["chemicalCapacity"],
                  salinityMilli=cfg["salinityMilli"], exchange=cfg["exchangePermille"],
                  initialAir=cfg["initialAirPermille"], n=len(sites),
                  regions="/".join(str(s["region"]) for s in sites),
                  assembled=sum(s["firstAssembly"] > 0 for s in sites),
                  copied=sum(s["firstCopy"] > 0 for s in sites),
                  founded=len(times), first=min(times, default=-1), last=max(times, default=-1),
                  activeSteps=sum(c > 0 for c in counts), peak=max(counts), final=counts[-1],
                  absorbed=sum(s["absorbedMmol"] for s in sea),
                  outgassed=sum(s["outgassedMmol"] for s in sea),
                  air=sea[-1]["airMmol"], aqueous=sea[-1]["aqueousMmol"],
                  oxygen=rows[-1]["oxygenPpm"], firstPhoto=rows[-1]["lines"][0]["bornAt"],
                  colony=rows[-1]["multicellularity"]["firstColony"],
                  differentiation=rows[-1]["multicellularity"]["firstDifferentiation"],
                  multicellular=data["events"]["multicellular"], criterion=int(data["criterionNow"]))
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    with ThreadPoolExecutor(max_workers=3) as pool:
        rows = list(pool.map(lambda case: run(args.bridge.resolve(), case), trials()))
    buf = io.StringIO()
    writer = csv.DictWriter(buf, rows[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    content = buf.getvalue().encode()
    if args.write:
        OUT.write_bytes(content)
    elif OUT.read_bytes() != content:
        raise SystemExit("Ocean comparison differs")
    print(len(rows), "histories", sum(r["founded"] >= 2 for r in rows), "with independent recruitment")
    print("Surviving source locations", [r["regions"] for r in rows if r["case"] == "region" and r["final"]])
