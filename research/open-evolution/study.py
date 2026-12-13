"""Generate all seed-level observations. Use verify.sh for byte comparison."""
import argparse
import csv
from collections import Counter
from math import sqrt
from multiprocessing import Pool
from pathlib import Path
from statistics import mean, stdev

import diagnostics
import figures
import levels
import mapping
import population
from evolution import B, D, N, history


def save(path, rows):
    with path.open('w', newline='', encoding='utf-8') as f:
        writer = csv.DictWriter(f, fieldnames=rows[0], lineterminator='\n')
        writer.writeheader()
        for row in rows:
            writer.writerow({k: format(x, '.10g') if isinstance(x, float) else x
                             for k, x in row.items()})


def pedigree(log):
    """Distinguish direct descendants, transfer participation and exact line survival."""
    children = Counter(r['parent'] for r in log)
    donors = Counter(r['donor'] for r in log)
    last = {r['line']: r['t'] for r in log}
    end = log[-1]['t']
    for r in log:
        stop = last[r['line']]
        r.update(offspring=children[r['id']] if r['t'] < end else '',
                 donations=donors[r['id']] if r['t'] < end else '',
                 extinction=stop+1 if stop < end else '')


def sample(key):
    rep, arm, seed = key
    capture = key == ('dag', 'fixed', 0)
    log = [] if capture else None
    r, trace, pop = history(rep, arm, seed, log)
    if log is not None:
        pedigree(log)
    if arm in B or arm == 'copy':
        assert r['copies'] == r['evaluated'] and not r['novel']
    if arm in D:
        assert r['evaluated'] == 1024*N and sum(r[f'q{i}'] for i in range(1,5)) == r['novel']
    if arm in ('reset', 'random'):
        assert r['depth'] == 0
    frames = [dict(rep=rep, arm=arm, seed=seed, t=t, second=share, novel=novel,
                   masks=masks, losses=loss, size=size)
              for t, share, novel, masks, loss, size in trace]
    if pop:
        ms = [mapping.metrics(rep, p.program) for p in pop]
        for k in ms[0]:
            r['final_'+k] = mean(x[k] for x in ms)
    return r, frames, log


def stats(rep, arm, metric, xs):
    return dict(rep=rep, arm=arm, metric=metric, n=len(xs), mean=mean(xs),
                se=stdev(xs)/sqrt(len(xs)), low=min(xs), high=max(xs))


def run(out):
    out.mkdir(exist_ok=True, parents=True)
    mapping.controls(out)
    population.run(out)
    levels.run(out)
    keys = [(rep, arm, seed) for rep in mapping.REPS for arm in B+D for seed in range(16)]
    with Pool(4) as pool:
        results = pool.map(sample, keys, chunksize=4)
    rows = [r for r, _, _ in results]
    assert len(rows) == len(keys)
    save(out/'runs.csv', rows)
    frames = [f for _, frames, _ in results for f in frames]
    save(out/'series.csv', frames)
    figures.curves(out, frames)
    figures.space(out)
    log, = [l for _, _, l in results if l]
    save(out/'ancestry.csv', log[:N*17])
    # Full table is reproducible with --pedigree. Report discoveries from the entire run.
    figures.tree(out, log)
    save(out/'events.csv', diagnostics.transitions(log))
    save(out/'ceiling.csv', list(diagnostics.ceiling(rows)))
    innovations = []
    seen = set()
    for r in log:
        if r['mask'] not in seen:
            seen.add(r['mask'])
            if r['t']:
                p = log[r['parent']]
                innovations.append(dict(**r, previous=p['mask'], source=p['program'],
                                        donor_code=log[r['donor']]['program'] if r['donor'] >= 0 else ''))
    assert len(innovations) == next(r['novel'] for r in rows if r['rep']=='dag'
                                    and r['arm']=='fixed' and r['seed']==0)
    save(out/'discoveries.csv', innovations)
    summaries, pairs, probes = [], [], []
    for rep in mapping.REPS:
        for i in range(3):
            g = mapping.start(rep, i)
            for e in range(8):
                y = mapping.scalar(rep, g, e)
                assert y == (e >> int(i==1)) & 1
                probes.append(dict(rep=rep, founder=i, environment=e, output=y))
        arms = {a: [r for r in rows if r['rep']==rep and r['arm']==a] for a in B+D}
        assert abs(mean(r['first'] for r in arms['equal'])-.5) <= 5*sqrt(.25/(N*16))
        for a, group in arms.items():
            assert [r['seed'] for r in group] == list(range(16))
            for metric in group[0]:
                if metric in ('rep','arm','seed','modal'):
                    continue
                summaries.append(stats(rep, a, metric, [r[metric] for r in group]))
            base = 'fixed' if a in D else ('free' if a == 'cost' else 'equal')
            for metric in (('novel','retained','sustained','losses') if a in D else ('first','last')):
                xs = [x[metric]-y[metric] for x,y in zip(group, arms[base])]
                summaries.append(stats(rep, a, metric+'_minus_'+base, xs))
        for x,y in zip(arms['pure0'],arms['pure1']):
            same = x['modal'] == y['modal'] and x['modal'] >= 0
            pairs.append(dict(rep=rep, seed=x['seed'], left=x['modal'], right=y['modal'],
                              equal=int(same), derived=int(same and x['modal'] not in (170,204))))
    save(out/'A.csv', probes)
    save(out/'convergence.csv', pairs)
    save(out/'summary.csv', summaries)
    print(f'{len(rows)} seed histories, {sum(r["evaluated"] for r in rows)} newborns')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('out', type=Path)
    parser.add_argument('--pedigree', nargs=3, metavar=('REP','ARM','SEED'))
    args = parser.parse_args()
    if args.pedigree:
        rep, arm, seed = args.pedigree
        if rep not in mapping.REPS or arm not in B+D:
            parser.error('unknown representation or intervention')
        log = []
        history(rep, arm, int(seed), log)
        pedigree(log)
        save(args.out, log)
    else:
        run(args.out)
