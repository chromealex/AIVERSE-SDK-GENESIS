"""Prespecified ablations, paired volcanic supplies and a transfer of the earlier iron settings."""
import argparse
import csv
import io
import itertools
import json
from pathlib import Path
import subprocess

from oxygenation import audit


def scenarios():
    yield "baseline", {}
    for key in ("respirationEvolution", "respirationVariationPermille", "assimilationPermille",
                "feedingPermille", "waterPermille", "photoCapacity"):
        yield "zero-" + key, {key: 0}
    yield "no-extra-source", dict(volcanicCO2Mmol=0, volcanicH2Mmol=0)
    # Keep total budget and requested shares identical. A missing gas is
    # never replaced, so every retained flux has exactly the baseline timing.
    yield "only-co2", dict(volcanicCO2Mmol=80000, volcanicH2Mmol=0)
    yield "only-h2", dict(volcanicCO2Mmol=0, volcanicH2Mmol=80000)
    for name, early, late in (("fall", 700, 100), ("level", 400, 400), ("rise", 100, 700)):
        for burial, iron in itertools.product((0, 300, 1000), ((100, 5), (10, 1))):
            yield name, dict(earlyH2Permille=early, lateH2Permille=late, organicBurialPermille=burial,
                             exposedIronPermille=iron[0], ironReleasePermille=iron[1])
    for seed, source in itertools.product(range(16), (False, True)):
        yield "paired", dict(seed=seed, volcanicCO2Mmol=50000 if source else 0,
                            volcanicH2Mmol=30000 if source else 0)


def trial(bridge, case, cfg, reference):
    request = json.dumps(dict(cfg, interval=1))
    d = json.loads(subprocess.check_output([bridge, request, "--earth-carbon"]))
    rows, settings = d["history"], d["settings"]
    if (d["schema"] != 17 or len(rows) != 513 or not d["elementBalance"] or d["energyResidualJ"]
            or d["sinkResidualMilliJ"] or any(settings[k] != v for k, v in cfg.items())):
        raise ValueError(f"Bad history for {request}")
    oxygen = audit(rows, settings)
    initial = rows[0]
    opening = initial["co2Mmol"] + initial["ch4Mmol"] + initial["cMmol"]
    for row in rows:
        g, b = row["geology"], row["biomass"]
        active = sum(b["livingMmol"]) + b["detritusMmol"]
        total = active + g["buriedCMmol"] + g["rockCO2Mmol"] + row["co2Mmol"] + row["ch4Mmol"]
        if active != row["cMmol"] or total != opening + g["externalCO2Mmol"]:
            raise ValueError(f"Carbon imbalance at {row['tick']}")
    for gas, single in (("co2Mmol", "only-co2"), ("h2Mmol", "only-h2")):
        if case in ("baseline", single):
            series = [r["volcanicFlux"][gas] for r in rows]
            if case == "baseline":
                reference[gas] = series
            elif series != reference[gas]:
                raise ValueError(f"{gas} history changed in single-gas control")
    v, w = row.get("volcanicFlux", {}), row.get("foodWeb", {})
    keys = ("seed", "exposedIronPermille", "ironReleasePermille", "organicBurialPermille", "earlyH2Permille",
            "lateH2Permille", "volcanicCO2Mmol", "volcanicH2Mmol")
    return dict(case=case, **{k: settings[k] for k in keys},
                emittedCO2=v.get("totalCO2Mmol", 0), emittedH2=v.get("totalH2Mmol", 0),
                living=sum(b["livingMmol"]), detritus=b["detritusMmol"], buried=g["buriedCMmol"],
                fixed=oxygen["produced"], oxidized=oxygen["oxidation"], ironSink=oxygen["ironSink"],
                hydrogenSink=oxygen["hydrogenSink"], firstOxygen=oxygen["firstCrossing"],
                persistentOxygen=oxygen["persistentSince"], drops=oxygen["drops"],
                firstAerobic=next((x["tick"] for x in rows if x["aerobicJ"]), -1),
                firstConsumer=w.get("firstHerbivore", -1), firstPredator=w.get("firstPredator", -1),
                oxygenPpm=oxygen["finalPpm"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    reference = {}
    rows = [trial(args.bridge.resolve(), name, cfg, reference) for name, cfg in scenarios()]
    buf = io.StringIO()
    writer = csv.DictWriter(buf, fieldnames=rows[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    target = Path(__file__).resolve().parents[1] / "docs" / "carbon.csv"
    data = buf.getvalue().encode()
    if args.write:
        target.write_bytes(data)
    elif not target.exists() or target.read_bytes() != data:
        raise SystemExit("docs/carbon.csv differs from the native histories")
    pairs = [r for r in rows if r["case"] == "paired"]
    off, on = pairs[::2], pairs[1::2]
    print(len(rows), "histories,", len(on), "pairs")
    for group in (off, on):
        for key in ("firstOxygen", "firstAerobic", "firstConsumer", "firstPredator"):
            print(key, sum(r[key] >= 0 for r in group))
    for key in ("oxygenPpm", "living", "buried"):
        diff = [a[key]-b[key] for a, b in zip(on, off, strict=True)]
        print(key, min(diff), max(diff), "decreased", sum(x < 0 for x in diff))


if __name__ == "__main__":
    main()
