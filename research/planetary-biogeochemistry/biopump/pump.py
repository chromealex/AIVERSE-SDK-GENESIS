"""Instantaneous conditional export for block B. No water motion, growth or O2 debit."""
from math import expm1, fsum, isfinite
from .c2_snapshot.competition.allocate import allocate

YEAR_S = 31557600
LIGHT_M = 50.
TRACERS = ("P", "Si")


def _amount(x, positive=False):
    if (type(x) not in (int, float) or not isfinite(x) or
            x < 0 or (positive and not x)):
        raise ValueError("Invalid export input")
    return x


def export(layers, dt_s, rate, length_m, remin, burial):
    """Apply a supplied annual hazard to a vertical column of mol inventories.

    Returns the only directed entries committed, as (i, source, j, target, mol).
    The external experiment explicitly supplies two independent carrier streams.
    The local .particle label holds existing material plus the export increment.
    This operator routes only the increment, including any terminal residue.
    """
    if not layers or len({id(x) for x in layers}) != len(layers):
        raise ValueError("Require distinct layers")
    _amount(dt_s)
    _amount(rate)
    lengths = length_m if isinstance(length_m, (tuple, list)) else (length_m, length_m)
    if len(lengths) != 2 or type(remin) is not bool or type(burial) is not bool:
        raise ValueError("Specify P and Si lengths, remineralization and burial")
    for value in lengths:
        _amount(value, True)
    for layer in layers:
        _amount(layer["kg"])
        _amount(layer["dz"], True)
        for key in TRACERS:
            for suffix in ("", ".particle", ".deposit"):
                _amount(layer[key+suffix])
    if not dt_s or not rate or not layers[0]["kg"]:
        return []
    if any(not l["kg"] for l in layers):
        raise ValueError("Cannot route export through dry layers")

    # A prescribed top parcel funds two independent tracer requests.
    # No C, oxygen or cellular quota is estimated from these fluxes.
    dz = layers[0]["dz"]
    f = min(1., LIGHT_M/dz) * -expm1(-rate * dt_s / YEAR_S)
    stock = {k: layers[0][k] for k in TRACERS}
    requests = {k: {k: stock[k]*f} for k in TRACERS}
    grants = allocate(stock, requests)
    staged = [l.copy() for l in layers]
    entries = []

    def move(i, source, j, target, amount):
        if not amount or (i == j and source == target):
            return
        if _amount(amount) > staged[i][source]:
            raise ArithmeticError(("export overdraft", i, source, amount))
        staged[i][source] -= amount
        staged[j][target] = _amount(staged[j][target] + amount)
        entries.append((i, source, j, target, amount))

    for k, length in zip(TRACERS, lengths):
        particle = k+".particle"
        amount = requests[k][k] * grants[k]
        move(0, k, 0, particle, amount)
        z = 0.
        for j, layer in enumerate(layers):
            distance = max(0., z + layer["dz"] - max(z, LIGHT_M))
            z += layer["dz"]
            if remin and distance:
                returned = amount * -expm1(-distance / length)
                move(0, particle, j, k, min(returned, staged[0][particle]))
                amount -= returned
        end = k+".deposit" if burial else (k if remin else particle)
        move(0, particle, len(layers)-1, end, min(amount, staged[0][particle]))

        def total(column):
            return fsum(l[k+s] for l in column for s in ("", ".particle", ".deposit"))
        if abs(total(layers) - total(staged)) > 1e-12 * max(1., total(layers)):
            raise ArithmeticError(("unbalanced export", k))
    for before, after in zip(layers, staged):
        before.update(after)
    return entries
