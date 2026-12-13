"""Reproduce the registered C5 information and statistics tables offline."""
import argparse
import csv
from io import StringIO
from itertools import product
from math import fsum, isfinite
from pathlib import Path
from statistics import median, stdev
import sys
import unittest

import synthetic as info

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(ROOT))
SEEDS = (*range(1, 9), 42)


class ControlTests(unittest.TestCase):
    def test_observational_equivalence(self):
        for seed in range(1, 65):
            self.assertEqual(info.sequences(seed, 'undocumented'), info.sequences(seed, 'exact'))

    def test_conditioning(self):
        self.assertAlmostEqual(info.mutual([[4, 0, 0, 4]]), 1., delta=1e-12)
        self.assertAlmostEqual(info.mutual([[4, 0, 0, 0], [0, 0, 0, 4]]), 0., delta=1e-12)
        self.assertAlmostEqual(info.mutual([[9, 1, 1, 9]]), info.truth('noisy'), delta=1e-12)
        self.assertIsNone(info.phi([4, 0, 0, 0]))
        self.assertEqual(info.phi([0, 2, 2, 0]), -1.)

    def test_permutation(self):
        d = [3, 5, 0, -2, 8, 1, -3, 2, 0, 0, 3, 5]
        tail = sum(abs(sum(a*b for a, b in zip(d, signs))) >= abs(sum(d))
                   for signs in product([-1, 1], repeat=12))
        self.assertEqual(info.block_p(d), tail/4096)
        self.assertEqual(info.block_p([0]*12), 1.)
        for k in range(11):
            self.assertAlmostEqual(info.block_p([1]*k+[-1]*(10-k)),
                                   info.iid_p(10, 2*k-10), delta=1e-12)

    def test_multiplicity(self):
        rows = [dict(p=v) for v in [0.2, 0.02, 0.011, 0.03]]
        info.holm(rows)
        self.assertEqual([r['holm'] for r in rows], [0.2, 0.06, 0.044, 0.06])
        self.assertAlmostEqual(info.wilson(0, 64)[1],
                               1/(1+64/1.959963984540054**2), delta=1e-12)


def original():
    import baseline  # installs the pinned, unmodified module
    import model
    if Path(model.__file__).resolve().parent != baseline.BASE.resolve():
        raise ValueError('wrong baseline')
    reports = []
    for case in ('open', 'isolated'):
        signs = []
        for seed in SEEDS:
            s = model.start(case, seed, n=16, rate=8)
            dynamics = model.Dynamics(s)
            histories = ([], [])
            for t in range(65):
                while s.step < 8*t:
                    dynamics.advance(s)
                for region, history in enumerate(histories):
                    cells = s.cells[8*region:8*(region+1)]
                    score = fsum(a+b-c-d for _, a, b, c, d in cells)/8
                    history.append(int(score > 0))
            signs.append(histories)
        for source, shift, length in product((0, 1), (0, 1), (8, 32, 64)):
            pairs = [(r[source], signs[(i+shift) % len(signs)][1-source], list(range(64)))
                     for i, r in enumerate(signs)]
            reports.append(dict(case=case, source=source, shift=shift, length=length,
                                **info.observe(pairs, length)))
    return reports


def summarize(case, time, metric, paired, threshold=False):
    ordered = sorted(paired)
    dropped = [paired[:i]+paired[i+1:] for i in range(len(paired))]
    loo = list(map(median, dropped))
    misses = [sum(v > 0.01 for v in subset) for subset in dropped]
    return dict(case=case, time=time, metric=metric, n=len(paired),
                **{f'seed_{s}': v for s, v in zip(SEEDS, paired)},
                minimum=ordered[0], lower_rank=ordered[1], median=median(paired),
                upper_rank=ordered[-2], maximum=ordered[-1], sd=stdev(paired),
                drop_min=min(loo), drop_max=max(loo),
                failures=sum(v > 0.01 for v in paired) if threshold else None,
                failures_drop_min=min(misses) if threshold else None,
                failures_drop_max=max(misses) if threshold else None)


def exact_int(value):
    parsed = float(value)
    if not parsed.is_integer():
        raise ValueError('noninteger panel key')
    return int(parsed)


def read_table(name, keys, metrics, keep):
    data = {}
    with (ROOT/name).open(encoding='utf-8', newline='') as stream:
        for record in csv.DictReader(stream):
            if keep(record):
                key = tuple(exact_int(record[k]) if k != 'case' else record[k] for k in keys)
                values = {k: float(record[k]) for k in metrics
                          if not (k == 'contrast' and key[-1] == 0 and not record[k])}
                if key in data or not all(isfinite(x) for x in values.values()):
                    raise ValueError((name, key))
                data[key] = values
    return data


def statistics():
    memory = read_table('memory.csv', ('seed', 'case', 'time'), ('signed', 'bound'),
                        lambda r: r['case'] in ('A', 'B'))
    metrics = ('bound', 'contrast', 'local')
    grid = read_table('convergence.csv', ('seed', 'n', 'time'), metrics,
                      lambda r: float(r['shift']) == float(r['boundary']) == 0
                      and r['order'] == 'RD' and float(r['n']) in (8, 16, 32)
                      and float(r['rate']) == 32 and float(r['time']) <= 128)
    if set(memory) != set(product(SEEDS, ('A', 'B'), range(257))):
        raise ValueError('incomplete memory panel')
    if set(grid) != set(product(SEEDS, (8, 16, 32), range(129))):
        raise ValueError('incomplete convergence panel')
    rows = []
    unique = len({tuple(memory[s, c, t]['signed'] for c in ('A', 'B') for t in range(257))
                  for s in SEEDS})
    for t in (8, 32, 64, 128, 256):
        delta = [memory[s, 'A', t]['signed'] - memory[s, 'B', t]['signed'] for s in SEEDS]
        rows.append(dict(**summarize('A-B', t, 'signed', delta), unique_pairs=unique,
                         positive=sum(d > 0 for d in delta), ties=sum(d == 0 for d in delta)))
    # Separate cross-check of the coordinator’s family of five sign tests.
    for r in rows:
        signs = [(r[f'seed_{s}'] > 0) - (r[f'seed_{s}'] < 0) for s in SEEDS]
        r['p'] = info.block_p(signs)
    info.holm(rows)
    expected = read_table('sign.csv', ('time',), ('plus', 'minus', 'ties', 'p', 'holm'),
                          lambda r: True)
    if set(expected) != {(r['time'],) for r in rows}:
        raise ValueError('incomplete sign tests')
    for r in rows:
        signed = dict(plus=r['positive'], minus=len(SEEDS)-r['positive']-r['ties'],
                      ties=r['ties'], p=r['p'], holm=r['holm'])
        if signed != expected[r['time'],]:
            raise ValueError('sign test mismatch')
    for (a, b), end, metric in product(((8, 16), (16, 32), (8, 32)), (64, 128), metrics):
        # At time zero every cell is empty of bound matter. Contrast is undefined.
        first = 1 if metric == 'contrast' else 0
        delta = [max(abs(grid[s, a, t][metric]-grid[s, b, t][metric]) for t in range(first, end+1))
                 for s in SEEDS]
        rows.append(summarize(f'{a}-{b}', end, metric, delta, metric == 'bound'))
    return rows


def save(name, table, write):
    target = HERE/name
    buf = StringIO()
    writer = csv.DictWriter(buf, fieldnames=list(table[0]), lineterminator='\n')
    writer.writeheader()
    for r in table:
        writer.writerow({k: format(v, '.12g') if isinstance(v, float) else v for k, v in r.items()})
    data = buf.getvalue().encode('utf-8')
    if write:
        target.write_bytes(data)
    if data != target.read_bytes():
        raise AssertionError(f'mismatch: {name}')
    print(f'{name} {len(table)}')


if __name__ == '__main__':
    args = argparse.ArgumentParser()
    args.add_argument('--write', action='store_true')
    write = args.parse_args().write
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(ControlTests)
    if not unittest.TextTestRunner().run(suite).wasSuccessful():
        raise SystemExit(1)
    runs, summary = info.simulate()
    if (len(runs), len(summary)) != (2304, 37):
        raise ValueError('incomplete controls')
    save('controls.csv', runs, write)
    save('rates.csv', summary, write)
    save('regions.csv', original(), write)
    save('audit.csv', statistics(), write)
