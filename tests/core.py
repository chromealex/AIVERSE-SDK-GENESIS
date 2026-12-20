"""Reproduce S22 in both modes and check the ledgers independently."""
import concurrent.futures
import csv
import math
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ARCHIVE = ROOT / "docs" / "core"
TEXT = ("body", "status", "thinner", "thicker", "chain", "scenario")
G = 6.67430e-11


def close(a, b, rel=1e-8):
    return math.isclose(a, b, rel_tol=rel, abs_tol=1e-10)


def parse(text):
    rows = list(csv.DictReader(text.splitlines()))
    for r in rows:
        for k, v in r.items():
            if k not in TEXT:
                r[k] = float(v)
                assert math.isfinite(r[k]), (k, v)
    return rows


def outputs():
    args = [(), ("--resolution",), ("--torque",), ("--ceiling",)]
    jobs = [(exe, a) for a in args for exe in sys.argv[1:3]]
    run = lambda job: subprocess.check_output([job[0], *job[1]], text=True, encoding="utf-8")
    with concurrent.futures.ThreadPoolExecutor(len(jobs)) as pool:
        data = list(pool.map(run, jobs))
    out = {}
    for name, i in zip(("interior", "resolution", "torque", "ceiling"), range(0, len(data), 2)):
        assert data[i] == data[i+1], f"{name}: numeric modes differ"
        out[name] = data[i]
    return out


def probe(name, index, r):
    step = int(r["iterations"])
    traces = [subprocess.check_output([exe, "--probe", name, str(index)], text=True)
              for exe in sys.argv[1:3]]
    assert traces[0] == traces[1]
    trace = list(map(float, traces[0].splitlines()))
    assert len(trace) == min(step+1, 1200) and all(x >= 1e-9 for x in trace[:step-1])
    assert trace[step-1] == r["residual_k"]
    assert all(math.isfinite(x) and x >= 0 for x in trace)
    return trace


def check_crossing(name, index, r, a):
    """Certify a one-step change from rounding at the 1 nK stop."""
    assert name in ("interior", "resolution") and r["valid"] == a["valid"] == 1
    step, archived = int(r["iterations"]), int(a["iterations"])
    assert step == r["iterations"] and archived == a["iterations"]
    assert abs(step - archived) == 1 and min(step, archived) > 0
    assert 0 <= r["residual_k"] < 1e-9 and 0 <= a["residual_k"] < 1e-9
    trace = probe(name, index, r)
    # At the same iteration require agreement within 10 pK. The first
    # success of the earlier run must itself be within 2 pK of the stop.
    assert abs(trace[archived-1] - a["residual_k"]) <= 1e-11
    earlier = min((r, a), key=lambda row: row["iterations"])
    assert abs(earlier["residual_k"] - 1e-9) <= 2e-12


def matches(name, text):
    rows, ref = parse(text), parse((ARCHIVE / f"{name}.csv").read_text(encoding="utf-8"))
    assert len(rows) == len(ref)
    for index, (r, a) in enumerate(zip(rows, ref)):
        assert r.keys() == a.keys()
        shifted = r.get("iterations") != a.get("iterations")
        if shifted:
            check_crossing(name, index, r, a)
        for k in r:
            if shifted and k in ("iterations", "residual_k"):
                continue
            assert r[k] == a[k] if k in TEXT else close(r[k], a[k]), (name, k, r[k], a[k])
    return rows


def torque_check(rows):
    # Independent S19 constants: Saturn, Enceladus and Dione.
    gm, radius, host = 37931206.23e9, 60268e3, 1.59e-4
    moons = [(7.21037e9/G, 238400e3), (73.11607e9/G, 238400e3*4**(1/3))]
    n = [math.sqrt(gm/a**3) for _, a in moons]
    lam = [m*math.sqrt(gm*a) for m, a in moons]
    nbar = sum(x*y for x, y in zip(n, lam))/sum(lam)
    tau = [1.5*host*G*m*m/a*(radius/a)**5 for m, a in moons]
    for r in rows:
        if r["chain"] != "enceladus-dione":
            continue
        k = (r["inner_k2q"], r["outer_k2q"])
        excess = sum((n[j]-nbar)*tau[j]*k[j]/host for j in range(2))
        assert close(excess/1e9, r["excess_gw"], 1e-10), r
    central = {r["scenario"]: r["excess_gw"] for r in rows}
    assert close(central["merged_central"], 9.810864000135, 1e-10)
    jup = [r for r in rows if r["chain"] == "io-europa-ganymede"]
    assert all(close(r["excess_gw"]/r["inner_k2q"], jup[0]["excess_gw"]/jup[0]["inner_k2q"]) for r in jup)


def ledger(rows):
    for r in rows:
        assert r["valid"] == all(r[k] == "ok" for k in ("status", "thinner", "thicker"))
        assert r["identity"] < 1e-6
        if not r["valid"]:
            continue
        enc = r["body"] == "enceladus"
        radius, surface = (252100, 75) if enc else (1560800, 100)
        d = 1000*r["km"]
        assert r["residual_k"] < 1e-9 and r["balance"] < 1e-12
        assert close(r["base_gw"] + r["ice_gw"], r["out_gw"])
        assert close(r["radio_gw"] + r["rock_gw"] + r["missing_gw"], r["base_gw"])
        cold = 4*math.pi*566.8*radius*(radius-d)*math.log(r["base_k"]/surface)/d
        assert r["out_gw"] > cold/1e9 > r["base_gw"] > 0
        rate = r["missing_gw"]*1e9*31557600/(4*math.pi*(radius-d)**2*333535)
        assert close(rate, r["freeze_mm_yr"])
        need = r["ice_gw"] + r["rock_gw"] + max(0, r["missing_gw"])
        assert close(r["chain_ratio"]*r["chain_gw"], need)
        if r["rock_mu"] == 0:
            assert r["rock_gw"] == 0


def membrane(rows, s21):
    # Rigid rock against the S21 membrane at the same resolution.
    ref = {tuple(r[k] for k in ("body", "km", "salt", "section", "eta")): r
           for r in s21 if r["n"] == 128}
    rigid = [r for r in rows if r["rock_mu"] == 0]
    assert len(rigid) == 96
    for r in rigid:
        a = ref[tuple(r[k] for k in ("body", "km", "salt", "section", "eta"))]
        assert r["valid"] == a["valid"] and r["screen_nu"] == a["screen_nu"]
        if r["valid"]:
            assert abs(r["real"]/a["real"]-1) < .07 and abs(r["loss"]/a["loss"]-1) < .035
            assert abs(r["base_gw"]-a["base_gw"]) < (15 if r["body"] == "europa" else .03)


def resolution(fine, rows):
    base = {tuple(r[k] for k in ("body", "km", "salt", "section", "eta", "rock_mu", "rock_eta")): r for r in rows}
    assert len(fine) == 576
    for r in fine:
        a = base[tuple(r[k] for k in ("body", "km", "salt", "section", "eta", "rock_mu", "rock_eta"))]
        assert r["valid"] == a["valid"]
        if r["valid"] and r["n"] == 256:
            for k in ("base_gw", "ice_gw", "rock_gw", "out_gw"):
                assert abs(r[k]-a[k]) <= .006*a["out_gw"], (k, r, a)


def findings(folder):
    summary = parse((folder / "summary.csv").read_text(encoding="utf-8"))
    coverage = {(r["body"], r["scenario"]): r for r in parse((folder / "coverage.csv").read_text(encoding="utf-8"))}
    closing = parse((folder / "closing.csv").read_text(encoding="utf-8"))
    enc = [r for r in summary if r["body"] == "enceladus"]
    assert max(r["rock_gw_max"] for r in enc) < 22
    assert sum(r["closed"] for r in enc) == 36 and sum(r["closed_central_torque"] for r in enc) == 0
    assert all(r["closed"] == 0 for r in enc if r["rock_eta"] > 1e12)
    assert coverage["enceladus", "merged_central"]["covered"] == 0
    assert coverage["enceladus", "members_central"]["covered"] == 0
    assert coverage["enceladus", "enceladus_plus1sigma"]["covered"] == 40
    assert coverage["enceladus", "dione_minus1sigma"]["covered"] == 12
    assert all(coverage["europa", s]["covered"] == 20 for s in ("central", "minus2sigma"))
    assert sum(r["closing_rocks"] > 0 for r in closing if r["body"] == "enceladus") == 12
    assert all(r["km"] == 26 for r in closing if r["body"] == "enceladus" and r["closing_rocks"])
    assert all(r["closing_rocks"] > 0 for r in closing if r["body"] == "europa")
    eur = [r for r in summary if r["body"] == "europa" and r["rock_eta"] == 1e20]
    assert sum(r["closed"] for r in eur) == 2


def main():
    out = outputs()
    rows = matches("interior", out["interior"])
    fine = matches("resolution", out["resolution"])
    torque = matches("torque", out["torque"])
    ceiling = matches("ceiling", out["ceiling"])
    assert len(rows) == 2016 and len(torque) == 17 and len(ceiling) == 30
    probe("interior", 0, rows[0])
    for name, grid in (("interior", rows), ("resolution", fine)):
        for index in ("-1", "1foo", str(len(grid))):
            bad = subprocess.run([sys.argv[1], "--probe", name, index], capture_output=True)
            assert bad.returncode > 0 and not bad.stdout
    torque_check(torque)
    s21 = parse((ROOT / "docs/shell/budgets.csv").read_text(encoding="utf-8"))
    ledger(rows)
    ledger(fine)
    membrane(rows, s21)
    resolution(fine, rows)
    enc = [r for r in ceiling if r["body"] == "enceladus"]
    assert all(r["valid"] and 1e10 < r["rock_eta"] < 1e20 for r in ceiling)
    assert min(r["rock_gw"] for r in enc) > 35 and max(r["need_gw"] for r in enc) < 70
    sys.path.insert(0, str(ROOT / "tools/reproduce/core"))
    import summary
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        (tmp / "interior.csv").write_text(out["interior"], encoding="utf-8")
        (tmp / "torque.csv").write_text(out["torque"], encoding="utf-8")
        summary.tables(tmp)
        for name in ("summary", "coverage", "closing"):
            assert (tmp / f"{name}.csv").read_text(encoding="utf-8") == \
                (ARCHIVE / f"{name}.csv").read_text(encoding="utf-8"), name
        findings(tmp)
    print("S22 verified 2016 interiors, 576 resolution rows, 17 torque scenarios and 30 ceilings")


if __name__ == "__main__":
    main()
