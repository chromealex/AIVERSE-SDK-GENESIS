"""Audit marine carbonate speciation on both sides of air-sea exchange."""
import argparse
from functools import lru_cache
import hashlib
import json
import math
from pathlib import Path
import subprocess

from check_carbonate_map import _solution, _volumes, audit_carbonate_map


@lru_cache(maxsize=16384)
def _constants(temp, salinity):
    # Evaluate the published formulae directly, independent of fixed-point code.
    t,s = temp/1000,salinity/1000
    x,r,ln = t-273.15,math.sqrt(s),math.log(t)
    # EOS-80, one atmosphere, kg/L.
    pure = (999.842594 + .06793952*x - .00909529*x**2 + 1.001685e-4*x**3
            - 1.120083e-6*x**4 + 6.536336e-9*x**5)
    a = .824493 - .0040899*x + 7.6438e-5*x**2 - 8.2467e-7*x**3 + 5.3875e-9*x**4
    b = -.00572466 + 1.0227e-4*x - 1.6546e-6*x**2
    rho = (pure + a*s + b*s*r + .00048314*s*s)/1000
    # Waters et al. (2014), Millero (1995), seawater pH scale.
    pk1 = (-126.34048 + 6320.813/t + 19.568224*ln + 13.40916*r + .031646*s
           - 5.1895e-5*s*s - (531.3642*r + 5.713*s)/t - 2.0669166*r*ln)
    pk2 = (-90.18333 + 5143.692/t + 14.613358*ln + 21.22589*r + .1245087*s
           - 3.7243e-4*s*s - (779.3444*r + 19.91739*s)/t - 3.3534679*r*ln)
    kw = math.exp(148.9802 - 13847.26/t - 23.6521*ln
                  + (-5.977 + 118.67/t + 1.0495*ln)*r - .01615*s)
    return rho,10**-pk1,10**-pk2,kw


@lru_cache(maxsize=32768)
def _marine_solution(carbon, volume, alk, temp, salinity):
    rho,k1,k2,kw = _constants(temp,salinity)
    lo,hi = kw,1.0
    for _ in range(40):
        h = math.sqrt(lo*hi)
        x,y,z = h*h,k1*h,k1*k2
        charge = carbon/(volume*1000)*(y+2*z)/(x+y+z) + rho*(kw/h-h)
        if charge > alk*1e-6:
            lo = h
        else:
            hi = h
    return -math.log10(h),carbon*x/(x+y+z),carbon*z/(x+y+z)


def _speciation(carbon, volume, alk, temp, salinity, enabled):
    if not enabled:
        return 0,carbon,0
    if volume < 1000 or not 0 <= carbon <= min(3000000,10*volume):
        return None
    if not salinity and 273150 <= temp <= 323150:
        return _solution(carbon,volume,alk,temp)
    if 1000 <= salinity <= 40000 and 273150 <= temp <= 313000:
        return _marine_solution(carbon,volume,alk,temp,salinity)
    return None


def audit_marine_carbonate(rows, cfg):
    """Requires interval=mapInterval=1. The initial row precedes exchange."""
    if not cfg["marine"]:
        assert all("marine" not in row for row in rows)
        audit_carbonate_map(rows,cfg)
        return
    sal = cfg["salinityMilli"]
    assert sal == 0 or 1000 <= sal <= 40000
    activity = round(1000*math.exp(-0.000544*sal/1000))
    alk,enabled = cfg["alkalinityMicroEqL"],cfg["carbonateEnabled"]
    for tick,row in enumerate(rows[1:],1):
        sea,p = row["marine"],row["processes"]
        assert row["tick"] == p["tick"] == tick
        bands = row["continents"]["map"].splitlines()
        assert len(bands)==32 and all(len(b)==64 and set(b) <= {"#", "."} for b in bands)
        land = [b.count("#") for b in bands]
        areas = land + [64-size for size in land]
        volumes = _volumes(areas,cfg["solutionVolumeL"],tick)
        climate = row["regional"]
        temps = climate["landMilliK"] + climate["oceanMilliK"]
        liquid = climate["landLiquidPermille"] + climate["oceanLiquidPermille"]
        fresh = row["geology"]["waterActivityPermille"]
        assert sea["activity"] == [fresh]*32 + [fresh*activity//1000]*32
        assert all(len(sea[key])==64 for key in ("freeBefore","flux","target","valid","airShare"))
        assert all(len(p[key])==64 for key in ("openingC","phMilli","valid","freeC","fixedC","methaneC"))
        assert 0 <= p["source"] <= 64
        source,sol = p["source"]-1,p["solution"]
        if source < 0:
            assert not any(sol.values()) and not p["localWater"] and not p["sourceTemperature"]
        else:
            assert p["sourceTemperature"] == temps[source]
            assert p["localWater"] == (liquid[source]*sea["activity"][source]//1000 if areas[source] else 0)

        wet_sites = unresolved = minimum = maximum = 0
        for k,carbon in enumerate(p["openingC"]):
            s = sal if k>=32 else 0
            t,v = temps[k],volumes[k]
            wet = bool(areas[k] and liquid[k] and sea["activity"][k])
            wet_sites += wet
            flux = sea["flux"][k]
            before = carbon-flux
            assert min(carbon,before)>=0 and (areas[k] or carbon==before==0)
            # Exchange is evaluated only over the ocean, even when S=0.
            prior = _speciation(before,v,alk,t,s,enabled) if wet and k>=32 and v>=1000 else None
            interface = prior is not None and 273150 <= t <= 313150 and row["planet"]["pressurePa"]>0
            assert sea["valid"][k] == interface, (tick,k,t,v,s)
            if not interface:
                assert sea["target"][k] == flux == 0
            if prior is None:
                assert sea["freeBefore"][k] == 0
            else:
                free = sea["freeBefore"][k]
                assert 0 <= free <= before and -free <= flux <= sea["airShare"][k]
                assert abs(free-prior[1]) <= 0.5001 + 2e-6*before + 2e-7*v, (tick,k,free,prior)

            # The post-exchange concentration can cross a validity boundary.
            now = _speciation(carbon,v,alk,t,s,enabled) if wet else None
            ph,free = p["phMilli"][k],p["freeC"][k]
            assert p["valid"][k] == (now is not None), (tick,k,t,s,carbon,v)
            assert 0 <= free <= carbon
            low = high = 0
            if now is None:
                unresolved += carbon
                assert ph == free == p["fixedC"][k] == p["methaneC"][k] == 0
            elif not enabled:
                assert not ph and free==carbon
            else:
                # The internal charge grid resolves 1e-10 eq/kg. Near neutral
                # water a tiny charge uncertainty can move pH significantly.
                tolerance = 1.2 if carbon*1000 < v else 0.75
                assert abs(ph-1000*now[0]) <= tolerance, (tick,k,ph,now)
                error = 0.0001 + 2e-6*carbon + 2e-7*v
                assert abs(free-now[1]) <= 0.5+error, (tick,k,free,now)
                low = max(0,math.ceil(now[2]-0.5-error))
                high = min(carbon-free,math.floor(now[2]+0.5+error))
                assert low <= high
                minimum += low
                maximum += high
            if source==k:
                assert (sol["valid"],sol["phMilli"],sol["co2Mmol"]) == (now is not None,ph,free)
                assert abs(sol["residualNano"]) <= 1
                if not enabled or now is None:
                    assert sol["residualNano"] == 0
                assert low <= sol["carbonateMmol"] <= high
                assert 0 <= sol["bicarbonateMmol"] == p["valid"][k]*carbon-free-sol["carbonateMmol"]
        assert sea["activeInterfaces"] == sum(sea["valid"])
        assert p["wetSites"] == wet_sites and p["validSites"] == sum(p["valid"])
        assert p["unresolvedMmol"] == unresolved and p["freeMmol"] == sum(p["freeC"])
        assert minimum <= p["carbonateMmol"] <= maximum
        assert 0 <= p["bicarbonateMmol"] == sum(p["openingC"])-unresolved-p["freeMmol"]-p["carbonateMmol"]


def controls(bridge):
    digests = []
    def checked(**extra):
        request = dict(generations=64,interval=1,mapInterval=1,**extra)
        payload = subprocess.check_output([bridge,json.dumps(request),"--earth-ocean"])
        digests.append(hashlib.sha256(payload).digest())
        data = json.loads(payload)
        assert data["schema"] == 21 and data["experiment"] == "earthOcean"
        cfg,rows = data["settings"],data["history"]
        assert len(rows)==65 and all(cfg[k]==v for k,v in extra.items())
        audit_marine_carbonate(rows,cfg)
        return rows[1:]

    base = checked()
    assert any(r["marine"]["activeInterfaces"] for r in base)
    assert any(r["processes"]["wetSites"] > r["processes"]["validSites"] for r in base)
    assert any(any(r["marine"]["flux"]) for r in base)
    for s in (0,1000,40000):
        assert any(r["marine"]["activeInterfaces"] for r in checked(salinityMilli=s))
    assert all(not any(r["marine"]["flux"]) for r in checked(exchangePermille=0))
    assert all(not r["processes"]["wetSites"] for r in checked(waterPermille=0))
    assert all(not r["processes"]["validSites"] for r in checked(solutionVolumeL=1000))
    assert any(r["processes"]["validSites"] for r in checked(carbonateEnabled=0))
    assert any(r["marine"]["activeInterfaces"] for r in checked(alkalinityMicroEqL=10000,solutionVolumeL=100000000))
    checked(marine=0)
    for invalid in (-1,1,999,40001):
        response = subprocess.run([bridge,json.dumps(dict(salinityMilli=invalid)),"--earth-ocean"],
                                  capture_output=True)
        assert response.returncode != 0
    return digests


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native",type=Path)
    folder = parser.parse_args().native
    runs = [controls(folder / f"specimens{mode}") for mode in (0,1)]
    assert runs[0] == runs[1]
    print(f"Marine carbonate verified across both modes, {len(runs[0])} matching histories")
