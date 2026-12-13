#!/usr/bin/env python3
"""Compare matched Earth histories and neutral copying in GENESIS schema 19."""
import argparse
import csv
import io
import json
from pathlib import Path
import subprocess


OUT = Path(__file__).resolve().parents[1] / "docs" / "prebiotic.csv"
SEEDS = (42, *range(1, 16))
PAIRS = {
    "base": {},
    "half_mobility": {"mobilityPermille": 500},
    "zero_mobility": {"mobilityPermille": 0},
    "isolated": {"transferToLife": 0},
    "neutral": {"transferToLife": 0, "selectionPermille": 0},
    "no_copy": {"copyingPermille": 0},
}
CONTROLS = {
    "no_input": {"abioticPermille": 0},
    "no_work": {"chemicalCapacity": 0},
    "no_assembly": {"assemblyPermille": 0},
    "no_exact": {"fidelityPermille": 0},
    "no_decay": {"decayPermille": 0},
    "continuous": {"assemblySteps": 512},
    "dark": {"lightPermille": 0},
    "no_impacts": {"bombardmentPermille": 0},
    "no_eruptions": {"eruptionPermille": 0},
    "no_migration": {"migrationPermille": 0},
    "without_selection": {"selectionPermille": 0},
}


def simulate(bridge, case, seed, controls):
    request = dict(controls, seed=seed, interval=1, mapInterval=1)
    raw = subprocess.check_output([bridge.resolve(), json.dumps(request), "--earth-prebiotic"])
    data = json.loads(raw)
    rows = data["history"]
    assert data["schema"] == 19 and len(rows) == 513 and data["elementBalance"]
    assert data["energyResidualJ"] == data["sinkResidualMilliJ"] == 0
    q = [row["prebiotic"] for row in rows]
    end = q[-1]
    first = end["firstPopulation"]
    population = [row["planet"]["population"] for row in rows]
    lost = next((t for t, n in enumerate(population) if 0 < first < t and not n), -1)
    assert lost < 0 or not any(population[lost:])
    assert first == next((i for i, size in enumerate(population) if size), -1)
    region = end["foundingRegion"]
    wet_loss = -1
    if region:
        medium = "land" if region <= 32 else "ocean"
        band = (region-1) % 32
        wet_loss = next((r["tick"] for r in rows[first:]
                         if not r["regional"][medium+"LiquidPermille"][band]), -1)
    record = dict(case=case, seed=seed, assembly=end["firstAssembly"], copy=end["firstCopy"],
                  exact=end["firstExact"], maxDepth=end["maxDepth"],
                  streak=end["longestNoAssemblyStreak"], firstPopulation=first, lost=lost,
                  region=region, firstDry=wet_loss, moved=sum(r["ecosystems"]["moved"] for r in rows),
                  firstPhoto=rows[-1]["lines"][0]["bornAt"], firstOxygen=data["events"]["firstOxygen"],
                  multicellular=data["events"]["multicellular"], transferred=sum(p["transferredMmol"] for p in q),
                  peakPopulation=max(population), finalPopulation=population[-1],
                  finalBound=end["boundMmol"], peakBound=max(p["boundMmol"] for p in q),
                  finalOxygen=rows[-1]["oxygenPpm"], criterion=int(data["criterionNow"]))
    for key in ("assembled", "copied", "errors", "decayed", "workSpentJ"):
        record[key] = sum(p[key] for p in q)
    # Once assembly closes, score each parent class per opening unit and tick.
    # Include failed opportunities and losses, exclude ticks after transfer.
    window = [(a, b) for a, b in zip(q, q[1:])
              if a["firstAssembly"] >= 0 and not b["assemblyActive"] and a["firstPopulation"] < 0]
    for i, name in enumerate(("fast", "middle", "persistent")):
        record[name+"Exposure"] = sum(a["counts"][i] for a, b in window)
        record[name+"Copies"] = sum(b["copiesByClass"][i] for a, b in window)
    return record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    records = [simulate(args.bridge, name, seed, cfg)
               for seed in SEEDS for name, cfg in PAIRS.items()]
    records += [simulate(args.bridge, name, 42, cfg) for name, cfg in CONTROLS.items()]
    buf = io.StringIO()
    writer = csv.DictWriter(buf, records[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(records)
    content = buf.getvalue().encode()
    if args.write:
        OUT.write_bytes(content)
    elif OUT.read_bytes() != content:
        raise SystemExit("Prebiotic study drift")
    print(len(records), "prebiotic histories")
    for name in PAIRS:
        group = [r for r in records if r["case"] == name]
        print(name, "founded", sum(r["firstPopulation"] > 0 for r in group),
              "surviving", sum(r["finalPopulation"] > 0 for r in group))
        if name in ("isolated", "neutral"):
            for profile in ("fast", "middle", "persistent"):
                print(profile, sum(r[profile+"Copies"] for r in group),
                      "/", sum(r[profile+"Exposure"] for r in group))


if __name__ == "__main__":
    main()
