import csv
import io
import unittest
from dataclasses import replace

from environments import Boundary, Budget, Interval, Patch, Request, Site, matrix, scenarios, settle


class EnvironmentTests(unittest.TestCase):
    def setUp(self):
        self.parent = Boundary("fixture", 3, 46, Interval(270, 286), Interval(100000, 110000),
                               liquid=500, work_uj=5, dissolved_p_mmol=3)
        self.local = replace(self.parent, temperature_k=Interval(289, 294),
                             work_uj=1, dissolved_p_mmol=1)
        self.site = Patch("a", Site.WATER, self.local, 2, 4, True)
        self.zero = Budget(0, 0, 0, 0)
        self.quota = Budget(10, 3, 5, 15)
        self.back = Budget(2, 1, 1, 1)
        self.req = Request(self.site, self.back, self.quota, self.back)

    def test_owner_clocks_and_contexts(self):
        out = io.StringIO()
        matrix(out)
        rows = list(csv.DictReader(io.StringIO(out.getvalue())))
        self.assertEqual(len(rows), 81)
        self.assertEqual(len({(r['context'], r['site']) for r in rows}), 81)
        d = scenarios()
        self.assertAlmostEqual(d['modern_earth'][0].temperature_k.low, 279.5356535488)
        self.assertEqual(d['early_earth'][0].temperature_k.low, 433.702)
        self.assertEqual(d['early_earth'][0].k, 46)
        self.assertEqual(d['anoxic'][0].oxygen_ppm, 0)
        self.assertIsNone(d['anoxic'][0].work_uj)
        self.assertEqual(d['no_free_work'][0].work_uj, 0)
        self.assertEqual(d['alternative'][0].ammonia, 500)
        self.assertIsNone(d['alternative'][0].work_uj)
        self.assertTrue(all(r['status'] == 'unknown' for r in rows if r['context'] == 'giant_layer'))

    def test_lifetime_and_phases(self):
        self.assertEqual(replace(self.site, end=3).status(), 'inactive')
        self.assertEqual(replace(self.site, observed=None).status(), 'unknown')
        self.assertEqual(replace(self.site, local=replace(self.local, liquid=0)).status(), 'phase_missing')
        self.assertEqual(replace(self.site, local=replace(self.local, liquid=None)).status(), 'unknown')
        self.assertEqual(self.site.status(), 'present')
        self.assertNotEqual(self.parent.temperature_k, self.local.temperature_k)

    def test_malformed(self):
        for bad in ({'work_uj': -1}, {'liquid': 1001}, {'k': 64}, {'tick': 1.5},
                    {'temperature_k': Interval(0, 0)}, {'methane': True}):
            with self.assertRaises(ValueError):
                replace(self.parent, **bad)
        with self.assertRaises(ValueError):
            Interval(1, float('inf'))
        with self.assertRaises(ValueError):
            Interval(2, 1)

    def test_exact_conservation_and_permutation(self):
        a = replace(self.req, inward=Budget(8, 2, 4, 14))
        b = replace(self.req, patch=replace(self.site, uid="b"), inward=self.back,
                    outward=self.zero)
        result = settle(self.parent, self.quota, (a, b))
        self.assertEqual(result, settle(self.parent, self.quota, (b, a)))
        parent, local = result
        self.assertEqual(parent, self.back)
        for i, n in enumerate(self.quota.values()):
            self.assertEqual(n + 2 * self.back.values()[i], parent.values()[i] +
                             sum(x.values()[i] for x in local.values()))

    def test_no_double_spend_or_same_tick_reuse(self):
        b = replace(self.req, patch=replace(self.site, uid="b"), inward=self.back)
        for requests in ((replace(self.req, opening=self.quota),),
                         (self.req, b), (self.req, self.req),
                         (replace(self.req, opening=self.zero),)):
            with self.assertRaises(ValueError):
                settle(self.parent, self.quota, requests)

    def test_missing_or_stale_authorization(self):
        for bad in ({'tick': 4}, {'k': 3}, {'k': None}, {'work_uj': None}, {'work_uj': 4},
                    {'dissolved_p_mmol': None}, {'dissolved_p_mmol': 2}):
            with self.assertRaises(ValueError):
                settle(replace(self.parent, **bad), self.quota, (self.req,))


if __name__ == '__main__':
    unittest.main()
