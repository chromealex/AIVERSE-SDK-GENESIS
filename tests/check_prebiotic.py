"""Audit prebiotic ancestry, founding, conservation and old schema replay."""
import argparse
import hashlib
import json
from pathlib import Path

from check_biomass import _divide
from check_nutrients import audit_nutrients
from check_prebiotic_ledger import audit_prebiotic_ledger
from check_pulses import PAIR, invoke


LIMITS = dict(prebiotic=1, abioticPermille=1000, assemblyPermille=1000,
              copyingPermille=1000, fidelityPermille=1000, decayPermille=1000,
              selectionPermille=1000, assemblySteps=512, transferToLife=1)


def audit(data):
    rows, cfg = data["history"], data["settings"]
    assert data["schema"] == 19 and data["experiment"] == "earthPrebiotic"
    assert data["elementBalance"] and data["energyResidualJ"] == data["sinkResidualMilliJ"] == 0
    audit_prebiotic_ledger(rows, cfg)
    audit_nutrients(rows, cfg)
    if not cfg["prebiotic"]:
        return
    assembly = copy = exact = population = -1
    streak = longest = depth = founding = region = 0
    classes = [0, 0, 0]
    extinct = False
    for t, row in enumerate(rows):
        q = row["prebiotic"]
        active = bool(t and population < 0 and cfg["assemblyPermille"] and
                      (assembly < 0 or t-assembly < cfg["assemblySteps"]))
        assert q["assemblyActive"] == active and (active or not q["assembled"])
        old = rows[t-1]["prebiotic"] if t else q
        assert sum(q["copiesByClass"]) == q["copied"]
        assert q["copied"] <= old["boundMmol"] - q["decayed"]
        for i in range(3):
            assert 0 <= q["copiesByClass"][i] <= old["counts"][i]
            assert 0 <= q["classDepth"][i] <= old["classDepth"][i]+1
            if not q["counts"][i]:
                assert not q["classDepth"][i]
        assert q["boundMmol"] <= 128 and q["depth"] == max(q["classDepth"])
        if q["assembled"] and assembly < 0:
            assembly = t
        if q["copied"] and copy < 0:
            copy = t
            assert 0 < assembly < copy
        if q["exact"] and exact < 0:
            exact = t
        assert (q["firstAssembly"], q["firstCopy"], q["firstExact"]) == (assembly, copy, exact)
        streak = streak+1 if not active and q["exact"] else 0
        longest = max(longest, streak)
        assert (streak, longest) == (q["noAssemblyStreak"], q["longestNoAssemblyStreak"])
        count = row["planet"]["population"]
        if population > 0 and not count:
            extinct = True
        if extinct:
            assert not count
        if q["transferredMmol"]:
            assert population < 0 and cfg["transferToLife"] and cfg["assimilationPermille"]
            assert streak >= 4 and t >= assembly + cfg["assemblySteps"] + 3
            population, founding, region = t, q["foundingDepth"], q["foundingRegion"]
            assert 3 <= founding <= old["depth"]+1 and 1 <= region <= 64
            assert count == row["lines"][1]["count"] > 0
            classes = q["founderClasses"]
            assert sum(classes) == q["transferredMmol"] >= 4 and not q["boundMmol"]
            if cfg["membranes"]:
                assert row["membranes"]["sharesPpm"] == _divide(10**6, [c*10**6 for c in classes])
        depth = max(depth, q["depth"], founding)
        assert q["maxDepth"] == depth
        assert (q["firstPopulation"], q["foundingDepth"], q["foundingRegion"]) == (population, founding, region)
        assert q["founderClasses"] == classes
        if population < 0:
            assert all(line["bornAt"] < 0 for line in row["lines"])
        else:
            assert not q["boundMmol"] and (t == population or not q["inputMmol"])
    assert data["events"]["firstLife"] == population


def controls(bridge):
    hashes = []

    def checked(**inputs):
        response = invoke(bridge, dict(inputs, interval=1), "earth-prebiotic")
        assert response.returncode == 0, (inputs, response.stderr)
        data = json.loads(response.stdout)
        audit(data)
        hashes.append(hashlib.sha256(response.stdout.encode()).digest())
        return data

    base = checked()
    rows = base["history"]
    assert len(rows) == 513 and base == checked()
    assert rows[:121] == checked(generations=120)["history"]
    last = rows[-1]["prebiotic"]
    assert last["firstPopulation"] > 0 and not rows[-1]["planet"]["population"]
    sparse = json.loads(invoke(bridge, dict(interval=512), "earth-prebiotic").stdout)
    for t in (last["firstAssembly"], last["firstCopy"], last["firstExact"],
              last["firstAssembly"]+base["settings"]["assemblySteps"], last["firstPopulation"]):
        assert rows[t] in sparse["history"]
    for key in ("assemblyPermille", "copyingPermille", "fidelityPermille", "abioticPermille",
                "chemicalCapacity", "assimilationPermille", "transferToLife", "waterPermille"):
        end = checked(**{key: 0})["history"][-1]["prebiotic"]
        assert end["firstPopulation"] == -1, key
        if key == "fidelityPermille":
            assert end["firstCopy"] > 0 and end["maxDepth"] == 0
        if key == "copyingPermille":
            assert end["firstAssembly"] > 0 and end["firstCopy"] == -1
    for cfg in (dict(assemblySteps=512), dict(decayPermille=1000)):
        assert checked(**cfg)["events"]["firstLife"] == -1
    assert all(not r["oxygenPpm"] for r in checked(lightPermille=0)["history"])
    slower = checked(mobilityPermille=500, mapInterval=1)
    assert slower["events"]["firstOxygen"] > slower["events"]["firstLife"] > 0
    assert slower["history"][-1]["planet"]["population"] > 0
    checked(mobilityPermille=0)
    checked(transferToLife=0, selectionPermille=0)
    checked(ventReservePermille=0, chemosynthesisPermille=0, membranes=0, oceanOxygen=0, nutrientCycles=0)
    checked(seed=8, pulses=PAIR)
    checked(decayPermille=0, fidelityPermille=1000, assemblySteps=1, assemblyPermille=1000)
    checked(chemicalCapacity=10000, abioticPermille=1000, co2Stock=10)
    disabled = checked(prebiotic=0)
    old = json.loads(invoke(bridge, dict(interval=1), "earth-origins").stdout)
    assert old["schema"] == 18
    for key in ("schema", "experiment"):
        del disabled[key], old[key]
    for key in LIMITS:
        del disabled["settings"][key]
    assert disabled == old
    for key, limit in LIMITS.items():
        for value in (0 if key == "assemblySteps" else -1, limit+1):
            result = invoke(bridge, {key: value}, "earth-prebiotic")
            assert result.returncode == 1 and result.stderr and not result.stdout
    return hashes


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    folder = parser.parse_args().native
    runs = [controls(folder / f"specimens{mode}") for mode in (0, 1)]
    assert runs[0] == runs[1]
    print(len(runs[0]), "matching histories per mode, ancestry, budgets, founding and schema 18")
