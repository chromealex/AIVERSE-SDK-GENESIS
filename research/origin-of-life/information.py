"""Finite information controls. Exact probabilities, floating-point logarithms."""

import csv
from collections import Counter
from fractions import Fraction
from math import fsum, log2
import sys


HALF = Fraction(1, 2)
FLIPS = (0, Fraction(1, 10), HALF, 1)


def marginal(joint, *axes):
    result = Counter()
    for state, weight in joint.items():
        result[tuple(state[i] for i in axes)] += weight
    return result


def entropy(distribution):
    return fsum(-p * log2(p) for p in distribution.values() if p)


def information(joint, conditional=False):
    """I(X; Y | E) or I(X; Y), in bits. Each key is (x, y, e)."""
    context = (2,) if conditional else ()
    px = marginal(joint, 0, *context)
    py = marginal(joint, 1, *context)
    pe = marginal(joint, *context)
    pxy = marginal(joint, 0, 1, *context)
    terms = []
    for key, p in pxy.items():
        if p:
            x, y = key[:2]
            e = key[2:]
            ratio = p * pe[e] / (px[(x,) + e] * py[(y,) + e])
            terms.append(p * log2(ratio))
    return fsum(terms)


def channel(p, steps):
    """Compose independent inversions, retaining the initial label X."""
    joint = Counter({(0, 0, 0): HALF, (1, 1, 0): HALF})
    for _ in range(steps):
        next_joint = Counter()
        for (x, y, e), weight in joint.items():
            next_joint[x, y, e] += weight * (1 - p)
            next_joint[x, 1 - y, e] += weight * p
        joint = next_joint
    return joint


def observations(p, steps):
    """Y is a count of noisy readings of one unchanged X."""
    joint = Counter({(0, 0, 0): HALF, (1, 0, 0): HALF})
    for _ in range(steps):
        next_joint = Counter()
        for (x, k, e), weight in joint.items():
            next_joint[x, k + x, e] += weight * (1 - p)
            next_joint[x, k + 1 - x, e] += weight * p
        joint = next_joint
    return joint


def closed(mapping):
    """Uniform ensemble of complete digital states and their images."""
    return {(x, y, 0): Fraction(1, len(mapping)) for x, y in enumerate(mapping)}


def retained(copy):
    """Labels after retention, followed by assigned copy or independent draw."""
    q = (Fraction(1, 4), Fraction(3, 4))
    total = sum(HALF * v for v in q)
    return {(x, y, 0): HALF * q[x] * (int(x == y) if copy else HALF) / total
            for x in range(2) for y in range(2)}


def describe(case, joint, steps=1, flip=None, labels=True):
    if sum(joint.values()) != 1 or min(joint.values()) < 0:
        raise ValueError("invalid probability measure")
    px, py = marginal(joint, 0), marginal(joint, 1)
    return dict(case=case, steps=steps, flip=flip,
                p_x1=px[1,] if labels else None,
                p_y1=py[1,] if labels else None,
                match=sum(w for (x, y, e), w in joint.items() if x == y) if labels else None,
                h_x=entropy(px), h_y=entropy(py), i_xy=information(joint),
                i_xy_given_e=information(joint, True))


def rows():
    for p in FLIPS:
        for t in range(1, 9):
            yield describe("channel", channel(p, t), t, p)
    yield describe("independent", {(x, y, 0): HALF**2 for x in range(2) for y in range(2)})
    yield describe("common_driver", {(e, e, e): HALF for e in range(2)})
    yield describe("closed_permutation", closed([1, 2, 3, 0]), labels=False)
    yield describe("closed_erasure", closed([0, 0, 1, 1]), labels=False)
    for t in range(1, 9):
        p = Fraction(1, 10)
        yield describe("readout", observations(p, t), t, p, labels=False)
    yield describe("retained_copy", retained(True))
    yield describe("retained_independent", retained(False))


def write(stream):
    data = list(rows())
    writer = csv.DictWriter(stream, fieldnames=list(data[0]), lineterminator="\n")
    writer.writeheader()
    for row in data:
        writer.writerow({k: format(float(v), ".16g") if isinstance(v, (Fraction, float)) else v
                         for k, v in row.items()})


if __name__ == "__main__":
    write(sys.stdout)
