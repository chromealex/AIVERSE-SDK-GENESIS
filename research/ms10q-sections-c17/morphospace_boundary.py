"""S1 independent physical seam evidence. No measurement selection.
GPU-TWIN: exempt — offline verification of decoded bind-pose bytes.
"""
from collections import defaultdict
from hashlib import sha256
import json
import struct

if __package__:
    from . import morphospace_geometry as geometry
else:
    import morphospace_geometry as geometry


def need(test, message):
    if not test:
        raise ValueError(message)


def digest(value):
    encoded = json.dumps(value, sort_keys=True, separators=(",", ":"), allow_nan=False)
    return sha256(encoded.encode()).hexdigest()


def _edges(model, owners):
    """Infer all actual borders before consulting the declared loops."""
    weld = model["weld"]
    pending = {}
    borders = defaultdict(dict)
    roots = list(range(len(owners)))

    def find(i):
        while i != roots[i]:
            roots[i] = roots[roots[i]]
            i = roots[i]
        return i

    for i, face in enumerate(model["faces"]):
        tri = [weld[k] for k in face]
        for j, b in enumerate(tri):
            a = tri[j-1]
            other = pending.pop((b,a), None)
            if other is None:
                need((a,b) not in pending, "repeated half-edge")
                pending[a,b] = i
            elif owners[i] == owners[other]:
                roots[find(i)] = find(other)
            else:
                for x,y,p,q in ((a,b,i,other),(b,a,other,i)):
                    sides = borders[owners[p],owners[q]]
                    need(x not in sides, "branched physical boundary")
                    sides[x] = y
    need(not pending, "open physical boundary")
    components = {}
    for i, name in enumerate(owners):
        need(components.setdefault(name,find(i))==find(i), "split owner patch")
    return borders


def _verify(data, plan, audit, expected):
    fingerprint = digest(audit)
    if expected is not None:
        need(fingerprint==expected, "untrusted audit map")
    ids,_,_ = geometry._plan_limits(plan)
    model = geometry.decoded(data)
    geometry._maps(data,plan,audit,model,ids)
    geometry._topology(model)
    borders = _edges(model,audit["faceParts"])
    parent = {p["id"]:p["parent"] for p in plan["parts"]}
    links = defaultdict(set)
    interfaces,parents = {},{}
    touched = set()
    count = 0
    for join in audit["joins"]:
        child,host,loop = join["child"],join["parent"],join["loop"]
        need(child in ids and host in ids and child!=host and child not in interfaces,
             "join identity")
        need(parent[child]==host or parent[child] is parent[host] is None, "false parent")
        need(isinstance(loop,list) and len(loop)>=3 and
             all(type(i) is int and 0<=i<len(model["weld"]) for i in loop), "join index")
        path = [model["weld"][i] for i in loop]
        need(len(set(path))==len(path), "repeated physical vertex")
        forward = borders.pop((child,host),{})
        reverse = borders.pop((host,child),{})
        need(len(forward)==len(reverse)==len(path), "missing or extra physical seam")
        need(all(reverse.get(y)==x for x,y in forward.items()), "unpaired physical seam")
        need(any(all(forward.get(x)==path[(i+d)%len(path)] for i,x in enumerate(path))
                 for d in (1,-1)), "foreign or discontinuous loop")
        need(touched.isdisjoint(path), "branched seam vertex")
        touched.update(path)
        count += len(path)
        links[child].add(host)
        links[host].add(child)
        interfaces[child] = [model["physical"][i] for i in path]
        parents[child] = host
    need(not borders, "unmapped physical boundary")
    need(all(p is None or parents.get(c)==p for c,p in parent.items()), "missing direct parent")
    todo,seen = [next(iter(ids))],set()
    while todo:
        key = todo.pop()
        if key not in seen:
            seen.add(key)
            todo.extend(links[key]-seen)
    need(seen==ids, "disconnected ownership")
    return dict(interfaces=interfaces,parents=parents,edgeCount=count,
                partCount=len(ids),mapSha256=fingerprint)


def validate(data, plan, audit, *, expected_map_sha256=None):
    """Require the complete physical graph, even if only one joint is measured."""
    try:
        return _verify(data,plan,audit,expected_map_sha256)
    except (KeyError,IndexError,TypeError,AttributeError,ArithmeticError,
            RecursionError,struct.error,UnicodeError) as exc:
        raise ValueError("malformed boundary input") from exc
