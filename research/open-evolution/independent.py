"""Audit the digital experiment from public inputs and the event stream."""
from bisect import bisect_right
from collections import Counter, defaultdict
from dataclasses import replace
from fractions import Fraction
from itertools import accumulate
import json
from random import Random

import evolution as sim
from study import pedigree


def table(rep, program):
    """Build the eight responses using four-entry truth tables, one input at a time."""
    mask = 0
    for e in range(8):
        memory = [e % 2, e // 2 % 2, e // 4]
        if rep == 'tape':
            memory.append(0)
        for op, a, b, *dest in program:
            value = ('0011', '0001', '0111', '0110', '1110')[op][2*memory[a]+memory[b]]
            if rep == 'dag':
                memory.append(int(value))
            else:
                memory[dest[0]] = int(value)
        mask += (memory[-1] if rep == 'dag' else memory[0]) * (2**e)
    return mask


def budget(rep):
    # Different masks and lengths, including actions indistinguishable at input 1.
    parents = []
    for i in range(24):
        row = (i % 5, i % 3, (i // 3) % 3)
        if rep == 'tape':
            row += (0,)
        parents.append(sim.Entity(i, (row,) * (1+i//6), i % 2, i, 0, 0))
    signatures = [table(rep, p.program) for p in parents]
    for arm in sim.B + sim.D:
        for t in (1, 8, 9, 16, 17, 48, 49, 96):
            # Express the allocation as a list of integer shares by input.
            supply = {
                'gradual': [(1, 96-t), (2, t-1)],
                'distributed': [(1, 1), (2, 1)],
                'periodic': [(1 if (t-1) % 16 < 8 else 2, 1)],
                'shock': [(1 if t <= 48 else 2, 1)],
                'changing': [(((t-1) % 128)//16, 1)],
            }.get(arm, [(1, 1)])
            gross = [Fraction()] * 24
            for e, share in supply:
                for choice, pool in enumerate((48, 96)):
                    claim = [i for i, mask in enumerate(signatures) if mask // (2**e) % 2 == choice]
                    for i in claim:
                        gross[i] += Fraction(pool*share, len(claim)*sum(s for _, s in supply))
            cost = {'cost': 2, 'free': 0}.get(arm, Fraction(1, 20))
            expected = [max(0, x-cost*len(p.program)) for x, p in zip(gross, parents)]
            if arm in ('neutral', 'equal', 'random'):
                expected = [1]*24
            actual = sim.receipts(rep, arm, t, parents)
            assert len(actual) == 24 and sum(abs(x-y) for x, y in zip(expected, actual)) < 1e-9
            if arm not in ('random', 'reset'):
                # Invert the rational cumulative distribution, independently of choices().
                cdf = list(accumulate(expected))
                rng = Random(t)
                ids = [bisect_right(cdf, Fraction(rng.random())*cdf[-1]) for _ in range(24)]
                _, events = sim.generation(rep, arm, t, parents[::-1], Random(t))
                assert ids == [p.id for p, *_ in events]
    # The high-cost padded founder has net 96/24 - 2*3 < 0.
    founder = sim.initial(rep, 'cost')[1]
    padded = [replace(founder, id=i, lineage=i) for i in range(24)]
    assert sim.generation(rep, 'cost', 1, padded, Random(0)) == ([], [])


def replay(rep, arm):
    """Reverse traversal and resume after an intermediate JSON round trip."""
    stream, mirror = Random(7), Random(7)
    population = alt = sim.initial(rep, arm)
    for t in range(1, 66):
        population, events = sim.generation(rep, arm, t, population, stream)
        alt, other = sim.generation(rep, arm, t, alt[::-1], mirror)
        assert (alt, other, mirror.getstate()) == (population, events, stream.getstate())
        if t == 31:
            wire = json.dumps(json.loads(sim.snapshot(rep, arm, t, population, stream)))
            r, a, tick, alt, mirror = sim.restore(wire)
            assert (r, a, tick, alt) == (rep, arm, t, population)
            assert mirror.getstate() == stream.getstate()


def audit_log(rep, arm):
    rows = []
    stats, _, _ = sim.history(rep, arm, 0, rows)
    pedigree(rows)
    assert len(rows) == 24*1025
    programs, origins = [], []
    observed, lives = defaultdict(set), defaultdict(set)
    offspring, donors = Counter(), Counter()
    edits = neutral = 0
    for i, r in enumerate(rows):
        t = i // 24
        assert (r['id'], r['t']) == (i, t)
        program = json.loads(r['program'])
        programs.append(program)
        mask = table(rep, program)
        assert mask == r['mask']
        observed[mask].add(t)
        parent, donor = r['parent'], r['donor']
        line, depth = i, 0
        if t:
            assert parent // 24 == t-1
            offspring[parent] += 1
            ancestor, depth = origins[parent]
            if programs[parent] == program:
                line = ancestor
            else:
                depth += 1
            before = programs[parent]
            op = r['operation']
            if op.startswith('splice'):
                assert donor // 24 == t-1
                donors[donor] += 1
                source = programs[donor]
                before = before[:len(before)-len(before)//2] + source[len(source)//2:]
                if rep == 'dag':
                    before = [[k, a % (j+3), b % (j+3)] for j, (k, a, b) in enumerate(before)]
            else:
                assert donor == -1
            if op in ('copy', 'splice') or op.endswith('-blocked'):
                assert before == program
            if before != program:
                edits += 1
                neutral += table(rep, before) == mask
        else:
            assert parent == donor == -1 and r['operation'] == 'founder'
            assert mask == (170, 204)[i % 2]
        origins.append((line, depth))
        assert (r['line'], r['since'], r['depth']) == (line, line//24, depth)
        lives[line].add(t)

    for r in rows:
        stop = max(lives[r['line']])
        assert r['extinction'] == (stop+1 if stop < 1024 else '')
        for field, counts in [('offspring', offspring), ('donations', donors)]:
            assert r[field] == (counts[r['id']] if r['t'] < 1024 else '')

    # Invert the history by mask, counting intervals instead of online set changes.
    novel = [times for times in observed.values() if 0 not in times]
    assert stats['novel'] == len(novel) <= 254
    assert stats['retained'] == sum(1024 in times for times in novel)
    assert stats['losses'] == sum(t < 1024 and t+1 not in times
                                  for times in observed.values() for t in times)
    assert stats['sustained'] == sum(any(all(t+j in times for j in range(5))
                                         for t in times) for times in novel)
    for q in range(4):
        assert stats[f'q{q+1}'] == sum((min(times)-1)//256 == q for times in novel)
    assert stats['plateau'] == int(all(min(times) <= 768 for times in novel))
    assert stats['transfers'] == sum(donors.values())
    assert (stats['edits'], stats['neutral']) == (edits, neutral)
    assert stats['depth'] == max(d for _, d in origins)
    assert all(len(times) == max(times)-min(times)+1 for times in lives.values())
    ended = [len(times) for times in lives.values() if 1024 not in times]
    assert (stats['ended'], stats['censored']) == (len(ended), len(lives)-len(ended))
    assert stats['lifespan'] == sum(ended)/len(ended)


def check():
    if not __debug__:
        raise RuntimeError('Assertions required')
    assert sim.N == 24
    for rep, arm in (('dag', 'fixed'), ('tape', 'changing')):
        budget(rep)
        for variant in sim.B + sim.D:
            replay(rep, variant)
        audit_log(rep, arm)
    print('Independent audit passed: 36 reversed/restarted histories, 49,200 ancestry records')


if __name__ == '__main__':
    check()
