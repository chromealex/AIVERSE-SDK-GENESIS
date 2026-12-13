import unittest

from controls import controls, mask, arc, rejected
from observer import segment, contacts, inspect


class Tests(unittest.TestCase):
    def test_ring_and_cuts(self):
        both = mask(arc(14, 1))
        self.assertEqual(segment(0, both).arcs[0].cells, (14, 15, 0, 1))
        self.assertEqual([a.cells for a in segment(0, both, isolated=True).arcs],
                         [(0, 1), (14, 15)])
        full = mask(arc(0, 15))
        self.assertEqual(segment(0, full).arcs, ())
        self.assertEqual(segment(0, full, isolated=True).filled, 2)

    def test_indistinguishable(self):
        scores, _, h = controls()
        for method in ("raw", "strict", "smooth"):
            self.assertEqual(h["C9_keep", method], h["C9_replace", method])
            self.assertEqual(h["C9_chance", method], h["C9_forcing", method])
        self.assertEqual([sum(r[k] or 0 for r in scores if r["method"] == "raw")
                          for k in ("tp", "fp", "fn")], [6, 1, 0])

    def test_local_measurement(self):
        _, _, h = controls()
        steps = h["C1", "raw"]
        self.assertEqual(inspect(steps)["longest"], 2)
        e, = contacts(*steps[:2])
        self.assertAlmostEqual(e.j, 3/5)
        self.assertEqual(e.d, 0)
        e, = contacts(*steps[-2:])
        self.assertAlmostEqual(e.j, 4/5)
        self.assertEqual((e.d, e.support), (1, "weak"))

    def test_non_unique(self):
        _, _, h = controls()
        self.assertEqual(inspect(h["C8", "raw"])["ambiguous_edges"], 4)
        counts = inspect(h["C3", "raw"])
        self.assertEqual((counts["forks"], counts["joins"], counts["longest"]), (1, 1, 0))

    def test_gap_and_id(self):
        _, _, h = controls()
        self.assertEqual(contacts(*h["C7", "raw"])[0].kind, "gap")
        events = contacts(*h["C10", "raw"])
        self.assertEqual(rejected(events, ((1, 1), (1, 9))), {(1, 9)})
        self.assertEqual(inspect(h["C2", "raw"])["longest"], 0)

    def test_inputs(self):
        with self.assertRaises(ValueError):
            segment(0, ((float('nan'), 0, 0, 0),)*16)
        with self.assertRaises(ValueError):
            contacts(segment(0, mask()), segment(0, mask()))
