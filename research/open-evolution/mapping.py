"""Bounded synthetic transducers. No history, budget or selection state here."""

from collections import Counter
import csv
from functools import lru_cache
import json
from math import log2
from pathlib import Path
from random import Random


INPUTS = (0xAA, 0xCC, 0xF0)
REPS = ("dag", "tape")


def validate(rep, g, limit):
    if (rep not in REPS or type(limit) is not int or type(g) is not tuple
            or not 1 <= len(g) <= limit):
        return False
    for i, row in enumerate(g):
        if type(row) is not tuple or len(row) != (3 if rep == "dag" else 4):
            return False
        if any(type(x) is not int for x in row) or not 0 <= row[0] < 5:
            return False
        if any(not 0 <= x < (3 + i if rep == "dag" else 4) for x in row[1:]):
            return False
    return True


def start(rep, variant=0):
    if rep not in REPS or variant not in (0, 1, 2):
        raise ValueError("unknown representation or founder")
    i = int(variant == 1)
    if rep == "dag":
        prefix = ((1, 0, 1), (3, 3, 2)) if variant == 2 else ()
        return prefix + ((0, i, 0),)
    prefix = ((1, 0, 1, 3), (3, 3, 2, 3)) if variant == 2 else ()
    return prefix + ((0, i, 0, 0),)


def _execute(rep, g, forced=-1, value=0):
    # Evaluate all eight environments in parallel. In interventions only the
    # value changes. The address, dependencies and write schedule stay fixed.
    dag = rep == "dag"
    signals = list(INPUTS) if dag else [*INPUTS, 0]
    for i, row in enumerate(g):
        op, a, b = row[:3]
        x, y = signals[a], signals[b]
        if i == forced:
            z = value
        elif op == 0:
            z = x
        elif op == 1:
            z = x & y
        elif op == 2:
            z = x | y
        elif op == 3:
            z = x ^ y
        else:
            z = 255 ^ (x & y)
        if dag:
            signals.append(z)
        else:
            signals[row[3]] = z
    return signals[-1 if dag else 0]


@lru_cache(maxsize=32768)
def signature(rep, g):
    if not validate(rep, g, len(g)):
        raise ValueError("invalid code")
    return _execute(rep, g)


def scalar(rep, g, e):
    """Independent single-environment interpreter for validated programs."""
    if e not in range(8):
        raise ValueError("expected a three-bit environment")
    cells = [bool(e & 1), bool(e & 2), bool(e & 4), False]
    for i, row in enumerate(g):
        op, left, right = row[:3]
        a, b = cells[left], cells[right]
        result = (a, a and b, a or b, a != b, not (a and b))[op]
        dst = row[3] if rep == "tape" else 3 + i
        if dst == len(cells):
            cells.append(result)
        else:
            cells[dst] = result
    return int(cells[0] if rep == "tape" else cells[-1])


def _repair(rep, rows):
    if rep == "tape":
        return tuple(rows)
    return tuple((op, a % (3 + i), b % (3 + i)) for i, (op, a, b) in enumerate(rows))


def combine(rep, g, donor, limit):
    """Ordered crossover. Raw addresses refer to positions in the new code."""
    if not validate(rep, g, limit) or not validate(rep, donor, limit):
        raise ValueError("invalid crossover source")
    cut = min((len(g) + 1) // 2, limit - 1)
    take = min((len(donor) + 1) // 2, limit - cut)
    return _repair(rep, g[:cut] + donor[-take:])


def _width(rep, i):
    return i + 3 if rep == "dag" else 4


def random_program(rep, rng, limit):
    """Independent sampling under the registered length and address prior."""
    if rep not in REPS or limit < 1:
        raise ValueError("invalid random program request")
    fields = 2 if rep == "dag" else 3
    return tuple((rng.randrange(5),) +
                 tuple(rng.randrange(_width(rep, i)) for _ in range(fields))
                 for i in range(rng.randrange(1, limit + 1)))


def _replace(g, i, field, value):
    row = g[i]
    return g[:i] + (row[:field] + (value,) + row[field + 1:],) + g[i + 1:]


def vary(rep, g, rng, limit, mode="uniform"):
    """A proposal uses no environment, output value, score or novelty data."""
    if mode not in ("uniform", "point") or not validate(rep, g, limit):
        raise ValueError("invalid variation request")
    n = len(g)
    kind = rng.randrange(2 if mode == "point" else 5)
    if kind < 2:
        i = rng.randrange(n)
        field = 0 if kind == 0 else rng.randrange(1, len(g[i]))
        width = 5 if field == 0 else _width(rep, i)
        value = (g[i][field] + rng.randrange(1, width)) % width
        return _replace(g, i, field, value), ("op", "rewire")[kind]
    if kind == 2:
        if n == limit:
            return g, "insert-blocked"
        i = rng.randrange(n + 1)
        fields = 2 if rep == "dag" else 3
        row = (rng.randrange(5),) + tuple(rng.randrange(_width(rep, i)) for _ in range(fields))
        return _repair(rep, g[:i] + (row,) + g[i:]), "insert"
    if n < 2:
        return g, ("delete-blocked" if kind == 3 else "swap-blocked")
    if kind == 3:
        i = rng.randrange(n)
        return _repair(rep, g[:i] + g[i+1:]), "delete"
    i, j = rng.sample(range(n), 2)
    rows = list(g)
    rows[i], rows[j] = rows[j], rows[i]
    return _repair(rep, rows), "swap"


def _graph(rep, g):
    # Negative identifiers denote input signals and the zero initial register.
    last = [-1, -2, -3, -4]
    deps = []
    for i, row in enumerate(g):
        n = 1 if row[0] == 0 else 2
        if rep == "dag":
            deps.append({x - 3 for x in row[1:1+n]})
        else:
            deps.append({last[x] for x in row[1:1+n]})
            last[row[3]] = i
    active = {len(g)-1 if rep == "dag" else last[0]}
    for i in reversed(range(len(g))):
        if i in active:
            active.update(deps[i])
    return deps, active


def _modules(deps):
    # Weak components, then Newman-Girvan Q for that partition. Input vertices
    # are external. Isolated instructions are counted but carry zero degree.
    group = list(range(len(deps)))
    edges = [(i, j) for i, parents in enumerate(deps) for j in parents if j >= 0]
    for i, j in edges:
        a, b = group[i], group[j]
        if a != b:
            group = [a if x == b else x for x in group]
    counts = Counter(group[i] for i, _ in edges)
    q = 1 - sum((k / len(edges))**2 for k in counts.values()) if edges else 0
    return len(set(group)), q


def _rank(vectors):
    basis = {}
    for value in vectors:
        while value:
            bit = value.bit_length()
            if bit not in basis:
                basis[bit] = value
                break
            value ^= basis[bit]
    return len(basis)


def _point_retention(rep, g, mask):
    """Exact probability of unchanged output conditional on mode='point'."""
    total = 0.0
    for i, row in enumerate(g):
        for j, old in enumerate(row):
            width = 5 if j == 0 else _width(rep, i)
            hits = sum(_execute(rep, _replace(g, i, j, x)) == mask
                       for x in range(width) if x != old)
            total += hits / ((width - 1) * (1 if j == 0 else len(row)-1))
    return total / (2 * len(g))


def _lz78(symbols, width):
    # Fixed-width literal and adaptive-width backreference. Mark the terminal
    # prefix without a literal, if any, using a presence bit on every phrase.
    table = {()}
    prefix = ()
    bits = 0
    for x in symbols:
        prefix += (x,)
        if prefix not in table:
            bits += (len(table) - 1).bit_length() + 1 + width
            table.add(prefix)
            prefix = ()
    if prefix:
        bits += (len(table) - 1).bit_length() + 1
    return bits


def metrics(rep, g):
    mask = signature(rep, g)
    deps, active = _graph(rep, g)
    modules, q = _modules(deps)
    symbols = [x for row in g for x in row]
    width = max(3, max(symbols).bit_length())
    counts = Counter(symbols)
    entropy = -sum((v / len(symbols)) * log2(v / len(symbols)) for v in counts.values())
    effects = []
    essential = 0
    for i in range(len(g)):
        pair = [mask ^ _execute(rep, g, i, value) for value in (0, 255)]
        essential += any(pair)
        effects.extend(pair)
    sensitive = sum(any((mask >> e ^ mask >> (e ^ b)) & 1 for e in range(8))
                    for b in (1, 2, 4))
    return dict(size=len(g), bits=width*len(symbols), entropy=round(entropy, 10),
                compressed=_lz78(symbols, width), edges=sum(map(len, deps)),
                active=sum(i >= 0 for i in active), sensitive=sensitive,
                modules=modules, modularity=round(q, 10), essential=essential,
                rank=_rank(effects), robustness=round(_point_retention(rep, g, mask), 10),
                diversity=len(set(g)))


def _operator_checks():
    # Separate diagnostic stream. No study population or model fitting.
    rng = Random(100)
    for rep in REPS:
        for cap in (1, 2, 3, 4, 12):
            for trial in range(500):
                g = random_program(rep, rng, cap)
                donor = random_program(rep, rng, cap)
                crossed = combine(rep, g, donor, cap)
                mutant, _ = vary(rep, g, rng, cap)
                point, kind = vary(rep, g, rng, cap, "point")
                assert len(point) == len(g) and point != g and kind in ("op", "rewire")
                for child in (g, crossed, mutant, point):
                    assert validate(rep, child, cap)
                    assert signature(rep, child) == sum(
                        scalar(rep, child, e) << e for e in range(8))
                if trial % 10 == 0:
                    m = metrics(rep, g)
                    assert 0 <= m["robustness"] <= 1 and 0 <= m["modularity"] <= 1
                    assert 0 <= m["essential"] <= m["active"] <= len(g)
                    assert 0 <= m["rank"] <= 8


def controls(out: Path):
    _operator_checks()
    records = []
    for rep in REPS:
        def code(*rows):
            return tuple(row[:3] if rep == "dag" else row for row in rows)

        base, other, padded = (start(rep, i) for i in range(3))
        part = (1, 0, 1, 3)
        terminal = (3, 3, 2, 0)
        latent = code(part, (0, 0, 0, 0))
        donor = code((0, 1, 1, 3), terminal)
        composite = combine(rep, latent, donor, 3)
        direct = code((1, 0, 1, 0))
        assert composite == code(part, terminal)
        assert not validate(rep, (), 3) and not validate(rep, padded, 2)
        assert not validate(rep, code((0, 4, 0, 0)), 1)
        assert not validate(rep, code((5, 1, 0, 0)), 1)
        assert not validate(rep, code((0, True, 0, 0)), 1)
        assert signature(rep, donor) == 0x3C
        # Tests name the comparisons explicitly. The sequence is not a pedigree.
        for change, before, after, expected, delta in (
            ("gain", base, composite, 0x78, (1, 1, 2)),
            ("loss", composite, base, 0xAA, (-1, -1, -2)),
            ("copy", base, base, 0xAA, (0, 0, 0)),
            ("padding", base, padded, 0xAA, (2, 0, 0)),
            ("new_same_size", base, direct, 0x88, (0, 0, 1)),
            ("alternate", base, other, 0xCC, (0, 0, 0)),
            ("recruit", latent, composite, 0x78, (0, 1, 2)),
            ("transfer", donor, composite, 0x78, (0, 0, 1)),
        ):
            old, new = metrics(rep, before), metrics(rep, after)
            assert tuple(new[k]-old[k] for k in ("size", "active", "sensitive")) == delta
            assert signature(rep, after) == expected
            for g in (before, after):
                restored = tuple(map(tuple, json.loads(json.dumps(g))))
                assert validate(rep, restored, 3) and restored == g
                assert signature(rep, g) == sum(scalar(rep, g, e) << e for e in range(8))
            records.append(dict(rep=rep, change=change, before=json.dumps(before),
                                after=json.dumps(after), previous=signature(rep, before),
                                mask=expected, **new))
    with (out / "mapping.csv").open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=records[0], lineterminator="\n")
        writer.writeheader()
        writer.writerows(records)
