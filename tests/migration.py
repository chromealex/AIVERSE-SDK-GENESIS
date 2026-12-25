"""Reconstruct the S24 bounds from orbital constants and audit both S23 builds."""
import csv
import json
import math
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / "tools/reproduce/migration"
sys.path.insert(0, str(TOOLS))
import invert

G = 6.67430e-11
GM = 37931206.23e9
GYR = 31557600e9
R = 60268e3
m = [7.21037e9/G, 73.11607e9/G]
a = [238400e3, 238400e3 * 4**(1/3)]
j = [mass*math.sqrt(GM*r) for mass, r in zip(m, a)]
n = [math.sqrt(GM/r**3) for r in a]
u = [1.5*G*mass**2/r*(R/r)**5*.382e-4 for mass, r in zip(m, a)]


def close(x, y):
    return math.isclose(x, y, rel_tol=2e-8, abs_tol=1e-8)


def check_bounds(folder):
    grid = invert.rows(folder/"thresholds.csv")
    assert len(grid) == 90*9
    for row in grid:
        t = float(row["gyr"])*GYR
        te, td = float(row["torque_e_nm"]), float(row["torque_d_nm"])
        assert close(te+td, sum(j)/(2*t))
        # Work supplied by Saturn minus the change of orbital binding energy.
        orbital = sum(GM*mass/(2*r*t) for mass, r in zip(m, a))
        power = (te*n[0]+td*n[1]-orbital)/1e9
        assert close(power, float(row["need_gw"])+float(row["dione_gw"]))
        assert close(te/(te+td), float(row["min_share"]))
        assert int(row["possible"]) == (td >= 0)
    assert sum(int(r["possible"]) == 0 for r in grid) == 10
    for r in invert.rows(folder/"ranges.csv"):
        for key, radius in zip(("e_cm_yr", "d_cm_yr"), a):
            assert close(float(r[key]), radius*100/(1e9*float(r["gyr"])))
        group = [v for v in grid if all(v[k] == r[k] for k in ("group", "gyr", "dione_gw"))]
        assert len(group) == int(r["cases"])
        assert sum(int(v["possible"]) for v in group) == int(r["possible"])
        for label, func in (("low", min), ("high", max)):
            assert close(float(r[label]), func(float(v["min_share"]) for v in group))


def check_fits(folder):
    inputs = json.loads((TOOLS/"protocol.json").read_text(encoding="utf-8"))["fits"]
    fits = invert.rows(folder/"fits.csv")
    assert len(fits) == 12
    for row in fits:
        heat, e, se, d, sd = next(v for v in inputs if v[0] == float(row["imposed_gw"]))
        t = sum(j)/(2*(e*u[0]+d*u[1]))
        assert close(float(row["central_gyr"]), t/GYR)
        residual = (n[0]*(e*u[0]-j[0]/(2*t)) + n[1]*(d*u[1]-j[1]/(2*t)))/1e9-heat
        assert close(float(row["remaining_gw"]), residual)
        def inside(gyr):
            delta = (heat+float(row["dione_gw"]))*1e9/(n[0]-n[1])
            qe = (j[0]/(2*gyr*GYR)+delta)/u[0]
            qd = (j[1]/(2*gyr*GYR)-delta)/u[1]
            return abs(qe-e) <= se and abs(qd-d) <= sd
        for time in (5, 9, 20):
            assert int(row[f"at{time}"]) == inside(time)
        if row["min_gyr"]:
            low, high = float(row["min_gyr"]), float(row["max_gyr"])
            assert low < high and inside((low+high)/2)
            for x, sign in ((low, 1), (high, -1)):
                assert inside(x*(1+sign*1e-6)) and not inside(x*(1-sign*1e-6))
        else:
            assert not row["max_gyr"] and float(row["dione_gw"]) == 25
            assert not any(inside(i/10) for i in range(1, 1001))


def main():
    archive = ROOT/"docs/migration"
    pair = invert.Pair(invert.rows(ROOT/"docs/locking/locking.csv"))
    assert close(pair.share(9, 0), j[0]/sum(j))
    for t, power in [(0, 0), (-1, 1), (5, -1), (math.inf, 0), (1, math.nan)]:
        try:
            pair.share(t, power)
        except ValueError:
            continue
        raise AssertionError("invalid input accepted")
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        data = [subprocess.check_output([exe], text=True) for exe in sys.argv[1:]]
        assert len(data) == 2 and data[0] == data[1]
        (folder/"locking.csv").write_text(data[0], encoding="utf-8")
        invert.generate(folder/"locking.csv", ROOT/"docs/core", folder)
        check_bounds(folder)
        check_fits(folder)
        for name in ("thresholds.csv", "ranges.csv", "fits.csv"):
            actual, expected = invert.rows(folder/name), invert.rows(archive/name)
            assert len(actual) == len(expected)
            for r, ref in zip(actual, expected):
                assert r.keys() == ref.keys()
                for key, value in r.items():
                    assert value == ref[key] or close(float(value), float(ref[key])), (name, key)
    print("S24: 810 inverse budgets and 12 conditional fits checked")


if __name__ == "__main__":
    main()
