"""Protocol arithmetic only. No file readers, geological records or model dependencies."""
from fractions import Fraction


def age(k):
    if type(k) is not int or not 0 <= k <= 512:
        raise ValueError("outside history")
    return Fraction(4540 * (512 - k), 512)


def transition(k):
    if k == 0:
        raise ValueError("left censored")
    return age(k), age(k - 1)


def signed_gap(model, observation):
    m, M = model
    y, o = observation
    if not (0 <= m <= M <= 4540 and 0 <= y <= o <= 4540):
        raise ValueError("invalid or untrimmed interval")
    return max(0, m - o) - max(0, y - M)


def first_required(series, persistence, observed):
    """Boolean samples from tick 0, required event, age window already clipped."""
    signed_gap((0, 4540), observed)
    if type(persistence) is not int or not 1 <= persistence <= 513:
        raise ValueError("invalid run length")
    if len(series) != 513 or any(type(x) is not bool for x in series):
        return "unavailable", None
    run = 0
    for k, active in enumerate(series):
        run = run + 1 if active else 0
        if run == persistence:
            start = k + 1 - persistence
            if start == 0:
                return "left", None
            gap = signed_gap(transition(start), observed)
            return ("T" if gap else "H"), gap
    if run and signed_gap(transition(513 - run), observed) == 0:
        return "right", None
    return "P", None


def agreement(hits, timing, missing):
    if any(type(n) is not int or n < 0 for n in (hits, timing, missing)):
        raise ValueError("invalid event counts")
    n = hits + timing + missing
    return Fraction(hits, n) if n else None
