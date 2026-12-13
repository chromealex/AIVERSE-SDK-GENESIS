import csv
import json
from pathlib import Path
import unittest

from model import State, start
from regions import components, units
from run import graph_metrics, observe

HERE = Path(__file__).parent


def read(name):
    with (HERE/name).open(newline="") as src:
        return list(csv.DictReader(src))


class Results(unittest.TestCase):
    def test_graph(self):
        full = [0.1]*4
        self.assertEqual(graph_metrics(full, [(0, 1), (1, 2), (2, 0)]), (4, 3, True))
        self.assertEqual(graph_metrics([0.1, 0, 0.1, 0.1], [(0, 1), (1, 0)]), (3, 0, False))
        self.assertFalse(graph_metrics(full, [(0, 1), (1, 2), (0, 2)])[2])

    def test_observations(self):
        rows = [[0.5, 0.5, 0, 0, 0] if k in (0, 2, 7) else [1, 0, 0, 0, 0] for k in range(8)]
        self.assertEqual(list(components(rows)), [[2], [7, 0]])
        self.assertEqual(list(components([rows[0]]*8)), [])
        s = start("isolated", 42, 8)
        s.cells = rows
        self.assertEqual(observe(s, (), None)["patches"], 3)
        packet = json.loads((HERE/"example.json").read_text())
        items = list(units(packet))
        self.assertTrue(items)
        for obj in items:
            self.assertIsNone(obj["parent"])
            self.assertIsNone(obj["transmission_bits"])
            self.assertIsNone(obj["transferable_mass"])
            self.assertIsNone(obj["transferable_work"])
            self.assertAlmostEqual(obj["free"]+obj["stored"], len(obj["cells"])/16)
        for frame in packet["history"]:
            self.assertEqual(frame["patches"], len(list(components(frame["state"]))))

    def test_ledger_corruption(self):
        s = start("open", 2)
        for field in ({"crossing": "x"}, {"formed": 1, "destroyed": 1},
                      {"work": 1, "formed": 1, "export": 1}):
            with self.assertRaises(ValueError):
                State.load(json.dumps({**vars(s), **field}))
        s.cells[0][0], s.cells[1][0] = 0.5, 1.5
        with self.assertRaises(ValueError):
            State.load(s.dump())

    def test_full_design(self):
        cases = "closed open cut uniform gradient constant ramp periodic shock isolated exchange reset off random linear porous autonomous depleted throughflow uncoupled pulseA pulseB".split()
        seeds = [1, 2, 3, 4, 5, 6, 7, 8, 42]
        rows = read("records.csv")
        self.assertEqual([(r["case"], int(r["seed"]), int(r["time"])) for r in rows],
                         [(c, s, t) for c in cases for s in seeds for t in range(65)])
        for r in rows:
            if r["case"] in ("closed", "uncoupled") or (r["case"], r["time"]) == ("reset", "32"):
                self.assertEqual(float(r["bound"]), 0)
                self.assertFalse(r["contrast"])
                self.assertFalse(r["memory"])
            if r["case"] == "isolated":
                self.assertEqual(float(r["cross"]), 0)
            if r["case"] in ("off", "linear"):
                self.assertEqual(float(r["cycle_fraction"]), 0)
        summaries = read("summary.csv")
        self.assertEqual(len(summaries), 234)
        for r in summaries:
            self.assertLessEqual(max(float(r[k]) for k in ("mass_error", "energy_error", "stock_error")), 1e-10)
        sensitivity = read("sensitivity.csv")
        self.assertEqual(len(sensitivity), 36)
        for r in sensitivity:
            self.assertEqual(int(r["within"]), int(float(r["max_delta"]) <= 0.01))
