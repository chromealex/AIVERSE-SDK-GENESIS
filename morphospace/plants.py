"""Plant axes and blade sweeps for the shared Morphospace plan (Y up, metres)."""
from hashlib import sha256
from math import cos, sin, sqrt, pi, tau

from . import traits


_GOLDEN = pi * (3 - sqrt(5))
_VERTICAL = (0., 1., 0.)


def _add(a, b, scale=1.):
    return [a[i] + scale*b[i] for i in range(3)]


def _unit(a):
    length = sqrt(sum(x*x for x in a))
    if length < 1e-12:
        raise ValueError("degenerate plant direction")
    return [x/length for x in a]


def _radial(angle):
    return (cos(angle), 0., sin(angle))


def _normal(axis, hint):
    dot = sum(x*y for x,y in zip(axis,hint))
    if abs(dot) > .9999:
        hint = min(((1.,0.,0.), _VERTICAL, (0.,0.,1.)),
                   key=lambda a: abs(sum(x*y for x,y in zip(a,axis))))
        dot = sum(x*y for x,y in zip(axis,hint))
    return _unit(_add(hint,axis,-dot))


def _arc(base, forward, side, length, angle, bend, steps):
    """Integrate unit tangents. Midpoint stations keep segment lengths positive."""
    points = [list(base)]
    for j in range(steps):
        theta = angle + bend*(j+.5)/steps
        d = [cos(theta)*x + sin(theta)*y for x,y in zip(forward,side)]
        points.append(_add(points[-1],d,length/steps))
    return points


def _attach(part, fraction):
    path = part["points"]
    f = fraction*(len(path)-1)
    i = min(int(f),len(path)-2)
    delta = _add(path[i+1],path[i],-1)
    return _add(path[i],delta,f-i), _unit(delta)


def _taper(points, width, depth, end):
    return [[width*.5*r,depth*.5*r] for i in range(len(points))
            for r in [1+(end-1)*i/(len(points)-1)]]


def _cross(a, b):
    return [a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]]


def _trap(emit, leaf, a, weight):
    """Snap trap: two lobes hinged on the midrib beyond the leaf tip, opened
    `pitch` above the blade and cupped by `bend`, `digits` teeth on each rim."""
    tip = leaf["points"][-1]
    d = _unit(_add(tip, leaf["points"][-2], -1))
    side = _normal(d, leaf["up"])
    face = _cross(d, side)
    if face[1] < 0:  # the trap opens towards the sky
        face = [-x for x in face]
    length, width, depth = a["length"]*weight, a["width"]*weight, a["depth"]*weight
    hinge = _add(tip, d, .5*width)
    n = a["segments"]
    for sign in (-1, 1):
        c, s = cos(a["pitch"]), sin(a["pitch"])
        out = _unit([sign*c*x + s*y for x, y in zip(side, face)])
        path = _arc(hinge, out, face, length, 0., a["bend"], n)
        radii = [[width*.5*r, depth*.5*r] for i in range(n+1) for r in [sin(pi*(.25+.6*i/n))]]
        lobe = emit("trap", leaf, path, radii, a["color"], d)
        end = _unit(_add(path[-1], path[-2], -1))
        for j in range(a["digits"]):
            f = (j+.5)/a["digits"]
            root = _add(path[-1], d, .84*(2*f-1)*radii[-1][0])
            spike = _unit(_add(end, face, .5))
            # Apart by 0.8 of their spacing: overlapping teeth blend along their
            # whole length and the contouring needs millions of cells.
            r = min(depth*.45, .4*(1.68*radii[-1][0]/a["digits"]))
            emit("tooth", lobe, [root, _add(root, spike, length*.38)], [[r, r], [r*.2, r*.2]], a["color"])


def _pitcher(emit, leaf, a, weight):
    """Pitcher: a vase rising from the leaf tip, `length` tall, `width` across
    the mouth, leaning `pitch` outwards and curving by `bend`, with a lid."""
    tip = leaf["points"][-1]
    d = _unit(_add(tip, leaf["points"][-2], -1))
    side = _normal(_VERTICAL, d)
    length, width, depth = a["length"]*weight, a["width"]*weight, a["depth"]*weight
    n = a["segments"]
    path = _arc(tip, _VERTICAL, side, length, a["pitch"], a["bend"], n)
    radii = [[width*.5*r, width*.46*r] for i in range(n+1) for r in [.4+.6*sin(pi*(.1+.75*i/n))]]
    tube = emit("pitcher", leaf, path, radii, a["color"], side)
    axis = _unit(_add(path[-1], path[-2], -1))
    rim = _add(path[-1], side, -radii[-1][0])
    lid = _unit(_add(side, axis, .5))
    emit("lid", tube, [rim, _add(rim, lid, width*.95)], [[width*.42, depth*.5], [width*.3, depth*.4]],
         a["color"], _normal(lid, _cross(axis, side)))


# GPU-TWIN: exempt — bounded offline asset authoring from one validated snapshot.
def build(vector, seed):
    """Return axes in parent-first order. No selection by asset name or path."""
    v = traits.validate(vector)
    seed = traits.validate_seed(seed)
    weight = v["plant"]
    parts = []
    if not weight:
        return {"parts": parts}

    def noise(addr):
        raw = sha256(f"{seed}/{addr}".encode()).digest()
        return v["variation"] * (int.from_bytes(raw[:4],"big")/2147483648 - 1)

    def emit(role, parent, points, radii, color, up=None):
        # The validated scalar is the snapshot intent. C18 resolves it by
        # role. Opposite blade margins follow ±u in the transported frame.
        # These landmarks declare no sharpness, even at the tip.
        part = dict(id="p"+str(len(parts)), parent=parent["id"] if parent else None,
                    points=points, radii=radii, color=list(color)+[1.],
                    role=role, cover=v["cover"], sharpEdges=[],
                    margins=[0., pi] if role in ("leaf", "leaflet") else [])
        if up is not None:
            part["up"] = list(up)
        parts.append(part)
        return part

    # The unlabelled growth addresses stay fixed when siblings or leaves are added.
    # Bound breadth across each generation, including legal extreme count products.
    roots = v["axes"]
    # Match the bounded tiller footprint in MorphPlan.h.
    tuft = (weight == 1 and roots > 1 and not v["orders"] and not v["ribs"]
            and v["leaves"] and not v["leafDivisions"])
    radius = min(.2*v["length"], roots*max(v["width"], v["depth"])) if tuft else 0.
    phase = .2 + pi*noise("phase")
    level = []
    for i in range(roots):
        addr = str(i)
        phi = phase+i*_GOLDEN + .38*noise(addr+"/phi")
        incline = v["tilt"] + v["spread"]*(.63+.37*sqrt((i+.5)/roots))*(roots > 1)
        size = v["length"]*weight*(1+.59*noise(addr+"/length"))
        base = tuple(radius*x for x in _radial(phi)) if radius else (0.,0.,0.)
        points = _arc(base,_VERTICAL,_radial(phi),size,
                      incline+.24*noise(addr+"/tilt"),v["bend"],v["segments"])
        w,d = v["width"]*weight,v["depth"]*weight
        stem = emit("stem",None,points,_taper(points,w,d,v["taper"]),v["color"])
        level.append((addr,stem,size,phi))

    stems = list(level)
    for order in range(v["orders"]):
        if not v["branches"]:
            break
        buds = []
        fan = min(v["branches"], max(1,96//len(level)))
        for addr, parent, length, phi in level:
            for j in range(fan):
                tag = addr+"/"+str(j)
                f = (j+.13+.08*noise(tag+"/level"))/fan
                start = v["branchStart"]
                base, tangent = _attach(parent,start+.94*(1-start)*f)
                angle = phi + j*_GOLDEN + .25*noise(tag+"/angle")
                if order:
                    angle = phi + (1 if j%2 else -1)*(.57+.41*j) + .25*noise(tag+"/angle")
                size = length*v["branchScale"]*(1-.32*f)*(1+.45*noise(tag+"/length"))
                steps = max(3,min(12,v["segments"]//(order+1)))
                # Depart in the local tangent frame, then curve back towards
                # the parent direction. Thick stems have more pronounced elbows.
                theta = v["branchAngle"]
                turn = -theta*min(1.,.38+.81*v["taper"])
                path = _arc(base,tangent,_normal(tangent,_radial(angle)),size,theta,turn,steps)
                ratio = .34 + .45*min(v["taper"],1.)
                a,b = parent["radii"][0]
                child = emit("branch",parent,path,_taper(path,2*a*ratio,2*b*ratio,v["taper"]),v["color"])
                buds.append((tag,child,size,angle))
        level = buds
        stems.extend(buds)

    # Longitudinal lobes are swept volumes fused to the core, not paint.
    if v["ribs"]:
        for addr,stem,_,phi in stems:
            n = min(v["ribs"],max(1,256//len(stems)))
            for j in range(n):
                ray = _radial(phi+tau*j/n)
                points = [stem["points"][0][:]]
                radii = [[.2*r for r in stem["radii"][0]]]
                for k, (p,(a,b)) in enumerate(zip(stem["points"][1:],stem["radii"][1:]),1):
                    _,axis = _attach(stem,(k-.5)/(len(stem["points"])-1))
                    side = _normal(axis,ray)
                    radius = min(a,b)
                    points.append(_add(p,side,.94*radius))
                    radii.append([.21*radius,.21*radius])
                emit("rib",stem,points,radii,v["accent"])

    if not v["leaves"]:
        return {"parts":parts}
    # Tufts have two alternating ranks. Other simple blades spiral. Divided blades carry
    # alternating lateral rows; their own lobes extend across the midrib.
    count = min(v["leaves"],max(1,256//len(level)))
    divisions = min(v["leafDivisions"],max(1,448//(count*len(level))))
    for addr,stem,_,phi in level:
        for j in range(count):
            tag = f"{addr}/blade/{j}"
            f = (j+.45+.19*noise(tag))/count
            start = v["branchStart"]
            pos,tangent = _attach(stem,start+(1-start)*f)
            if divisions:
                angle = phi + (1 if j%2 else -1)*pi/2
                shortening = 1-.65*f*f
            else:
                angle = phi + ((j%2)*pi if tuft else j*_GOLDEN) + .4*noise(tag+"/phi")
                shortening = 1.
            out = _normal(tangent,_radial(angle))
            length = weight*v["leafLength"]*shortening*(1+.35*noise(tag+"/size"))
            width = weight*v["leafWidth"]*shortening
            path = _arc(pos,tangent,out,length,v["leafAngle"],v["leafBend"],5)
            wide = _normal(out,tangent if divisions else _radial(angle+pi/2))
            if divisions:
                width *= .34
            radii = [[width*.5*r,width*.105*r] for r in (.19,.69,1.,.86,.50,.055)]
            blade = emit("leaf",stem,path,radii,v["leafColor"],wide)
            for k in range(divisions):
                f = (k+.55)/divisions
                base,axis = _attach(blade,.08+.83*f)
                for sign in (-1,1):
                    side = _normal(axis,[sign*x for x in tangent])
                    span = weight*v["leafWidth"]*(.94-.46*f)
                    path = _arc(base,axis,side,span,1.02,.16,2)
                    w = min(.38*span,.60*length/divisions)
                    radii = [[w*r,.25*w*r] for r in (.15,.5,.055)]
                    emit("leaflet",blade,path,radii,v["leafColor"],_normal(axis,side))

    # Carnivorous organs at the tips of the first `count` leaves.
    blades = [p for p in parts if p["role"] == "leaf"]
    for a in v["appendages"]:
        if a["kind"] not in ("trap", "pitcher"):
            continue
        hinges = []
        for leaf in blades[:a["count"]]:
            if a["kind"] == "trap":
                # Only where the open lobes and teeth (1.38 trap lengths to each
                # side) clear every trap already placed: crossing teeth blend into
                # sub-millimetre fillets and break the leaf labels.
                tip = leaf["points"][-1]
                d = _unit(_add(tip, leaf["points"][-2], -1))
                hinge = _add(tip, d, .5*(a["width"]*weight))
                reach = 2.76*(a["length"]*weight)
                if any((hinge[0]-h[0])*(hinge[0]-h[0]) + (hinge[1]-h[1])*(hinge[1]-h[1])
                       + (hinge[2]-h[2])*(hinge[2]-h[2]) < reach*reach for h in hinges):
                    continue
                hinges.append(hinge)
                _trap(emit, leaf, a, weight)
            else:
                _pitcher(emit, leaf, a, weight)
    return {"parts":parts}
