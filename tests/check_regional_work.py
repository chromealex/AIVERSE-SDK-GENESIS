"""Independently audit regional gas activities and usable work in earthProcesses."""
import argparse
from bisect import bisect_left
from hashlib import sha256
import json
from math import ceil, floor, log, exp
from pathlib import Path

from check_pulses import invoke


def _saturation(milli_k):
    """IAPWS auxiliary vapour-pressure correlation, with the SDK's knot spacing."""
    t = milli_k / 1000
    x = 1 - t/647.096
    series = (-7.85951783*x + 1.84408259*x**1.5 - 11.7866497*x**3 +
              22.6807411*x**3.5 - 15.9618719*x**4 + 1.80122502*x**7.5)
    return ceil(22064000 * exp(647.096/t * series))


_VAPOUR = [(t, _saturation(t)) for t in sorted([273160, 298150, *range(275000, 400001, 5000)])]
_CO2 = [(200000, -394085), (298150, -394389), (300000, -394394), (400000, -394675)]
_CH4 = [(250000, -54536), (298150, -50768), (300000, -50618), (350000, -46445), (400000, -42054)]
_WATER = [(280000, -240123), (298150, -237141), (300000, -236839), (320000, -233598),
          (340000, -230396), (360000, -227231), (400000, -221006)]


def _interpolate(t, knots):
    i = max(1, bisect_left(knots, (t,)))
    x0, y0 = knots[i-1]
    x1, y1 = knots[i]
    return ceil(((x1-t)*y0 + (t-x0)*y1)/(x1-x0))


def _partition(total, areas, tick):
    """Obtain each share by differencing cumulative quotas, including the phase."""
    offset = ((37*tick + 32) % 64) * 32
    edge = previous = 0
    shares = []
    for area in areas:
        edge += area
        quota = (total*edge + offset)//2048
        shares.append(quota-previous)
        previous = quota
    assert sum(shares) == total
    return shares


def _deltas(t, pressure, activity, co2, h2, ch4, total):
    """J/mol, from partial pressures in Pa and real logarithms of reaction quotients."""
    if not (273160 <= t <= 400000 and activity and co2 and h2 >= 2):
        return None
    dry = pressure - ceil(_interpolate(t, _VAPOUR)*activity/1000)
    if dry <= 0:
        return None
    pc, ph, pm = (dry*n/total for n in (co2, h2, max(ch4, 1)))
    qc = (activity/1000)**2 / ((pc/100000)*(ph/100000)**2)
    qm = qc*(pm/100000)/(ph/100000)**2
    g = 2*_interpolate(t, _WATER) - _interpolate(t, _CO2)
    rt = 8.314462618*t/1000
    return g + rt*log(qc), g + _interpolate(t, _CH4) + rt*log(qm)


def _prices(deltas, h2):
    if deltas is None:
        return 0, 0
    return (min(80, max(0, floor(-deltas[0]/1000))),
            min(131, max(0, floor(-deltas[1]/1000))) if h2 >= 4 else 0)


def _source(p, active, deltas, h2, limited):
    e = p["energy"]
    assert e["valid"] == int(deltas is not None), (p["tick"], "source validity")
    reported = e["carbonDeltaMilliJ"], e["methaneDeltaMilliJ"]
    if deltas is None:
        assert reported == (0, 0)
    else:
        # The model rounds RT to 0.001 and the correction upward to 1 mJ/mmol.
        for value, reference in zip(reported, deltas, strict=True):
            assert -0.11 < value-reference < 1.11, (p["tick"], value, reference)
    expected = (80, 131) if active and not limited else _prices(reported, h2)
    assert (e["carbonJ"], e["methaneJ"]) == expected, (p["tick"], "source prices")


def audit_regional_work(rows, cfg):
    """Check all 64 regions at each tick. Requires interval=mapInterval=1."""
    assert rows and rows[0]["tick"] == 0
    if not cfg["processes"]:
        assert all("processes" not in row for row in rows)
        return
    limited = cfg["workLimitEnabled"]
    for tick, row in enumerate(rows):
        p = row["processes"]
        assert row["tick"] == p["tick"] == tick, "Expected consecutive ticks"
        grid = row["continents"]["map"].splitlines()
        assert len(grid) == 32 and all(len(line) == 64 for line in grid)
        area = [line.count(char) for char in "#." for line in grid]
        assert sum(area) == 2048
        inert = _partition(1000000, area, tick)
        methane = _partition(rows[max(tick-1, 0)]["ch4Mmol"], area, tick)
        climate = row["regional"]
        temps = climate["landMilliK"] + climate["oceanMilliK"]
        liquid = climate["landLiquidPermille"] + climate["oceanLiquidPermille"]
        pressure = row["planet"]["pressurePa"]
        activity = row["geology"]["waterActivityPermille"]
        site = p["source"]-1
        assert -1 <= site < 64
        if site < 0:
            _source(p, False, None, 0, limited)
        else:
            assert p["sourceTemperature"] == temps[site]
            assert p["solution"]["co2Mmol"] == p["freeC"][site]
        assert p["sourceWorkJ"] == (p["workJ"][site] if site >= 0 else 0)
        for key in ("freeC", "fixedC", "methaneC", "openingC", "openingH2", "remainingC",
                    "remainingH2", "workJ", "capacity", "valid"):
            assert len(p[key]) == 64 and min(p[key]) >= 0, (tick, key)
        for k, size in enumerate(area):
            assert (inert[k] > 0) == bool(size)
            c, h, m = p["freeC"][k], p["openingH2"][k], methane[k]
            fixed, reduced, work = p["fixedC"][k], p["methaneC"][k], p["workJ"][k]
            assert c <= p["openingC"][k]
            assert p["openingC"][k]-p["remainingC"][k] == fixed+reduced <= p["capacity"][k]
            assert h-p["remainingH2"][k] == 2*fixed + 4*reduced
            active = size and liquid[k] and activity and p["valid"][k] and c and p["capacity"][k]
            if not active:
                assert fixed == reduced == work == 0, (tick, k, "inactive site")
                if k == site:
                    _source(p, False, None, h, limited)
                continue
            total = inert[k]+c+h+m
            delta = _deltas(temps[k], pressure, activity, c, h, m, total)
            if k == site:
                _source(p, True, delta, h, limited)
            standard = 80*fixed + 131*reduced
            if not limited:
                assert work == standard, (tick, k, "uncapped control")
                continue
            if delta is None or not fixed+reduced:
                assert work == fixed == reduced == 0, (tick, k, "invalid state")
                continue
            # At a single turnover (or one substep), the observed opening
            # composition sets both prices. Later substeps lack CO2* samples.
            # Bound their Q from below by maximising reactant amounts and
            # minimising both the methane amount and the dry inventory.
            single = cfg["chemistrySteps"] == 1 or fixed+reduced == 1
            if not single:
                min_total = inert[k]+max(2, p["remainingH2"][k])+1+m
                delta = _deltas(temps[k], pressure, activity, p["openingC"][k], h, m, min_total)
            # Tiny uncertainty in RT can matter at an integer-joule boundary.
            hi_c, hi_m = _prices([v-0.11 for v in delta], h)
            assert not fixed or hi_c > 0, (tick, k, "unfavourable C")
            assert not reduced or hi_m > 0, (tick, k, "unfavourable CH4")
            lower = fixed+reduced
            if single:
                lo_c, lo_m = _prices([v+0.11 for v in delta], h)
                lower = max(lower, fixed*lo_c + reduced*lo_m)
            assert lower <= work <= fixed*hi_c + reduced*hi_m <= standard, (tick, k, work, delta)

        assert sum(p["fixedC"]) == row["hydrothermal"]["fixedMmol"]
        assert sum(p["methaneC"]) == row["reducedMmol"]
        gross = 80*sum(p["fixedC"]) + 131*sum(p["methaneC"])
        usable = sum(p["workJ"])
        assert 0 <= usable == p["usableJ"] <= gross == row["anaerobicJ"], tick
        assert p["unavailableJ"] == gross-usable
        spent = row["prebiotic"]["workSpentJ"]
        assert 0 <= spent <= p["sourceWorkJ"] <= usable
        if "membranes" in row:
            membrane = row["membranes"]
            assert membrane["costJ"] + membrane["usefulJ"] == membrane["workJ"] == usable-spent+row["aerobicJ"]


def controls(bridge):
    hashes = []
    for case in ({}, dict(chemistrySteps=1, outletPermille=0),
                 dict(pressurePa=5000, carbonateEnabled=0, chemistrySteps=1),
                 dict(pressurePa=10000, hydrogenStock=500, ventReservePermille=0,
                      carbonateEnabled=0, chemistrySteps=1),
                 dict(pressurePa=300000, sourceRegion=40), dict(workLimitEnabled=0),
                 dict(hydrogenStock=0), dict(waterPermille=0), dict(chemicalCapacity=0)):
        request = dict(case, interval=1, mapInterval=1, generations=128)
        response = invoke(bridge, request, "earth-processes")
        assert response.returncode == 0, (case, response.stderr)
        result = json.loads(response.stdout)
        assert result["schema"] == 20 and result["experiment"] == "earthProcesses"
        rows, cfg = result["history"], result["settings"]
        assert len(rows) == 129 and all(cfg[k] == v for k, v in request.items())
        audit_regional_work(rows, cfg)
        usable = sum(r["processes"]["usableJ"] for r in rows)
        withheld = sum(r["processes"]["unavailableJ"] for r in rows)
        if any(case.get(key) == 0 for key in ("hydrogenStock", "waterPermille", "chemicalCapacity")):
            assert usable == withheld == 0, case
        else:
            assert usable > 0 and bool(withheld) == bool(cfg["workLimitEnabled"]), case
            assert any(r["processes"]["energy"]["valid"] for r in rows), case
        if case.get("hydrogenStock") == 500:
            uphill = [r["processes"] for r in rows if r["processes"]["energy"]["carbonDeltaMilliJ"] > 0
                      and r["processes"]["energy"]["methaneDeltaMilliJ"] > 0]
            assert uphill and all(p["sourceWorkJ"] == 0 for p in uphill)
        hashes.append(sha256(response.stdout.encode()).digest())
    return hashes


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    folder = parser.parse_args().native
    runs = [controls(folder / f"specimens{mode}") for mode in (0, 1)]
    assert runs[0] == runs[1]
    print(len(runs[0]), "matching histories per mode, source Gibbs energies and regional work bounds")
