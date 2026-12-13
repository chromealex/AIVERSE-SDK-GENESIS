import csv
import unittest

from replay import HERE, ORDERS, STEPS, advance, logistic


class TimingTests(unittest.TestCase):
    def test_owner_examples(self):
        self.assertEqual(logistic(4, 11, 116), 295)
        self.assertEqual(logistic(5, 3, 73), -243)
        self.assertEqual(logistic(5, 1, 73), -365)
        self.assertEqual(logistic(5, 0, 73), -365)
        self.assertEqual(advance(1, 1, 14, 84, 93, "joint", 1),
                         (0, 985, 77, 93, 1, "both"))

    def test_singleton_order(self):
        self.assertEqual(advance(1, 0, 9, 108, 94, "joint", 1)[:2], (1, 1))
        self.assertEqual(advance(1, 0, 9, 108, 94, "growth_first", 1)[:2], (1, 1))
        self.assertEqual(advance(1, 0, 9, 108, 94, "death_first", 1),
                         (0, 906, 0, 94, 1, "death"))

    def test_fractional_rates(self):
        # Even 1 milli-unit per tick must survive subdivision into 64 parts.
        for steps in STEPS:
            for order in ORDERS:
                b = advance(1, 500*steps, 0, 1, 1, order, steps)
                self.assertEqual(b[:4], (1, 498*steps, -steps, steps))
                self.assertEqual(advance(0, b.carry, 10, 500, 1, order, steps)[:2],
                                 (0, b.carry))

    def test_exact_cancellation(self):
        for steps in STEPS:
            self.assertEqual(advance(1, 0, 2, 80, 40, "joint", steps)[:2], (1, 0))

    def test_fail_closed(self):
        for n, c, k, r, m in [(1, 1000, 2, 1, 2), (1, 0, 0, 500, 600), (1, 0, -1, 0, 0)]:
            with self.assertRaises(ValueError):
                advance(n, c, k, r, m, "joint", 1)

    def test_independent_owner_replays(self):
        # Previously checked against pinned native stepEcology by biosphere/owner.cpp.
        with (HERE.parents[1] / "biosphere" / "ledger.csv").open(newline="") as src:
            rows = list(csv.DictReader(src))
        self.assertEqual(len(rows), 2477)
        for row in rows:
            start = [int(row[k]) for k in ("N", "carryIn", "K", "growth", "mortality")]
            expected = tuple(int(row[k]) for k in ("observed", "carryOut", "logistic", "deaths"))
            self.assertEqual(advance(*start, "joint", 1)[:4], expected)


if __name__ == "__main__":
    unittest.main()
