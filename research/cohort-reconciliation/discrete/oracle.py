"""One isolated Ecology update. No imports from GENESIS, engine or archived ledgers."""

from fractions import Fraction


LIMIT = 10**9
INPUTS = ("n", "k", "growth", "mortality", "carry_in")
OUTPUTS = ("births", "deaths", "closing", "carry_out")
SCHEMA = ("id", *INPUTS, *OUTPUTS)


def step(n, k, growth, mortality, carry_in=0):
    """Integer counts, per-period milli rates, signed carry. Returns a plain dict."""
    for name, value, lo, hi in (("n", n, 0, LIMIT), ("k", k, 0, LIMIT),
                                ("growth", growth, 0, 100000),
                                ("mortality", mortality, 0, 100000),
                                ("carry_in", carry_in, -999, 999)):
        if type(value) is not int or not lo <= value <= hi:
            raise ValueError(f"{name} must be an integer in [{lo},{hi}]")

    # Exact rationals. int() truncates toward zero even for above-capacity losses.
    ratio = max(-1000, min(1000, int(Fraction(1000*(k-n), k)))) if k else -1000
    logistic = int(Fraction(n*growth*ratio, 1000))
    births = max(logistic, 0)
    deaths = n*mortality + max(-logistic, 0)
    total = carry_in + births - deaths
    # Euclidean division here intentionally differs from truncating the products.
    whole, carry_out = divmod(total, 1000)
    raw = n + whole
    closing = min(LIMIT, max(0, raw))
    return dict(ratio_milli=ratio, logistic=logistic, births=births, deaths=deaths,
                total_milli=total, whole=whole, closing=closing, carry_out=carry_out,
                clamp_delta=closing-raw, extinct=int(n > 0 and closing == 0))
