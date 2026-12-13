#!/usr/bin/env python3
"""Offline tests, matched statistics, quantisation and fossil time resolution."""
from collections import Counter
import csv
from statistics import median
import sys

from audit import HERE, PAIRS, SEEDS, balance, table


def read(name):
    with (HERE/name).open() as f:
        return list(csv.DictReader(f))


def verify(runs, ledger):
    ids = {x['id']: x for x in runs}
    assert len(ids) == len(runs) == 246
    original = [ids[f'run{i}'] for i in range(1, 162)]
    assert Counter(x['outcome'] for x in original) == {
        'no_admission': 62, 'no_assembly': 2, 'no_copy': 1, 'no_quota': 10,
        'dry': 83, 'wet_Kpositive': 3}
    assert sum(int(x['founded']) for x in original) == 92
    assert [int(r['regions']) for r in original if r['case']=='region' and int(r['activeSteps'])] == list(range(43,55))
    assert all(int(x['maxScoreWithQuota']) <= 120 for x in runs if x['outcome']=='no_admission')
    assert all(int(x['lastAlive']) < 400 and not int(x['final']) for x in runs)
    assert len(ledger) == 2477
    original_rows = [r for r in ledger if r['id'].startswith('run')]
    wet = [r for r in original_rows if int(r['water_permille'])]
    assert len(original_rows) == 1242 and len(wet) == 310
    assert sum(int(x['logistic']) < int(x['deaths']) for x in wet) == 300
    assert sum(int(x['growth']) < int(x['mortality']) for x in wet) == 203
    assert all(int(x['N']) <= int(x['K']) for x in wet)
    assert sum(int(x['observed']) == 0 for x in original_rows) == 92
    assert sum(int(x['observed']) == 0 for x in wet) == 3
    assert max(int(x['lastAlive']) for x in original) == 69
    seen = set()
    for x in ledger:
        key = (x['id'], x['tick'], x['region'])
        assert key not in seen and x['id'] in ids
        seen.add(key)
        n, g, d, c, after, out = (int(x[k]) for k in
            ('N','logistic','deaths','carryIn','observed','carryOut'))
        assert 1000*n+c+g-d == 1000*after+out and 0 <= out < 1000
        assert after == int(x['predicted'])
        if not int(x['water_permille']):
            assert int(x['temp_mK']) < 273160 and int(x['K']) == int(x['work_J']) == 0
        if not after:
            assert n == 1 and c+g-d < 0
    assert balance(1, 14, 84, 93, 1) == (77, 0, 985)
    assert balance(1, 14, 84, 93, 16) == (77, 1, 0)
    assert balance(1, 0, 70, 93, 146) == (-70, 0, 983)
    assert balance(3, 2, 95, 93, 0) == (-142, 2, 579)
    assert balance(0, 1, 95, 90, 985) == (0, 0, 985)


def comparisons(runs):
    ids = {x['id']: x for x in runs}
    for group, seeds in [('original', SEEDS[:9]), ('extra', SEEDS[9:]), ('all', SEEDS)]:
        for case in PAIRS:
            sample = [ids[case+str(s)] for s in seeds]
            duration = [int(x['activeSteps']) for x in sample]
            delta = [v-int(ids['baseline'+str(s)]['activeSteps']) for s,v in zip(seeds,duration)]
            yield dict(group=group, case=case, n=len(seeds), recruited=sum(x>0 for x in duration),
                       wetLoss=sum(x['outcome']=='wet_Kpositive' for x in sample),
                       medianActive=median(duration), medianDelta=median(delta),
                       longer=sum(d>0 for d in delta), equal=delta.count(0), shorter=sum(d<0 for d in delta))


def resolution(ledger):
    # One update on frozen inputs. The fractional opening stock scales too.
    for x in ledger:
        if int(x['observed']) or not x['id'].startswith('exchangeOff') or not int(x['K']):
            continue
        n,k,r,m,c = (int(x[f]) for f in ('N','K','growth','mortality','carryIn'))
        for scale in (1, 10, 100, 1000):
            assert c*scale <= 1000
            extra, carry = divmod(c*scale,1000)
            g, count, residual = balance(n*scale+extra,k*scale,r,m,carry)
            yield dict(id=x['id'],tick=x['tick'],scale=scale,N=n*scale+extra,K=k*scale,
                       carry=carry,logistic=g,after=count,afterOriginalUnits=count/scale,
                       carryOut=residual)


def earth(runs):
    # Independent literature points. See README for definitions and uncertainties.
    step = 4540/512
    for name, age, kind in [
        ('Sydney_flora_bound',252.3,'older_than'), ('Meishan_start',251.941,'dated'),
        ('Meishan_end',251.880,'dated'), ('Smithian_peak',251.941-2,'approx'),
        ('generic_recovery',251.941-5,'approx'), ('Rhaetian',201.3,'interval_end')]:
        tick = (4540-age)/step
        assert all(int(r['lastAlive']) < int(tick) for r in runs)
        yield dict(event=name,ageMa=round(age,3),kind=kind,tick=round(tick,5),left=int(tick),
                   right=int(tick)+1, histories=len(runs), populatedAtEitherBoundary=0)


if __name__ == '__main__':
    if not __debug__ or sys.argv[1:] not in ([], ['--write']):
        raise SystemExit('check.py [--write], with assertions enabled')
    runs, ledger = read('runs.csv'), read('ledger.csv')
    verify(runs, ledger)
    try:
        verify(runs, [dict(ledger[0], observed='0'), *ledger[1:]])
    except AssertionError:
        pass
    else:
        raise AssertionError('corruption undetected')
    for name, rows in [('pairs.csv', comparisons(runs)), ('resolution.csv', resolution(ledger)),
                       ('earth.csv', earth(runs))]:
        table(name, list(rows), '--write' in sys.argv)
