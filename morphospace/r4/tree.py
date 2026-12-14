"""Sparse dyadic cells for the offline R4 field. No simulation state."""
# GPU-TWIN: exempt — offline asset construction only.
from math import isfinite


def _integer(x, low, high):
    if type(x) is not int or not low <= x <= high:
        raise ValueError("invalid lattice integer")
    return x


def _parent(c):
    x, y, z, h = c
    return x & ~h, y & ~h, z & ~h, 2*h


def _children(c):
    x, y, z, h = c
    s = h//2
    for bit in range(8):
        yield (x+s*(bit & 1), y+s*((bit >> 1) & 1), z+s*(bit >> 2), s)


class Index:
    """Read-only active leaves, plus only the occupied ancestor paths."""

    def __init__(self, leaves, depth):
        self._size = n = 1 << _integer(depth, 0, 52)
        self._leaves = set()
        self._branches = set()
        for cell in leaves:
            if type(cell) is not tuple or len(cell) != 4:
                raise ValueError("invalid cell")
            h = _integer(cell[3], 1, n)
            if h & (h-1) or any(_integer(x, 0, n-h) % h for x in cell[:3]):
                raise ValueError("unaligned cell")
            if cell in self._leaves or cell in self._branches:
                raise ValueError("overlapping leaves")
            self._leaves.add(cell)
            while cell[3] < n:
                cell = _parent(cell)
                if cell in self._leaves:
                    raise ValueError("overlapping leaves")
                if cell in self._branches:
                    break
                self._branches.add(cell)

    def locate(self, i, j, k):
        if any(type(x) is not int for x in (i,j,k)):
            raise ValueError("invalid lattice point")
        n = self._size
        if not (0 <= i < n and 0 <= j < n and 0 <= k < n):
            return None
        cell = (0,0,0,n)
        while cell in self._branches:
            n //= 2
            cell = (i & -n, j & -n, k & -n, n)
        return cell if cell in self._leaves else None

    def neighbors(self, cell, axis, side):
        _integer(axis, 0, 2)
        if type(side) is not int or side not in (-1,1):
            raise ValueError("invalid side")
        if type(cell) is not tuple or any(type(x) is not int for x in cell) or cell not in self._leaves:
            raise ValueError("unknown leaf")
        h = cell[3]
        target = list(cell)
        target[axis] += side*h
        if not 0 <= target[axis] < self._size:
            return ()
        other = tuple(target)
        if other not in self._branches:
            while other not in self._leaves:
                if other[3] == self._size or other in self._branches:
                    return ()
                other = _parent(other)
            return (other,)

        result = []
        def visit(c):
            if c in self._leaves:
                result.append(c)
            elif c in self._branches:
                for bit, child in enumerate(_children(c)):
                    if (bit >> axis) & 1 == (side < 0):
                        visit(child)
        visit(other)
        return tuple(result)


def _build(config, value, decide, balance, stats):
    depth = _integer(config["depth"], 0, 18)
    max_nodes = _integer(config["max_nodes"], 1, 1000000)
    max_leaves = _integer(config["max_leaves"], 1, 250000)
    origin, step = config["origin"], config["step"]
    if (len(origin) != 3 or any(type(x) not in (int,float) or not isfinite(x)
                               for x in (*origin,step)) or step <= 0):
        raise ValueError("invalid world cube")
    span = step*(1 << depth)
    if any(not isfinite(x+span) or x+step == x or x+span-step == x+span for x in origin):
        raise ValueError("unrepresentable lattice")
    nodes = live = 0

    def descend(cell, out):
        nonlocal nodes, live
        if stats is not None:
            stats.update(cell=cell, stage="nodes")
        if nodes >= max_nodes:
            raise ValueError("R4 max_nodes exceeded")
        nodes += 1
        if stats is not None:
            stats.update(nodes=nodes, stage="sample")
        x,y,z,h = cell
        values = tuple(value(x+h*(b & 1), y+h*((b >> 1) & 1), z+h*(b >> 2))
                       for b in range(8))
        if not all(isfinite(d) for d in values):
            raise ValueError("nonfinite distance")
        center = tuple(o+step*(i+h/2) for o,i in zip(origin,cell[:3]))
        if stats is not None:
            stats["stage"] = "decide"
        action = decide(center,step*h,values)
        if action == "skip":
            return
        if action == "leaf":
            if stats is not None:
                stats["stage"] = "leaves"
            if live >= max_leaves:
                raise ValueError("R4 max_leaves exceeded")
            live += 1
            if stats is not None:
                stats["leaves"] = live
            out.append(cell)
        elif action == "split":
            if stats is not None:
                stats["stage"] = "depth"
            if h == 1:
                raise ValueError("R4 depth exhausted")
            for child in _children(cell):
                descend(child,out)
        else:
            raise ValueError("invalid refinement decision")

    leaves = []
    descend((0,0,0,1 << depth),leaves)
    while balance:
        index = Index(leaves,depth)
        marks = set()
        for c in leaves:
            if c[3] < 4:
                continue
            if any(2*t[3] < c[3] for axis in range(3) for side in (-1,1)
                   for t in index.neighbors(c,axis,side)):
                marks.add(c)
        if not marks:
            break
        updated = []
        live -= len(marks)
        if stats is not None:
            stats["leaves"] = live
            stats["balance_splits"] += len(marks)
        for cell in leaves:
            if cell in marks:
                for child in _children(cell):
                    descend(child,updated)
            else:
                updated.append(cell)
        leaves = updated
    return leaves


def _run(config, value, decide, balance, stats):
    if stats is None:
        return _build(config, value, decide, balance, None)
    if type(stats) is not dict or stats:
        raise ValueError("expected empty diagnostics")
    stats.update(stage="config", cell=None, nodes=0, leaves=0,
                 balance_splits=0, reason=None)
    try:
        leaves = _build(config, value, decide, balance, stats)
    except Exception as exc:
        stats["reason"] = str(exc)
        raise
    stats.update(stage="done", cell=None)
    return leaves


def build(config, value, decide, *, stats=None):
    return _run(config, value, decide, False, stats)


def build_balanced(config, value, decide, *, stats=None):
    return _run(config, value, decide, True, stats)


def balance_report(leaves, depth):
    """Count active face contacts once. Never refine or sample the field."""
    cells = tuple(leaves)
    index = Index(cells, depth)
    pairs = violations = max_ratio = 0
    first = None
    for cell in sorted(cells):
        for axis in range(3):
            for other in index.neighbors(cell, axis, 1):
                pairs += 1
                a, b = cell[3], other[3]
                ratio = max(a,b) // min(a,b)
                max_ratio = max(max_ratio, ratio)
                if ratio > 2:
                    violations += 1
                    if first is None:
                        first = (cell, other)
    return dict(pairs=pairs, max_ratio=max_ratio, violations=violations, first=first)
