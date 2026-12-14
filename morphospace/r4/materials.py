"""R4 post-UV provenance gate. Q1 remains the sole procedural material owner."""
from morphospace import materials as q1_pbr, mesh


def _need(ok, why):
    if not ok:
        raise ValueError("R4 PBR: " + why)


def _check(plan, surface):
    parents = {part["id"]: part["parent"] for part in plan["parts"]}
    labels = surface["faceParts"]
    indices = surface["indices"]
    _need(labels and len(indices) == 3 * len(labels) and set(labels) == set(parents),
          "owner coverage")
    _need(surface.get("face_parts", labels) == labels, "conflicting owners")

    # C8 appends UV copies. Original welded indices are first occurrences.
    positions = surface["positions"]
    colors = surface["colors"]
    _need(len(colors) == len(positions), "color coverage")
    first = {}
    source = []
    for i, point in enumerate(positions):
        root = first.setdefault(tuple(point), i)
        _need(root < len(first) and colors[i] == colors[root], "changed UV copy")
        source.append(root)
    supplied = surface.get("source_indices", source)
    _need(len(supplied) == len(source) and
          all(type(k) is int and k == source[i] for i, k in enumerate(supplied)),
          "UV source")
    _need(all(type(i) is int and 0 <= i < len(source) for i in indices) and
          len(set(indices)) == len(source), "vertex coverage")
    welded = [source[i] for i in indices]
    joins = surface["joins"]
    links = {(j["child"], j["parent"]) for j in joins}
    _need(all(p is None or (k, p) in links for k, p in parents.items()), "lost join")
    mesh._check_boundaries(welded, labels, joins, parents, len(first))

    # The undirected Q1 topology check alone cannot detect swapped sides.
    expected = {}
    for j in joins:
        loop = j["loop"]
        for i, v in enumerate(loop):
            u = loop[i-1]
            expected[u, v] = j["child"]
            expected[v, u] = j["parent"]
    for i, owner in enumerate(labels):
        a, b, c = welded[3*i:3*i+3]
        for edge in ((a, b), (b, c), (c, a)):
            _need(expected.pop(edge, owner) == owner, "reversed ownership")
    _need(not expected, "unused join")


def build(plan, surface, fields, seed):
    """Preserve input face order. Q1 groups by canonical cover in glb.export."""
    try:
        _check(plan, surface)
        return q1_pbr.build(plan, surface, fields, seed)
    except (AttributeError, IndexError, KeyError, TypeError, OverflowError) as exc:
        raise ValueError("R4 PBR: malformed surface or binding") from exc
