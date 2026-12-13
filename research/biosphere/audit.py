#!/usr/bin/env python3
"""Read-only schema 21 demographic audit. Run with Python 3.10+ without -O."""
import argparse
import csv
import io
import json
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / 'examples'))
from earth_ocean import trials

SEEDS = (42, *range(1, 9), *range(101, 109))
PAIRS = {'baseline': {}, 'iceOff': {'iceFeedbackPermille': 0},
         'exchangeOff': {'exchangePermille': 0},
         'oneSubstep': {'chemistrySteps': 1}, 'eightSubsteps': {'chemistrySteps': 8}}


def sites(row, opening, before):
    # Reconstruct water-chemical only, using the reported fields, not new physics.
    sea, p, reg = row['marine'], row['processes'], row['regional']
    area = [line.count('#') for line in row['continents']['map'].split()]
    area += [64 - a for a in area]
    water = reg['landLiquidPermille'] + reg['oceanLiquidPermille']
    for k, humidity in enumerate(row['air']['moisturePermille']):
        water[k] = water[k] * humidity // 1000
    sources = {s['region']-1: s for s in sea['sources']}
    budget = p['usableJ'] - row['prebiotic']['workSpentJ']
    m = row['membranes']
    assert budget == m['workJ'] and not row['aerobicJ'] and not row['oxygenPpm']
    energy = min(1000, m['usefulJ'] * 3 // 10)
    n = row['nutrients']['nitrogen']['availablePermille']
    sulfur = row['nutrients']['sulfur']['availablePermille']
    factor = (1000 - row['planet']['stressPermille']) * sulfur // 1000
    carbon = min(1000, row['co2Mmol'] // 10)
    scores = []
    for k, a in enumerate(area):
        liquid = water[k] * sea['activity'][k] // 1000 if a else 0
        phosphorus = row['spatialChemistry']['phosphorusPermille'][k]
        limit = min(liquid, carbon*1000//800, n, phosphorus*1000//850)
        support = limit * factor // 1000
        cap = support*8000*a // (8000*a + opening[k]*2048) if a else 0
        site = sources.get(k, {})
        local = p['workJ'][k] - site.get('workSpentJ', 0)
        chem = energy*local//budget if budget and (site or not before) else 0
        score = cap*chem//1000
        capacity = (score*3*a+1024)//2048
        quota = site.get('quota', 0)
        added = min(quota, capacity) if score > 120 and not opening[k] else 0
        scores.append((a, liquid, score, capacity, added))
    total = sum(a*s for a, _, s, _, _ in scores)
    assert total//2048 == row['lines'][1]['opportunity'], (row['tick'], total, row['lines'][1])
    intrinsic = total // max(1, sum(a for a, _, s, _, _ in scores if s))
    return scores, 70 + intrinsic*3//10


def balance(n, capacity, growth, mortality, carry):
    # C++ truncates signed products towards zero, then Ecology floors the sum.
    if capacity:
        ratio = min(1000, abs(capacity-n)*1000//capacity)
        logistic = n*growth*ratio//1000 * (1 if n <= capacity else -1)
    else:
        logistic = -n*growth
    whole, residual = divmod(carry + logistic - n*mortality, 1000)
    return logistic, max(0, n+whole), residual


def audit(bridge, case):
    key, label, request, reference = case
    request = dict(request, interval=1, mapInterval=1)
    result = json.loads(subprocess.check_output([bridge, json.dumps(request), '--earth-ocean']))
    cfg, history = result['settings'], result['history']
    assert result['schema'] == 21 and result['elementBalance'] and cfg['marine'] == 1
    assert not result['energyResidualJ'] and not result['sinkResidualMilliJ']
    assert all(cfg[k] == v for k, v in request.items())
    assert [r['tick'] for r in history] == list(range(513))
    counts = [r['planet']['population'] for r in history]
    src = history[-1]['marine']['sources']
    active = [t for t, c in enumerate(counts) if c]
    first, last = (active[0], active[-1]) if active else (-1, -1)
    summary = dict(id=key, case=label, seed=cfg['seed'], regions='/'.join(str(s['region']) for s in src),
                   capacity=cfg['chemicalCapacity'], salinityMilli=cfg['salinityMilli'],
                   exchange=cfg['exchangePermille'], initialAir=cfg['initialAirPermille'],
                   ice=cfg['iceFeedbackPermille'], substeps=cfg['chemistrySteps'],
                   assembled=sum(s['firstAssembly']>0 for s in src), copied=sum(s['firstCopy']>0 for s in src),
                   founded=sum(s['firstPopulation']>0 for s in src), first=first, lastAlive=last,
                   activeSteps=len(active), peak=max(counts), final=counts[-1])
    if reference:
        for field in reference.keys() & summary.keys():
            assert reference[field] == str(summary[field]), (key, field, summary[field], reference[field])
    if key in ('baseline42', 'iceOff42', 'exchangeOff42'):
        assert (first, last) == {'baseline42': (52,63), 'iceOff42': (64,105), 'exchangeOff42': (56,56)}[key]
    trace, residual = [], [0]*64
    max_quota = max_score = admitted = 0
    for t, row in enumerate(history):
        sea, eco = row['marine'], row['ecosystems']
        assert sea['airMmol'] + sea['aqueousMmol'] == row['co2Mmol']
        assert counts[t] == sum(eco['chemical']) == row['lines'][1]['count']
        assert not eco['moved'], (key, t, 'net migration, requires flow ledger')
        if not t:
            continue
        prev = history[t-1]
        opening = prev['ecosystems']['chemical']
        offered = [s for s in sea['sources'] if s['quota']]
        if not (offered or eco['founded'] or counts[t-1] or counts[t]):
            continue
        scores, growth = sites(row, opening, prev['prebiotic']['firstPopulation'] < 0)
        assert sum(s[-1] for s in scores) == eco['founded'], (key, t, 'unexpected founding')
        admitted += eco['founded']
        for site in offered:
            max_quota = max(max_quota, site['quota'])
            max_score = max(max_score, scores[site['region']-1][2])
        tolerance = prev['lines'][1]['tolerance'] if prev['lines'][1]['bornAt'] >= 0 else 100
        mortality = 90 + tolerance*40//1000
        if counts[t-1]:
            mortality += (1000-mortality)*row['clock']['dryMortalityPermille']//1000
        for k, (area, water, score, capacity, added) in enumerate(scores):
            n = opening[k]+added
            if not n:
                assert not eco['chemical'][k]
                continue
            assert area, (key, t, 'area removal')
            carry = 0 if added else residual[k]
            g, predicted, residual[k] = balance(n, capacity, growth, mortality, carry)
            observed = eco['chemical'][k]
            assert predicted == observed, (key,t,k+1,n,capacity,growth,mortality,carry,g,predicted,observed)
            temp = row['regional']['landMilliK' if k<32 else 'oceanMilliK'][k%32]
            trace.append(dict(id=key, tick=t, region=k+1, temp_mK=temp, water_permille=water,
                              work_J=row['processes']['workJ'][k], area=area, score=score,
                              K=capacity, introduced=added, N=n, growth=growth, mortality=mortality,
                              carryIn=carry, logistic=g, deaths=n*mortality, carryOut=residual[k],
                              predicted=predicted, observed=observed))
    if last < 0:
        outcome = ('no_assembly' if not summary['assembled'] else 'no_copy' if not summary['copied']
                   else 'no_quota' if not max_quota else 'no_admission' if not admitted else 'lost_on_entry')
    elif last == 512:
        outcome = 'present'
    else:
        final = [x for x in trace if x['tick']==last+1]
        assert final
        outcome = ('dry' if not any(x['water_permille'] for x in final) else
                   'wet_K0' if not any(x['K'] for x in final) else 'wet_Kpositive')
    summary.update(maxQuota=max_quota, maxScoreWithQuota=max_score, introduced=admitted,
                   wetOccupied=sum(x['water_permille']>0 and x['observed']>0 for x in trace),
                   outcome=outcome)
    return summary, trace


def table(name, rows, write):
    buf = io.StringIO()
    writer = csv.DictWriter(buf, list(rows[0]), lineterminator='\n')
    writer.writeheader()
    writer.writerows(rows)
    data = buf.getvalue().encode()
    if write:
        (HERE/name).write_bytes(data)
    elif data != (HERE/name).read_bytes():
        raise SystemExit(f'{name} differs')
    print(name, len(rows))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('bridge')
    parser.add_argument('--write', action='store_true')
    parser.add_argument('--workers', type=int, default=2)
    parser.add_argument('--smoke', action='store_true')
    args = parser.parse_args()
    pairs = [(f'{label}{seed}', label, dict(seed=seed, sourceRegion=47, **extra), None)
             for seed in SEEDS for label, extra in PAIRS.items()]
    with (ROOT/'docs/earth-ocean.csv').open() as f:
        panel = [(f'run{i}', label, req, ref)
                 for i, ((label,req),ref) in enumerate(zip(trials(),csv.DictReader(f),strict=True),1)]
    assert len(panel)==161
    if args.smoke:
        for case in pairs[:3]:
            summary, trace = audit(args.bridge, case)
            print(summary, trace[-1])
        return
    cases = pairs+panel
    with ProcessPoolExecutor(max_workers=args.workers) as pool:
        results = list(pool.map(audit, [args.bridge]*len(cases), cases))
    table('runs.csv', [s for s,_ in results], args.write)
    table('ledger.csv', [x for _,trace in results for x in trace], args.write)


if __name__ == '__main__':
    if not __debug__:
        raise SystemExit('Enable assertions')
    main()
