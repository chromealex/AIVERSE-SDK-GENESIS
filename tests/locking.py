"""Reproduce S23 in both modes and rebuild the torques from published constants."""
import csv
import math
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ARCHIVE = ROOT / "docs" / "locking"
G, GYR = 6.67430e-11, 1e9*31557600


def close(a, b, rel=1e-9):
    return math.isclose(a, b, rel_tol=rel, abs_tol=1e-12)


def main():
    out = [subprocess.check_output([exe], text=True, encoding="utf-8") for exe in sys.argv[1:3]]
    assert out[0] == out[1], "numeric modes differ"
    rows = list(csv.DictReader(out[0].splitlines()))
    ref = list(csv.DictReader((ARCHIVE / "locking.csv").read_text(encoding="utf-8").splitlines()))
    assert len(rows) == len(ref) == 23
    for r, a in zip(rows, ref):
        for k in r:
            assert r[k] == a[k] if k in ("migration", "split") else close(float(r[k]), float(a[k]), 1e-8)
    # S19 constants: Saturn, Enceladus and Dione.
    gm, radius, spin = 37931206.23e9, 60268e3, 2*math.pi/(10*3600+33*60+34)
    moons = [(7.21037e9/G, 238400e3), (73.11607e9/G, 238400e3*4**(1/3))]
    n = [math.sqrt(gm/a**3) for _, a in moons]
    J = [m*math.sqrt(gm*a) for m, a in moons]
    nbar = sum(x*y for x, y in zip(n, J))/sum(J)
    unit = [1.5*G*m*m/a*(radius/a)**5 for m, a in moons]
    for r in rows:
        f = {k: float(v) for k, v in r.items() if k not in ("migration", "split")}
        tau = (f["torque_e_nm"], f["torque_d_nm"])
        assert close(sum(tau), (J[0]+J[1])/(2*f["t_tide_gyr"]*GYR))
        assert close(f["k2q_e"], tau[0]/unit[0]) and (tau[1] == 0 or close(f["k2q_d"], tau[1]/unit[1]))
        assert close(f["excess_gw"]*1e9, sum((n[i]-nbar)*tau[i] for i in range(2)))
        assert close(f["saturn_tw"]*1e12, sum(tau[i]*(spin-n[i]) for i in range(2)))
        assert close(f["enceladus_share"], tau[0]/sum(tau))
    merged = next(r for r in rows if r["split"] == "s19_merged")
    assert close(float(merged["excess_gw"]), 9.810864000135)
    # Fuller et al. 2016 Eq. 12 with t_p infinite and t_alpha 50 Gyr.
    grav = next(r for r in rows if r["migration"] == "gravity_talpha50")
    assert close(float(grav["t_tide_gyr"]), 1.5*50/(spin/n[0]-1))
    sys.path.insert(0, str(ROOT / "tools/reproduce/locking"))
    import summary
    with tempfile.TemporaryDirectory() as tmp:
        p = Path(tmp) / "locking.csv"
        p.write_text(out[0], encoding="utf-8")
        summary.coverage(p, ROOT / "docs/core", Path(tmp) / "coverage.csv")
        text = (Path(tmp) / "coverage.csv").read_text(encoding="utf-8")
    assert text == (ARCHIVE / "coverage.csv").read_text(encoding="utf-8")
    cov = {(r["migration"], r["split"]): r for r in csv.DictReader(text.splitlines())}
    for m in ("observed_5gyr", "observed_10gyr", "observed_20gyr", "inertial_tp6"):
        assert cov[m, "enceladus_only"]["rigid_covered"] == "40"
        assert cov[m, "lainey2020_3gw"]["rigid_covered"] == "0"
    assert cov["observed_10gyr", "equal_k2q"]["rigid_covered"] == "0"
    assert cov["observed_5gyr", "equal_k2q"]["rigid_covered"] == "12"
    print("S23 verified 23 torque scenarios against published constants and S22 requirements")


if __name__ == "__main__":
    main()
