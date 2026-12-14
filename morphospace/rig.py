"""Plan axes -> local glTF joints and linear skin. Pure offline export, metres, Y up."""
from math import isfinite, sqrt
from struct import Struct

# GPU-TWIN: exempt — offline asset serialization, no engine runtime state or solver.
_XYZ = Struct("<3f")


def _vec(p, n=3):
    if (not isinstance(p, (list, tuple)) or len(p) != n or
            any(type(x) not in (int, float) or not isfinite(x) or abs(x) > 3.4e38 for x in p)):
        raise ValueError("invalid station or vertex")
    return tuple(map(float, p))


def _f32(p):
    return _XYZ.unpack(_XYZ.pack(*p))


def _segment(a, b):
    dx, dy, dz = (b[i]-a[i] for i in range(3))
    length2 = dx*dx + dy*dy + dz*dz
    if not length2:
        raise ValueError("coincident consecutive stations")
    return (*a, dx, dy, dz, length2)


def _distance(point, seg):
    x, y, z, u, v, w, length2 = seg[:7]
    x, y, z = point[0]-x, point[1]-y, point[2]-z
    t = (x*u+y*v+z*w)/length2
    t = 0. if t <= 0 else 1. if t >= 1 else t
    x, y, z = x-t*u, y-t*v, z-t*w
    return x*x+y*y+z*z, t


def _skeleton(parts, by_part=None):
    # Insert actual attachment stations before numbering the parent chain.
    axes, roots = {}, 0
    for part in parts:
        name, parent = part["id"], part["parent"]
        if not isinstance(name, str) or not name or name in axes:
            raise ValueError("duplicate or missing part id")
        # Project in the same frame as the GLB. In particular a difference in
        # upstream binary64 summation must not split an exported attachment.
        points = [_vec(p) for p in part["points"]]
        sizes = [_vec(r, 2) for r in part["radii"]]
        if len(points)<2 or len(points)!=len(sizes) or any(min(r)<=0 for r in sizes):
            raise ValueError("invalid sweep")
        sizes = [_f32((*r,0.))[:2] for r in sizes]
        if any(min(r)<=0 for r in sizes):
            raise ValueError("unrepresentable radius")
        # Different input stations may share one float32 pivot. Keep the
        # first station of each run, never change the geometric Plan.
        chain_points, chain_sizes = [], []
        for i,p in enumerate(points):
            if i and p==points[i-1]:
                raise ValueError("coincident consecutive stations")
            pivot = _f32(p)
            if not chain_points or pivot!=chain_points[-1]:
                chain_points.append(pivot)
                chain_sizes.append(sizes[i])
        if len(chain_points)<2:
            raise ValueError("axis collapsed at export precision")
        points,sizes = chain_points,chain_sizes
        links = [_segment(a,b) for a,b in zip(points,points[1:])]
        stations = {i:(p,min(r)) for i,(p,r) in enumerate(zip(points,sizes))}
        attach = None
        if parent is None:
            roots += 1
        else:
            if not isinstance(parent,str) or parent not in axes:
                raise ValueError("unknown or forward parent")
            chain, anchors, _ = axes[parent]
            _, i, t = min((d,j,t) for j,s in enumerate(chain)
                          for d,t in [_distance(points[0],s)])
            # Merge only projections indistinguishable from an end in the exported frame.
            seg = chain[i]
            p = _f32(tuple(seg[k]+t*seg[k+3] for k in range(3)))
            if p==anchors[i][0]:
                t = 0.
            elif p==anchors[i+1][0]:
                t = 1.
            loc = i+t
            if loc not in anchors:
                size = (1-t)*anchors[i][1] + t*anchors[i+1][1]
                anchors[loc] = p, size
            attach = (parent,loc)
        axes[name] = links, stations, attach

    bones, pivots, segments, ids = [], [], [], {}

    def add(p, parent):
        if len(bones)>=65536:
            raise ValueError("joint index limit")
        p = _f32(p)
        origin = pivots[parent] if parent>=0 else (0.,0.,0.)
        local = [x-y for x,y in zip(p,origin)]
        _f32(local)  # require representable local translations
        # Same convention as examples/fauna_mesh.py, MAT4 flattened by column.
        matrix = [1.,0.,0.,0., 0.,1.,0.,0., 0.,0.,1.,0., -p[0],-p[1],-p[2],1.]
        bones.append(dict(parent=parent,translation=local,inverseBind=matrix))
        pivots.append(p)
        return len(bones)-1

    common = add((0.,0.,0.),-1) if roots>1 else -1
    for name, (_,stations,attach) in axes.items():
        start = len(segments)
        parent = common if attach is None else ids[attach]
        for loc,(p,r) in sorted(stations.items()):
            # C17: multiple attachments can project to one exported pivot.
            # Original segments were already checked above.
            if loc and p==a:
                ids[name,loc] = parent
                continue
            j = add(p,parent)
            ids[name,loc] = j
            if loc:
                segments.append((*_segment(a,p),parent,j,r0,r))
            a,r0,parent = p,r,j
        if by_part is not None:
            by_part[name] = segments[start:]
    return bones, segments


def _tree(segments):
    # Median split on the widest spatial axis. Leaves hold complete line segments.
    lo = tuple(min(min(s[k],s[k]+s[k+3]) for s in segments) for k in range(3))
    hi = tuple(max(max(s[k],s[k]+s[k+3]) for s in segments) for k in range(3))
    if len(segments)<=6:
        return lo,hi,segments,None
    k = max(range(3),key=lambda i:hi[i]-lo[i])
    segments.sort(key=lambda s:s[k]+s[k+3]*.5)
    mid = len(segments)//2
    return lo,hi,_tree(segments[:mid]),_tree(segments[mid:])


def _lower(p, node):
    (a,b,c),(d,e,f) = node[:2]
    x,y,z = p
    x = a-x if x<a else x-d if x>d else 0.
    y = b-y if y<b else y-e if y>e else 0.
    z = c-z if z<c else z-f if z>f else 0.
    return x*x+y*y+z*z


def _nearest(p, tree):
    first = second = (float("inf"),)
    stack = [(0.,tree)]
    while stack:
        bound, node = stack.pop()
        if bound>second[0]:
            continue
        left,right = node[2:]
        if right is None:
            for seg in left:
                d,t = _distance(p,seg)
                item = d,seg[8],t,seg
                if item<first:
                    first,second = item,first
                elif item<second:
                    second = item
        else:
            dl,dr = _lower(p,left),_lower(p,right)
            if dl>dr:
                dl,dr,left,right = dr,dl,right,left
            if dr<=second[0]:
                stack.append((dr,right))
            if dl<=second[0]:
                stack.append((dl,left))
    return first,second


def _skin(p,tree):
    first,second = _nearest(p,tree)
    _,_,t,s = first
    blend = 0.
    if len(second)>1:
        _,_,u,q = second
        radius = min((1-t)*s[9]+t*s[10], (1-u)*q[9]+u*q[10])
        gap = (sqrt(second[0])-sqrt(first[0]))/radius
        if gap<1.:
            blend = .5*(1.-gap*gap*(3.-2.*gap))
    influences = {s[7]:(1.-blend)*(1.-t),s[8]:(1.-blend)*t}
    if blend:
        for i,x in ((q[7],1.-u),(q[8],u)):
            influences[i] = influences.get(i,0.)+blend*x
    # Dyadic quantization keeps the sum exactly one in the float32 accessor.
    items = sorted(influences.items(),key=lambda z:(-z[1],z[0]))
    scale = 1<<23
    tail = [round(w*scale) for _,w in items[1:]]
    values = [scale-sum(tail),*tail]
    joints,weights = [0]*4,[0.]*4
    for k,((i,_),w) in enumerate(zip(items,values)):
        if w:
            joints[k],weights[k] = i,w/scale
    return joints,weights


def _mapped(surface, positions, owners, by_part):
    # Union incident faces after exact float32 welding. UV copies may have
    # disjoint incident sets. A nearby but unrelated axis must never win.
    indices = surface["indices"]
    if not owners or len(indices)!=3*len(owners):
        raise ValueError("invalid face ownership length")
    points = {}
    canonical = []
    for i,point in enumerate(positions):
        p = _f32(_vec(point))
        canonical.append(points.setdefault(p,i))
    groups = [None]*len(positions)
    for k,name in enumerate(owners):
        if name not in by_part:
            raise ValueError("unknown face owner")
        for idx in indices[3*k:3*k+3]:
            if type(idx) is not int or not 0<=idx<len(positions):
                raise ValueError("invalid face index")
            j = canonical[idx]
            group = groups[j]
            if group is None:
                groups[j] = (name,)
            elif name not in group:
                groups[j] = (*group,name)
    order = {name:i for i,name in enumerate(by_part)}
    trees = {}
    joints,weights = [None]*len(positions),[None]*len(positions)
    for p,i in points.items():
        group = groups[i]
        if not group:
            raise ValueError("unbound vertex")
        if group not in trees:
            trees[group] = _tree([s for name in sorted(group,key=order.get)
                                  for s in by_part[name]])
        joints[i],weights[i] = _skin(p,trees[group])
    for i,j in enumerate(canonical):
        if i!=j:
            joints[i],weights[i] = joints[j][:],weights[j][:]
    return joints,weights


def build(plan, surface):
    """Bind the final indexed surface before material grouping. No plan mutation."""
    try:
        parts,positions = plan["parts"],surface["positions"]
        if not parts or not positions:
            raise ValueError("empty plan or surface")
        by_part = {}
        bones,segments = _skeleton(parts,by_part)
        if "faceParts" in surface or "face_parts" in surface:
            owners = surface.get("faceParts",surface.get("face_parts"))
            if not isinstance(owners,(list,tuple)) or surface.get("face_parts",owners)!=owners:
                raise ValueError("invalid face map")
            joints,weights = _mapped(surface,positions,owners,by_part)
        else:
            if "uvs" in surface or "joins" in surface:
                raise ValueError("Q1 requires faceParts")
            # Legacy, unlabelled position probes.
            tree = _tree(segments)
            joints,weights = [],[]
            for point in positions:
                j,w = _skin(_f32(_vec(point)),tree)
                joints.append(j)
                weights.append(w)
        return dict(bones=bones,joints=joints,weights=weights)
    except (IndexError,KeyError,TypeError,OverflowError) as e:
        raise ValueError("invalid plan or surface") from e
