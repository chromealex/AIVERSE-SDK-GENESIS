"""E1/2. Pure endpoint correspondence and depth-clocked plan construction."""
from copy import deepcopy
from fractions import Fraction
from math import hypot

from . import traits, transitions

TICKS = 10**14
GUARD = 10**8
VERSION = "ms10q-events/2"


def _require(ok, reason):
    if not ok:
        raise ValueError(reason)


def tick(t):
    _require(type(t) in (float, int) and 0 <= t <= 1, "invalid interpolation parameter")
    return round(t * TICKS)


def birth(depth):
    """Integer tick for an incoming slot, root depth zero."""
    _require(type(depth) is int and depth >= 0, "depth")
    return tick(round(.25 + 3*depth/(8*(depth+1)), 14))


def _endpoint(vector, seed):
    from . import plan, identity
    body = plan(vector, seed)
    slots = identity.resolve(vector, seed, body)
    _require(set(slots) == {p["id"] for p in body["parts"]}, "missing slot")
    parts, parents, depths = {}, {}, {}
    for part in body["parts"]:
        address = slots[part["id"]]
        _require(type(address) is str and address and address not in parts, "ambiguous slot")
        parent = None if part["parent"] is None else slots.get(part["parent"])
        _require(part["parent"] is None or parent in parts, "missing parent")
        parts[address] = part
        parents[address] = parent
        depths[address] = 0 if parent is None else depths[parent]+1
    return body, slots, parts, parents, depths


def _mix(a,b,u):
    return [x+(y-x)*u for x,y in zip(a,b,strict=True)]


def _station(rows,fraction):
    position = fraction*(len(rows)-1)
    i = min(int(position),len(rows)-2)
    if position == i or position == i+1:
        return rows[int(position)]
    return _mix(rows[i],rows[i+1],float(position-i))


def _projection(point, axis):
    candidates = []
    for i,(a,b) in enumerate(zip(axis,axis[1:])):
        delta = [y-x for x,y in zip(a,b)]
        length2 = sum(x*x for x in delta)
        _require(length2>0,"collapsed parent segment")
        dot = sum((x-y)*d for x,y,d in zip(point,a,delta))
        u = min(1.,max(0.,dot/length2))
        anchor = _mix(a,b,u)
        d2 = sum((x-y)**2 for x,y in zip(point,anchor))
        candidates.append((d2,i,u,anchor))
    _,i,u,anchor = min(candidates)
    return (i+u)/(len(axis)-1),anchor


def _common(a,b):
    fractions = sorted({Fraction(i,len(p["points"])-1)
                        for p in (a,b) for i in range(len(p["points"]))})
    tracks = {name:[(_station(a[name],f),_station(b[name],f)) for f in fractions]
              for name in ("points","radii")}
    angles = a.get("up"),b.get("up")
    if all(angles):
        def unit(p):
            length = hypot(*p)
            _require(length>0,"invalid orientation")
            return [x/length for x in p]
        angles = tuple(map(unit,angles))
        _require(hypot(*(x+y for x,y in zip(*angles)))>1.e-12,"antipodal orientation")
    return tracks,angles


def _parts(recipe,u):
    tracks,angles = recipe
    result = {field:[_mix(a,b,u) for a,b in pairs] for field,pairs in tracks.items()}
    if all(angles):
        up = _mix(*angles,u)
        result["up"] = [x/hypot(*up) for x in up]
    elif any(angles):
        result["up"] = list(angles[0] or angles[1])
    return result


class Path:
    """One prepared endpoint pair. Evaluation has no history or mutable world state."""

    def __init__(self, a, b, seed):
        self.seed = traits.validate_seed(seed)
        a,b = traits.validate(a),traits.validate(b)
        x,y = traits.canonical(a),traits.canonical(b)
        self.reverse, self.constant = x > y, x == y
        self.left,self.right = (b,a) if self.reverse else (a,b)
        self._legacy = tuple(transitions.samples(a,b))
        self._a = _endpoint(self.left,seed)
        self._b = _endpoint(self.right,seed)
        left,right = self._a[2],self._b[2]
        self._parents = {**self._a[3], **self._b[3]}
        self._ids = {s:p["id"] for s,p in left.items()}
        self._windows = {}
        self._events = set()
        for s in left.keys() & right.keys():
            _require(self._a[3][s] == self._b[3][s] and
                     left[s]["role"] == right[s]["role"] and
                     left[s]["id"][0] == right[s]["id"][0], "incompatible matched slot")
        for s in self._parents:
            if s in left and s in right:
                self._windows[s] = (0,TICKS+1)
            elif s in left:
                death = TICKS-birth(self._a[4][s])
                self._windows[s] = (0,death)
                self._events.add(death)
            else:
                start = birth(self._b[4][s])
                self._windows[s] = (start,TICKS+1)
                self._events.add(start)
                self._ids[s] = right[s]["id"][0]+"r"+right[s]["id"][1:]
        _require(len(set(self._ids.values()))==len(self._ids), "ID collision")
        for s,parent in self._parents.items():
            if parent is not None:
                low,high = self._windows[s]
                p,q = self._windows[parent]
                _require(p<=low<high<=q, "unstable dependency")

        self._common,self._anchors = self._geometry()

    def _geometry(self):
        # Compile from immutable endpoint data only. No decisions use a measured limit.
        left,right = self._a[2],self._b[2]
        shared,anchors = {},{}
        for s,parent in self._parents.items():
            if s in left and s in right:
                shared[s] = _common(left[s],right[s])
                continue
            side,other = (left,right) if s in left else (right,left)
            if parent is None:
                anchors[s] = ([0.,0.,0.],[0.,0.,0.])
            elif parent not in other:
                anchors[s] = anchors[parent]
            else:
                f,origin = _projection(side[s]["points"][0],side[parent]["points"])
                anchors[s] = origin,_station(other[parent]["points"],f)
        return shared,anchors

    def _interior(self,k,*,cohort=None,preserve_offsets=False):
        active_tick = k if cohort is None else cohort
        u = k/TICKS
        v = transitions.interpolate(self.left,self.right,u)
        left,right = self._a[2],self._b[2]
        mixed = self.left["plant"] != self.right["plant"]
        slots,parts = {},[]
        for s,(low,high) in self._windows.items():
            if not low<=active_tick<high:
                continue
            source = left[s] if s in left else right[s]
            parent = self._parents[s]
            name = self._ids[s]
            parent_id = self._ids.get(parent)
            _require(parent is None or parent_id in slots, "orphan active slot")
            part = dict(id=name,parent=parent_id,role=source["role"],
                        cover=v["cover"],sharpEdges=list(source["sharpEdges"]))
            if "margins" in source:
                part["margins"] = list(source["margins"])
            if s in self._common:
                part.update(_parts(self._common[s],u))
                part["color"] = _mix(source["color"],right[s]["color"],u)
            else:
                origin,other = self._anchors[s]
                anchor = _mix(origin,other,u if s in left else 1-u)
                scale = 1.
                if mixed and not preserve_offsets:
                    scale = v["plant"] if source["id"].startswith("p") else 1-v["plant"]
                _require(scale>0,"inactive architecture")
                part["points"] = [[a+(x-y)*scale for a,x,y in zip(anchor,p,origin)]
                                  for p in source["points"]]
                part["radii"] = [[x*scale for x in r] for r in source["radii"]]
                part["color"] = list(source["color"])
                if "up" in source:
                    part["up"] = list(source["up"])
            parts.append(part)
            slots[name] = s
        _require(parts,"empty active plan")
        return dict(vector=v,seed=self.seed,plan=dict(parts=parts),slots=slots)

    def events(self):
        return sorted((TICKS-t if self.reverse else t)/TICKS for t in self._events)

    def samples(self):
        points = {tick(t) for t in self._legacy}
        for e in self._events:
            center = TICKS-e if self.reverse else e
            points.update(center+d for d in (-GUARD,0,GUARD) if 0<=center+d<=TICKS)
        return [t/TICKS for t in sorted(points)]

    def at(self,t):
        return self.at_tick(tick(t))

    def at_tick(self,t14):
        _require(type(t14) is int and 0<=t14<=TICKS, "invalid t14")
        k = TICKS-t14 if self.reverse else t14
        if self.constant or k in (0,TICKS):
            body,slots = (self._a if k==0 or self.constant else self._b)[:2]
            v = self.left if k==0 or self.constant else self.right
            return dict(vector=deepcopy(v),seed=self.seed,plan=deepcopy(body),slots=dict(slots))
        return self._interior(k)


def prepare(a,b,seed=42):
    return Path(a,b,seed)


def events(path):
    return path.events()


def sample(path,t):
    return path.at(t)


def plan(a,b,t,seed=42):
    return prepare(a,b,seed).at(t)["plan"]
