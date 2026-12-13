"""Exact nested Price identity on a finite constructed hierarchy."""
import csv
from collections import defaultdict
from fractions import Fraction
from itertools import product
from pathlib import Path
from statistics import mean

LEVELS = ('community', 'population', 'group', 'system', 'component')


def check_case(case, coefficients):
    parents = []
    offspring = []
    for path in product((-1, 1), repeat=len(LEVELS)):
        z = Fraction(5 + sum(path), 10)
        w = 6 + sum(a*s for a, s in zip(coefficients, path))
        parents.append((path, z, w))
        offspring.extend([z]*w)

    before = mean(z for _, z, _ in parents)
    after = mean(offspring)
    output = Fraction(len(offspring), len(parents))
    if before != Fraction(1, 2) or output != 6:
        raise AssertionError((case, before, output))

    # Difference successive covariances of conditional means. Weight each
    # prefix by its share of parents, regardless of descendant counts.
    previous = Fraction(0)
    for depth, level in enumerate(LEVELS, start=1):
        prefixes = defaultdict(list)
        for path, z, w in parents:
            prefixes[path[:depth]].append((z, w))
        covariance = Fraction(0)
        for members in prefixes.values():
            z, w = zip(*members)
            share = Fraction(len(members), len(parents))
            covariance += share * (mean(z)-before) * (Fraction(sum(w), len(w))-output)
        cumulative = covariance/output
        increment = cumulative-previous
        exact = Fraction(coefficients[depth-1], 60)
        if increment != exact:
            raise AssertionError((case, level, increment, exact))
        yield dict(case=case, level=level, units=len(prefixes),
                   contribution=increment, analytic=exact, cumulative=cumulative,
                   before=before, after=after, observed_change=after-before)
        previous = cumulative
    if previous != after-before:
        raise AssertionError((case, previous, after-before))


def run(out: Path):
    rows = []
    for case, sign in [('conflict', 1), ('neutral', 0), ('reversed', -1)]:
        rows.extend(check_case(case, [sign, -sign, sign, -sign, sign]))
    with (out / 'levels.csv').open('w', newline='', encoding='utf-8') as stream:
        writer = csv.DictWriter(stream, fieldnames=rows[0], lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
