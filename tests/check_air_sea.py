"""Audit finite air and dissolved CO2 histories, including regional Weiss equilibria."""
import argparse
from hashlib import sha256
import json
from math import exp, log, sqrt, trunc
from pathlib import Path

from check_earth_processes import opening
from check_pulses import PAIR, invoke
from check_regional_work import _partition


def _target_range(temp, pressure, salinity, volume, air, free, inert):
    # Weiss (1974), table I, volume basis, mol/L/atm.
    x = temp/100000
    k = exp(-58.0931 + 90.5069/x + 22.2940*log(x)
            + salinity/1000*(0.027766 - 0.025888*x + 0.0050578*x*x))
    total = air + free
    capacity = k*1000*volume*pressure/101325

    def target(c, rounding):
        # Solve W^2 - (N+I+C) W + CN = 0 for W. Rationalise the
        # smaller root to avoid cancellation for small CO2 fractions.
        radical = sqrt((total+inert-c)**2 + 4*c*inert)
        root = 2*c*total/(total+inert+c+radical)
        limited = min(3000000, max(total-3000000, root))
        return free + trunc(limited-free + rounding)

    # Allow for quantisation of the fixed-point log, exp and final K0.
    # This permits adjacent integers only near a root on a mmol boundary.
    return target(capacity*(1-3e-7), -1e-8), target(capacity*(1+3e-7), 1e-8)


def _interfaces(row, cfg, area, before):
    tick, sea = row["tick"], row["marine"]
    salinity = cfg["salinityMilli"]
    pressure = row["planet"]["pressurePa"]
    inert = _partition(1000000, area, tick)
    volume = _partition(cfg["solutionVolumeL"], area, tick)
    regional = row["regional"]
    base = row["geology"]["waterActivityPermille"]
    salt_factor = round(1000*exp(-544e-9*salinity))
    assert sea["activity"] == [base]*32 + [base*salt_factor//1000]*32, (tick, "water activity")
    for k in range(64):
        air = sea["airShare"][k]
        free, target, flux = sea["freeBefore"][k], sea["target"][k], sea["flux"][k]
        assert 0 <= free <= before[k] and -free <= flux <= air, (tick, k, "overdraw")
        if k < 32:
            assert not (sea["valid"][k] or free or target or flux), (tick, k, "land exchange")
            continue
        t = regional["oceanMilliK"][k-32]
        wet = area[k] and regional["oceanLiquidPermille"][k-32] and sea["activity"][k]
        resolved = bool(wet and volume[k] >= 1000)
        chem_min = 271150 if cfg.get("coldChemistry") else 273150
        gas_min = (273150, 272150, 271150)[cfg.get("coldExchange", 0)]
        if cfg["carbonateEnabled"]:
            resolved &= before[k] <= 10*volume[k] and chem_min <= t <= (313000 if salinity else 323150)
        elif resolved:
            assert free == before[k], (tick, k, "CO2 without speciation")
        valid = resolved and gas_min <= t <= 313150 and pressure > 0
        assert sea["valid"][k] == valid, (tick, k, "exchange domain")
        if not resolved:
            assert not free
        if not valid:
            assert not (target or flux)
            continue
        lo, hi = _target_range(t, pressure, salinity, volume[k], air, free, inert[k])
        assert lo <= target <= hi, (tick, k, "finite equilibrium", lo, target, hi)
        assert 0 <= air+free-target <= 3000000 and 0 <= target <= 3000000
        step = abs(target-free)*cfg["exchangePermille"]//1000
        assert flux == (step if target >= free else -step), (tick, k, "exchange rate")
    assert sea["activeInterfaces"] == sum(sea["valid"])
    assert sea["absorbedMmol"] == sum(max(v, 0) for v in sea["flux"])
    assert sea["outgassedMmol"] == sum(max(-v, 0) for v in sea["flux"])


def audit_air_sea(rows, cfg):
    """Requires interval=mapInterval=1 and observations starting at zero."""
    assert rows and rows[0]["tick"] == 0
    if not cfg["marine"]:
        assert all("marine" not in row for row in rows)
        return
    initial = rows[0]["co2Mmol"]
    air = initial*cfg["initialAirPermille"]//1000
    dissolved = initial-air
    rock = external = 0
    fields = ("activity", "airShare", "freeBefore", "flux", "target", "valid")
    for tick, row in enumerate(rows):
        assert tick == row["tick"], "Expected consecutive ticks"
        sea, p, g = row["marine"], row["processes"], row["geology"]
        assert all(len(sea[key]) == 64 for key in fields)
        if not tick:
            assert all(not any(sea[key]) for key in fields)
            assert all(not sea[key] for key in ("openingAirMmol", "airWeatheredMmol", "activeInterfaces",
                                                "absorbedMmol", "outgassedMmol"))
        else:
            prev = rows[tick-1]
            area = [line.count(c) for c in "#." for line in row["continents"]["map"].splitlines()]
            assert len(area) == 64 and sum(area) == 2048
            external += g["addedCO2Mmol"]
            assert g["addedCO2Mmol"] >= 0
            air += g["addedCO2Mmol"]
            assert sea["openingAirMmol"] == air == sum(sea["airShare"]), (tick, "opening air")
            assert sea["airShare"] == _partition(air, area, tick)
            before = opening(prev["processes"]["remainingC"], dissolved, area, cfg["resourceMixPermille"], tick)
            _interfaces(row, cfg, area, before)
            for k, stock in enumerate(before):
                local = stock+sea["flux"][k]
                assert local == p["openingC"][k] >= 0, (tick, k, "after exchange")
                assert p["remainingC"][k] == local-p["fixedC"][k]-p["methaneC"][k] >= 0
            net = sum(sea["flux"])
            air -= net
            dissolved += net
            assert dissolved == sum(p["openingC"]) and air >= 0
            assert dissolved == sum(p[key] for key in ("freeMmol", "bicarbonateMmol", "carbonateMmol", "unresolvedMmol"))
            assert sum(p["fixedC"]) == row["hydrothermal"]["fixedMmol"]
            assert sum(p["methaneC"]) == row["reducedMmol"]
            dissolved -= sum(p["fixedC"]) + sum(p["methaneC"])
            assert dissolved == sum(p["remainingC"]) >= row["fixedMmol"], (tick, "unavailable C spent")
            dissolved += row["oxidizedMmol"]-row["fixedMmol"]
            weather, returned = g["weatheredCO2Mmol"], g["returnedCO2Mmol"]
            total = air+dissolved
            assert 0 <= weather <= total and 0 <= returned <= rock
            air_loss = weather*air//total if total else 0
            assert sea["airWeatheredMmol"] == air_loss, tick
            rock += weather-returned
            air += returned-air_loss
            dissolved -= weather-air_loss
        assert air == sea["airMmol"] >= 0 and dissolved == sea["aqueousMmol"] >= 0, (tick, "closing stocks")
        assert air+dissolved == row["co2Mmol"] and rock == g["rockCO2Mmol"], tick
        natural = row["planet"]["co2TotalMmol"] + row["outgassing"]["totalCO2Mmol"]
        volcanic = row.get("volcanicFlux", {}).get("totalCO2Mmol", 0)
        manual = sum(pulse.get("co2Mmol", 0) for pulse in cfg.get("pulses", []) if pulse["tick"] <= tick)
        assert external == g["externalCO2Mmol"] == natural+volcanic+manual, (tick, "external CO2")
        assert air+dissolved+rock+row["cMmol"]+g["buriedCMmol"]+row["ch4Mmol"] == initial+external, tick


def controls(bridge):
    hashes = []
    for case in ({}, dict(initialAirPermille=1000), dict(initialAirPermille=0, exchangePermille=1000),
                 dict(salinityMilli=0), dict(salinityMilli=40000, resourceMixPermille=0),
                 dict(exchangePermille=0, pulses=PAIR), dict(waterPermille=0),
                 dict(solutionVolumeL=1000), dict(carbonateEnabled=0), dict(marine=0)):
        request = dict(interval=1, mapInterval=1, generations=128, **case)
        response = invoke(bridge, request, "earth-ocean")
        assert response.returncode == 0, (case, response.stderr)
        result = json.loads(response.stdout)
        assert result["schema"] == 21 and result["experiment"] == "earthOcean"
        rows, cfg = result["history"], result["settings"]
        assert len(rows) == 129 and all(cfg[k] == v for k, v in request.items() if k != "pulses")
        audit_air_sea(rows, cfg)
        if cfg["marine"]:
            absorbed = sum(r["marine"]["absorbedMmol"] for r in rows)
            escaped = sum(r["marine"]["outgassedMmol"] for r in rows)
            if not case or case.get("initialAirPermille") == 0:
                assert absorbed > 0 and escaped > 0
            if case.get("initialAirPermille") == 1000:
                assert absorbed > 0
            if not cfg["exchangePermille"] or not cfg["waterPermille"] or cfg["solutionVolumeL"] == 1000:
                assert not absorbed and not escaped
            if "pulses" in case:
                assert rows[100]["geology"]["addedCO2Mmol"] >= 1000
        hashes.append(sha256(response.stdout.encode()).digest())
    return hashes


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    folder = parser.parse_args().native
    runs = [controls(folder / f"specimens{mode}") for mode in (0, 1)]
    assert runs[0] == runs[1]
    print(len(runs[0]), "matching histories per mode, finite CO2 equilibria and air/water budgets")
