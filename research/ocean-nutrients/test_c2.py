import math
import unittest

import c2


def fixture(cfg):
    return {**dict.fromkeys(c2.SOURCE.values(), 1.), **c2.pools(cfg)}


def run(box, cfg, dt=1., kg=1000.):
    def move(src, dst, x):
        assert src.split('.')[0] == dst.split('.')[0]
        assert 0 < x <= box[src]
        box[src] -= x
        box[dst] += x

    return c2.step(box, {"kg": kg}, dt, cfg, move)


class TestC2(unittest.TestCase):
    def test_energy_and_liquid(self):
        cfg = c2.example()
        b = fixture(cfg)
        self.assertEqual(run(b, cfg, kg=0), {"a": 0., "b": 0.})
        self.assertEqual(b, fixture(cfg))
        self.assertEqual(run(b, cfg), {"a": .0005, "b": .001})
        self.assertEqual(b["Si.bio_b"], .00005)
        self.assertNotIn("Si.bio_a", b)
        cfg["cohorts"]["a"]["energyJyr"] = 0.
        self.assertEqual(run(b, cfg)["a"], 0.)

    def test_shared_limitation(self):
        cfg = c2.example()
        b = fixture(cfg)
        b["P.aq"] = 1.25e-5
        copy = b.copy()
        result = run(b, cfg)
        self.assertEqual(result, {"a": .00025, "b": .0005})
        self.assertAlmostEqual(b["P.aq"], 0., delta=1e-16)
        cfg["cohorts"] = dict(reversed(list(cfg["cohorts"].items())))
        self.assertEqual(run(copy, cfg), result)
        self.assertEqual(copy, b)
        b = fixture(cfg)
        b["P.aq"], b["Si.aq"] = 5e-6, 0.
        self.assertEqual(run(b, cfg), {"a": .0005, "b": 0.})

    def test_trace_and_empty(self):
        cfg = c2.example()
        del cfg["cohorts"]["b"]
        cfg["cohorts"]["a"]["quota"] = {"Mo": 1e-4}
        b = fixture(cfg)
        with self.assertRaises(ValueError):
            run(b, cfg)
        cfg["accessible"] = {"Mo": .25}
        b["Mo.aq"] = 1e-7
        self.assertAlmostEqual(run(b, cfg)["a"], 2.5e-4)
        b["Mo.aq"] = 0.
        self.assertEqual(run(b, cfg)["a"], 0.)
        cfg["cohorts"]["a"]["quota"] = {}
        with self.assertRaises(ValueError):
            run(b, cfg)

    def test_turnover(self):
        cfg = c2.example()
        b = fixture(cfg)
        run(b, cfg)
        self.assertEqual(b["P.detritus"], 0.)
        cfg["cohorts"]["a"]["quota"] = {"P": .01}
        cfg["cohorts"].pop("b")
        saved = b["P.bio_b"]
        before = b["N.bio_a"]
        run(b, cfg)
        self.assertAlmostEqual(b["N.detritus"], before * (1 - math.exp(-.2)), delta=1e-15)
        self.assertEqual(b["N.burial"], 0.)
        cfg["cohorts"] = {}
        run(b, cfg)
        self.assertGreater(b["N.burial"], 0.)
        self.assertEqual(saved, b["P.bio_b"])
        self.assertAlmostEqual(b["N.nh4"],
                               1 - before + 5 * b["N.burial"], delta=1e-12)

    def test_balance(self):
        cfg = c2.example()
        b = fixture(cfg)
        for _ in range(500):
            run(b, cfg)
            for e in c2.SOURCE:
                total = math.fsum(v for k, v in b.items() if k.startswith(e + '.'))
                self.assertAlmostEqual(total, 1., delta=1e-12)
            self.assertGreaterEqual(min(b.values()), 0.)
