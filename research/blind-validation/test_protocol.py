"""Synthetic fixtures only. Does not read the cruise, reserve or run a model."""
import csv
import io
import unittest
from fractions import Fraction
import cohort as c
from chronology import age, agreement, first_required, signed_gap, transition


def sample(**changes):
    # Arbitrary numeric tokens to test presence and integrity, no measured values.
    row = dict.fromkeys(c.FIELDS, "1")
    row.update(dict.fromkeys(c.FLAGS, "2"))
    row.update(EXPOCODE=c.SOURCES["expocode"], STNNBR="3", CASTNO="1", SAMPNO="7")
    row.update(changes)
    return row


def exchange(unit_overrides=None):
    f = io.StringIO()
    w = csv.writer(f)
    w.writerow(["BOTTLE", c.SOURCES["edition"]])
    w.writerow(c.PROJECTION)
    units = c.UNITS | (unit_overrides or {})
    w.writerow([units.get(k, "") for k in c.PROJECTION])
    w.writerow([sample()[k] for k in c.PROJECTION])
    w.writerow(["END_DATA"])
    return f.getvalue().encode()


class Blind(unittest.TestCase):
    def test_base_and_headers(self):
        c.check_base()
        self.assertEqual(list(c.decode(exchange())), [sample()])
        for raw in (exchange({"PH_TMP": "K"}), exchange()[:-12], exchange()+b"extra\n"):
            with self.assertRaises(c.StopAudit):
                list(c.decode(raw))

    def test_all_flags(self):
        for name in c.FLAGS:
            self.assertEqual(c.eligible(sample(**{name: "3"})), "qc")
        self.assertEqual(c.eligible(sample(PH_TOT="-999.0")), "missing")
        self.assertEqual(c.eligible(sample(SILCAT="NaN")), "missing")
        self.assertEqual(c.eligible(sample(CTDTMP="-1", PH_TMP="39.85")), "selected")
        self.assertEqual(c.eligible(sample(PH_TMP="39.851")), "domain")
        self.assertEqual(c.eligible(sample(PHSPHT="-1")), "domain")

    def test_blind_digest(self):
        a = c.summarize([sample()])
        b = c.summarize([sample(PH_TOT="-17")])
        self.assertNotEqual(a.pop("projection_sha256"), b.pop("projection_sha256"))
        self.assertEqual(a, b)
        self.assertEqual(set(a), {"total", "counts", "stations", "casts"})

    def test_identity(self):
        for bad in ([sample(EXPOCODE="PS94")], [sample(EXPOCODE="A16N 2013")],
                    [sample(), sample(SAMPNO="007")], [sample(STNNBR="")], []):
            with self.assertRaises(c.StopAudit):
                c.summarize(bad)

    def test_order_and_waterfall(self):
        rows = [sample(), sample(SAMPNO="9", SILCAT="-999", PH_TOT_FLAG_W="9"),
                sample(CASTNO="2"), sample(STNNBR="4")]
        a = c.summarize(rows)
        self.assertEqual(a, c.summarize(reversed(rows)))
        self.assertEqual((a["stations"], a["casts"], a["counts"]["qc"]), (2, 3, 1))


class Geology(unittest.TestCase):
    def test_clock(self):
        self.assertEqual((age(0), age(512)), (4540, 0))
        for k in range(1, 513):
            y, o = transition(k)
            self.assertEqual(o-y, Fraction(4540, 512))
        for k in (0, -1, 513):
            with self.assertRaises(ValueError):
                transition(k)

    def test_edges(self):
        self.assertEqual(signed_gap(transition(5), transition(6)), 0)
        self.assertGreater(signed_gap(transition(5), transition(7)), 0)
        self.assertLess(signed_gap(transition(7), transition(5)), 0)
        with self.assertRaises(ValueError):
            signed_gap((2, 1), (2, 3))

    def test_sustained(self):
        flags = [False]*513
        flags[12:23] = [True]*11
        flags[30:42] = [True]*12
        self.assertEqual(first_required(flags, 12, transition(30)), ("H", 0))
        self.assertEqual(first_required(flags, 12, transition(41))[0], "T")

    def test_censoring(self):
        flags = [False]*513
        self.assertEqual(first_required(flags, 12, transition(100)), ("P", None))
        self.assertEqual(first_required(flags[:-1], 12, transition(100))[0], "unavailable")
        self.assertEqual(first_required([True]*513, 12, transition(100))[0], "left")
        flags[-5:] = [True]*5
        self.assertEqual(first_required(flags, 12, transition(508))[0], "right")
        self.assertEqual(first_required(flags, 12, transition(100))[0], "P")
        self.assertEqual(agreement(1, 1, 2), Fraction(1, 4))
        self.assertIsNone(agreement(0, 0, 0))


if __name__ == "__main__":
    unittest.main()
