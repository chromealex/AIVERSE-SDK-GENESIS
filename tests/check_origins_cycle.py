"""Audit coupled hydrothermal production, oxygen, membrane work and element ledgers."""
import argparse
import hashlib
import json
from pathlib import Path

from check_biomass import audit_biomass
from check_exchange import audit_exchange
from check_geochemistry import balance, sink_energy
from check_hydrothermal import audit_hydrothermal
from check_nutrients import audit_nutrients
from check_pulses import PAIR, invoke


LIMITS = dict(ventReservePermille=1000, ventRatePermille=1000, chemosynthesisPermille=1000,
              membranes=1, membraneVariationPermille=1000, oceanOxygen=1,
              nutrientCycles=1, nutrientRecyclingPermille=1000)


def audit(data):
    rows, cfg = data["history"], data["settings"]
    assert data["schema"] == 18 and data["experiment"] == "earthOrigins"
    assert data["elementBalance"] and data["energyResidualJ"] == data["sinkResidualMilliJ"] == 0
    for check in (audit_nutrients, audit_hydrothermal, audit_exchange, audit_biomass):
        check(rows, cfg)
    c, fe, h, o, p = balance(rows[0])
    for prev, row in zip(rows, rows[1:]):
        geo = row["geology"]
        co2, h2 = geo["externalCO2Mmol"], geo["externalH2Mmol"]
        dissolved = row.get("oceanOxygen", {}).get("totalMmol", 0)
        assert balance(row) == (c+co2, fe, h+2*h2, o+2*co2-2*dissolved, p+geo["externalPMmol"])
        work = row["dissipatedJ"] + row["aerobicJ"] + row["anaerobicJ"] - row["lightJ"]
        assert row["potentialJ"] + work == prev["potentialJ"] - 394*geo["addedCO2Mmol"]
        assert geo["sinkPotentialMilliJ"] == sink_energy(geo)
        assert row["aerobicJ"] == 394*row["oxidizedMmol"]
        m = row.get("membranes")
        if m:
            assert m["usefulJ"] + m["costJ"] == m["workJ"] == row["aerobicJ"] + row["anaerobicJ"]
        if not cfg["lightPermille"] or not cfg["photoCapacity"]:
            assert not row["lightJ"] and not row["fixedMmol"]
        oxygen = row["oxygenPpm"]
        assert oxygen + dissolved == rows[0]["oxygenPpm"] + row["oxygenation"]["producedMmol"] - row["oxygenation"]["consumedMmol"]


def controls(bridge):
    hashes = []

    def checked(**inputs):
        response = invoke(bridge, dict(inputs, interval=1), "earth-origins")
        assert response.returncode == 0, (inputs, response.stderr)
        d = json.loads(response.stdout)
        assert all(d["settings"][k] == v for k, v in inputs.items()
                   if not isinstance(v, (list, dict)))
        audit(d)
        hashes.append(hashlib.sha256(response.stdout.encode()).digest())
        return d

    full = checked()
    assert full == checked() and full["history"][:121] == checked(generations=120)["history"]
    first = full["history"][-1]["hydrothermal"]["firstFixation"]
    sparse = json.loads(invoke(bridge, dict(interval=512), "earth-origins").stdout)
    assert first > 0 and full["history"][first] in sparse["history"]
    dark = checked(lightPermille=0)["history"]
    assert all(not r["oxygenPpm"] and not r["oceanOxygen"]["totalMmol"] for r in dark)
    assert dark[-1]["biomass"]["livingMmol"][1] > 0
    assert sum(r["hydrothermal"]["fixedMmol"] for r in dark) > 0
    for change in (dict(chemosynthesisPermille=0), dict(hydrogenStock=0), dict(waterPermille=0),
                   dict(ventRatePermille=0, ventReservePermille=1000), dict(assimilationPermille=0),
                   dict(elements={"N": 0}), dict(elements={"S": 0})):
        rows = checked(lightPermille=0, **change)["history"]
        assert all(not r["hydrothermal"]["fixedMmol"] and not sum(r["biomass"]["livingMmol"]) for r in rows)
    inert = checked(lightPermille=0, chemicalCapacity=0)["history"]
    assert all(not r["anaerobicJ"] and r["h2Mmol"] == inert[0]["h2Mmol"] for r in inert)
    still = checked(currentPermille=0)["history"]
    assert max(r["oceanOxygen"]["surfaceMmol"] for r in still) > 0
    assert all(not r["oceanOxygen"]["deepMmol"] for r in still)
    finite = checked(lightPermille=0, ventReservePermille=0, hydrogenStock=20000)["history"]
    assert max(r["biomass"]["livingMmol"][1] for r in finite) > 0
    assert not finite[-1]["h2Mmol"] and not sum(finite[-1]["biomass"]["livingMmol"])
    end_work = max(r["tick"] for r in finite if r["anaerobicJ"])
    end_life = max(r["tick"] for r in finite if sum(r["biomass"]["livingMmol"]))
    assert 0 < end_work < end_life < 512
    assert all(r["h2Mmol"] == 0 and not r["hydrothermal"]["fixedMmol"] for r in finite[end_work+1:])
    checked(nutrientCycles=0, membranes=0)
    checked(oceanOxygen=0, pulses=PAIR)
    checked(photoCapacity=0, ventReservePermille=1000, ventRatePermille=1000)
    checked(exposedIronPermille=10, ironReleasePermille=1, currentPermille=1)
    checked(oxygenPpm=50000, settlingPermille={"N": 2, "S": 1}, releasePermille={"N": 5, "S": 8})
    checked(chemosynthesisPermille=1000, chemicalCapacity=10000, co2Stock=10, generations=100)
    checked(membraneVariationPermille=0, nutrientRecyclingPermille=0)
    disabled = checked(chemosynthesisPermille=0, ventReservePermille=0, membranes=0, oceanOxygen=0, nutrientCycles=0)
    old = json.loads(invoke(bridge, dict(interval=1), "earth-carbon").stdout)
    assert old["schema"] == 17
    for key in ("schema", "experiment"):
        del disabled[key], old[key]
    for key in LIMITS:
        del disabled["settings"][key]
    assert disabled == old

    def reject(request):
        result = invoke(bridge, request, "earth-origins")
        assert result.returncode == 1 and result.stderr and not result.stdout, request

    for key, limit in LIMITS.items():
        reject({key: -1})
        reject({key: limit + 1})
    reject(dict(biomass=0, respirationEvolution=0))
    reject('{"membranes":0,"membranes":1}')
    return hashes


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    folder = parser.parse_args().native
    runs = [controls(folder / f"specimens{mode}") for mode in (0, 1)]
    assert runs[0] == runs[1]
    print(len(runs[0]), "matching histories per mode, H2, C, O2, Fe, P, N, S, energy and schema 17")
