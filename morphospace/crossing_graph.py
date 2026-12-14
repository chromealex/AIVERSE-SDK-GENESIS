"""R2 directed intersection circuits. No geometry edits or tolerance decisions."""
from collections import defaultdict


def _adjacent(a, b, opposite, node, cache):
    edge = sorted(set(a).intersection(b))
    if len(edge) != 2 or cache.get((*edge, opposite)) != node:
        return False
    x, y = edge
    return ((a.index(y)-a.index(x)) % 3 != (b.index(y)-b.index(x)) % 3)


def _continues(left, right, cache):
    _, node, f, g = left
    _, _, h, i = right
    return ((g == i and _adjacent(f, h, g, node, cache)) or
            (f == h and _adjacent(g, i, f, node, cache)))


def _match(incoming, outgoing, cache):
    # A unique perfect matching in a bipartite graph has a forced edge.
    # Otherwise an alternating cycle admits at least two assignments.
    choices = {a: {b for b in outgoing if _continues(a,b,cache)} for a in incoming}
    while choices:
        if not all(choices.values()):
            raise ValueError("unmatched crossing incidence")
        a = next((k for k,v in choices.items() if len(v)==1), None)
        if a is None:
            raise ValueError("ambiguous crossing incidence")
        b, = choices.pop(a)
        yield a,b
        for others in choices.values():
            others.discard(b)


def circuits(segments, cache, nodes):
    """Return closed walks of owner-bearing arcs. Not yet simple contours."""
    incoming, outgoing = defaultdict(list), defaultdict(list)
    edges = set()
    for arc in segments:
        a,b,f,g = arc
        edge = min(a,b),max(a,b)
        if a == b or edge in edges:
            raise ValueError("collapsed or repeated crossing edge")
        if len(set(f)) != 3 or len(set(g)) != 3 or f == g:
            raise ValueError("invalid crossing owner")
        edges.add(edge)
        incoming[b].append(arc)
        outgoing[a].append(arc)
    if not edges:
        raise ValueError("no transverse contact")
    if incoming.keys() != outgoing.keys():
        raise ValueError("open seam at previous contact")
    if set(nodes) != incoming.keys():
        raise ValueError("unresolved float32 crossing")
    successor = {}
    for node,ends in incoming.items():
        starts = outgoing[node]
        if len(ends) != len(starts):
            raise ValueError("unbalanced crossing")
        if len(ends) == 1:
            successor[ends[0]] = starts[0]
        else:
            successor.update(_match(ends,starts,cache))
    loops = []
    for first in sorted(successor):
        if first not in successor:
            continue
        loop = []
        current = first
        while current in successor:
            loop.append(current)
            current = successor.pop(current)
        if current != first or len(loop)<3:
            raise ValueError("open seam at previous contact")
        loops.append(loop)
    return loops


def trace(segments, cache, nodes):
    """Only simple contours qualify for the C7 interface."""
    loops = []
    for path in circuits(segments, cache, nodes):
        loop = [arc[0] for arc in path]
        if len(set(loop)) != len(loop):
            raise ValueError("self-touching contour")
        loops.append(loop)
    return loops
