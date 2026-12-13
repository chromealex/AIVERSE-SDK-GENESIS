"""Read the unmodified SDK profile and audit published joint mean fluxes."""
import argparse
import csv
import io
import math
from decimal import Decimal as D
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / "examples"))
from planets import layers, profile

SIGMA = 5.670374419e-8


def check(ok, why):
    if not ok:
        raise ValueError(why)


def read(name):
    with (HERE / name).open(encoding="utf-8") as f:
        return list(csv.DictReader(f, strict=True))


def fluxes():
    rows = read("heat.csv")
    check(len(rows) == len({r["name"] for r in rows}) == 10, "coverage")
    sources = {r["id"] for r in read("sources.csv")}
    for r in rows:
        check(None not in r and set(r["sources"].split()) <= sources, "source")
        if r["bond"]:
            check(0 < float(r["bond"]) < 1 and float(r["bond_err"]) > 0, "albedo")
        if not r["internal_Wm2"]:
            check(not any(r[k] for k in ("asr_Wm2", "olr_Wm2", "tidal_Wm2")), "unknown")
            continue
        a, t, i = (D(r[k + "_Wm2"]) for k in ("asr", "olr", "internal"))
        halfstep = sum(D(10)**v.as_tuple().exponent for v in (a, t, i)) / 2
        residual = a + i - t
        check(abs(residual) <= halfstep, "tabulated balance")
        check(abs(residual + i) > halfstep, "double-count control")
        check(not r["tidal_Wm2"], "unallocated source")
        cold, full = [(float(f) / SIGMA)**.25 for f in (a, t)]
        yield [r["name"], residual, halfstep, residual + i, round(float(t/a), 5),
               round(cold, 4), round(full, 4), round(full - cold, 4)]


def profiles():
    check(set(layers()) == {"jupiter", "saturn", "uranus", "neptune"}, "profiles")
    for name, grid in layers().items():
        p = sorted(r["pressurePa"] for r in grid)
        for outside in (p[0] - 1, p[-1] + 1):
            try:
                profile(name, outside)
            except ValueError:
                continue
            raise ValueError("uncontrolled extrapolation")
        previous = -math.inf
        for k in range(101):
            pressure = round(p[0] * (p[-1] / p[0])**(k / 100))
            t = profile(name, pressure)["temperatureC"] + 273.15
            check(t >= previous, "non-monotone pressure grid")
            previous = t
        for pressure in p:
            yield [name, pressure, round(profile(name, pressure)["temperatureC"] + 273.15, 2)]


def comparison():
    errors = []
    for r in read("temperatures.csv"):
        sdk = profile("jupiter", int(r["Pa"]))["temperatureC"] + D("273.15")
        error = sdk - D(r["T_K"])
        inside = abs(error) <= D(r["u_K"])
        if r["sample"].startswith("Voyager"):
            errors.append(abs(error))
        yield [r["sample"], sdk, error, int(inside)]
    check(len(errors) == 2, "Voyager coverage")
    print("Voyager 1 paired MAE (K)", sum(errors) / len(errors))


def save(name, header, rows, write):
    buf = io.StringIO(newline="")
    out = csv.writer(buf, lineterminator="\n")
    out.writerow(header.split())
    out.writerows(rows)
    data = buf.getvalue().encode()
    if write:
        (HERE / name).write_bytes(data)
    else:
        check((HERE / name).read_bytes() == data, name + " replay")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    write = parser.parse_args().write
    balances = list(fluxes())
    check(len(balances) == 4, "giants")
    save("budget.csv", "name net_Wm2 rounding_Wm2 duplicated_internal_net_Wm2 "
         "olr_asr_ratio asr_equiv_K effective_K difference_K", balances, write)
    save("levels.csv", "name pressure_Pa T_K", profiles(), write)
    save("residuals.csv", "sample sdk_K sdk_minus_reference_K inside_published", comparison(), write)
    # Cassini epoch energies, in 1e23 J, Creecy et al. 2021 (T1).
    titan = 100 * (1.208 - 1.174) / 1.174
    check(abs(titan - 2.9) <= 0.8, "Titan integral")
    print(f"Titan net/emitted {titan:.4f}%. Four flux closures and 404 profile samples checked.")
