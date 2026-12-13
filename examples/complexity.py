"""Matched controls for the joint model. Regenerate only with --write."""
import argparse
import csv
import io
import json
from pathlib import Path
import subprocess

from oxygenation import audit


def scenarios():
    yield "baseline", {}
    for key in ("feedingPermille", "cooperationPermille", "variationPermille", "organizationPermille",
                "inheritance", "spatialChemistry", "waterPermille"):
        yield "zero-" + key, {key: 0}
    for seed in range(16):
        for feeding in (0, 1000):
            yield "paired", dict(seed=seed, feedingPermille=feeding)


def trial(bridge, case, cfg):
    request = json.dumps(dict(cfg, interval=1))
    result = json.loads(subprocess.check_output([bridge, request, "--earth-complexity"]))
    rows, settings = result["history"], result["settings"]
    if (result["schema"] != 16 or len(rows) != 513 or not result["elementBalance"]
            or result["energyResidualJ"] or result["sinkResidualMilliJ"]
            or any(settings[k] != v for k, v in cfg.items())):
        raise ValueError(f"Invalid record in {request}")
    oxygen = audit(rows, settings)
    dev = rows[-1]["development"]
    web = [r.get("foodWeb", {}) for r in rows]

    def first(key, start=0):
        return next((r["tick"] for r in rows if any(r["development"][key][start:])), -1)

    def series(key):
        return [w.get(key, 0) for w in web]

    return dict(case=case, seed=settings["seed"], feeding=settings["feedingPermille"],
                roles=first("rolesPpm", 1), tissues=first("tissuesPermille"), organs=first("organsPermille"),
                specialists5pct=dev["firstSpecialization"], tissue200=dev["firstTissue"], organ200=dev["firstOrgan"],
                firstHerbivore=web[-1].get("firstHerbivore", -1), firstPredator=web[-1].get("firstPredator", -1),
                peakHerbivores=max(series("herbivores")), peakPredators=max(series("predators")),
                herbivores=series("herbivores")[-1], predators=series("predators")[-1],
                eatenBasalMilli=sum(series("eatenBasalMilli")), eatenHerbivoreMilli=sum(series("eatenHerbivoreMilli")),
                defensePermille=rows[-1].get("inheritance", {}).get("defensePermille", ""),
                population=rows[-1]["planet"]["population"], firstOxygen=oxygen["firstCrossing"],
                persistentOxygen=oxygen["persistentSince"], oxygenPpm=oxygen["finalPpm"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    rows = [trial(args.bridge.resolve(), name, cfg) for name, cfg in scenarios()]
    buffer = io.StringIO()
    writer = csv.DictWriter(buffer, fieldnames=rows[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    target = Path(__file__).resolve().parents[1] / "docs" / "complexity.csv"
    data = buffer.getvalue().encode()
    if args.write:
        target.write_bytes(data)
    elif not target.exists() or target.read_bytes() != data:
        raise SystemExit("docs/complexity.csv differs from the native histories")
    pairs = [r for r in rows if r["case"] == "paired"]
    off, on = pairs[::2], pairs[1::2]
    print(len(rows), "trials,", len(on), "pairs")
    for key in ("firstHerbivore", "firstPredator", "predators"):
        print(key, sum(r[key] >= (1 if key == "predators" else 0) for r in on))
    for key in ("population", "oxygenPpm", "defensePermille"):
        diff = [a[key]-b[key] for a, b in zip(on, off, strict=True)]
        print(key, min(diff), max(diff), "decreased", sum(x < 0 for x in diff))


if __name__ == "__main__":
    main()
