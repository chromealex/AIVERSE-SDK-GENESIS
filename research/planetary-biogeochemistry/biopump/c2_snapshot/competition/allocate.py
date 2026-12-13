"""Simultaneous fractions of immutable bundles. Caller owns the only debit."""
from math import fsum, isfinite


def _check(row):
    if not isinstance(row, dict):
        raise ValueError("Expected quantities by resource")
    for key, value in row.items():
        if not isinstance(key, str) or not key or type(value) not in (int, float):
            raise ValueError("A named resource needs a known quantity")
        if not isfinite(value) or value < 0:
            raise ValueError("Expected finite nonnegative quantities")


def allocate(stock: dict[str, float], requests: dict[str, dict[str, float]],
             policy: str = "fair") -> dict[str, float]:
    """Max-min fair satisfaction or a single proportional pass, with no side effects.

    Each grant multiplies every component of that group's request once. Positive
    demands require an explicit supply, including zero when known unavailable.
    A group requesting nothing is fully satisfied. Missing demand means zero.
    """
    if policy not in ("fair", "proportional"):
        raise ValueError("Unknown allocation policy")
    _check(stock)
    if not isinstance(requests, dict) or not all(isinstance(g, str) and g for g in requests):
        raise ValueError("Expected requests by named group")
    groups = sorted(requests)
    consumers = {}
    for g in groups:
        _check(requests[g])
        for r, amount in requests[g].items():
            if amount:
                if r not in stock:
                    raise ValueError(f"Unknown supply: {r}")
                consumers.setdefault(r, []).append((g, amount))
    resources = sorted(consumers)
    grants = dict.fromkeys(groups, 1.0)
    if policy == "proportional" or len(groups) == 1:
        for r in resources:
            share = stock[r] / fsum(d for _, d in consumers[r])
            if share < 1:
                for g, _ in consumers[r]:
                    grants[g] = min(grants[g], share)
        return grants

    # Active groups share one absolute satisfaction level. Freeze every
    # consumer of a binding resource, then redistribute only uncommitted stock.
    active = set(groups)
    while active:
        level = 1.0
        binding = set()
        for r in resources:
            row = consumers[r]
            slope = fsum(d for g, d in row if g in active)
            if not slope:
                continue
            fixed = fsum(d*grants[g] for g, d in row if g not in active)
            cap = max(0.0, stock[r] - fixed) / slope
            if cap < level:
                level = cap
                binding.clear()
            if cap == level and level < 1:
                binding.update(g for g, _ in row if g in active)
        if not binding:
            break
        for g in binding:
            grants[g] = level
        active.difference_update(binding)
    return grants
