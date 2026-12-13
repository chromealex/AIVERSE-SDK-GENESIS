"""Block C and offline demographic controls. Run via verify.sh."""
import csv
import hashlib
import math
from collections import Counter
from pathlib import Path
from random import Random
from statistics import mean, stdev

ROOT = Path(__file__).resolve().parents[2]
SEEDS = range(128)
MODES = ("isolated", "free", "limited", "contact", "refound", "local")


def check(ok, *detail):
    if not ok:
        raise AssertionError(detail)


def rows(path, digest):
    source = ROOT / path
    check(hashlib.sha256(source.read_bytes()).hexdigest() == digest, path)
    with source.open() as stream:
        yield from csv.DictReader(stream)


def references():
    sites = rows("docs/paired-sites.csv",
                 "fa14ce050ff1faafe59296baa4d4cd8e84bd4b699c4bad99445a90f918a8787b")
    pair = [r for r in sites if (r["schema"], r["seed"], r["mobility"]) == ("20", "42", "0")
            and r["source"] in ("62", "63")]
    check(len(pair) == 2 and len({r["mapSHA256"] for r in pair}) == 1, pair)
    wet = {int(r["source"]): int(r["wet"]) for r in pair}
    check(wet == {62: 238, 63: 153}, wet)
    # The cohort count and carbon belong to C2. Never create them from a tag.
    ledger = rows("research/cohort-reconciliation/local.csv",
                  "14be3e486cd7014f6471c2d53fc8402ad48512b9858fac19d951cf88f7bb9100")
    count, worst = 0, 0
    for r in ledger:
        n, tail = int(r["C2_N"]), float(r["incomplete_C"])
        error = abs(float(r["C2_live"]) - 4*n - tail)
        check(n >= 0 and 0 <= tail < 4 and error <= 1e-8, r["tick"], error)
        count += 1
        worst = max(worst, error)
    check(count > 0)
    return wet, dict(rows=count, max_abs_mmol=worst)


def spatial(seed, mode, wet, trace, reverse=False):
    a, b = sorted(wet)
    preferred = {r: int(wet[r] == max(wet.values())) for r in wet}
    # Each founder has an origin tag, plus a balanced passive marker (parity).
    state = {a: list(range(32, 64)), b: list(range(32))}
    master = Random(seed)
    stream = {r: Random(master.getrandbits(128)) for r in sorted(state)}
    moved = 0
    for t in range(1, 65):
        m = {"isolated": 0, "limited": .02, "free": .5, "local": .02,
             "contact": .5 if t > 32 else 0, "refound": 0}[mode]
        new = {}
        for here in sorted(state, reverse=reverse):
            other = b if here == a else a
            rng = stream[here]
            if mode == "refound" and here == b and t in (32, 33):
                new[b] = [] if t == 32 else rng.choices(state[a], k=4)
                moved += len(new[b])
                continue
            pool = state[here] + state[other]
            weights = [1-m]*len(state[here]) + [m]*len(state[other])
            if mode == "local":
                weights = [w * (1.25 if i//32 == preferred[here] else 1)
                           for i, w in zip(pool, weights)]
            picks = rng.choices(range(len(pool)), weights, k=32)
            moved += sum(j >= len(state[here]) for j in picks)
            new[here] = [pool[j] for j in picks]
        state = new
        trace.append((new[a], new[b]))
        if t in (32, 33, 64):
            x, y = state[a], state[b]
            p = mean(i//32 for i in x)
            q = mean(i//32 for i in y) if y else None
            gap = fst = tv = passive = match = None
            if y:
                gap = abs(p-q)
                u = (len(x)*p + len(y)*q)/(len(x)+len(y))
                if 0 < u < 1:
                    fst = (len(x)*(p-u)**2+len(y)*(q-u)**2)/((len(x)+len(y))*u*(1-u))
                cx, cy = Counter(x), Counter(y)
                tv = sum(abs(cx[i]/len(x)-cy[i]/len(y)) for i in range(64))/2
                passive = abs(mean(i%2 for i in x) - mean(i%2 for i in y))
                match = (p+1-q)/2
            yield dict(seed=seed, mode=mode, t=t, n62=len(x), n63=len(y), p62=p,
                       p63=q, gap=gap, fst=fst, founder_tv=tv, passive_gap=passive,
                       match=match, foreign_draws=moved, founders=len(set(x+y)),
                       tag_lost=int(len({i//32 for i in x+y}) == 1))


def drift(seed, n, substeps):
    rng = Random(seed)
    marker = [0, 1]*(n//2)
    for step in range(1, 16*substeps+1):
        if step % substeps == 0:
            marker = rng.choices(marker, k=n)
            p = sum(marker)/n
            yield dict(seed=seed, mode=f"drift{n}", t=step//substeps,
                       p=p, heterozygosity=2*p*(1-p))


def exact_drift(n):
    # Independent finite-state transition probabilities over *counts*.
    k = range(n+1)
    matrix = [[math.comb(n, j)*(i/n)**j*(1-i/n)**(n-j) for j in k] for i in k]
    check(all(abs(sum(row)-1) < 1e-12 for row in matrix), n)
    d = [int(i == n//2) for i in k]
    for t in range(1, 17):
        d = [sum(d[i]*matrix[i][j] for i in k) for j in k]
        if t in (1, 16):
            p = [i/n for i in k]
            for metric, values, truth in [
                ("p", p, .5),
                ("heterozygosity", [2*x*(1-x) for x in p], .5*(1-1/n)**t),
            ]:
                check(abs(sum(d[i]*values[i] for i in k)-truth) <= 1e-12, n, t)
                variance = sum(d[i]*(values[i]-truth)**2 for i in k)
                yield f"drift{n}", t, metric, truth, variance


def founders(seed):
    rng = Random(seed)
    ids = list(range(32))
    for t, n in enumerate((4, 32), start=1):
        ids = rng.choices(ids, k=n)
        yield dict(seed=seed, mode="bottleneck", t=t, size=n, founders=len(set(ids)),
                   rare_p=ids.count(0)/n, rare_lost=int(0 not in ids))


def public_good(seed, mixed):
    rng = Random(seed)
    x = [0, 1]*64 if mixed else [0]*64 + [1]*64
    for t in range(1, 17):
        p = sum(x)/128
        shares = [sum(x[i:i+8])/8 for i in range(0, 128, 8)]
        weights = [1 + .6*shares[i//8] - .2*z for i, z in enumerate(x)]
        w = sum(weights)/128
        within = -.2 * sum(q*(1-q) for q in shares)/(16*w)
        between = .4 * sum((q-p)**2 for q in shares)/(16*w)
        expected = sum(z*v for z, v in zip(x, weights))/(128*w)
        check(abs(p + within + between - expected) < 1e-12, seed, t)
        if t == 1:
            check(expected < p if mixed else expected > p, seed)
        x = rng.choices(x, weights, k=128)
        yield dict(seed=seed, mode="mixed" if mixed else "assorted", t=t, opening=p,
                   within=within, between=between, expected=expected, closing=sum(x)/128)
        if mixed:
            rng.shuffle(x)
        else:
            x.sort()


def branch(seed, n):
    rng = Random(seed)
    size = n
    for _ in range(16):
        size = sum(rng.random() < .5 for _ in range(2*size))
    return dict(seed=seed, mode=f"branch{n}", t=16, size=size, extinct=int(size == 0))


def expectations():
    for n in (8, 32):
        yield from exact_drift(n)
    q = 0
    for _ in range(16):
        q = ((1+q)/2)**2
    for n in (1, 8):
        p = q**n
        yield f"branch{n}", 16, "extinct", p, p*(1-p)


def summarize(tables):
    tests = {(m, t, k): (truth, var) for m, t, k, truth, var in expectations()}
    groups = {}
    for table in tables:
        for record in table:
            for field, value in record.items():
                if field in ("seed", "mode", "t"):
                    continue
                key = record["mode"], record["t"], field
                groups.setdefault(key, []).append(value)
    for key, series in groups.items():
        check(len(series) == len(SEEDS), key)
        valid = [x for x in series if x is not None]
        n = len(valid)
        estimate = mean(valid) if n else None
        truth = analytic_se = None
        if key in tests:
            truth, variance = tests.pop(key)
            analytic_se = math.sqrt(variance/n)
            check(n == len(SEEDS) and abs(estimate-truth) <= 5*analytic_se, key, estimate, truth)
        yield dict(mode=key[0], t=key[1], metric=key[2], n=n, mean=estimate,
                   se=stdev(valid)/math.sqrt(n) if n > 1 else None,
                   min=min(valid, default=None), max=max(valid, default=None),
                   analytic=truth, analytic_se=analytic_se)
    check(not tests, tests)


def write(out, name, table):
    with (out / f"C_{name}.csv").open("w", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=table[0], lineterminator="\n")
        writer.writeheader()
        writer.writerows(table)


def run(out: Path):
    wet, audit = references()
    tables = {name: [] for name in ("space", "drift", "founders", "price", "branch")}
    for seed in SEEDS:
        for mode in MODES:
            forward, backward = [], []
            sample = list(spatial(seed, mode, wet, forward))
            replay = list(spatial(seed, mode, wet, backward, reverse=True))
            check(forward == backward and sample == replay, seed, mode)
            if mode == "isolated":
                check(all(s["gap"] == s["fst"] == 1 and not s["foreign_draws"] for s in sample))
            if mode == "refound":
                check([s["n63"] for s in sample] == [0, 4, 32] and sample[-1]["tag_lost"])
            tables["space"].extend(sample)
        for n in (8, 32):
            history = list(drift(seed, n, 1))
            check(history == list(drift(seed, n, 4)), seed, n)
            tables["drift"].extend(r for r in history if r["t"] in (1, 16))
        tables["founders"].extend(founders(seed))
        for mixed in (False, True):
            tables["price"].extend(r for r in public_good(seed, mixed) if r["t"] in (1, 16))
        tables["branch"].extend(branch(seed, n) for n in (1, 8))
    summary = list(summarize(tables.values()))
    for name, table in tables.items():
        write(out, name, table)
    write(out, "summary", summary)
    write(out, "ledger", [audit])
