"""Reproduce S21 in both modes and check the energy ledger independently."""
import csv
import math
from pathlib import Path
import subprocess
import sys

ARCHIVE = Path(__file__).resolve().parents[1] / "docs" / "shell"


def close(a, b):
    return math.isclose(a, b, rel_tol=1e-8, abs_tol=1e-10)


def read(name, *args):
    def run(exe):
        return subprocess.check_output([exe, *args], text=True, encoding="utf-8")
    data = run(sys.argv[1])
    assert data == run(sys.argv[2])
    rows = list(csv.DictReader(data.splitlines()))
    archived = list(csv.DictReader((ARCHIVE / name).read_text(encoding="utf-8").splitlines()))
    assert len(rows) == len(archived)
    for r, ref in zip(rows, archived):
        assert r.keys() == ref.keys()
        for k, v in r.items():
            if k in ("body", "status", "thinner", "thicker"):
                assert v == ref[k]
            else:
                r[k] = float(v)
                assert math.isfinite(r[k]) and close(r[k], float(ref[k])), (name, k, v, ref[k])
    return rows


def audit():
    sys.path.insert(0, str(ARCHIVE.parents[1] / "tools/reproduce/shell"))
    import plot
    source = (ARCHIVE / "budgets.csv").read_text(encoding="utf-8")
    assert plot.figure(list(csv.DictReader(source.splitlines()))) == (ARCHIVE / "power.svg").read_text(encoding="utf-8")

    io = read("io.csv", "--io")
    assert len(io) == 20
    assert sum(r["response_ok"] for r in io) == 2
    assert not any(r["response_ok"] and r["heat_ok"] for r in io)
    example, = read("inverse.csv", "--inverse")
    assert example["overlap_low"] < example["loss"] < example["overlap_high"]
    assert 93 < example["total_tw"] < 117 and close(example["real"], .125)
    for r in io + [example]:
        # S19 Io constants. Reconstruct the response from compliance.
        radius, gm = 1821490, 5959.91547e9
        n = math.sqrt(126686531.9e9 / 421800000**3)
        rho = gm / 6.67430e-11 / (4*math.pi/3 * radius**3)
        compliance = 1/(r["gpa"]*1e9) - 1j/(n*r["eta"])
        k = 1.5 / (1 + 9.5 * radius/(rho * gm * compliance))
        assert close(k.real, r["real"]) and close(-k.imag, r["loss"])
        if "tidal_tw" in r:
            assert close(r["tidal_tw"], 10.5*(n*radius)**5 * .004**2 * r["loss"]/6.67430e-11/1e12)
    rows = read("budgets.csv")
    assert len(rows) == 288
    groups = {}
    for r in rows:
        key = tuple(r[k] for k in ("body", "km", "salt", "section", "eta"))
        groups.setdefault(key, {})[r["n"]] = r
        assert r["valid"] == all(r[k] == "ok" for k in ("status", "thinner", "thicker"))
        if not r["valid"]:
            assert r["status"] == "inverted" and r["base_gw"] < 0
            continue
        assert r["residual_k"] < 1e-9 and r["balance"] < 1e-12
        assert 0 < r["base_gw"] < r["cold_gw"] < r["out_gw"]
        assert close(r["base_gw"] + r["ice_gw"], r["out_gw"])
        assert close(r["radio_gw"] + r["missing_gw"], r["base_gw"])
        enc = r["body"] == "enceladus"
        radius, surface = (252100, 75) if enc else (1560800, 100)
        d = 1000*r["km"]
        cold = 4*math.pi*566.8*radius*(radius-d)*math.log(r["base_k"]/surface)/d
        assert close(cold/1e9, r["cold_gw"])
        rate = r["missing_gw"]*1e9*31557600/(4*math.pi*(radius-d)**2*333535)
        assert close(rate, r["freeze_mm_yr"])
        assert close(r["chain_ratio"]*r["chain_gw"], r["out_gw"]-r["radio_gw"])
        assert r["slope_gw_km"] < 0
        if enc:
            assert r["chain_ratio"] > 2
    assert len(groups) == 96
    for g in groups.values():
        assert set(g) == {64, 128, 256}
        assert len({r["valid"] for r in g.values()}) == 1
        if g[256]["valid"]:
            for name in ("base_gw", "out_gw", "ice_gw"):
                assert abs(g[256][name]-g[128][name]) < .1
    fine = [g[256] for g in groups.values() if g[256]["valid"]]
    assert len(fine) == 88
    assert sum(20 <= r["out_gw"] <= 35 for r in fine if r["body"] == "enceladus") == 30
    assert sum(r["missing_gw"] < 0 for r in fine) == 6
    conductive = [r for r in fine if r["screen_nu"] == 1]
    assert len(conductive) == 60 and all(r["missing_gw"] > 0 for r in conductive)
    assert sum(r["body"] == "enceladus" for r in conductive) == 40
    print("S21 verified 20 Io cases, one inverse example, 96 paired three-resolution profiles")


if __name__ == "__main__":
    audit()
