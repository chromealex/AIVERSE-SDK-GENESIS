"""Offline regression controls for the observed section."""
import csv
import unittest

from section import HERE, band, errors, exclusion


class Quality(unittest.TestCase):
    def setUp(self):
        with (HERE / "bottles.csv").open() as f:
            self.rows = list(csv.DictReader(f))
        self.good = next(r for r in self.rows if exclusion(r) == "retained")

    def test_pair(self):
        for name in ("PHSPHT", "SILCAT"):
            self.assertEqual(exclusion({**self.good, name: "0"}), "retained")
            for bad in ("", "-999", "nan", "inf", "10001"):
                self.assertEqual(exclusion({**self.good, name: bad}), "pressure_or_pair_range")
            self.assertEqual(exclusion({**self.good, name + "_FLAG_W": "3"}),
                             "bottle_pressure_pair_flag")

    def test_ph(self):
        for k, v in (("SALNTY", "32.99"), ("PH_TMP", "24.9"), ("PH_TOT", "-999")):
            self.assertEqual(exclusion({**self.good, k: v}), "chemistry_range_or_temperature")
        self.assertEqual(exclusion({**self.good, "PH_TOT_FLAG_W": "9"}), "chemistry_flag")

    def test_counts(self):
        self.assertEqual(len(self.rows), 2666)
        self.assertEqual(sum(exclusion(r) == "retained" for r in self.rows), 1605)
        self.assertEqual(sum(exclusion(r).startswith("chemistry") for r in self.rows), 559)

    def test_metrics(self):
        self.assertEqual([band(p) for p in (100, 100.1, 999, 1000)],
                         ["shallow", "middle", "middle", "deep"])
        self.assertEqual(errors([-3, 3]), (0, 3, 3))


if __name__ == "__main__":
    unittest.main()
