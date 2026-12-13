"""Descriptive analysis after the first series. See EXTENSION.md."""
from itertools import product
import json

import mapping as m


def transitions(log):
    found = {}
    seen = {170, 204}
    for r in log[24:]:
        p = log[r['parent']]
        old, new = (tuple(map(tuple, json.loads(x['program']))) for x in (p, r))
        a, b = [m._graph('dag', g)[1] & set(range(len(g))) for g in (old, new)]
        recruited = [i for i in sorted(b-a) if i < len(old) and old[i] == new[i]
                     and any(m._execute('dag', new, i, v) != r['mask'] for v in (0, 255))]
        tests = dict(copy=r['operation']=='copy', gain=len(b)>len(a), loss=len(b)<len(a),
                     padding=len(new)>len(old) and p['mask']==r['mask'],
                     new_same_size=r['mask'] not in seen and len(old)==len(new),
                     recruit=bool(recruited))
        for test, hit in tests.items():
            if hit and test not in found:
                found[test] = dict(test=test, t=r['t'], parent=p['id'], child=r['id'],
                                   op=r['operation'], previous=p['mask'], mask=r['mask'],
                                   active_before=len(a), active_after=len(b),
                                   before=p['program'], after=r['program'], recruited=str(recruited))
        seen.add(r['mask'])
        if len(found)==len(tests):
            break
    return [found.get(test, dict(test=test)) for test in tests]


def ceiling(rows):
    for rep in m.REPS:
        fields = [range(3)]*2 if rep == 'dag' else [range(4)]*3
        space = list(product(range(5), *fields))
        masks = {m.signature(rep, (g,)) for g in space}
        for r in rows:
            if r['rep']==rep and r['arm']=='point':
                assert r['novel'] + 2 <= len(masks)
                yield dict(rep=rep, seed=r['seed'], instructions=len(space),
                           possible=len(masks), observed=r['novel']+2,
                           exhausted=int(r['novel']+2 == len(masks)))
