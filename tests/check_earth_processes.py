"""Replay schema 20, including all 64 compartments and both clocks."""
import argparse
import hashlib
import json
from pathlib import Path

from check_carbonate_map import audit_carbonate_map
from check_regional_work import audit_regional_work
from check_nutrients import audit_nutrients
from check_prebiotic_ledger import audit_prebiotic_ledger
from check_pulses import PAIR, invoke


LIMITS = dict(processes=(0, 1), chemistrySteps=(1, 16), copySteps=(1, 16), sourceRegion=(0, 64),
              outletPermille=(0, 1000), resourceMixPermille=(0, 1000), conversionPermille=(0, 1000),
              solutionVolumeL=(1000, 100000000), alkalinityMicroEqL=(0, 10000),
              carbonateEnabled=(0, 1), workLimitEnabled=(0, 1))


def allocate(n, weights, tick):
    total = sum(weights)
    if not n:
        return [0]*64
    carry = total*((37*tick+32) % 64)//64
    shares = []
    for weight in weights:
        amount, carry = divmod(n*weight + carry, total)
        shares.append(amount)
    assert sum(shares) == n
    return shares


def opening(old, total, area, mix, tick):
    present = [v if a else 0 for v, a in zip(old, area, strict=True)]
    keep = min(sum(present), total)*(1000-mix)//1000
    return [x+y for x, y in zip(allocate(keep, present, tick), allocate(total-keep, area, tick), strict=True)]


def audit(data):
    assert data["schema"] == 20 and data["experiment"] == "earthProcesses"
    assert data["elementBalance"] and data["energyResidualJ"] == data["sinkResidualMilliJ"] == 0
    cfg, rows = data["settings"], data["history"]
    audit_prebiotic_ledger(rows, cfg)
    audit_nutrients(rows, cfg)
    if not cfg["processes"]:
        assert all("processes" not in r for r in rows)
        return
    audit_carbonate_map(rows, cfg)
    audit_regional_work(rows, cfg)
    source = copies = 0
    for tick in range(1, len(rows)):
        row, prev = rows[tick], rows[tick-1]
        q, p, last = row["prebiotic"], row["processes"], prev["processes"]
        vent, g = row["hydrothermal"], row["geology"]
        if prev["prebiotic"]["firstPopulation"] < 0:
            copies += cfg["copySteps"]
        assert p["tick"] == tick and p["chemicalTicks"] == tick*cfg["chemistrySteps"]
        assert p["copyTicks"] == copies and q["maxDepth"] <= copies
        land = [line.count("#") for line in row["continents"]["map"].splitlines()]
        area = land + [64-n for n in land]
        fields = row["regional"]
        wet = [a*v for a, v in zip(area, fields["landLiquidPermille"]+fields["oceanLiquidPermille"], strict=True)]
        if cfg["sourceRegion"]:
            source = cfg["sourceRegion"]
        elif prev["prebiotic"]["firstAssembly"] < 0:
            source = wet.index(max(wet))+1 if sum(wet) else 0
        assert p["source"] == source
        if q["transferredMmol"]:
            assert q["foundingRegion"] == source and q["firstPopulation"] == tick
        c = prev["co2Mmol"] + g["addedCO2Mmol"]
        h = prev["h2Mmol"] - vent["reserveMmol"]
        mix = cfg["resourceMixPermille"]
        assert p["openingC"] == opening(last["remainingC"], c, area, mix, tick)
        assert p["openingH2"] == opening(last["remainingH2"], h, area, mix, tick)
        assert c == sum(p[k] for k in ("freeMmol", "bicarbonateMmol", "carbonateMmol", "unresolvedMmol"))
        assert sum(p["freeC"]) == p["freeMmol"]
        assert sum(p["fixedC"]) == vent["fixedMmol"] and sum(p["methaneC"]) == row["reducedMmol"]
        assert sum(p["capacity"]) <= cfg["chemicalCapacity"]
        assert sum(p["valid"]) == p["validSites"] <= p["wetSites"] <= 64
        assert sum(p["workJ"]) == p["usableJ"] == row["anaerobicJ"]-p["unavailableJ"]
        assert p["unavailableJ"] >= 0
        assert p["sourceWorkJ"] == (p["workJ"][source-1] if source else 0)
        assert p["sourceInputMmol"] == (p["fixedC"][source-1] if source else 0)
        assert q["workSpentJ"] <= p["sourceWorkJ"]
        assert q["assembled"]+q["copied"] <= p["sourceInputMmol"]
        for k in range(64):
            fixed, reduced = p["fixedC"][k], p["methaneC"][k]
            assert min(fixed, reduced) >= 0 and fixed+reduced <= p["capacity"][k]
            assert p["remainingC"][k] == p["openingC"][k]-fixed-reduced >= 0
            assert p["remainingH2"][k] == p["openingH2"][k]-2*fixed-4*reduced >= 0
            assert 0 <= p["workJ"][k] <= 80*fixed + 131*reduced
            if not wet[k] or not p["valid"][k]:
                assert not fixed and not reduced and not p["workJ"][k]


def controls(bridge):
    hashes = []

    def checked(**request):
        response = invoke(bridge, dict(request, interval=1, mapInterval=1), "earth-processes")
        assert response.returncode == 0, (request, response.stderr)
        hashes.append(hashlib.sha256(response.stdout.encode()).digest())
        d = json.loads(response.stdout)
        audit(d)
        return d

    full = checked()
    assert full["history"][:65] == checked(generations=64)["history"]
    assert full == checked()
    assert full["events"]["firstLife"] == -1
    assert checked(workLimitEnabled=0)["events"]["firstLife"] > 0
    assert checked(sourceRegion=47, mobilityPermille=500)["history"][-1]["planet"]["population"] > 0
    for cfg in (dict(chemistrySteps=1, copySteps=1), dict(chemistrySteps=16, copySteps=16),
                dict(sourceRegion=64, resourceMixPermille=0, pulses=PAIR),
                dict(resourceMixPermille=1000, outletPermille=0),
                dict(carbonateEnabled=0, membranes=0, nutrientCycles=0, oceanOxygen=0),
                dict(alkalinityMicroEqL=3500), dict(chemicalCapacity=10000, co2Stock=10),
                dict(transferToLife=0, abioticPermille=1000)):
        checked(**cfg)
    for cfg in (dict(waterPermille=0), dict(solutionVolumeL=1000), dict(conversionPermille=0)):
        assert all(not row["processes"]["usableJ"] for row in checked(**cfg)["history"])
    old = json.loads(invoke(bridge, dict(interval=1, mapInterval=1), "earth-prebiotic").stdout)
    off = checked(processes=0)
    for key in LIMITS:
        del off["settings"][key]
    for key in ("schema", "experiment"):
        del off[key], old[key]
    assert off == old
    for key, (low, high) in LIMITS.items():
        for v in (low-1, high+1):
            p = invoke(bridge, {key: v}, "earth-processes")
            assert p.returncode == 1 and p.stderr and not p.stdout
    return hashes


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    native = parser.parse_args().native
    runs = [controls(native / f"specimens{mode}") for mode in (0, 1)]
    assert runs[0] == runs[1]
    print(len(runs[0]), "matching histories per mode, regional flows, clocks, work, schema 19")
