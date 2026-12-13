import math
import unittest

import redox as r


def run(box, cfg, dt=1, kg=1000):
    def move(src, dst, x):
        assert src.split('.')[0] == dst.split('.')[0]
        assert 0 < x <= box[src]
        box[src] -= x
        box[dst] += x
    return r.step(box, {"kg": kg}, dt, cfg, move)


def only(*names):
    return {"metabolism": [], "rates": {k: 1e-5 if k in names else 0 for k in r.REACTIONS}}


def totals(box):
    return [math.fsum(v for k, v in box.items() if k.startswith(group + '.'))
            for group in ('N', 'Fe', 'S', 'H2', 'O2')]


class TestRedox(unittest.TestCase):
    def test_formal_reactions(self):
        # Independent H, O, formal charge vectors. Paired solid labels neutral together.
        species = {
            'N.n2': (0, 0, 0), 'N.nh4': (4, 0, 1), 'N.no2': (0, 2, -1),
            'N.no3': (0, 3, -1), 'N.organic': (3, 0, 0), 'N.buried': (3, 0, 0),
            'O2.air': (0, 2, 0), 'O2.aq': (0, 2, 0), 'O2.used': (0, 0, 0),
            'H2.aq': (2, 0, 0), 'H2.used': (0, 0, 0),
            'S.vent': (1, 0, -1), 'S.sulfide': (1, 0, -1), 'S.sulfate': (0, 4, -2),
            'Fe.vent': (0, 0, 2), 'Fe.II': (0, 0, 2), 'Fe.III': (0, 0, 3),
            'Fe.oxide': (1, 2, 0), 'S.zero': (0, 0, 0), 'S.fes': (0, 0, 0),
            'Fe.fes': (0, 0, 0), 'S.pyrite': (0, 0, 0), 'Fe.pyrite': (0, 0, 0),
        }
        exchange = dict(lightning=(1, -.5), photo=(1, -.5), fixation=(-1, 0),
                        mineralization=(-1, 0), ammonia_oxidation=(2, 1),
                        denitrification=(-1, 3), anammox=(0, 2), oxidation=(-1, .5),
                        hydrolysis=(3, -2), iron_reduction=(-2, 2), sulfate_reduction=(-1, 4),
                        sulfide_oxidation=(1, 0), sulfidation=(-5, 4), fes=(1, 0),
                        weathering=(2, -1))
        for name, lanes in r.REACTIONS.items():
            proton, water = exchange.get(name, (0, 0))
            residual = [proton + 2 * water, water, proton]
            for a, b, n in lanes:
                self.assertEqual(a.split('.')[0], b.split('.')[0])
                for i in range(3):
                    residual[i] += n * (species[b][i] - species[a][i])
            self.assertEqual(residual, [0, 0, 0], name)

    def test_regimes(self):
        cfg = r.example()
        cfg["metabolism"] = list(r.BIO)
        for o2, fe, hs in [(.2, .001, 0), (0, .1, 0), (0, .01, .1)]:
            b = r.pools()
            b.update({"O2.aq": o2, "Fe.II": fe, "S.sulfide": hs})
            opening = totals(b)
            for _ in range(100):
                run(b, cfg)
                self.assertGreaterEqual(min(b.values()), 0)
                for x, y in zip(opening, totals(b)):
                    self.assertAlmostEqual(x, y, delta=1e-12)
            if hs:
                self.assertGreater(b["Fe.pyrite"], 0)
                self.assertAlmostEqual(2 * b["Fe.pyrite"], b["S.pyrite"], delta=1e-12)
            if o2:
                self.assertGreater(b["Fe.oxide"], .01)

    def test_capabilities(self):
        for name in r.BIO:
            cfg, b = only(name), r.pools()
            if name in r.ANOXIC:
                b["O2.aq"] = 0.
            before = b.copy()
            run(b, cfg)
            self.assertEqual(b, before)
            cfg["metabolism"] = [name]
            run(b, cfg)
            self.assertNotEqual(b, before, name)

    def test_atmosphere_and_empty(self):
        b = dict.fromkeys(r.pools(), 0.)
        run(b, r.example())
        self.assertFalse(any(b.values()))
        b["N.n2"] = 1000.
        self.assertIn("anoxic_atmospheric_NOx_unresolved", run(b, r.example()))
        self.assertEqual(sum(b.values()), b["N.n2"])
        b["O2.air"] = 1.
        saved = b.copy()
        run(b, only())
        run(b, r.example(), kg=0)
        self.assertEqual(b, saved)
        run(b, r.example())
        self.assertGreater(b["N.no2"], 0)
        self.assertGreater(b["N.no3"], 0)
        self.assertEqual(b["N.nh4"], 0)

    def test_competing_oxidants(self):
        b = r.pools()
        b["O2.aq"] = 1e-5
        b["S.sulfide"] = 1e-3
        run(b, only("oxidation", "sulfide_oxidation"))
        self.assertAlmostEqual(b["O2.used"], 1e-5, delta=1e-15)
        self.assertAlmostEqual(b["Fe.III"] / 4, 5e-6, delta=1e-15)
        self.assertAlmostEqual(2 * (b["S.sulfate"] - 1), 5e-6, delta=1e-15)

    def test_refinement(self):
        for steps in (1, 2, 4):
            b = r.pools()
            b["O2.aq"] = 1e-5
            for _ in range(steps):
                run(b, only("oxidation"), 1 / steps)
            self.assertAlmostEqual(b["Fe.III"], 4e-5, delta=1e-12)
            cfg, b = r.example(), r.pools()
            cfg["rates"] = {k: v if k in ("oxidation", "hydrolysis") else 0
                            for k, v in cfg["rates"].items()}
            for _ in range(steps):
                run(b, cfg, 1 / steps)
            self.assertAlmostEqual(.0101 - b["Fe.oxide"], .0001 / steps, delta=1e-12)

    def test_pyrite_cancellation(self):
        # Nearly exhausted FeS2 receives S from two pools, only one Fe credit.
        b = r.pools()
        b["Fe.pyrite"] = 7.080122555658018e-08
        b["S.pyrite"] = 1.4160245110568276e-07
        before = totals(b)
        run(b, only("weathering"))
        self.assertLess(b["Fe.pyrite"] + b["S.pyrite"], 1e-14)
        for x, y in zip(before, totals(b)):
            self.assertAlmostEqual(x, y, delta=1e-12)

    def test_reject(self):
        for v in (-1, float("nan"), float("inf"), None):
            with self.assertRaises(ValueError):
                run({**r.pools(), "Fe.II": v}, r.example())
        with self.assertRaises(ValueError):
            run({**r.pools(), "S.fes": 1.}, r.example())
        with self.assertRaises(ValueError):
            run(r.pools(), {**r.example(), "metabolism": ["unknown"]})
