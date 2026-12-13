"""Synthetic controls only. No schema readers or estimation from holdouts."""
import argparse
import csv
import io
from math import exp, log1p
import unittest

from paired import HERE, Stock, paired

INITIAL = Stock(8., 1., 2.)
# Place a transition between 32 and 64 parts before the wet recovery window.
CASES = {"wet": [(1, 1., 640., 1.), (2, 1., 640., 1.)],
         "dry_return": [(1, 3.36, 0., 0.), (2, .05, 1280., 1.)]}
GRIDS = (1, 2, 4, 8, 16, 32, 64, 128)


def matrix():
    for name, windows in CASES.items():
        for q in (0., .0625, .125, .25, .5, 1.):
            for m in GRIDS:
                for record in paired(INITIAL, windows, 8., q, m, packet_pair=q<1):
                    yield dict(case=name, **record)


def threshold():
    # One cohort, no synthesis, constant hazard. Independent analytic crossing.
    for n in GRIDS[1:]:
        critical = -n*log1p(-1/n)/.3
        for sign in (-1, 1):
            duration = critical*(1+sign*1e-7)
            w = [(1, duration, 0., 0.)]
            packet = paired(INITIAL, w, 8., .5, n)[1]
            continuous = paired(INITIAL, w, 8., 0., n)[0]
            exact = exp(-.3*duration)
            if ((packet["zero_b"] is not None) != (sign > 0) or
                    abs(continuous["final_a"] - exact) > 1e-13):
                raise ArithmeticError("Analytic dry limit mismatch")
            yield dict(steps=n, critical_years=critical, tested_years=duration,
                       exact_live_C=exact, continuous_C=continuous["final_a"],
                       one_packet_C=packet["final_b"], last_loss_part=packet["part_b"])


class Tests(unittest.TestCase):
    def test_analytic_boundary(self):
        rows = list(threshold())
        self.assertEqual(len(rows), 14)
        self.assertTrue(all(r["last_loss_part"] == r["steps"] for r in rows[1::2]))

    def test_fixed_integral(self):
        for row in matrix():
            self.assertEqual(row["supplied_J"], 1280.)
            self.assertLessEqual(max(row["used_a_J"], row["used_b_J"]), 1280.+1e-10)
            if row["axis"] == "units":
                self.assertEqual(row["max_live_gap"], 0.)
            elif row["axis"] == "time":
                self.assertEqual(row["q_a"], row["q_b"])
            else:
                self.assertEqual(row["steps_a"], row["steps_b"])

    def test_time_sensitive_recovery(self):
        out = paired(INITIAL, CASES["dry_return"], 8., 1., 32, packet_pair=False)[0]
        self.assertGreater(out["final_a"], 0)
        self.assertEqual(out["zero_b"], 1)
        self.assertEqual(out["final_b"], 0)
        # A longer return window reveals delayed loss on the coarse grid.
        long = [(1, 3.36, 0., 0.), (2, 1., 1280., 1.)]
        out = paired(INITIAL, long, 8., 1., 32, packet_pair=False)[0]
        self.assertEqual((out["zero_a"], out["zero_b"]), (2, 1))
        self.assertEqual((out["final_a"], out["final_b"]), (0, 0))

    def test_growth_limit(self):
        # In a well-supplied wet interval, dB/dt=(growth-loss) B.
        errors = []
        for n in GRIDS:
            r = paired(INITIAL, CASES["wet"], 8., 0., n)[0]
            errors.append(abs(r["final_a"] - exp(.15*2)))
        self.assertTrue(all(a > b for a,b in zip(errors, errors[1:])))
        self.assertLess(errors[-1], errors[0]/100)

    def test_bad_windows_and_unfunded_packet(self):
        for w, q in [([], 0.), ([(1,0.,1.,1.)], 0.), (CASES["wet"][::-1], 0.),
                     (CASES["wet"], .75)]:
            with self.assertRaises(ValueError):
                paired(INITIAL, w, 8., q)


def save(name, rows, write):
    stream = io.StringIO()
    writer = csv.DictWriter(stream, fieldnames=list(rows[0]), lineterminator="\n")
    writer.writeheader()
    for row in rows:
        writer.writerow({k: format(v, ".12g") if isinstance(v, float) else v for k,v in row.items()})
    file = HERE / (name+".csv")
    data = stream.getvalue().encode()
    if write:
        file.write_bytes(data)
    if file.read_bytes() != data:
        raise ValueError("Stale "+name)
    print(name, len(rows))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(Tests)
    if not unittest.TextTestRunner().run(suite).wasSuccessful():
        raise SystemExit(1)
    save("pairs", list(matrix()), args.write)
    save("boundary", list(threshold()), args.write)
