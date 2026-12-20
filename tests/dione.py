"""Independent orbital and thermal checks for S25."""
import math
from pathlib import Path
import subprocess
import sys
import tempfile

from migration import ROOT, GYR, close, invert, j, n, u

sys.path.insert(0, str(ROOT/"tools/reproduce/dione"))
import budget


def check_window(pair, fit, t):
    heat, e, se, d, sd = fit
    band = budget.bounds(pair, fit, t)
    # Recover direct torques at fixed total angular momentum input.
    def inside(p):
        shift = (heat+p)*1e9/(n[0]-n[1])
        if t is None:
            low = max(0, (e-se)*u[0]-shift)/j[0]
            high = ((e+se)*u[0]-shift)/j[0]
            return max(low, (max(0,d-sd)*u[1]+shift)/j[1]) <= min(high, ((d+sd)*u[1]+shift)/j[1])
        return (abs((j[0]/(2*t*GYR)+shift)/u[0]-e) <= se and
                abs((j[1]/(2*t*GYR)-shift)/u[1]-d) <= sd)
    probes = [0, 5, 25, *[x/10 for x in range(300)]]
    if band:
        lo, hi = band
        probes.extend([hi-1e-6, hi+1e-6, lo+1e-6])
        if lo > 0:
            probes.append(lo-1e-6)
    for p in probes:
        assert inside(p) == (band is not None and band[0] <= p <= band[1])


def main():
    raw = [subprocess.check_output([exe], text=True) for exe in sys.argv[1:]]
    assert len(raw) == 2 and raw[0] == raw[1]
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp)
        source = path/"locking.csv"
        source.write_text(raw[0], encoding="utf-8")
        pair = invert.Pair(invert.rows(source))
        budget.generate(source, path)
        for name, count in (("windows.csv", 16), ("shells.csv", 12)):
            actual = invert.rows(path/name)
            ref = invert.rows(ROOT/"docs/dione"/name)
            assert len(actual) == len(ref) == count
            for row, expected in zip(actual, ref):
                assert row.keys() == expected.keys()
                for key, v in row.items():
                    assert v == expected[key] or close(float(v), float(expected[key]))
        for fit in budget.FITS:
            for t in (None, 5, 9, 20):
                check_window(pair, fit, t)
        for row in invert.rows(path/"shells.csv"):
            heat, need = float(row["enceladus_gw"]), float(row["need_gw"])
            steps = 4096
            dr = float(row["km"])*1000/steps
            resistance = sum(dr/(4*math.pi*(561400-(i+.5)*dr)**2) for i in range(steps))
            assert close(651*math.log(270/87)/resistance/1e9, need+2)
            assert close(float(row["loss_gw"]), need+2)
            shift = (heat+need)*1e9/(n[0]-n[1])
            assert close(float(row["free_delta_per_gyr"]), 2*GYR*shift*(1/j[0]+1/j[1]))
            fit = next(f for f in budget.FITS if f[0] == heat)
            for t in (None, 5, 9, 20):
                band = budget.bounds(pair, fit, t)
                allowed = bool(row["min_gyr"]) if t is None else bool(int(row[f"at{t}"]))
                assert allowed == (band is not None and band[0] <= need <= band[1])
            if row["min_gyr"]:
                for key, sign in (("min_gyr", 1), ("max_gyr", -1)):
                    for eps in (-1e-6, 1e-6):
                        band = budget.bounds(pair, fit, float(row[key])+eps)
                        assert (band is not None and band[0] <= need <= band[1]) == (sign*eps > 0)
    assert 18.9 < budget.conduction(120) < 19.3
    for bad in (0, -1, 561.4, math.nan):
        try:
            budget.conduction(bad)
        except ValueError:
            continue
        raise AssertionError("invalid shell")
    print("S25: 16 power windows and 12 shell cases verified")


if __name__ == "__main__":
    main()
