"""Audit the coupled carbon ledger at every tick and compare both native packages."""
import argparse
import hashlib
import json
from pathlib import Path

from check_biomass import audit_biomass
from check_geochemistry import sink_energy
from check_pulses import PAIR, invoke
from check_respiration import audit_respiration
from check_transitions import audit_oxygen
from check_volcanic_flux import audit_volcanic

LIMITS = dict(organicBurialPermille=1000, biomass=1, respirationEvolution=1, assimilationPermille=1000,
              respirationVariationPermille=1000, earlyH2Permille=1000, lateH2Permille=1000,
              volcanicCO2Mmol=100000, volcanicH2Mmol=100000)


def audit(data):
    rows, cfg = data["history"], data["settings"]
    assert data["schema"] == 17 and data["experiment"] == "earthCarbon"
    assert data["elementBalance"] and data["energyResidualJ"] == data["sinkResidualMilliJ"] == 0
    for check in (audit_volcanic, audit_biomass, audit_respiration, audit_oxygen):
        check(rows, cfg)
    carry = 0
    for prev, row in zip(rows, rows[1:]):
        t = row["tick"]
        g, old = row["geology"], prev["geology"]
        fixed, oxidized = row["fixedMmol"], row["oxidizedMmol"]
        burial, uplift = g["burialFluxMmol"], g["returnedCMmol"]
        assert row["cMmol"] - prev["cMmol"] == fixed - oxidized - burial + uplift
        assert g["buriedCMmol"] - old["buriedCMmol"] == burial - uplift
        assert g["rockCO2Mmol"] - old["rockCO2Mmol"] == g["weatheredCO2Mmol"] - g["returnedCO2Mmol"]
        work = row["dissipatedJ"] + row["aerobicJ"] + row["anaerobicJ"] - row["lightJ"]
        assert row["potentialJ"] + work == prev["potentialJ"] - 394 * g["addedCO2Mmol"]
        assert sink_energy(g) == g["sinkPotentialMilliJ"]
        if cfg["biomass"]:
            m = row["biomass"]
            live = m["livingMmol"][0]
            empty = 4 * row["lines"][0]["count"] - live
            active = (1000 * live + empty * cfg["assimilationPermille"]) // 4000
            assert row["ecosystems"]["photoActivity"] == min(active, m["photoPotentialPermille"])
            opening = prev["biomass"]["detritusMmol"]
            assert 0 <= oxidized + burial <= opening
            stock = opening - oxidized
            activity = min(1000, sum(line["count"] for line in prev["lines"]))
            rate = row["liquidPermille"][0] * activity * cfg["organicBurialPermille"] // 100
            expected, carry = divmod(stock * rate + carry, 10**9)
            if expected == stock:
                carry = 0
            assert burial == expected, (t, burial, expected)
            web = row.get("foodWeb", {})
            if web.get("foundedHerbivores") or web.get("foundedPredators"):
                assert prev["biomass"]["supportPermille"] >= 100
                if cfg["respirationEvolution"]:
                    assert prev["respiration"]["supportPermille"] >= 100


def controls(bridge):
    hashes = []

    def checked(**inputs):
        response = invoke(bridge, dict(inputs, interval=1), "earth-carbon")
        assert response.returncode == 0, (inputs, response.stderr)
        d = json.loads(response.stdout)
        assert all(d["settings"][k] == v for k, v in inputs.items() if k != "pulses")
        audit(d)
        hashes.append(hashlib.sha256(response.stdout.encode()).digest())
        return d

    full = checked()
    assert full == checked() and full["history"][:101] == checked(generations=100)["history"]
    first = full["history"][-1]["respiration"]["firstAerobicWork"]
    sparse = json.loads(invoke(bridge, dict(interval=512), "earth-carbon").stdout)
    assert first > 0 and full["history"][first] in sparse["history"]
    dry = checked(waterPermille=0)
    assert all(not sum(r["biomass"]["livingMmol"]) for r in dry["history"])
    zero = checked(assimilationPermille=0)
    assert all(not sum(r["biomass"]["livingMmol"]) and not r["aerobicJ"] and not r["fixedMmol"] and not r["oxygenPpm"]
               for r in zero["history"])
    assert not checked(organicBurialPermille=0)["history"][-1]["geology"]["buriedCMmol"]
    assert checked(burialPermille=0)["history"][-1]["geology"]["buriedCMmol"] > 0
    checked(assimilationPermille=100, organicBurialPermille=1000)
    assert not any(r["aerobicJ"] for r in checked(respirationVariationPermille=0)["history"])
    checked(earlyH2Permille=0, lateH2Permille=1000, volcanicH2Mmol=3, pulses=PAIR)
    checked(earlyH2Permille=1000, lateH2Permille=1000, volcanicCO2Mmol=0, volcanicH2Mmol=100000)
    checked(feedingPermille=0)
    checked(respirationEvolution=0)
    checked(photoCapacity=2500, exposedIronPermille=10, ironReleasePermille=1)
    # Matched controls for the two drops reported in the seed 8 case.
    episodes = checked(seed=8)["history"]
    drops = [t for t in range(1, len(episodes)) if episodes[t-1]["oxygenPpm"] >= 3 > episodes[t]["oxygenPpm"]]
    assert drops == [478, 481]
    for t in drops:
        gas = episodes[t]["geology"]
        assert gas["eruptions"] == 1 and gas["hydrogenSinkMmol"] > episodes[t]["fixedMmol"]
    for change in (dict(eruptionPermille=0), dict(volcanicCO2Mmol=0, volcanicH2Mmol=0)):
        assert checked(seed=8, **change)["history"][-1]["oxygenation"]["drops"] == 0
    disabled = checked(biomass=0, respirationEvolution=0, volcanicH2Mmol=0, volcanicCO2Mmol=0)
    old = json.loads(invoke(bridge, dict(interval=1), "earth-complexity").stdout)
    assert old["schema"] == 16
    for key in ("schema", "experiment"):
        del disabled[key], old[key]
    for key in LIMITS:
        del disabled["settings"][key]
    assert disabled == old

    def reject(request):
        result = invoke(bridge, request, "earth-carbon")
        assert result.returncode == 1 and result.stderr and not result.stdout, request

    for key, limit in LIMITS.items():
        reject({key: -1})
        reject({key: limit + 1})
    reject(dict(biomass=0))
    reject(dict(cycles=0))
    reject(dict(co2Stock=950000, volcanicCO2Mmol=50000))
    reject('{"volcanicH2Mmol":0,"volcanicH2Mmol":1}')
    return hashes


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    folder = parser.parse_args().native
    runs = [controls(folder / f"specimens{mode}") for mode in (0, 1)]
    assert runs[0] == runs[1]
    print(len(runs[0]), "matching histories per mode, finite carbon, oxygen, energy, gas sources and schema 16")
