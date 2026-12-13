"""Synchronous, finite digital inheritance experiment. No physical stocks."""
from collections import Counter
from dataclasses import dataclass
from functools import lru_cache
import json
from random import Random

from mapping import start, signature, combine, vary, random_program, validate

N = 24
B = ('equal', 'limited', 'gradual', 'periodic', 'shock', 'free', 'cost', 'distributed')
D = ('fixed', 'changing', 'reset', 'copy', 'neutral', 'random', 'small', 'point', 'pure0', 'pure1')


@dataclass(frozen=True, slots=True)
class Entity:
    id: int
    program: tuple
    root: int
    lineage: int
    since: int
    depth: int


@lru_cache(maxsize=16384)
def action(rep, g):
    return signature(rep, g)


def initial(rep, arm):
    def founder(i):
        if arm in ('pure0', 'pure1'):
            return int(arm[-1])
        return (i % 2) * (2 if arm in ('free', 'cost') else 1)
    return [Entity(i, start(rep, founder(i)), founder(i), i, 0, 0) for i in range(N)]


def schedule(arm, t):
    if arm == 'changing':
        return [((t-1)//16 % 8, 1)]
    if arm == 'gradual':
        return [(1, (96-t)/95), (2, (t-1)/95)]
    if arm == 'distributed':
        return [(1, .5), (2, .5)]
    if arm == 'shock':
        return [(1 + int(t > 48), 1)]
    if arm == 'periodic':
        return [(1 + (t-1)//8 % 2, 1)]
    return [(1, 1)]


def receipts(rep, arm, t, parents):
    """Only realized actions, competition and storage costs affect allocation."""
    if arm in ('neutral', 'equal', 'random'):
        return [1] * len(parents)
    gross = [0.] * len(parents)
    for e, share in schedule(arm, t):
        choices = [(action(rep, p.program) >> e) & 1 for p in parents]
        ones = sum(choices)
        counts = len(parents)-ones, ones
        for i, a in enumerate(choices):
            gross[i] += share * (48, 96)[a] / counts[a]
    assert sum(gross) <= 144 + 1e-9
    cost = {'cost': 2, 'free': 0}.get(arm, .05)
    return [max(0., x - cost*len(p.program)) for x, p in zip(gross, parents)]


def generation(rep, arm, t, parents, rng):
    parents = sorted(parents, key=lambda x: x.id)
    weights = receipts(rep, arm, t, parents)
    if not sum(weights):
        return [], []
    selected = rng.choices(parents, weights, k=N)
    limit = 4 if arm == 'small' else 12
    children, events = [], []
    for i, p in enumerate(selected):
        uid = N*t + i
        g, op, donor = p.program, 'copy', None
        if arm == 'random':
            g, op = random_program(rep, rng, limit), 'random'
        elif arm == 'reset':
            g, op = start(rep, rng.randrange(2)), 'reset'
        elif arm in D and arm not in ('point', 'copy') and rng.random() < .03:
            donor = rng.choice(parents)
            g = combine(rep, g, donor.program, limit)
            op = 'splice'
        before = g
        if arm in D and arm not in ('random', 'copy') and rng.random() < .25:
            g, edit = vary(rep, g, rng, limit, 'point' if arm == 'point' else 'uniform')
            op = edit if op == 'copy' else op+'+'+edit
        independent = arm in ('reset', 'random')
        changed = independent or g != p.program
        child = Entity(uid, g, -1 if independent else p.root,
                       uid if changed else p.lineage, t if changed else p.since,
                       0 if independent else p.depth + int(changed))
        children.append(child)
        events.append((None if independent else p, donor, op, before))
    return children, events


def snapshot(rep, arm, t, parents, rng):
    return json.dumps([1, rep, arm, t, [[p.id, p.program, p.root, p.lineage,
                                         p.since, p.depth] for p in parents], rng.getstate()])


def restore(data):
    version, rep, arm, t, rows, state = json.loads(data)
    if version != 1 or arm not in B + D or len(rows) not in (0, N) or t < 0:
        raise ValueError('bad checkpoint')
    parents = []
    for i, (uid, program, root, line, since, depth) in enumerate(rows):
        g = tuple(map(tuple, program))
        if (not validate(rep, g, 4 if arm == 'small' else 12) or uid != N*t+i
                or since < 0 or since > t or line//N != since or not 0 <= depth <= t):
            raise ValueError('bad entity')
        parents.append(Entity(uid, g, root, line, since, depth))
    rng = Random(0)
    rng.setstate((state[0], tuple(state[1]), state[2]))
    return rep, arm, t, parents, rng


def ancestry(rep, pop, events, t):
    for p, (parent, donor, op, _) in zip(pop, events):
        yield dict(id=p.id, t=t, region=47, line=p.lineage, since=p.since, depth=p.depth,
                   parent=parent.id if parent else -1, donor=donor.id if donor else -1,
                   operation=op, program=json.dumps(p.program, separators=(',', ':')),
                   mask=action(rep, p.program))


def history(rep, arm, seed, log=None):
    rng = Random(seed)
    pop = initial(rep, arm)
    if log is not None:
        log.extend(ancestry(rep, pop, [(None, None, 'founder', None)]*N, 0))
    opening = {action(rep, p.program) for p in pop}
    live = {p.lineage: 0 for p in pop}
    seen, previous = set(opening), opening
    streak, sustained = {}, set()
    quarters = [0]*4
    total = 96 if arm in B else 1024
    first = last = -1
    lost = deaths = duration = edits = neutral = blocked = 0
    copies = transfers = depth = evaluated = diversity = size_sum = 0
    trace = []
    for t in range(1, total+1):
        pop, events = generation(rep, arm, t, pop, rng)
        if log is not None:
            log.extend(ancestry(rep, pop, events, t))
        masks = Counter(action(rep, p.program) for p in pop)
        present = set(masks)
        novel = present - seen
        quarters[(t-1)//(total//4)] += len(novel)
        seen.update(novel)
        lost += len(previous - present)
        previous = present
        streak = {m: streak.get(m, 0)+1 for m in present-opening}
        sustained.update(m for m in streak if streak[m] >= 5)
        now = {p.lineage: p.since for p in pop}
        for line in live.keys()-now.keys():
            deaths += 1
            duration += t-live[line]
        live = now
        for p, (parent, donor, op, before) in zip(pop, events):
            if op == 'copy':
                assert p.program == parent.program
                copies += 1
            transfers += donor is not None
            blocked += op.endswith('-blocked')
            if p.program != before:
                edits += 1
                neutral += action(rep, p.program) == action(rep, before)
            depth = max(depth, p.depth)
        last = sum(p.root > 0 for p in pop)/N
        if t == 1:
            first = last
        evaluated += len(pop)
        diversity += len(present)
        size_sum += sum(len(p.program) for p in pop)
        if t in (1, total) or t % (8 if arm in B else 64) == 0:
            trace.append((t, last, len(seen-opening), len(present), lost,
                          sum(len(p.program) for p in pop)/N))
        if not pop:
            break
    modal = min(masks, key=lambda m: (-masks[m], m)) if masks else -1
    result = dict(rep=rep, arm=arm, seed=seed, evaluated=evaluated, extinct=int(not pop),
                  first=first, last=last, modal=modal, novel=len(seen-opening),
                  retained=len(previous-opening), sustained=len(sustained), losses=lost,
                  diversity=diversity/t, size=size_sum/max(1, evaluated),
                  end_size=sum(len(p.program) for p in pop)/N,
                  depth=depth, copies=copies, edits=edits, neutral=neutral, blocked=blocked,
                  transfers=transfers, ended=deaths, lifespan=duration/max(1, deaths),
                  censored=len(live), plateau=int(not quarters[-1]),
                  **{f'q{i+1}': v for i, v in enumerate(quarters)})
    return result, trace, pop
