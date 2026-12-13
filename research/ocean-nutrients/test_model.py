import json
import re
import unittest
from copy import deepcopy
from math import fsum
from pathlib import Path
import model
from scenarios import setup, simulate, CASES, water
from run import mesh


class Contract(unittest.TestCase):
    def setUp(self):
        self.state, self.env, self.cfg = setup("modern")

    def test_units_and_unknown(self):
        e = self.env
        b = {"P.aq": .001, "Si.aq": .005}
        s = model.sample(b, e | {"kg": 500}, 1)
        self.assertEqual(s["oceanAlkalinity"], dict(phosphateUmolKg=2., silicateUmolKg=10.))
        for k in ("kg", "region", "reservoir", "source", "tempC", "sp", "phase", "dbar"):
            out = model.sample(b, e | {k: None}, 1)
            self.assertIsNone(out["phosphateUmolKg"])
            self.assertTrue(out["reasons"])
            self.assertFalse(out["oceanAlkalinity"])
        for k in ({"phase": "unknown"}, {"phase": "dry", "kg": 0.}, {"phase": "ice", "kg": 0.}):
            self.assertIsNone(model.sample(b, e | k, 1)["silicateUmolKg"])
        for k in ({"kg": 1.e-6}, {"sp": 32}, {"tempC": -2., "sp": 33.}, {"dbar": 1}):
            self.assertFalse(model.sample(b, e | k, 1)["oceanAlkalinity"])
        sample = model.sample({"P.aq": 0.}, e, 1)
        self.assertIsNone(sample["silicateUmolKg"])
        self.assertEqual(sample["phosphateUmolKg"], 0.)
        self.assertFalse(sample["oceanAlkalinity"])
        self.assertTrue(model.sample({"P.aq": 0., "Si.aq": 0.}, e, 1)["oceanAlkalinity"])

    def test_restore(self):
        for name in CASES:
            state, env, cfg = setup(name)
            state = model.advance(state, env, .125, cfg)[0]
            args = [state, env, .125, cfg]
            restored = json.loads(json.dumps(args, sort_keys=True, allow_nan=False))
            self.assertEqual(model.advance(*args), model.advance(*restored), name)

    def test_atomic_reject(self):
        before = deepcopy(self.state)
        for key, val in (("kg", -1), ("tempC", -300), ("kg", 0), ("phase", "gas"),
                         ("dbar", -1), ("sp", 300), ("pH", 15), ("kg", True)):
            with self.assertRaises(ValueError):
                model.advance(self.state, self.env | {key: val}, 1, self.cfg)
        for x in (-1, float("inf"), float("nan"), 1e99, True, None):
            with self.assertRaises(ValueError):
                model.advance(self.state, self.env, x, self.cfg)
            if x is None:
                self.assertIsNone(model.sample({"P.aq": x}, self.env, 1)["phosphateUmolKg"])
            else:
                with self.assertRaises(ValueError):
                    model.sample({"P.aq": x}, self.env, 1)
        self.cfg["minerals"]["caRate"] = -1
        with self.assertRaises(ValueError):
            model.advance(self.state, self.env, 1, self.cfg)
        self.assertEqual(self.state, before)

    def test_phase_and_exhaustion(self):
        for phase in ("ice", "dry"):
            state, e, cfg = setup("closed")
            dry = e | {"phase": phase, "kg": 0.}
            frozen = model.advance(state, dry, 100., cfg)[0]
            self.assertEqual(frozen["box"]["P.aq_retained"], .001)
            self.assertEqual(model.advance(frozen, dry, 1., cfg)[1], [])
            restored = model.advance(frozen, e, 1., cfg)[0]
            self.assertEqual(restored["box"], model.advance(state, e, 1., cfg)[0]["box"])
        self.state["box"] = dict.fromkeys(self.state["box"], 0.)
        next_state, log, _, grants = model.advance(self.state, self.env, 1e6, self.cfg)
        self.assertFalse(log)
        self.assertEqual(sum(grants.values()), 0.)
        self.assertEqual(next_state["box"], self.state["box"])

    def test_transport(self):
        c = dict(box={"P.aq": .01, "P.rock": 1.}, env=self.env)
        cells = {"a": c, "b": dict(box={"P.aq": .002}, env=self.env)}
        for edges in ([("a", "b", 600)]*2, [("a", "b", -1)], [("a", "a", 1)]):
            with self.assertRaises(ValueError):
                model.transport(cells, edges, ["P.aq"])
        edges = [("a", "b", 1000), ("b", "a", 1000)]
        a, _ = model.transport(cells, edges, ["P.aq"])
        b, _ = model.transport(cells, reversed(edges), ["P.aq"])
        self.assertEqual(a, b)
        self.assertEqual(a["a"]["box"]["P.aq"], .002)
        for species in (["P.rock"], ["P.aq", "P.aq"]):
            with self.assertRaises(ValueError):
                model.transport(cells, edges, species)
        cells["a"]["env"] = self.env | {"kg": 0, "phase": "ice"}
        with self.assertRaises(ValueError):
            model.transport(cells, edges, ["P.aq"])

    def test_refine(self):
        for n in (1, 4, 16, 64):
            kg = 1000/n
            cell = dict(env=self.env | {"kg": kg}, box={"Si.aq": .007/n})
            cells = {i: deepcopy(cell) for i in range(n)}
            cells["deep"] = dict(env=self.env, box={"Si.aq": 0.})
            _, log = model.transport(cells, [(i, "deep", kg/2) for i in range(n)], ["Si.aq"])
            self.assertAlmostEqual(fsum(t[-1] for t in log), .0035, places=14)
        for row in list(mesh())[1:]:
            self.assertLess(abs(row[-1] - 4), .04)
        self.assertEqual(len(list(water())), 39)

    def test_geology(self):
        state, env, cfg = setup("sterile")
        def weather(changes):
            g = cfg["geology"] | changes
            log = model.advance(state, env, 1., cfg | {"geology": g})[1]
            return fsum(q for a, b, q in log if b == "P.river")
        for field in ({"landM2": 0}, {"glacier": 1}, {"runoffMyr": 0}):
            self.assertEqual(weather(field), 0)
        for field in ({"tempC": 20}, {"pH": 6}, {"co2Pa": 80}, {"ageYr": 0}, {"bioticFactor": 2}):
            self.assertGreater(weather(field), weather({}))
        with self.assertRaises(ValueError):
            weather({"rainMyr": 0})
        state["box"]["P.regolith"] = 0.
        self.assertEqual(weather(dict(erosionYr=0, volcanicYr=0, renewalYr=0)), 0.)
        self.assertGreater(weather({}), 0.)

    def test_catalog(self):
        symbols = set(re.findall(r'\{\d+,"([A-Z][a-z]?)",', Path("../../src/ElementData.h").read_text()))
        catalog = model.trace_catalog()
        self.assertEqual(len(symbols), 118)
        self.assertEqual(set(catalog), set(model.c2.TRACE))
        self.assertTrue(set(catalog) <= symbols)
        trace = simulate("trace")
        for key in catalog:
            self.assertGreater(trace["final"][key+".aq"], 0)
            self.assertGreater(trace["final"][key+".buried"], 0)

    def test_contrasts(self):
        starved = simulate("N_poor")["final"]
        self.assertEqual(starved["N.n2"], 100.)
        self.assertEqual(sum(starved["N."+x] for x in ("nh4","no2","no3")), 0.)
        self.assertFalse(simulate("sterile")["grantedMolC"])
        self.assertGreater(simulate("oxygenation")["final"]["Fe.oxide"],
                           simulate("ferruginous")["final"]["Fe.oxide"])
        self.assertGreater(simulate("euxinic")["final"]["Fe.pyrite"], 0.)
        self.assertLess(sum(simulate("low_P")["grantedMolC"].values()),
                        sum(simulate("competition")["grantedMolC"].values()))
