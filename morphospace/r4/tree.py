"""Sparse dyadic cells for the offline R4 field. No simulation state."""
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


def _build(config, value, decide, balance):
    depth = _integer(config["depth"], 0, 52)
    max_nodes = _integer(config["max_nodes"], 1, 2**63-1)
    max_leaves = _integer(config["max_leaves"], 1, 2**63-1)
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
        if nodes >= max_nodes:
            raise ValueError("R4 max_nodes exceeded")
        nodes += 1
        x,y,z,h = cell
        values = tuple(value(x+h*(b & 1), y+h*((b >> 1) & 1), z+h*(b >> 2))
                       for b in range(8))
        if not all(isfinite(d) for d in values):
            raise ValueError("nonfinite distance")
        center = tuple(o+step*(i+h/2) for o,i in zip(origin,cell[:3]))
        action = decide(center,step*h,values)
        if action == "skip":
            return
        if action == "leaf":
            if live >= max_leaves:
                raise ValueError("R4 max_leaves exceeded")
            live += 1
            out.append(cell)
        elif action == "split":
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
        for cell in leaves:
            if cell in marks:
                for child in _children(cell):
                    descend(child,updated)
            else:
                updated.append(cell)
        leaves = updated
    return leaves


def build(config, value, decide):
    return _build(config,value,decide,False)


def build_balanced(config, value, decide):
    return _build(config,value,decide,True)
