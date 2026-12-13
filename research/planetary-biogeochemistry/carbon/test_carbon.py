import json
import unittest
from carbon import INITIAL, YEAR, advance, isotope, checks, replay, audit_matrix


class Geological(unittest.TestCase):
    def test_isotope(self):
        self.assertAlmostEqual(isotope(11., 1000., .01), 100.)
        self.assertEqual(isotope(7., 10., ratio=True), .7)
        self.assertIsNone(isotope(2., 4.))
        self.assertIsNone(isotope(None, 4., .1))
        self.assertIsNone(isotope(0., 0., ratio=True))
        with self.assertRaises(ValueError):
            isotope(-1., 1., .01)

    def test_replay(self):
        audit_matrix()
        b, _ = advance(INITIAL, {}, 0, YEAR)
        self.assertEqual(advance(b, {}, YEAR, 2*YEAR),
                         advance(json.loads(json.dumps(b, sort_keys=True)), {}, YEAR, 2*YEAR))

    def test_empty(self):
        empty = dict.fromkeys(INITIAL, 0.)
        b, q = advance(empty, {"gross": 1.}, 0, YEAR)
        self.assertEqual(b, empty)
        self.assertFalse(any(q.values()))
        with self.assertRaises(ValueError):
            advance(empty, {}, YEAR, YEAR)
        with self.assertRaises(ValueError):
            advance(INITIAL | {"DIC": -1.}, {}, 0, YEAR)
        with self.assertRaises(ValueError):
            advance(INITIAL, {"thaw": True}, 0, 1000000*YEAR)

    def test_constraints(self):
        for case in ("noLand", "noRunoff", "frozen"):
            b, q, _, _ = replay(case, years=1000)
            self.assertEqual(q["silicate"] + q["carbonateRock"] + q["gross"], 0.)
            self.assertEqual(b["living"], 0.)
        self.assertEqual(replay("noDegas", years=1000)[1]["degassing"], 0.)

    def test_clock(self):
        b, _ = advance(INITIAL, {}, 0, 86400)
        hourly = INITIAL
        for t in range(0, 86400, 3600):
            hourly, _ = advance(hourly, {}, t, t+3600)
        self.assertLess(max(abs(b[k] - hourly[k]) for k in b), 1.e-11)
        for k, x in checks(hourly).items():
            self.assertAlmostEqual(x, checks(INITIAL)[k], places=11)


if __name__ == "__main__":
    unittest.main()
