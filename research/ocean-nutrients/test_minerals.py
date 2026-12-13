"""Mechanism checks according to MINERALS.md. No field data or fitted rates."""

import math
import unittest

import minerals as m


class MineralTests(unittest.TestCase):
    def setUp(self):
        self.env = dict(kg=1000., kgL=1., tempC=2., sp=35., dbar=0., pH=8.)
        self.box = m.pools()
        self.box.update({"P.aq": 0.002, "Si.aq": 0.01, "Fe.oxide": 0.01, "O2.aq": 0.2})
        self.cfg = {k: 0. if k.endswith("Rate") else v for k, v in m.example().items()}

    def run_step(self, dt=1., **rates):
        before = self.box.copy()

        def move(src, dst, n):
            self.assertIn(src, m.pools())
            self.assertIn(dst, m.pools())
            self.assertEqual(src.split(".")[0], dst.split(".")[0])
            self.assertTrue(0 < n <= self.box[src])
            self.box[src] -= n
            self.box[dst] += n

        notes = m.step(self.box, self.env, dt, dict(self.cfg, **rates), move)
        for el in ("P.", "Si."):
            change = math.fsum(self.box[k] - before[k] for k in before if k.startswith(el))
            self.assertLess(abs(change), 1e-12)
        for name in ("Fe.oxide", "O2.aq"):
            self.assertEqual(self.box[name], before[name])
        return notes

    def test_reference(self):
        for si, expected in ((0, .075), (.67, .011), (2.2, .002)):
            self.assertTrue(math.isclose(m.fe_kd(si), expected, rel_tol=1e-12))
        base = m.opal_umol_kg(0, 35, 0, 8)
        self.assertTrue(math.isclose(base, 10**(6.44 - 968/273.15), rel_tol=1e-12))
        for args in ((0, 35, 500, 8), (20, 35, 0, 8), (0, 35, 0, 9)):
            self.assertGreater(m.opal_umol_kg(*args), base)
        self.assertNotEqual(base, m.opal_umol_kg(0, 33, 0, 8))

    def test_si_fe_and_ph(self):
        def scavenged(si, ph):
            self.box.update({"P.aq": 0.002, "P.onFe": 0., "Si.aq": si})
            self.env["pH"] = ph
            self.run_step(100, feRate=1.)
            return self.box["P.onFe"]

        # Kd = .075, Fe=10 uM. Bound / free = 0.75
        ref = scavenged(0, 8)
        self.assertTrue(math.isclose(ref, .002 * .75 / 1.75, rel_tol=1e-12))
        self.assertLess(scavenged(0, 9), ref)
        self.assertLess(scavenged(2.2, 8), ref)
        self.box["Fe.oxide"] = 0.
        self.run_step(100, feRate=1.)
        self.assertEqual(self.box["P.onFe"], 0.)

    def test_al_and_ca(self):
        self.run_step(100, alRate=1.)
        y = self.box["P.onAl"]
        self.assertTrue(0 < y < .0002)
        aq = self.box["P.aq"]
        self.assertAlmostEqual(y, .0002 * aq / (.001 + aq), places=14)
        self.run_step(100, caRate=1., caEqUmolKg=1.)
        self.assertAlmostEqual(self.box["P.aq"], .001)
        self.run_step(100, caRate=1.)
        self.assertEqual(self.box["P.CaP"], 0.)

    def test_opal_and_burial(self):
        self.box["Si.aq"] = 3.
        self.run_step(100, opalRate=1.)
        sat = .001 * m.opal_umol_kg(2, 35, 0, 8)
        self.assertAlmostEqual(self.box["Si.aq"], sat)
        self.box["Si.aq"] = 0.
        self.run_step(100, opalRate=1.)
        self.assertAlmostEqual(self.box["Si.aq"], sat)
        self.run_step(1e6, **m.example())
        self.assertGreater(self.box["Si.deepSolid"], 0.)
        self.assertGreater(self.box["P.deepSolid"], 0.)

    def test_inputs(self):
        before = self.box.copy()
        self.run_step()
        self.run_step(0, **m.example())
        for key, bad in (("sp", -1), ("kg", 0), ("dbar", math.nan), ("tempC", -300)):
            saved = self.env[key]
            self.env[key] = bad
            with self.assertRaises(ValueError):
                self.run_step(**m.example())
            self.env[key] = saved
        with self.assertRaises(ValueError):
            self.run_step(burialRate=-1)
        self.assertEqual(before, self.box)


if __name__ == "__main__":
    unittest.main()
