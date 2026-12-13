"""Audit independent source histories, regional transfers and schema 20 replay."""
import argparse
import hashlib
import json
from pathlib import Path

from check_air_sea import audit_air_sea
from check_marine_carbonate import audit_marine_carbonate
from check_nutrients import audit_nutrients
from check_prebiotic_ledger import _redox, _biomass
from check_pulses import PAIR, invoke


NEW = "marine salinityMilli exchangePermille initialAirPermille sourceRegion2 sourceRegion3 sourceRegion4".split()


def audit(data):
    assert data["schema"] == 21 and data["experiment"] == "earthOcean"
    assert data["elementBalance"] and data["energyResidualJ"] == data["sinkResidualMilliJ"] == 0
    rows, cfg = data["history"], data["settings"]
    audit_air_sea(rows, cfg)
    audit_marine_carbonate(rows, cfg)
    audit_nutrients(rows, cfg)
    if not cfg["marine"]:
        return
    configured = sorted(v for key, v in cfg.items() if key.startswith("sourceRegion") and v)
    stocks, first, windows = {}, {}, {}
    locked = 0
    for tick, row in enumerate(rows):
        p, q, s = row["processes"], row["prebiotic"], row["marine"]["sources"]
        regions = [a["region"] for a in s]
        assert len(regions) == len(set(regions)) <= 4
        if configured:
            assert regions == configured
        elif locked:
            assert regions == [locked]
        assert sum(p["capacity"]) <= cfg["chemicalCapacity"]
        assert p["usableJ"] == sum(p["workJ"]) == row["anaerobicJ"]-p["unavailableJ"]
        assert p["unavailableJ"] >= 0
        for k in range(64):
            fixed, reduced = p["fixedC"][k], p["methaneC"][k]
            assert min(fixed, reduced) >= 0 and fixed+reduced <= p["capacity"][k]
            assert p["remainingH2"][k] == p["openingH2"][k]-2*fixed-4*reduced >= 0
            assert 0 <= p["workJ"][k] <= 80*fixed + 131*reduced
        old_bound = sum(stocks.values())
        for a in s:
            region = a["region"]
            k = region-1
            if not configured and a["firstAssembly"] > 0:
                locked = region
            opening = stocks.get(region, 0)
            new = a["assembled"]+a["copied"]
            assert a["inputMmol"] == (0 if region in first else p["fixedC"][k])
            assert new <= a["inputMmol"]
            assert a["exact"]+a["errors"] == a["copied"]
            assert a["workJ"] == p["workJ"][k] >= a["workSpentJ"]
            assert a["workSpentJ"] == 400*a["assembled"]+300*a["copied"]
            assert a["releasedMmol"] == a["inputMmol"]-new+a["decayed"]
            available = opening+new-a["decayed"]
            assert 0 <= available <= 128
            windows[region] = windows.get(region, 0)+1 if not a["assemblyActive"] and a["exact"] else 0
            assert a["noAssemblyStreak"] == windows[region]
            if a["transferredMmol"]:
                assert region not in first and cfg["transferToLife"] and cfg["assimilationPermille"]
                assert a["quota"] == available//4 > 0 and windows[region] >= 4
                assert a["maxDepth"] >= 3 and a["transferredMmol"] == available
                assert 0 < a["founderCarbonMmol"] <= min(available, 4*row["ecosystems"]["chemical"][k])
                first[region] = tick
            else:
                assert a["founderCarbonMmol"] == 0
            assert a["firstPopulation"] == first.get(region, -1)
            stocks[region] = available-a["transferredMmol"]
            assert stocks[region] == sum(a["counts"]) == a["boundMmol"]
        for key in ("assembled", "copied", "decayed", "inputMmol", "workSpentJ", "boundMmol",
                    "releasedMmol", "transferredMmol", "founderCarbonMmol", "exact", "errors"):
            assert sum(a[key] for a in s) == q[key], (tick, key)
        assert q["firstPopulation"] == min(first.values(), default=-1)
        if not first:
            assert not row["planet"]["population"] and not any(row["biomass"]["livingMmol"])
        if not tick:
            continue
        prev = rows[tick-1]
        g, b = row["geology"], row["biomass"]
        dark = row["hydrothermal"]["fixedMmol"]
        assert q["inputMmol"] <= dark
        _redox(row, prev, dark, q["workSpentJ"]+p["unavailableJ"])
        supply = (prev["biomass"]["detritusMmol"]-g["burialFluxMmol"]-row["oxidizedMmol"]+
                  g["returnedCMmol"]+row["fixedMmol"]+dark+old_bound-q["boundMmol"]-q["founderCarbonMmol"])
        _biomass(row, prev, supply, q["founderCarbonMmol"], cfg["assimilationPermille"])
        assert b["detritusMmol"]+sum(b["livingMmol"])+q["boundMmol"] == row["cMmol"]
    assert data["events"]["firstLife"] == min(first.values(), default=-1)


def controls(bridge):
    hashes = []

    def checked(**extra):
        request = dict(extra, interval=1, mapInterval=1)
        response = invoke(bridge, request, "earth-ocean")
        assert response.returncode == 0, (extra, response.stderr)
        hashes.append(hashlib.sha256(response.stdout.encode()).digest())
        data = json.loads(response.stdout)
        audit(data)
        return data

    full = checked()
    assert full["history"][:65] == checked(generations=64)["history"]
    pair = dict(sourceRegion=47, sourceRegion2=53, chemicalCapacity=80)
    two = checked(**pair)
    assert two == checked(**pair)
    assert two["history"] == checked(sourceRegion=53, sourceRegion2=47, chemicalCapacity=80)["history"]
    times = [s["firstPopulation"] for s in two["history"][-1]["marine"]["sources"]]
    assert len(set(times)) == 2 and min(times) > 0
    sparse = json.loads(invoke(bridge, dict(pair, interval=512), "earth-ocean").stdout)
    assert set(times) <= {r["tick"] for r in sparse["history"]}
    simultaneous = checked(sourceRegion=47, sourceRegion2=48, chemicalCapacity=40, copySteps=1)
    times = [s["firstPopulation"] for s in simultaneous["history"][-1]["marine"]["sources"]]
    assert times[0] == times[1] > 0
    for cfg in (dict(pair, sourceRegion3=40, sourceRegion4=56), dict(pair, transferToLife=0),
                dict(pair, copyingPermille=0), dict(sourceRegion=47, salinityMilli=0),
                dict(chemicalCapacity=0), dict(waterPermille=0), dict(exchangePermille=0, pulses=PAIR),
                dict(initialAirPermille=1000, exchangePermille=0), dict(initialAirPermille=0, exchangePermille=1000),
                dict(sourceRegion=1, salinityMilli=40000), dict(chemistrySteps=1, carbonateEnabled=0)):
        checked(**cfg)
    off = checked(marine=0)
    old = json.loads(invoke(bridge, dict(interval=1, mapInterval=1), "earth-processes").stdout)
    for key in NEW:
        del off["settings"][key]
    for key in ("schema", "experiment"):
        del off[key], old[key]
    assert off == old
    for request in (dict(marine=2), dict(initialAirPermille=1001), dict(exchangePermille=-1),
                    dict(sourceRegion=47, sourceRegion2=65), dict(processes=0),
                    dict(sourceRegion=1, sourceRegion2=2, sourceRegion3=3, sourceRegion4=2)):
        p = invoke(bridge, request, "earth-ocean")
        assert p.returncode == 1 and p.stderr and not p.stdout
    return hashes


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    folder = parser.parse_args().native
    runs = [controls(folder / f"specimens{mode}") for mode in (0, 1)]
    assert runs[0] == runs[1]
    print(len(runs[0]), "matching histories per mode, independent origins, marine chemistry, schema 20")
