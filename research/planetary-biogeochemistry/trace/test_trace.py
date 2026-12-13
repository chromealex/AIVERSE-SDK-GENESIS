import math
import unittest
from binding import split, available, catalog, experiment


class Trace(unittest.TestCase):
    def test_registry(self):
        self.assertEqual(len(list(catalog())), 118)

    def test_incomplete(self):
        self.assertIsNone(split(1, 0, 0, 0, 1, 1))
        self.assertIsNone(split(1, 1, 0, 0, None, 1))
        self.assertIsNone(available((0,0,0)))
        self.assertEqual(split(0, 1, 2, 3, 5, 6), (0,0,0))
        for bad in (-1, float("inf"), float("nan")):
            with self.assertRaises(ValueError):
                split(1, 1, bad, 0, 1, 1)
        with self.assertRaises(ValueError):
            available((1,2,3), (0,1,2))

    def test_single_ligand(self):
        for l in (0., .5e-6, 2e-6):
            x = 1e-6
            h = 1000/1e9
            y = 2*x*l/(x+l+h+math.sqrt((x+l+h)**2-4*x*l))
            parts = split(x, 1000, l, 0, 1e9, 0)
            self.assertLess(abs(y - parts[1]), 1.e-18)

    def test_grid(self):
        grid = list(experiment())
        self.assertEqual(len(grid), 45)
        for o, i, a, b, free, org, inorg, single, labile, residual in grid:
            self.assertTrue(0 <= org <= o and 0 <= inorg <= i)
            self.assertLessEqual(abs(residual), 1.e-18)
            if o and i:
                ref = split(1e-6, 1000., o, 0, a, b)
                self.assertLess(single, ref[0])
                self.assertGreater(labile, ref[0])


if __name__ == "__main__":
    unittest.main()
