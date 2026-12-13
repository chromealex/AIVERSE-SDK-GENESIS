"""Small offline negative controls and analytical checks. No external files required."""
from datetime import date, timedelta
from types import SimpleNamespace
import unittest

import numpy as np
from run import layer, units
from surface import bands, climatology, discrepancy, pulse, NDAYS


class Observations(unittest.TestCase):
    def test_calendar(self):
        self.assertEqual(NDAYS.tolist(), [310, 282, 310, 300, 310, 300, 310, 310, 300, 310, 300, 310])
        x = np.zeros(120)
        x[31] = 1  # February 2008
        self.assertAlmostEqual(climatology(x)[1], 29/282)
        with self.assertRaises(ValueError):
            climatology(x[:-1])
        x[0] = np.nan
        with self.assertRaises(ValueError):
            climatology(x)

    def test_era5_errors(self):
        header = "# Units: deg. C\ndate,2t,status\n"
        row = "2005-07-01,10.000,FINAL\n"
        for text, error in [(header, "incomplete"), (header + row*2, "duplicate"),
                            (header + row.replace("07-01", "07-02"), "gap"),
                            (header + row.replace("FINAL", "PRELIMINARY"), "Preliminary"),
                            (header.replace("deg. C", "K") + row, "units"),
                            (header + row.replace("10.000", "nan"), "value")]:
            with self.assertRaisesRegex(ValueError, error):
                pulse(text)
        start = date(2005, 7, 1)
        fake = "".join(f"{start + timedelta(days=d)},10.000,FINAL\n" for d in range(3652))
        with self.assertRaisesRegex(ValueError, "subset changed"):
            pulse(header + fake)

    def test_weights(self):
        x, _ = np.polynomial.legendre.leggauss(94)
        lat, lon = np.degrees(np.arcsin(x[::-1])), np.arange(192)*1.875
        _, area, globe = bands(lat, lon)
        np.testing.assert_allclose(area @ np.ones(94), np.ones(12))
        np.testing.assert_allclose(area.mean(axis=0), globe)
        self.assertTrue(np.all(np.diff(area @ lat) > 0))
        with self.assertRaises(ValueError):
            bands(lat[::-1], lon)
        with self.assertRaises(ValueError):
            bands(lat, lon[1:])

    def test_profile(self):
        a = np.array([[[250., 300.]]])
        pressure = np.array([[[800., 1000.]]])
        w = np.array([[.25, .75]])
        coverage, weighted, full = layer(a, pressure, 1000, w)
        self.assertEqual(coverage[0], .75)
        self.assertEqual(weighted[0]/coverage[0], 300)
        self.assertEqual(full[0], 287.5)
        with self.assertRaises(ValueError):
            layer(a, pressure, 1010, w)
        a[0, 0, 1] = -9e36
        with self.assertRaises(ValueError):
            layer(a, pressure, 500, w)
        field = SimpleNamespace(attrs={"units": b"Pa", "level_desc": b"Surface"})
        with self.assertRaises(ValueError):
            units(field, b"millibars", b"Surface")

    def test_metric_sign_and_weights(self):
        result = discrepancy(np.array([1., 3.]), np.array([2., 1.]), [1, 3])
        np.testing.assert_allclose(result, [2.5, 1.25, 1.25, 1.75, np.sqrt(3.25), 2.])


if __name__ == "__main__":
    unittest.main()
