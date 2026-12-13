"""Light-independent production, nutrient limitations and paired H2 release controls."""
import argparse
import csv
import io
import json
from pathlib import Path
import subprocess


def scenarios():
    yield "baseline", {}
    yield "no-photosynthesis", dict(photoCapacity=0)
    yield "no-light", dict(lightPermille=0)
    for k in ("chemosynthesisPermille", "hydrogenStock", "waterPermille", "assimilationPermille",
              "membranes", "membraneVariationPermille", "nutrientRecyclingPermille"):
        yield "dark-zero-" + k, {k: 0, "lightPermille": 0}
    for symbol in ("N", "S"):
        yield "dark-no-" + symbol, dict(lightPermille=0, elements={symbol: 0})
    for k in ("oceanOxygen", "currentPermille", "nutrientCycles", "membranes"):
        yield "zero-" + k, {k: 0}
    for stock in (8000, 12000, 20000, 40000):
        yield "finite", dict(lightPermille=0, ventReservePermille=0, hydrogenStock=stock)
    for seed in range(16):
        for rate in (0, 500):
            yield "paired", dict(seed=seed, lightPermille=0, ventReservePermille=1000, ventRatePermille=rate)


def trial(bridge, case, cfg):
    request = json.dumps(dict(cfg, interval=1))
    d = json.loads(subprocess.check_output([bridge, request, "--earth-origins"]))
    rows, settings = d["history"], d["settings"]
    if (d["schema"] != 18 or len(rows) != 513 or not d["elementBalance"] or d["energyResidualJ"]
            or d["sinkResidualMilliJ"] or any(settings[k] != v for k, v in cfg.items() if k != "elements")):
        raise ValueError(f"Bad history for {request}")
    live, dark = [], []
    for tick, row in enumerate(rows):
        v, g, b = row.get("hydrothermal", {}), row["geology"], row["biomass"]
        total = sum(b["livingMmol"])
        if tick != row["tick"] or total + b["detritusMmol"] != row["cMmol"]:
            raise ValueError(f"Carbon imbalance at {tick}")
        oxygen = row["oxygenPpm"] + row.get("oceanOxygen", {}).get("totalMmol", 0)
        if not settings["lightPermille"] and (oxygen or row["fixedMmol"] or row["lightJ"]):
            raise ValueError(f"Unexpected oxygen or photochemistry in dark control at {tick}")
        live.append(total)
        dark.append(v.get("fixedMmol", 0))

    def first(values):
        return next((t for t, n in enumerate(values) if n), -1)

    n = row.get("nutrients", {})
    sea = row.get("oceanOxygen", {})
    return dict(case=case, seed=settings["seed"], light=settings["lightPermille"],
                reserve=settings["ventReservePermille"], rate=settings["ventRatePermille"],
                initialH2=rows[0]["h2Mmol"], released=v.get("releasedTotalMmol", 0),
                finalH2=row["h2Mmol"], firstPopulation=d["events"]["firstLife"],
                firstDark=first(dark), firstBiomass=first(live), lastDark=512-first(dark[::-1]) if any(dark) else -1,
                totalDark=sum(dark), totalPhoto=sum(r["fixedMmol"] for r in rows),
                lastLiving=512-first(live[::-1]) if any(live) else -1,
                methane=sum(r["reducedMmol"] for r in rows),
                peakLiving=max(live), living=live[-1], detritus=b["detritusMmol"], buried=g["buriedCMmol"],
                boundN=n.get("nitrogen", {}).get("boundMmol", ""), boundS=n.get("sulfur", {}).get("boundMmol", ""),
                atmospherePpm=row["oxygenPpm"], surface=sea.get("surfaceMmol", ""), deep=sea.get("deepMmol", ""),
                firstSurface=first([r.get("oceanOxygen", {}).get("surfaceMmol", 0) for r in rows]),
                firstDeep=first([r.get("oceanOxygen", {}).get("deepMmol", 0) for r in rows]),
                firstAerobic=first([r["aerobicJ"] for r in rows]),
                firstOxygen=row["oxygenation"]["firstCrossing"],
                oxidized=sum(r["oxidizedMmol"] for r in rows),
                chemicalJ=sum(r["anaerobicJ"] for r in rows), aerobicJ=sum(r["aerobicJ"] for r in rows),
                membraneCostJ=sum(r.get("membranes", {}).get("costJ", 0) for r in rows))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    rows = [trial(args.bridge.resolve(), name, cfg) for name, cfg in scenarios()]
    buf = io.StringIO()
    writer = csv.DictWriter(buf, fieldnames=rows[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    target = Path(__file__).resolve().parents[1] / "docs" / "origins-cycle.csv"
    data = buf.getvalue().encode()
    if args.write:
        target.write_bytes(data)
    elif not target.exists() or target.read_bytes() != data:
        raise SystemExit("docs/origins-cycle.csv differs from the native histories")
    print(len(rows), "histories")
    for rate in (0, 500):
        pairs = [r for r in rows if r["case"] == "paired" and r["rate"] == rate]
        print(rate, "release,", len(pairs), "histories")
        for key in ("firstBiomass", "totalDark", "peakLiving", "living", "finalH2"):
            values = [r[key] for r in pairs]
            print(key, min(values), max(values), "positive", sum(x > 0 for x in values))


if __name__ == "__main__":
    main()
