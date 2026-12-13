"""Audit the carbonate partition at each region's opening, before local reactions."""
import argparse
from functools import lru_cache
import hashlib
import json
import math
from pathlib import Path
import subprocess


def _usgs(temp):
    # USGS alkalinity calculator, table A2. Return log10 K1, K2, Kw.
    return tuple(a+b*temp+c/temp+d*math.log10(temp)+e/temp**2 for a,b,c,d,e in (
        (-356.3094, -0.06091964, 21834.37, 126.8339, -1684915),
        (-107.8871, -0.03252849, 5151.79, 38.92561, -563713.9),
        (-283.971, -0.05069842, 13323.0, 102.24447, -1119669.0)))


@lru_cache(maxsize=50001)
def _constants(temp):
    # Use the documented linear interpolant, without the integer lookup tables.
    degrees, remainder = divmod(temp-273150, 1000)
    cold = _usgs(degrees+273.15)
    warm = _usgs(min(degrees+1, 50)+273.15)
    return tuple(10**(x+(y-x)*remainder/1000-ref-pk)
                 for x,y,ref,pk in zip(cold, warm, _usgs(298.15), (6.352, 10.329, 13.997)))


@lru_cache(maxsize=32768)
def _solution(carbon, volume, alk, temp):
    k1,k2,kw = _constants(temp)
    # The diagnostic resolves total carbon to 1e-10 M. Solve independently
    # in hydrogen concentration with geometric bisection and floating point.
    total = math.floor(carbon*1e7/volume+0.5)*1e-10
    lo,hi = kw,1.0
    for _ in range(36):
        h = math.sqrt(lo*hi)
        x,y,z = h*h,k1*h,k1*k2
        if total*(y+2*z)/(x+y+z)+kw/h-h > alk*1e-6:
            lo = h
        else:
            hi = h
    return -math.log10(h), carbon*x/(x+y+z), carbon*z/(x+y+z)


def _volumes(areas, total, tick):
    # Cumulative boundaries rather than a running remainder.
    shift = (37*tick+32) % 64
    boundaries = [0]
    area = 0
    for size in areas:
        area += size
        boundaries.append((total*area + shift*32)//2048)
    assert area == 2048 and boundaries[-1] == total
    return [b-a for a,b in zip(boundaries, boundaries[1:])]


def audit_carbonate_map(rows, cfg):
    """Requires interval=mapInterval=1. The initial row precedes chemistry."""
    if not cfg["processes"]:
        assert all("processes" not in row for row in rows[1:])
        return
    enabled = cfg["carbonateEnabled"]
    alk = cfg["alkalinityMicroEqL"]
    for tick,row in enumerate(rows[1:], 1):
        p = row["processes"]
        assert row["tick"] == p["tick"] == tick
        bands = row["continents"]["map"].splitlines()
        assert len(bands) == 32 and all(len(b)==64 and set(b) <= {"#", "."} for b in bands)
        land = [b.count("#") for b in bands]
        areas = land + [64-size for size in land]
        volumes = _volumes(areas, cfg["solutionVolumeL"], tick)
        r = row["regional"]
        temps = r["landMilliK"] + r["oceanMilliK"]
        liquid = r["landLiquidPermille"] + r["oceanLiquidPermille"]
        activity = row["geology"]["waterActivityPermille"]
        assert len(temps) == len(liquid) == 64
        assert all(len(p[k]) == 64 for k in ("openingC","valid","freeC","phMilli","fixedC","methaneC"))
        assert 0 <= p["source"] <= 64
        source = p["source"]-1
        sol = p["solution"]
        if source < 0:
            assert not any(sol.values()) and not p["localWater"] and not p["sourceTemperature"]
        else:
            assert p["sourceTemperature"] == temps[source]
            assert p["localWater"] == (liquid[source]*activity//1000 if areas[source] else 0)

        wet_sites = unresolved = minimum = maximum = 0
        for k,carbon in enumerate(p["openingC"]):
            t,v = temps[k],volumes[k]
            assert carbon >= 0 and (areas[k] or carbon == 0)
            wet = bool(liquid[k] and activity and areas[k])
            wet_sites += wet
            valid = wet and (not enabled or (v >= 1000 and carbon <= 10*v and 273150 <= t <= 323150))
            ph,free = p["phMilli"][k],p["freeC"][k]
            assert p["valid"][k] == valid, (tick,k,v,t,carbon)
            assert 0 <= free <= carbon
            low = high = 0
            if not valid:
                unresolved += carbon
                assert ph == free == p["fixedC"][k] == p["methaneC"][k] == 0
            elif not enabled:
                assert ph == 0 and free == carbon
            else:
                ideal,neutral,carbonate = _solution(carbon,v,alk,t)
                # Account for rounding of the output and the internal charge grid.
                assert abs(ph-1000*ideal) <= 0.75, (tick,k,ph,ideal)
                error = 0.000002*carbon + v*1e-7 + 0.0001
                assert abs(free-neutral) <= 0.5+error, (tick,k,free,neutral)
                # The two extreme fractions are rounded to the nearest mmol.
                # Carry the admissible integer range into the global sum.
                low = max(0, math.ceil(carbonate-0.5-error))
                high = min(carbon-free, math.floor(carbonate+0.5+error))
                assert low <= high, (tick,k,low,high)
                minimum += low
                maximum += high
            if k == source:
                assert (sol["valid"],sol["phMilli"],sol["co2Mmol"]) == (valid,ph,free)
                assert abs(sol["residualNano"]) <= 1
                assert low <= sol["carbonateMmol"] <= high
                assert 0 <= sol["bicarbonateMmol"] == valid*carbon-free-sol["carbonateMmol"]
                if not enabled or not valid:
                    assert sol["residualNano"] == 0

        assert p["wetSites"] == wet_sites and p["validSites"] == sum(p["valid"])
        assert p["unresolvedMmol"] == unresolved and p["freeMmol"] == sum(p["freeC"])
        assert minimum <= p["carbonateMmol"] <= maximum, (tick,minimum,p["carbonateMmol"],maximum)
        charged = sum(p["openingC"])-unresolved-p["freeMmol"]
        assert 0 <= p["bicarbonateMmol"] == charged-p["carbonateMmol"]


def controls(bridge):
    digests = []
    def checked(**extra):
        request = dict(generations=64, interval=1, mapInterval=1, **extra)
        payload = subprocess.check_output([bridge,json.dumps(request),"--earth-processes"])
        digests.append(hashlib.sha256(payload).digest())
        data = json.loads(payload)
        assert data["schema"] == 20 and data["experiment"] == "earthProcesses"
        cfg,rows = data["settings"],data["history"]
        assert len(rows) == 65 and all(cfg[k] == v for k,v in extra.items())
        audit_carbonate_map(rows,cfg)
        return [r["processes"] for r in rows[1:] if "processes" in r]

    base = checked()
    assert any(p["validSites"] and p["solution"]["valid"] for p in base)
    assert any(p["wetSites"] and not p["validSites"] for p in base)
    for volume in (1000, 35000):
        assert all(not p["validSites"] for p in checked(solutionVolumeL=volume))
    assert all(not p["wetSites"] for p in checked(waterPermille=0))
    assert any(p["validSites"] for p in checked(solutionVolumeL=100000000, alkalinityMicroEqL=10000))
    assert any(p["validSites"] for p in checked(sourceRegion=16, alkalinityMicroEqL=0))
    assert any(p["validSites"] for p in checked(carbonateEnabled=0, solutionVolumeL=1000))
    assert not checked(processes=0)
    return digests


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    folder = parser.parse_args().native
    runs = [controls(folder / f"specimens{mode}") for mode in (0,1)]
    assert runs[0] == runs[1]
    print(f"Carbonate maps verified across both modes, {len(runs[0])} matching histories")
