"""Reproduce the schema 22 bridge experiments for both native modes."""
import argparse
import csv
import io
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "docs/seasonal-comparison.csv"


def call(exe, method, params, reject=False):
    p = subprocess.run([exe, json.dumps(params), "--"+method], text=True, capture_output=True)
    if reject:
        assert p.returncode == 1 and p.stderr, (method, p.returncode)
        return
    if p.returncode:
        raise ValueError(p.stderr)
    return json.loads(p.stdout)


def column(ppm):
    return dict(areaM2=1, gravityMS2=9.80665, co2Mmol=357*ppm, otherDryMmol=357*(1000000-ppm),
                otherDryMolarG=28.96, referencePpm=280, meanN2OPpb=320, modernEarth=True)


def check(exe):
    gas = call(exe, "atmospheric-column", column(400))
    assert gas["schema"] == 22 and abs(gas["co2Pa"]-40.56371346) < 1e-7
    assert abs(gas["co2Pa"]+gas["otherDryPa"]-gas["pressurePa"]) < 1e-7
    assert abs(gas["forcingWm2"]-1.917393189829) < 1e-8
    for c, reason in [(column(2001), "outside_fit"), (dict(column(400), modernEarth=False),
                                                        "profile_unspecified")]:
        result = call(exe, "atmospheric-column", c)
        assert result["status"] == reason and result["forcingWm2"] is None
        call(exe, "earth-season", dict(column=c), reject=True)
    for bad in (dict(temperatureC=25, salinity=4), dict(temperatureC=40, salinity=35)):
        data = call(exe, "marine-alkalinity", dict(bad, taUmolKg=2300, dicUmolKg=2000))
        assert not data["valid"] and "phTotal" not in data
    samples = list(csv.DictReader((ROOT / "data/a16n.csv").open()))
    errors = list(csv.DictReader((ROOT / "docs/a16n-errors.csv").open()))
    for r, ref in zip(samples[::100], errors[::100]):
        assert r["sample_id"] == ref["sample_id"]
        test = call(exe, "marine-alkalinity", dict(temperatureC=25, salinity=float(r["salinity"]),
                    taUmolKg=float(r["ta"]), dicUmolKg=float(r["dic"])))
        assert test["valid"] and abs(test["phSws"]-float(ref["extended_sws"])) < 1e-8
        assert abs(test["residualUmolKg"]) < 1e-8
    ocean = call(exe, "earth-ocean", dict(seed=42, interval=512, mapInterval=512))
    land = ocean["history"][-1]["continents"]["map"]
    blocked = "\n".join(["#"*64]*32)
    scenarios = [("baseline", dict(column=column(280))), ("doubleCO2", dict(column=column(560))),
                 ("noTilt", dict(tiltDeg=0)), ("lessSalt", dict(salinity=5)),
                 ("geography", dict(landMap=land)), ("noSea", dict(landMap=blocked))]
    report = []
    for case, request in scenarios:
        result = call(exe, "earth-season", dict(request, periods=.25))
        assert result["maxResidualWm2"] < 1e-7 and len(result["dailyWm2"]) == 32
        assert abs(result["annualWm2"]-340.33907824) < 1e-6
        if case == "noSea":
            assert not (result["reachableMask"] or result["persistentMask"] or
                        result["refugeDays"] or sum(result["liquidDays"]))
        if case == "baseline":
            assert result["reachableMask"] == 2**32-1 and result["refugeDays"] == 365
        for i in range(32):
            report.append(dict(case=case, region=33+i, forcingWm2=f'{result["forcingWm2"]:.6f}',
                               minK=f'{result["minK"][i]:.6f}', maxK=f'{result["maxK"][i]:.6f}',
                               liquidDays=result["liquidDays"][i], longest=result["longestLiquidDays"][i],
                               persistent=(result["persistentMask"] >> i) & 1,
                               reachableEnd=(result["reachableMask"] >> i) & 1,
                               refugeDays=result["refugeDays"], driftK=f'{result["driftK"]:.6f}'))
    return report


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("build", type=Path)
    p.add_argument("--write", action="store_true")
    args = p.parse_args()
    rows = check(args.build.resolve()/"specimens0")
    assert rows == check(args.build.resolve()/"specimens1")
    buf = io.StringIO()
    w = csv.DictWriter(buf, rows[0], lineterminator="\n")
    w.writeheader()
    w.writerows(rows)
    if args.write:
        OUT.write_bytes(buf.getvalue().encode())
    elif OUT.read_bytes() != buf.getvalue().encode():
        raise SystemExit("Season diagnostics differ")
    print("Both plugin modes matched. Case, region 33 liquid days, persistent bands, refuge days")
    for k in range(0, len(rows), 32):
        print(rows[k]["case"], rows[k]["liquidDays"], sum(x["persistent"] for x in rows[k:k+32]),
              rows[k]["refugeDays"])
