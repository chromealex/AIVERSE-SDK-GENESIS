"""Independent orbital and thermal checks for S25 through S27."""
import math
from pathlib import Path
import subprocess
import sys
import tempfile

from migration import ROOT, GYR, close, invert, j, n, u

sys.path.insert(0, str(ROOT/"tools/reproduce/dione"))
import budget
import ocean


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


def check_evolution(pair, path):
    # Reconstruct the energy ledger in SI from the exported state, without
    # using the solver's power, time or latent-energy conversion constants.
    records = invert.rows(path/"evolution.csv")
    ends = {}
    for row in records:
        key = tuple(row[name] for name in
                    ("enceladus_gw", "common_gyr", "initial_ice_km", "initial_core_k"))
        age = float(row["elapsed_myr"])*GYR/1000
        r = 411000 + 1000*float(row["ocean_km"])
        assert 411000 <= r < 561400
        assert close(r, (561.4-float(row["ice_km"]))*1000)
        if key in ends:
            assert age > float(ends[key]["elapsed_myr"])*GYR/1000
            assert float(ends[key]["ocean_km"]) > 0
        else:
            assert age == 0
        ends[key] = row
        core_heat = (4*math.pi/3)*411000**3*2300*1000
        temp = 370+(float(key[3])-370)*math.exp(-age*2e7/core_heat)
        assert close(temp, float(row["core_k"]))
        supplied = (float(row["tide_gw"])+2)*1e9*age
        loss = float(row["lost_gw_myr"])*1e6*GYR
        latent = (4*math.pi/3)*920*333000*(r**3-(561400-1000*float(key[2]))**3)
        stored = core_heat*(temp-float(key[3]))
        scale = max(supplied, loss, 1e22)
        assert abs(latent+stored+loss-supplied) < 1e-8*scale
        for field, joules in (("latent_delta_gw_myr", latent), ("core_delta_gw_myr", stored),
                              ("supplied_gw_myr", supplied)):
            assert abs(float(row[field])*1e6*GYR-joules) < 1e-8*scale
    summary = invert.rows(path/"lifetime.csv")
    assert len(ends) == len(summary) == 117
    for row in summary:
        heat, time, shell, core = key = tuple(row[name] for name in
            ("enceladus_gw", "common_gyr", "initial_ice_km", "initial_core_k"))
        end = ends.pop(key)
        for field in ("elapsed_myr", "ice_km", "ocean_km", "core_k", "tide_gw"):
            assert row[field] == end[field]
        if heat == "control":
            assert time == "none" and float(row["tide_gw"]) == 0
        else:
            fit = next(f for f in budget.FITS if f[0] == float(heat))
            power = budget.bounds(pair, fit, None if time == "any" else float(time))[1]
            assert close(power, float(row["tide_gw"]))
        assert float(row["max_rel_error"]) < 1e-8
        frozen = row["state"] == "frozen"
        assert float(row["fine_difference"]) < (2e-5 if frozen else 1e-8)
        if frozen:
            assert float(row["ocean_km"]) == 0 and 0 < float(row["elapsed_myr"]) <= 4500
        else:
            assert row["state"] == "liquid" and float(row["ocean_km"]) > 0
            assert float(row["elapsed_myr"]) == 4500

    # At steady core temperature the freeze time is separable. Integrate
    # dt/dr over radius with independent midpoint quadrature.
    dr = 30400/4096
    radii = [411000+(i+.5)*dr for i in range(4096)]
    exact = math.fsum(4*math.pi*r*r*dr*920*333000 /
        (4*math.pi*651*math.log(270/87)*561400*r/(561400-r)-2e9) for r in radii)/(GYR/1000)
    errors = [abs(ocean.evolve(120, 370, 0, h)[-1][0]-exact) for h in (10, 5, 2.5)]
    assert errors[2] < 5e-8 and errors[2]*10 < errors[1] < errors[0]/10
    balance = budget.conduction(120)-2
    assert all(close(r[1], 120) for r in ocean.evolve(120, 370, balance, 5))
    assert ocean.evolve(120, 370, balance+1, 5)[-1][1] < 120
    for args in ((150.4,370,0,5), (120,269,0,5), (120,370,-1,5), (120,370,0,0)):
        try:
            ocean.evolve(*args)
        except ValueError:
            continue
        raise AssertionError("invalid moving boundary")


def check_transfer(pair, path):
    """Integrate the transit Green function independently by Simpson quadrature."""
    maximum = max(budget.bounds(pair, fit, 9)[1] for fit in budget.FITS)
    seen = set()
    for row in invert.rows(path/"transfer.csv"):
        temp, mean, phase, lag, t, energy, stored, delivered, err, coarse, fine = map(float, row.values())
        key = temp, mean, phase, lag
        assert key not in seen and 0 < t < 4500
        seen.add(key)
        assert mean*(1+abs(phase)) <= maximum+1e-8
        assert err < 1e-9 and coarse < 1e-6 and fine < 1e-7
        assert min(energy, stored, delivered) >= 0 and close(energy, stored+delivered)
        # Integrate the actual source, including the truncated final cycle.
        total = transit = 0.
        n = 1024
        for i in range(n+1):
            x = t*i/n
            weight = 1 if i in (0, n) else 4 if i%2 else 2
            q = mean*(1+phase*math.cos(math.tau*x/100))*weight*t/(3*n)
            total += q
            if lag:
                transit += q*math.exp((x-t)/lag)
        assert close(total, energy) and close(transit, stored)
        if not lag and not phase:
            assert close(t, ocean.evolve(120, temp, mean, .5)[-1][0])
    assert len(seen) == 36
    for args in ((1, 2, 1, 1), (1, 0, 0, 1), (1, 0, 1, -1), (math.nan, 0, 1, 1)):
        try:
            ocean.Transfer(*args)
        except ValueError:
            continue
        raise AssertionError("invalid forcing accepted")


def main():
    raw = [subprocess.check_output([exe], text=True) for exe in sys.argv[1:]]
    assert len(raw) == 2 and raw[0] == raw[1]
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp)
        source = path/"locking.csv"
        source.write_text(raw[0], encoding="utf-8")
        pair = invert.Pair(invert.rows(source))
        budget.generate(source, path)
        ocean.generate(source, path)
        check_evolution(pair, path)
        check_transfer(pair, path)
        for name, count in (("windows.csv", 16), ("shells.csv", 12),
                            ("lifetime.csv", 117), ("evolution.csv", 435), ("transfer.csv", 36)):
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
    print("S27: 36 transient histories, independent transit integral and zero-lag limit verified")
    print("S26: 117 trajectories, first-law closure, melting and step halving verified")
    print("S25: 16 power windows and 12 shell cases verified")


if __name__ == "__main__":
    main()
