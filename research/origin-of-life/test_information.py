import csv
import io
import itertools
import math
from pathlib import Path
import unittest

import information as model


def binary_entropy(p):
    return 0.0 if p in (0, 1) else -p * math.log2(p) - (1 - p) * math.log2(1 - p)


class InformationControls(unittest.TestCase):
    def test_composed_channel_against_parity_formula(self):
        rows = [r for r in model.rows() if r['case'] == 'channel']
        self.assertEqual([(float(r['flip']), r['steps']) for r in rows],
                         [(p, t) for p in (0, 0.1, 0.5, 1) for t in range(1, 9)])
        for row in rows:
            p, t = float(row['flip']), row['steps']
            odd = (1 - (1 - 2*p)**t) / 2
            with self.subTest(p=p, t=t):
                self.assertAlmostEqual(row['match'], 1 - odd, delta=1e-12)
                self.assertEqual(row['h_x'], 1)
                self.assertEqual(row['h_y'], 1)
                self.assertAlmostEqual(row['i_xy'], 1 - binary_entropy(odd), delta=1e-12)
                self.assertEqual(row['i_xy_given_e'], row['i_xy'])

    def test_common_cause_and_independent_assignment(self):
        rows = {r['case']: r for r in model.rows()}
        common = rows['common_driver']
        self.assertEqual((common['match'], common['i_xy'], common['i_xy_given_e']), (1, 1, 0))
        self.assertEqual(rows['independent']['i_xy'], 0)

    def test_closed_maps(self):
        for mapping in itertools.product(range(4), repeat=4):
            row = model.describe("map", model.closed(mapping), labels=False)
            self.assertLessEqual(row['h_y'], row['h_x'])
            self.assertEqual(row['h_y'] == row['h_x'], len(set(mapping)) == 4)
            self.assertAlmostEqual(row['i_xy'], row['h_y'], delta=1e-12)

    def test_independent_readings_against_binomial(self):
        previous = 0
        for t in range(1, 9):
            joint = model.observations(model.FLIPS[1], t)
            for x in range(2):
                p = 0.9 if x else 0.1
                for k in range(t + 1):
                    expected = math.comb(t, k) * p**k * (1-p)**(t-k) / 2
                    self.assertAlmostEqual(joint[x, k, 0], expected, delta=1e-12)
            bits = model.information(joint)
            self.assertGreater(bits, previous)
            self.assertLessEqual(bits, 1)
            previous = bits

    def test_differential_retention(self):
        copied = model.describe("copy", model.retained(True))
        independent = model.describe("draw", model.retained(False))
        self.assertEqual(copied['p_x1'], independent['p_x1'])
        self.assertEqual(copied['p_x1'], 0.75)
        self.assertEqual(copied['p_y1'], 0.75)
        self.assertAlmostEqual(copied['i_xy'], binary_entropy(0.75), delta=1e-12)
        self.assertEqual(independent['p_y1'], 0.5)
        self.assertEqual(independent['i_xy'], 0)

    def test_saved_result(self):
        output = io.StringIO()
        model.write(output)
        observed = list(csv.reader(io.StringIO(output.getvalue())))
        with Path(__file__).with_name("information.csv").open(newline="") as stream:
            saved = list(csv.reader(stream))
        self.assertEqual(len(observed), 47)
        self.assertEqual(observed[0], saved[0])
        self.assertEqual(len(saved), len(observed))
        for a, b in zip(observed[1:], saved[1:]):
            self.assertEqual(a[:2], b[:2])
            self.assertEqual(len(a), len(b))
            for x, y in zip(a[2:], b[2:]):
                if x and y:
                    self.assertAlmostEqual(float(x), float(y), delta=1e-12)
                else:
                    self.assertEqual(x, y)


if __name__ == "__main__":
    unittest.main()
