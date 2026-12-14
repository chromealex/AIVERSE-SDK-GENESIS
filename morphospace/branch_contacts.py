"""Transactional sibling-base cuts for C7. No plan or tolerance changes."""
from . import contacts, junctions as j


def _check_rims(before, after, links):
    """Compare oriented halfedges per owner, including every pre-existing rim."""
    expected = {key:j._rim_edges(sheet) for key,sheet in before.items()}
    for link in links:
        loop = link["boundary"]
        if len(set(loop)) != len(loop) or len(loop)<3:
            raise ValueError("invalid branch contour")
        for i,b in enumerate(loop):
            a = loop[i-1]
            for owner,edge in ((link["child"],(a,b)),(link["parent"],(b,a))):
                prior = expected[owner]
                if edge in prior or edge[::-1] in prior:
                    raise ValueError("previous seam reused")
                prior.add(edge)
    for key,edges in expected.items():
        if not after[key] or j._rim_edges(after[key]) != edges:
            raise ValueError("previous seam changed")


def _compact(sheets,pos):
    used = sorted({i for s in sheets for f in s for i in f})
    if not used or used[0]<0 or used[-1]>=len(pos):
        raise ValueError("invalid branch indices")
    remap = {i:n for n,i in enumerate(used)}
    return [[tuple(remap[i] for i in f) for f in s] for s in sheets],[pos[i] for i in used]


def apply(parts, faces, pos, colors, children, *, contact_guard=None):
    """Return a new face table plus new links. Commit appendices only after proof.

    A broad-phase component is not a contact. Direct transverse support is
    required for every child. A proper intersection of three sheets must
    involve the host. Existing interfaces are immutable on both sides.
    """
    keys = j._siblings(parts,children)
    if len(pos)!=len(colors) or not set(keys)<=faces.keys():
        raise ValueError("incomplete branch input")
    owners = [parts[k] for k in keys]
    before = {k:faces[k] for k in keys}
    sheets = list(before.values())
    small,xyz = _compact(sheets,pos)
    for sheet in small[1:]:
        if conflict(small[0],sheet,xyz) or conflict(sheet,small[0],xyz):
            raise ValueError("incoming sheet crosses previous seam")
    graph = contacts.guard(owners,small,xyz)
    if not any(keys[0] in t.parts for t in graph.triples):
        raise ValueError("no transverse group on support")
    if contact_guard is not None:
        from copy import deepcopy
        contact_guard(*deepcopy((owners,sheets,pos)))

    # C7 appends fragments, and may replace local positions for a fillet.
    # A previous rim crossing cannot be repaired by closing a trace with a cap.
    n = len(pos)
    points,tints = list(pos),list(colors)
    regions,links = j._group_patch(parts,keys,before,points,tints,True)
    if {a["child"] for a in links}!=set(keys[1:]):
        raise ValueError("incomplete branch contacts")
    _check_rims(before,regions,links)
    if points[:n]!=pos or tints[:n]!=colors or len(points)!=len(tints):
        raise ValueError("previous seam moved")
    pos.extend(points[n:])
    colors.extend(tints[n:])
    return {**faces,**regions},links


def _pierces(segment, triangle, pos):
    """Strict open segment/open triangle crossing using exact input dyadics."""
    pts = [pos[i] for i in (*segment,*triangle)]
    fractions = [[x.as_integer_ratio() for x in p] for p in pts]
    scale = max(d for p in fractions for _,d in p)
    a,b,p,q,r = [tuple(n*(scale//d) for n,d in point) for point in fractions]
    sub,cross,dot = contacts._sub,contacts._cross,contacts._dot
    normal = cross(sub(q,p),sub(r,p))
    if dot(normal,sub(a,p))*dot(normal,sub(b,p))>=0:
        return False
    ray = sub(b,a)
    signs = [dot(ray,cross(sub(x,a),sub(y,a))) for x,y in ((p,q),(q,r),(r,p))]
    return min(signs)>0 or max(signs)<0


def conflict(host, incoming, pos):
    """First exact rim piercing, or None. Absence does not prove separation."""
    rim = sorted(j._rim_edges(host))
    if not rim:
        return None
    elements = rim + list(incoming)
    boxes = [tuple((min(x),max(x)) for x in zip(*(pos[v] for v in item)))
             for item in elements]
    boundary = contacts._tree(list(range(len(rim))),boxes)
    sheet = contacts._tree(list(range(len(rim),len(elements))),boxes)
    for i,k in contacts._pairs(boundary,sheet,boxes):
        if _pierces(elements[i],elements[k],pos):
            return elements[i],elements[k]
    return None


def batch(parts, faces, pos, colors, groups, *, contact_guard=None):
    """Atomic sequence of certified groups in parent-first plan order.

    This explicit operation is for proven groups only, not the broad-phase
    list. A failed descendant invalidates the entire local construction.
    """
    order = {k:i for i,k in enumerate(parts)}
    jobs = []
    used = set()
    for children in groups:
        keys = j._siblings(parts,children)
        if used.intersection(keys[1:]):
            raise ValueError("duplicate branch request")
        used.update(keys[1:])
        jobs.append(keys)
    n = len(pos)
    points,tints = list(pos),list(colors)
    regions,links = dict(faces),[]
    for keys in sorted(jobs,key=lambda g:(order[g[0]],order[g[1]])):
        regions,new = apply(parts,regions,points,tints,keys[1:],contact_guard=contact_guard)
        links.extend(new)
    pos.extend(points[n:])
    colors.extend(tints[n:])
    return regions,links
