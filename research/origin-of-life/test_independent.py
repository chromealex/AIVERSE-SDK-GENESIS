"""Independent balance checks against PROTOCOL.md and DESIGN.md.

No production rate, graph, boundary, random-draw or audit helpers in the
reference step. The probe inventories are artificial, not experiment results.
"""
from hashlib import sha256
from itertools import permutations
import json
from math import cos, fsum, isfinite, pi, sin
from statistics import mean
import unittest

from model import Dynamics, State, start


def key(seed, *parts):
    return int(sha256(repr((seed,) + parts).encode()).hexdigest()[:16], 16)


def reference(s):
    """Single step using a destination-centric reaction and a mixing matrix."""
    case, n, dt = s.case, len(s.cells), 1 / s.rate
    t = (s.step + 0.5) * dt
    shock = case == 'shock' and 32 <= t < 36
    scale = {'periodic': 1 + sin(pi * t / 4), 'ramp': t / 32}.get(case, 1)
    if shock or (case == 'cut' and t >= 32):
        scale = 0
    links = [(j ^ 1, j) for j in range(4)]
    if case == 'random':
        links = sorted(permutations(range(4), 2),
                       key=lambda pair: key(s.seed, 'edge', *pair))[:4]
    if case in ('linear', 'off'):
        links = []

    reactions, blocked, gains, costs, work = [], [], [], [], []
    for i, (free, *x) in enumerate(s.cells):
        flat = case in ('constant', 'uniform', 'pulseA', 'pulseB')
        spatial = 1 if flat else 1 + 0.8 * cos(pi * (2*i+1) / n)
        work.append(0.8 * scale * spatial * dt)
        weights = []
        for j in range(4):
            base = 0.035
            if case not in ('gradient', 'uniform', 'pulseA', 'pulseB'):
                u = key(s.seed, 'site', int(i >= n//2), j) / 2**64
                base *= 1 + (u - 0.5) / 5
            if case == 'autonomous' and t >= 32:
                base = 0
            if case == ('pulseA' if j < 2 else 'pulseB') and t < 8:
                base *= 2
            weights.append(base + fsum((2*x[k])**2 for k, dst in links if dst == j))
        total = fsum(weights)
        gain = min(work[-1] * min(0.5, free * total), free)
        gains.append(0 if case == 'uncoupled' else gain)
        old = fsum(x)
        charge = 0 if case == 'off' else dt * 0.04 * old**2 / (0.16 + old**2)
        costs.append(old * charge)
        survival = 1 - dt * (0.16 + int(shock)) - charge
        bound = [v * survival + (gains[-1] * w / total if total else 0)
                 for v, w in zip(x, weights)]
        new = fsum(bound)
        reactions.append([free + old - new] + bound)
        blocked.append(0 if case in ('off', 'porous') else new**2 / (0.16 + new**2))

    # Each destination gathers from both neighbours. No in-place face updates.
    matrix = [[0.] * n for _ in range(n)]
    for i, row in enumerate(matrix):
        for j in ((i-1) % n, (i+1) % n):
            if case == 'isolated' and i // (n//2) != j // (n//2):
                continue
            row[j] = 0.0015 * dt * n**2 * (1 - 0.9 * mean((blocked[i], blocked[j])))
        row[i] = 1 - fsum(row)
    crossing = fsum(matrix[i][j] * abs(reactions[i][k] - reactions[j][k])
                    for i, j in ((0, n-1), (n//2-1, n//2)) for k in range(1, 5)) / n
    cells = [[fsum(a*b for a, b in zip(row, field)) for field in zip(*reactions)]
             for row in matrix]
    fraction = 0.05 * dt if case == 'throughflow' else 0
    incoming = fraction * mean(map(sum, cells))
    export = fraction * mean(sum(r[1:]) for r in cells)
    retained = 0 if case == 'reset' and t < 32 <= t + dt/2 else 1 - fraction
    for row in cells:
        row[0] += (1-retained) * fsum(row[1:])
        row[1:] = [x*retained for x in row[1:]]
    delta = mean(fsum(a[1:]) - fsum(b[1:]) for a, b in zip(cells, s.cells))
    return cells, dict(work=mean(work), heat=mean(work)-delta-export,
                       export=export, incoming=incoming, outgoing=incoming,
                       crossing=crossing, upkeep=mean(costs), formed=mean(gains),
                       destroyed=mean(gains)-delta-export)


class DynamicsChecks(unittest.TestCase):
    def assert_balance(self, s):
        # Stronger local invariant for this fixture. Each cell starts with
        # unit total density and all species share one conservative transport.
        for r in s.cells:
            self.assertTrue(all(isfinite(v) and v >= 0 for v in r))
            self.assertAlmostEqual(fsum(r), 1, delta=1e-10)
        bound = mean(1-r[0] for r in s.cells)
        first = 0.5 if s.case == 'depleted' else 0.
        self.assertAlmostEqual(s.outgoing, s.incoming, delta=1e-10)
        self.assertAlmostEqual(bound + s.heat + s.export, first + s.work, delta=1e-10)
        self.assertAlmostEqual(bound + s.destroyed + s.export, first + s.formed, delta=1e-10)
        self.assertLessEqual(s.upkeep, s.heat + 1e-10)
        self.assertLessEqual(2*s.formed, s.work + 1e-10)

    def test_inhomogeneous_probe(self):
        cases = 'open uniform gradient constant exchange isolated random linear off porous'
        probes = [(c, 100) for c in cases.split()]
        probes += [(c, 256) for c in 'throughflow uncoupled periodic autonomous cut shock'.split()]
        probes += [('shock', 288), ('reset', 255), ('reset', 256), ('ramp', 511),
                   ('pulseA', 63), ('pulseB', 63), ('pulseA', 64)]
        for case, step in probes:
            with self.subTest(case=case, step=step):
                s = start(case, 42, n=8, rate=8)
                s.step = step
                # Deliberately test the free-mass and half-work caps as well
                # as the kinetic branch. Both regional boundaries are active.
                for i, amount in enumerate((0.99, 0.65, 0.2, 0., 0.3, 0.4, 0.1, 0.5)):
                    s.cells[i][0] -= amount
                    s.cells[i][i%4 + 1] = amount
                s.formed = s.heat = mean(1-r[0] for r in s.cells)
                s.work = 2*s.formed
                expected, increments = reference(s)
                initial = vars(s).copy()
                Dynamics(s).advance(s)
                self.assertEqual(step+1, s.step)
                self.assert_balance(s)
                for i, row in enumerate(expected):
                    for j, target in enumerate(row):
                        self.assertAlmostEqual(s.cells[i][j], target, delta=1e-10)
                for name, increment in increments.items():
                    self.assertAlmostEqual(getattr(s, name)-initial[name], increment,
                                           delta=1e-10, msg=name)

    def test_closed_decay(self):
        for case in ('closed', 'depleted'):
            s = start(case, 1)
            engine = Dynamics(s)
            left = 0.5 if case == 'depleted' else 0.
            for _ in range(64*s.rate):
                old = left
                left *= 1 - (0.16 + 0.04*left**2/(0.16 + left**2)) / s.rate
                engine.advance(s)
                self.assert_balance(s)
                self.assertEqual((s.work, s.export, s.incoming, s.outgoing, s.formed), (0,)*5)
                for _, current, *other in s.cells:
                    self.assertLessEqual(current, old + 1e-10)
                    self.assertAlmostEqual(current, left, delta=1e-10)
                    self.assertEqual(other, [0.]*3)

    def test_restart_and_replay(self):
        def run(s, end):
            engine = Dynamics(s)
            while s.step < end:
                engine.advance(s)
            return s
        for case in ('random', 'reset', 'throughflow', 'shock'):
            with self.subTest(case=case):
                first = run(start(case, 7), 255)
                checkpoint = first.dump()
                restored = State.load(checkpoint)
                self.assertEqual(restored.dump(), checkpoint)
                final = run(first, 512).dump()
                self.assertEqual(run(restored, 512).dump(), final)
                self.assertEqual(run(start(case, 7), 512).dump(), final)

    def test_corrupt_checkpoint(self):
        valid = json.loads(start('closed', 1).dump())
        negative = [[1., -0.1, 0.1, 0., 0.]] * 16
        for delta in (dict(case='missing'), dict(seed=9), dict(rate=0),
                      dict(step=0.5), dict(step=513), dict(upkeep=0.2),
                      dict(cells=valid['cells'][:7]), dict(cells=negative),
                      dict(cells=[[1.001, 0., 0., 0., 0.]]*16),
                      dict(heat=0.1), dict(destroyed=0.2), dict(heat=float('nan')),
                      dict(crossing=-1), dict(incoming=1, outgoing=1),
                      dict(work=1, heat=1), dict(extra=0)):
            with self.subTest(fields=delta.keys()), self.assertRaises((ValueError, ArithmeticError)):
                State.load(json.dumps({**valid, **delta}))
        del valid['heat']
        with self.assertRaises(ValueError):
            State.load(json.dumps(valid))


if __name__ == '__main__':
    unittest.main()
