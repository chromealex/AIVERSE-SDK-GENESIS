"""Evaluate the frozen archive, without feeding any legacy Earth defaults."""
import csv
import json
import math
from pathlib import Path
import statistics
import subprocess
import sys
import unittest

from archive import COLUMNS, NAMES, QUERY, encode


def read(name):
    with open(name + ".csv", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def blackbody(teff, n=8192):
    # Dimensionless Planck power. Integrate directly instead of expanding in exp(-x).
    x = 1.438776877e-2/(700e-9*teff)
    step = (80-x)/n
    def integrand(i):
        u = x+i*step
        return u**3/math.expm1(u)
    weighted = math.fsum((4 if i % 2 else 2)*integrand(i) for i in range(1, n))
    return (integrand(0)+weighted+integrand(n))*step*5/math.pi**4


def evaluate(exe):
    rows = read("catalog")
    args = [(10**float(r["log_lum_solar"]), float(r["axis_au"]), float(r["teff_k"])) for r in rows]
    request = "".join(f"{lstar} {a} {t}\n" for lstar, a, t in args)
    response = subprocess.check_output([exe], input=request, text=True).splitlines()
    solar = 3.828e26/(4*math.pi*149597870700**2)
    for r, (lstar, a, t), line in zip(rows, args, response, strict=True):
        beam, fraction = map(float, line.split())
        axis = beam / solar
        observed = float(r["insolation_earth"])
        numerical = abs(axis/(lstar/a**2)-1)
        difference = abs(fraction-blackbody(t))
        if not (numerical <= 1e-12 and difference <= 1e-9):
            raise ValueError(r["name"])
        yield dict(name=r["name"], sdk_beam_at_axis_w_m2=f"{beam:.8g}",
                   sdk_axis_earth=f"{axis:.8g}", archive_insol_earth=observed,
                   difference_pct=f"{100*(axis/observed-1):.6f}",
                   planck_below700_fraction=f"{fraction:.9f}",
                   axis_rel_err=f"{numerical:.2e}", planck_abs_err=f"{difference:.2e}")


class Catalog(unittest.TestCase):
    def test_population(self):
        rows = read("catalog")
        self.assertEqual(sorted(r["name"] for r in rows), sorted(NAMES))
        self.assertEqual(len(rows), 19)
        self.assertEqual(json.loads(Path("tap.json").read_text())["query"], QUERY)
        for r in rows:
            self.assertTrue(r["observed_signal"] and r["ks_mag"])
            self.assertTrue(2000 <= float(r["teff_k"]) <= 8000)
            self.assertGreater(float(r["axis_au"]), 0)
            self.assertGreater(float(r["insolation_earth"]), 0)
            self.assertTrue(r["unknown_or_unconstrained_here"])

    def test_domains(self):
        catalog = {r["name"]: r for r in read("catalog")}
        self.assertFalse(catalog["Proxima Cen b"]["radius_earth"])
        self.assertFalse(catalog["Proxima Cen b"]["mass_earth"])
        self.assertTrue(catalog["Proxima Cen b"]["msini_earth"])
        self.assertFalse(catalog["WASP-12 b"]["eccentricity"])
        self.assertFalse(catalog["Kepler-452 b"]["mass_earth"])
        params = read("parameters")
        self.assertEqual(len({(p["name"], p["source_field"]) for p in params}), len(COLUMNS)*len(NAMES))
        for p in params:
            if p["value"]:
                self.assertTrue(p["url"].startswith("https://"))
            v = catalog[p["name"]][p["field"]]
            if p["evidence"] in ("limit", "zero without uncertainty", "disputed RV eccentricity"):
                self.assertFalse(v)
            else:
                self.assertEqual(v, p["value"])


if __name__ == "__main__":
    if not unittest.TextTestRunner().run(unittest.defaultTestLoader.loadTestsFromTestCase(Catalog)).wasSuccessful():
        sys.exit(1)
    output = list(evaluate(sys.argv[1]))
    path = Path("diagnostics.csv")
    if sys.argv[2:] == ["--write"]:
        path.write_bytes(encode(output))
    old = read("diagnostics")
    for a, b in zip(output, old, strict=True):
        if a["name"] != b["name"]:
            sys.exit("order changed")
        for key in a.keys() - {"name"}:
            eps = 1e-9 if key == "planck_abs_err" else 1e-12
            if not math.isclose(float(a[key]), float(b[key]), rel_tol=1e-8, abs_tol=eps):
                sys.exit("numeric drift")
    diff = [abs(float(r["difference_pct"])) for r in output]
    print("n, median and maximum absolute relative difference (%)", len(diff), statistics.median(diff), max(diff))
    for key in ("axis_rel_err", "planck_abs_err"):
        print(key, max(float(r[key]) for r in output))
