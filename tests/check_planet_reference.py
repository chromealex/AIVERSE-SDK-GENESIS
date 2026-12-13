"""Check today's endpoints and validate a future 32-band TOA flux export."""
import argparse
import csv
import hashlib
import json
import math
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SKIN = ROOT / "data/climate-skin.csv"
ORBIT = ROOT / "data/orbit-32.csv"


def fixed(path, sha):
    if hashlib.sha256(path.read_bytes()).hexdigest() != sha:
        raise ValueError(f"{path.name} reference changed")
    with path.open() as f:
        return list(csv.DictReader(f))


def orbit(candidate):
    rows = fixed(ORBIT, "2d32accb0ac69f6dba90363328e07191f41d02bdc96d0429ed299cbcdda6a39c")
    assert len(rows) == 730
    actual = None
    if candidate is not None:
        with candidate.open() as f:
            actual = list(csv.DictReader(f))
        if len(actual) != len(rows):
            raise ValueError("Expected 365 times per orbit")
    peak = 0.
    columns = [f"band{i:02d}_w_m2" for i in range(32)]
    solar = 3.828e26 / (4*math.pi*149597870700**2)
    for idx, (case, e) in enumerate((("mild", .0167), ("eccentric", .6))):
        means = []
        for j in range(365):
            n = idx*365+j
            r = rows[n]
            assert r["case"] == case and abs(float(r["periods"])-(j+.5)/365) < 1e-12
            band = [float(r[k]) for k in columns]
            assert all(math.isfinite(x) and x >= 0 for x in band)
            mean = math.fsum(band)/32
            assert abs(mean-float(r["global_w_m2"])) < 2e-8
            assert abs(mean-solar/float(r["radius_au"])**2/4) < 2e-7
            means.append(mean)
            if actual is not None:
                a = actual[n]
                if a["case"] != case or not abs(float(a["periods"])-float(r["periods"])) <= 1e-10:
                    raise ValueError(f"Orbit/time mismatch at row {n+1}")
                for k, expected in zip(columns, band):
                    x = float(a[k])
                    if not math.isfinite(x) or x < 0 or abs(x-expected) > .001:
                        raise ValueError(f"{case} sample {j} {k} expected {expected}, found {x}")
                    peak = max(peak, abs(x-expected))
        annual = math.fsum(means)/365
        assert abs(annual-solar/(4*math.sqrt(1-e*e))) < 1e-7
        print(case, "annual W/m2", round(annual, 8))
    if actual is not None:
        print("candidate max error W/m2", peak)


def climate(bridge, schema, skin):
    request = dict(interval=512, mapInterval=512, seed=42)
    method = "--earth-processes" if schema == 20 else "--earth-ocean"
    data = json.loads(subprocess.check_output([bridge, json.dumps(request), method]))
    r = data["history"][-1]
    assert data["schema"] == schema and r["tick"] == 512
    assert r["regional"]["meanMilliK"] == r["temperatureMilliK"]
    ref = ["test_R1_K", "test_R2_K"]
    grid = r["continents"]["map"].splitlines()
    warm = cold = present = 0
    for obs in skin[1:]:
        i, kind = int(obs["band"]), obs["surface"]
        sea = grid[i].count(".")
        if not (sea if kind == "ocean" else 64-sea) or not float(obs["area_fraction"]):
            continue
        present += 1
        t = r["regional"][kind+"MilliK"][i]/1000
        pair = [float(obs[k]) for k in ref]
        warm += max(pair) < 273.16 <= t
        cold += t < 273.16 <= min(pair)
    temp = r["temperatureMilliK"]/1000
    result = (schema, temp, *(round(temp-float(skin[0][k]), 6) for k in ref),
              present, warm, cold, r["planet"]["greenhouseMilliK"], r["planet"]["icePermille"])
    print("schema K deltaR1 deltaR2 present warm cold G_mK ice", result)
    return result


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("build", type=Path)
    p.add_argument("--candidate", type=Path, help="Future TOA CSV matching orbit-32.csv")
    args = p.parse_args()
    orbit(args.candidate)
    skin = fixed(SKIN, "063bac1308e97af4c6190ceeb312bb79188887b167daab4536cecb6cccd3a343")
    assert len(skin) == 65 and skin[0]["band"] == "all"
    for schema in (20, 21):
        a, b = [climate(args.build.resolve()/f"specimens{mode}", schema, skin)
                for mode in (0, 1)]
        assert a == b
        assert a[1] == (301.522 if schema == 20 else 268.043)
        assert a[4:7] == ((63, 7, 0) if schema == 20 else (63, 0, 25))
