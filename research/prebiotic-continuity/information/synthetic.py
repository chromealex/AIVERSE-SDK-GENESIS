"""Synthetic C5 controls. No simulation object, SDK state or population is touched."""
from collections import Counter
from itertools import product
from math import fsum, log2, sqrt
from random import Random
from statistics import mean

NULLS = ('independent', 'shared', 'periodic', 'initial', 'autocorr', 'ids', 'erased')
ERROR = {'exact': 0, 'inverse': 1, 'noisy': 0.1, 'erased': 0.5}
CASES = NULLS + ('time', 'undocumented', 'exact', 'inverse', 'noisy')
LENGTHS = (8, 32, 128)
ALPHA = 0.05


def sequences(seed, case):
    """Undocumented common cause and exact channel are observationally identical."""
    name = 'exact' if case == 'undocumented' else case
    rng = Random(f'{seed}/{name}')
    bit = lambda: rng.getrandbits(1)
    pairs = []
    for _ in range(12):
        initial = bit()
        e = [bit() if case == 'shared' else (t//4) % 2 if case == 'periodic'
             else initial if case == 'initial' else 0 for t in range(128)]
        for _ in range(2):
            x, y = [bit() for _ in e], [bit()]
            if case in ('initial', 'shared', 'periodic'):
                x = [v ^ (rng.random() < 0.1) for v in e]
                y.extend(v ^ (rng.random() < 0.1) for v in e)
            elif case == 'autocorr':
                for t in range(len(e)):
                    if t:
                        x[t] = x[t-1] ^ (rng.random() < 0.05)
                    y.append(y[-1] ^ (rng.random() < 0.05))
            elif case == 'undocumented':
                # Both readings come from the same unobserved external tape.
                tape = x
                x = tape.copy()
                y.extend(tape)
            elif case in ERROR:
                p = ERROR[case]
                y.extend((v ^ (rng.random() < p) if p else v) for v in x)
            elif case in ('time', 'ids'):
                order = x.copy()
                if case == 'time':
                    rng.shuffle(order)
                y.extend(order)
            elif case == 'independent':
                y.extend(bit() for _ in e)
            else:
                raise ValueError(case)
            pairs.append((x, y, e))
    if case == 'ids':
        outputs = [y for _, y, _ in pairs]
        rng.shuffle(outputs)
        pairs = [(x, new_y, e) for (x, _, e), new_y in zip(pairs, outputs)]
    return pairs


def mutual(tables):
    """Sum p(x,y,z) log2[p(x,y|z)/(p(x|z)p(y|z))] across observed strata."""
    terms, n = [], 0
    for a, b, c, d in tables:
        size = a+b+c+d
        n += size
        for obs, total_x, total_y in ((a, a+b, a+c), (b, a+b, b+d),
                                      (c, c+d, a+c), (d, c+d, b+d)):
            if obs:
                terms.append(obs * log2(obs * size / (total_x * total_y)))
    return fsum(terms)/n


def phi(table):
    a, b, c, d = table
    denom = (a+b)*(a+c)*(b+d)*(c+d)
    return (a*d-b*c)/sqrt(denom) if denom else None


def observe(pairs, length):
    """One unit is an entire paired trajectory, also during leave-one-out."""
    nstrata = 2 * (1 + max(max(e[:length]) for _, _, e in pairs))
    total = [0] * (4*nstrata)
    by_history = []
    lag, simultaneous, auto = [0]*4, [0]*4, [0]*4
    for x, y, e in pairs:
        local = [0] * len(total)
        for t in range(length):
            a, b, previous = x[t], y[t+1], y[t]
            index = 2*a+b
            lag[index] += 1
            simultaneous[2*a+previous] += 1
            auto[2*previous+b] += 1
            local[4*(2*e[t]+previous)+index] += 1
        total = [v+w for v, w in zip(total, local)]
        by_history.append(local)

    def conditional(counts):
        return mutual(zip(*[iter(counts)]*4))

    omitted = [conditional(v-w for v, w in zip(total, local)) for local in by_history]
    return dict(mi=mutual([lag]), cmi=conditional(total), lag=phi(lag),
                simultaneous=phi(simultaneous), auto_y=phi(auto),
                cmi_drop_min=min(omitted), cmi_drop_max=max(omitted))


def block_p(differences):
    """Count all paired-history permutations, including ties, by convolution."""
    counts = Counter({0: 1})
    for d in differences:
        next_counts = Counter()
        for value, n in counts.items():
            next_counts[value+d] += n
            next_counts[value-d] += n
        counts = next_counts
    observed = abs(sum(differences))
    return sum(n for v, n in counts.items() if abs(v) >= observed) / 2**len(differences)


def iid_p(n, score):
    """Deliberately ignore within-history dependence for the comparison."""
    if not score:
        return 1.
    k = (n-abs(score))//2
    tail = mass = 1
    for j in range(k):
        mass = mass * (n-j) // (j+1)
        tail += mass
    return 2*tail / 2**n


def permutation(pairs, length):
    scores, active = [], 0
    for (x, y, _), (u, v, _) in zip(pairs[::2], pairs[1::2]):
        differences = [(x[t]-u[t])*(y[t+1]-v[t+1]) for t in range(length)]
        scores.append(sum(differences))
        active += sum(map(abs, differences))
    return dict(score=sum(scores), active=active, p=block_p(scores),
                p_iid=iid_p(active, sum(scores)))


def holm(rows):
    ordered = sorted(rows, key=lambda row: row['p'])
    adjusted = 0.
    for i, row in enumerate(ordered):
        adjusted = max(adjusted, (len(rows)-i)*row['p'])
        row['holm'] = min(1., adjusted)


def wilson(k, n):
    z = 1.959963984540054
    midpoint = (k + z*z/2)/(n+z*z)
    half = z*sqrt(k*(1-k/n) + z*z/4)/(n+z*z)
    return (0. if k == 0 else midpoint-half, 1. if k == n else midpoint+half)


def truth(case):
    if case == 'independent':
        return 0.
    if case in ERROR:
        p = ERROR[case]
        return 1 + fsum(q*log2(q) for q in (p, 1-p) if q)
    return None


def simulate():
    rows, summary = [], []
    for seed in range(1, 65):
        family = []
        for case in CASES:
            histories = sequences(seed, case)
            for length in LENGTHS:
                family.append(dict(seed=seed, case=case, length=length,
                                   **observe(histories, length), **permutation(histories, length)))
        holm(family)
        rows.extend(family)
    for case, length in product(CASES, LENGTHS):
        group = [r for r in rows if r['case'] == case and r['length'] == length]
        target = truth(case)
        mi, cmi = (mean(r[key] for r in group) for key in ('mi', 'cmi'))
        summary.append(dict(case=case, length=length, n=len(group), mi=mi, cmi=cmi,
                            truth=target, bias_mi=None if target is None else mi-target,
                            bias_cmi=None if target is None else cmi-target,
                            **rates([[r] for r in group])))
    null = [[r for r in rows if r['case'] in NULLS and r['seed'] == s] for s in range(1, 65)]
    summary.append(dict(case='any_null', length='all', n=len(null), **rates(null)))
    return rows, summary


def rates(groups):
    values = {}
    for test in ('p', 'p_iid', 'holm'):
        k = sum(any(r[test] <= ALPHA for r in group) for group in groups)
        values[test] = k/len(groups)
        values[test+'_low'], values[test+'_high'] = wilson(k, len(groups))
    return values
