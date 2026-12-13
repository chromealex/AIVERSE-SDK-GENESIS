"""Reproduce E, verify C2 source bytes, validate transaction and pump controls."""
import csv
from dataclasses import replace
from hashlib import sha256
import io
import json
from math import exp, fsum
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT.parent))
from biopump import exchange as x
from biopump.pump import export, YEAR_S


def new_column(depths=x.DEPTHS):
    return [{"dz": dz, "kg": 1000.*dz, "P": 0. if i else .001, "Si": 0. if i else .01,
             **{k+s: 0. for k in ("P", "Si") for s in (".particle", ".deposit")}}
            for i, dz in enumerate(depths)]


def conditional(steps, length):
    layers = new_column()
    for _ in range(steps):
        export(layers, YEAR_S//steps, 1., length, True, True)
    records = []
    for k, amount in (("P", .001), ("Si", .01)):
        end = layers[-1][k+".deposit"]
        err = max(abs(end-amount*(1-exp(-1))*exp(-5950/length)),
                  abs(layers[0][k]-amount*exp(-1)),
                  abs(fsum(v[k] + v[k+".deposit"] + v[k+".particle"] for v in layers)-amount))
        if err > 1e-12:
            raise ArithmeticError(("E2", k, steps, length, err))
        records.append(dict(case="E2", steps=steps, time_s=YEAR_S, length_m=length,
                            tracer=k, initial_mol=amount, surface_mol=layers[0][k],
                            returned_mol=fsum(v[k] for v in layers[1:]), deposit_mol=end, err_mol=err))
    return records


def trial(case):
    start = x.initial(case)
    owner = x.Owner(start)
    a, e = 0., 0.
    totals = dict.fromkeys(("incoming", "heat", "unused", "take_a_P", "take_b_P", "take_C",
                            "fresh_C", "fresh_P", "sunk_P", "returned_P", "mineral_C"), 0.)
    horizon = 100 if case == "E8" else 4
    first_zero = None
    for _ in range(horizon * 16):
        offer = x.propose(owner.state())
        log = owner.confirm(offer)
        for k in ("incoming", "heat", "unused"):
            totals[k] += log[k]
        totals["returned_P"] += fsum(d["returned_P"] for d in log["cells"])
        totals["mineral_C"] += fsum(d["mineral"] for d in log["cells"])
        totals["sunk_P"] += fsum(q for i, k, j, _, q in log["settled"] if i == 0 and k == "DP")
        for name, g in log["groups"][0].items():
            totals["take_"+name+"_P"] += g["take_P"]
            totals["take_C"] += g["take_C"]
            totals["fresh_C"] += g["give_D"]
            totals["fresh_P"] += g["give_DP"]
        end = owner.state()
        if start.layers[0].groups and first_zero is None and not any(g.b for g in end.layers[0].groups.values()):
            first_zero = end.time_s
        ar, er = x.residual(start, end, totals["incoming"], totals["heat"], totals["unused"])
        a = max(a, ar, log["residual"][0])
        e = max(e, er, log["residual"][1])
    live = fsum(g.b for g in end.layers[0].groups.values())
    return dict(case=case, time_s=end.time_s, first_zero_s=first_zero,
                opening_P=start.layers[0].pools["P"], closing_P=end.layers[0].pools["P"],
                live_C=live, particle_P=fsum(w.pools["DP"] for w in end.layers),
                buried_P=end.layers[-1].pools["ZP"], **totals,
                max_atom_error_mmol=a, max_energy_error_J=e)


class Tests(unittest.TestCase):
    def test_owner_sources(self):
        for relative, expected in {
                "living.py":"397600713ac306924fae64a60408ccf33c6137cfe84074a672362b85a01a9cdf",
                "competition/allocate.py":"0070ba441f44197316c457f32d31dde34be4449b22400e04df7dcaefde59b0c5"
                }.items():
            self.assertEqual(sha256((ROOT/"c2_snapshot"/relative).read_bytes()).hexdigest(), expected)

    def test_atomic(self):
        initial = x.initial("E4")
        owner = x.Owner(initial)
        offer = x.propose(initial)
        with self.assertRaises(ValueError):
            owner.confirm(replace(offer, closing=initial.checkpoint()))
        self.assertEqual(initial, owner.state())
        owner.confirm(offer)
        with self.assertRaises(ValueError):
            owner.confirm(offer)
        saved = owner.state().checkpoint()
        self.assertEqual(x.propose(owner.state()), x.propose(x.Snapshot.restore(saved)))
        flipped = list(initial.layers)
        flipped[0] = replace(flipped[0], groups=dict(reversed(list(flipped[0].groups.items()))))
        self.assertEqual(x.propose(replace(initial, layers=tuple(flipped))), offer)
        with self.assertRaises(ValueError):
            x.propose(initial, 0)
        with self.assertRaises(ValueError):
            x.propose(replace(x.initial("E5"), time_s=YEAR_S-1))

    def test_silence(self):
        for dry, rate in ((True, 1.), (False, 0.)):
            c = new_column()
            if dry:
                c[0]["kg"] = 0.
            old = json.dumps(c)
            self.assertFalse(export(c, YEAR_S, rate, 500., True, True))
            self.assertEqual(json.dumps(c), old)
        c = new_column()
        for bad in (-1, float("nan"), None, True):
            with self.assertRaises(ValueError):
                export(c, YEAR_S, bad, 500., False, True)
        with self.assertRaises(ValueError):
            export([c[0], c[0]], YEAR_S, 1., 500., False, True)

    def test_depth_and_fate(self):
        for depths in ((6000,), (100, 5900), x.DEPTHS):
            for remin, burial in ((True, False), (False, False), (False, True)):
                c = new_column(depths)
                for layer in c:
                    layer["P"] = layer["dz"]*1e-6
                    layer["Si"] = layer["dz"]*1e-5
                opening = [d.copy() for d in c]
                log = export(c, YEAR_S, 1., (500., 2000.), remin, burial)
                self.assertAlmostEqual(log[0][-1], 50e-6*(1-exp(-1)), delta=1e-12)
                for i, src, j, dst, n in log:
                    opening[i][src] -= n
                    opening[j][dst] += n
                self.assertEqual(c, opening)
                target = "P.deposit" if burial else ("P" if remin else "P.particle")
                if not remin:
                    self.assertAlmostEqual(c[-1][target], 50e-6*(1-exp(-1)), delta=1e-12)
                self.assertAlmostEqual(fsum(d["P"]+d["P.deposit"]+d["P.particle"] for d in c),
                                       .006, delta=1e-12)

    def test_dynamic(self):
        records = {case: trial(case) for case in ("E1","E3","E4","E5","E6","E7","E8","E9","E10")}
        self.assertEqual(records["E1"]["take_C"], 0.)
        self.assertGreater(records["E3"]["fresh_P"], 0.)
        self.assertGreater(records["E4"]["take_a_P"], 0.)
        self.assertGreater(records["E4"]["take_b_P"], 0.)
        self.assertLessEqual(records["E4"]["take_a_P"] + records["E4"]["take_b_P"], .02+1e-10)
        self.assertEqual(records["E5"]["live_C"], 0.)
        self.assertEqual(records["E6"]["returned_P"], 0.)
        self.assertGreater(records["E7"]["returned_P"], 0.)
        self.assertLessEqual(records["E7"]["mineral_C"], 8.+1e-10)
        self.assertGreater(records["E8"]["buried_P"], .07999)
        self.assertEqual(records["E9"]["take_C"], 0.)
        self.assertGreater(records["E10"]["take_C"], records["E9"]["take_C"])
        compare("dynamic.csv", list(records.values()))

    def test_external(self):
        compare("conditional.csv", [r for length in (100, 500, 2000) for n in (1, 4, 16)
                                    for r in conditional(n, length)])


def compare(name, items):
    out = io.StringIO()
    table = csv.writer(out, lineterminator="\n")
    table.writerow(items[0].keys())
    for item in items:
        table.writerow([format(v, ".12g") if isinstance(v, float) else v for v in item.values()])
    target = ROOT/name
    if WRITE:
        target.write_text(out.getvalue())
    if out.getvalue() != target.read_text():
        raise ValueError("Comparison mismatch " + name)


if __name__ == "__main__":
    WRITE = "--write" in sys.argv
    unittest.main(argv=[sys.argv[0]])
