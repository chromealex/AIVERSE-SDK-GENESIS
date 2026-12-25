"""Stage 1. Pure swept axes from a detached trait snapshot, metres, Y up."""
from math import asin, atan2, cos, exp, floor, nextafter, pi, sin, sqrt, tau

from . import sections, traits


def _move(point, direction, length):
    return [p + d * length for p, d in zip(point, direction)]


def _direction(yaw, pitch):
    return [sin(yaw)*cos(pitch), sin(pitch), cos(yaw)*cos(pitch)]


def _sample(part, fraction):
    """Point and radii on the same piecewise linear axis used for the sweep."""
    points = part["points"]
    f = fraction * (len(points)-1)
    i = min(int(f), len(points)-2)
    return tuple([x+(y-x)*(f-i) for x, y in zip(row[i], row[i+1])]
                 for row in (points, part["radii"]))


def _reach(w, h, angle):
    """Radius of the section ellipse (w across X, h along up) in one direction."""
    c, s = h*cos(angle), w*sin(angle)
    return w*h/sqrt(c*c + s*s)


def _slope(part, fraction, angle):
    """Axis direction and d(reach)/ds of the segment that holds `fraction`."""
    points, radii = part["points"], part["radii"]
    f = fraction * (len(points)-1)
    i = min(int(f), len(points)-2)
    a = [y-x for x, y in zip(points[i], points[i+1])]
    n = sqrt(a[0]*a[0] + a[1]*a[1] + a[2]*a[2])
    slope = (_reach(*radii[i+1], angle) - _reach(*radii[i], angle))/n
    return [x/n for x in a], slope


def _inset(reach, child):
    # Distance from the parent axis at which the rim of a child root of radius
    # `child` lies on the parent surface, so the join loop is the root section.
    return sqrt(max(reach*reach - child*child, 0.))


# Children must not cover the parent's own section rays (+-X, +-up), which the
# Q1 detail check samples at every half station. Keep their roots this far away.
def _clear(angle, child, reach):
    # At most halfway to the next ray: a wider margin lands next to that one.
    margin = min(pi/4, 2.2*child/reach)
    k = round(angle/(pi/2))
    off = angle - k*(pi/2)
    if abs(off) >= margin:
        return angle
    # Match the one-ULP atan2 tie in MorphPlan.h across libm variants.
    axis = k*(pi/2)
    return axis + (margin if angle >= nextafter(axis, -float("inf")) else -margin)


def _buried(part, x):
    """Whether x lies inside the part's tube (largest section radius, no domes)."""
    points, radii = part["points"], part["radii"]
    for i in range(len(points)-1):
        a, b = points[i], points[i+1]
        d = [b[0]-a[0], b[1]-a[1], b[2]-a[2]]
        n = d[0]*d[0] + d[1]*d[1] + d[2]*d[2]
        t = ((x[0]-a[0])*d[0] + (x[1]-a[1])*d[1] + (x[2]-a[2])*d[2])/n
        t = min(max(t, 0.), 1.)
        e = [x[0]-(a[0]+d[0]*t), x[1]-(a[1]+d[1]*t), x[2]-(a[2]+d[2]*t)]
        r = max(radii[i][0]+(radii[i+1][0]-radii[i][0])*t, radii[i][1]+(radii[i+1][1]-radii[i][1])*t)
        if e[0]*e[0] + e[1]*e[1] + e[2]*e[2] < r*r:
            return True
    return False


def _normal(w, h, cx, sy, up):
    """Outward unit normal of the parent section ellipse at direction (cx, sy)."""
    x, y = cx/(w*w), sy/(h*h)
    k = sqrt(x*x + y*y)
    return _move([x/k, 0., 0.], up, y/k)


def _unit_hash(seed):
    # Local, repeatable variation shared by both sides of each section.
    x = (seed ^ (seed >> 16)) * 0x45d9f3b & 0xffffffff
    x = (x ^ (x >> 16)) * 0x45d9f3b & 0xffffffff
    return (x ^ (x >> 16)) / 0xffffffff


class _Plan:
    def __init__(self, vector, seed):
        self.v = vector
        self.parts = []
        self.length = vector["length"]
        self.half = [vector["width"]/2, vector["depth"]/2]
        self.forward = _direction(0, vector["tilt"])
        self.up = _direction(0, vector["tilt"] + pi/2)
        self.phase = tau * _unit_hash(seed)

    def add(self, parent, points, radii, color, up=None, *, role):
        part = dict(id=f"a{len(self.parts)}", parent=parent and parent["id"],
                    points=points, radii=radii, color=[*color, 1.0],
                    # Validated snapshot token. C18 resolves material intent by role.
                    # No declared sharp features, including at the terminal station.
                    cover=self.v["cover"], role=role, sharpEdges=[])
        if up is not None:
            part["up"] = up
        self.parts.append(part)
        return part

    def trunk(self):
        # origin_body.skin relief and fauna.body paired girdles in the new frame.
        v = self.v
        radial = v["symmetry"] == "radial"
        shell = v["cover"] == "shell"
        n = v["segments"] * (2 if shell else 1)
        points, radii = [], []
        for i in range(n+1):
            t = i/n
            p = _move([0, 0, 0], self.forward, self.length*(t-.5))
            p[0] += self.length*v["bend"]*sin(tau*t)/tau
            if radial:
                scale = sqrt(1-t*t) + v["taper"]*t**6
                scale *= 1 + .025*cos(tau*t)*sin(pi/v["rays"])
            else:
                scale = .43*t + v["taper"]*(1-t) + .71*sin(pi*t)**1.35
                scale += .18*(exp(-75*(t-.2)**2)+exp(-75*(t-.8)**2))
                scale -= .15*exp(-48*(t-.45)**2)
            relief = {"shell": .24, "cloth": .055, "ribs": .1,
                      "fur": .04, "feathers": .055, "scales": .02}.get(v["cover"], 0)
            scale *= 1 + relief*(-1 if shell and not i%2 else 1)
            scale *= 1 + .04*v["variation"]*cos(self.phase + tau*t)
            if v["ribs"]:
                scale *= 1 - .06*cos(tau*v["ribs"]*t)
            points.append(p)
            radii.append([r*scale for r in self.half])
        return self.add(None, points, radii, v["color"], role="body")

    def axial(self, body):
        v = self.v
        parent = body
        for key in ("neck", "head"):
            length = v[key]*self.length
            if not length:
                continue
            root = parent["points"][-1]
            if key == "neck":
                # Arched neck: leaves the body and enters the head tangentially,
                # so end-to-end join planes are not crossed by section rays.
                lift = .63*cos(v["tilt"])
                points = [root]
                for k in range(4):
                    t = k/3
                    # Leaves along the body axis (tilt): starting level kinked
                    # tilted (upright, hanging) bodies at the neck root.
                    pitch = v["tilt"] + .8*lift*sin(pi*t)
                    points.append(_move(points[-1], _direction(0, pitch), length/4))
            else:
                axis = _direction(0, v["tilt"])
                points = [_move(root, axis, length*i/4) for i in range(5)]
            profile = (.51, .42, .36, .34, .39) if key == "neck" else (.46, .71, .76, .64, .31)
            radii = [[r*s for r in self.half] for s in profile]
            parent = self.add(parent, points, radii, v["color"], role=key)
        if v["tail"]:
            length = v["tail"]*self.length
            points, radii = [], []
            for i in range(9):
                t = i/8
                p = _move(body["points"][0], self.forward, -length*t)
                p[0] -= length*v["bend"]*sin(pi*t)/pi
                points.append(_move(p, self.up, -.16*length*t*t))
                radii.append([r*(1-.95*t)*.78 for r in body["radii"][0]])
            self.add(body, points, radii, v["color"], role="tail")
        return parent if v["head"] else body

    def sensors(self, head):
        v = self.v
        size = min(self.half)*2*v["sensorSize"]
        if not size:
            return
        center, (w, h) = _sample(head, v["sensorPosition"])
        for i in range(v["sensors"]):
            angle = tau*i/v["sensors"] if v["sensors"] != 2 else pi*i
            angle = _clear(angle, size, _reach(w, h, angle))
            reach = _reach(w, h, angle)
            unit = _move([cos(angle), 0, 0], self.up, sin(angle))
            # Stand on the head surface normal (taper included), so the root
            # rim is level and every side of the sensor is measurable.
            axis, slope = _slope(head, v["sensorPosition"], angle)
            normal = _move(unit, axis, -slope)
            k = sqrt(normal[0]*normal[0] + normal[1]*normal[1] + normal[2]*normal[2])
            normal = [x/k for x in normal]
            surface = _move(center, unit, reach)
            # The root sits .2 size deeper: Q1 measures a short sensor from
            # its root loop on the head to the tip of its end dome.
            # The root sits .1 size deeper: Q1 measures a stubby sensor from
            # its root loop on the head to the tip of its end dome (+12 %).
            points = [_move(surface, normal, _inset(reach, size)-reach-.1*size), _move(surface, normal, 1.5*size)]
            self.add(head, points, [[size]*2, [size*.88]*2], [.01, .012, .018], role="sensor")

    def appendages(self, body, head, a):
        if a["kind"] in ("trap", "pitcher"):
            return  # plant organs, built by plants.py
        if a["kind"] == "membrane":
            return self.membrane(body, a)
        if a["kind"] == "plate":
            return self.plates(body, a)
        paired = a["layout"] == "paired"
        ring = a["layout"] == "ring"
        count = a["count"]
        for i in range(count):
            u = a["position"]
            if not ring:
                u = max(0., min(1., u+(i-(count-1)/2)*a["spacing"]))
            parent = head if a["kind"] in ("beak", "antenna") else body
            u = self.clear_ends(parent, u, max(a["width"], a["depth"])/2)
            # Upright bodies (bipeds): legs hang from the lower half, arms from
            # the upper half, both crowd the narrow torso (owner decision 14 Dec).
            upright = a["kind"] == "limb" and parent is body and abs(self.forward[1]) > .7
            hip = upright and u < .5
            if hip:
                # Hip roots 1.5 radii above the free lower end: a root nearer
                # the end wraps its join loop round the end dome.
                pts = parent["points"]
                length = 0.
                for p, q in zip(pts, pts[1:]):
                    dx, dy, dz = q[0]-p[0], q[1]-p[1], q[2]-p[2]
                    length += sqrt(dx*dx + dy*dy + dz*dz)
                u = max(u, min(.5, 1.5*max(a["width"], a["depth"])/2/length))
            center, (w, h) = _sample(parent, u)
            normal = None
            yaw = a["yaw"] + (tau*i/count if ring else 0)
            child = max(a["width"], a["depth"])/2
            for sign in ((-1, 1) if paired else (1,)):
                root = center.copy()
                if paired:
                    # Paired organs leave the side above (wings, antennae, horns,
                    # flaps) or below (legs, fins) the lateral ray.
                    angle = pi/4 if a["kind"] in ("wing", "antenna", "horn", "flap") else -pi/4
                    reach = _reach(w, h, angle)
                    out = _inset(reach, child)
                    root[0] += sign*cos(angle)*out
                    root = _move(root, self.up, sin(angle)*out)
                    normal = _normal(w, h, sign*cos(angle), sin(angle), self.up)
                elif ring:
                    angle = _clear(atan2(-cos(yaw), sin(yaw)), child, min(w, h))
                    reach = _reach(w, h, angle)
                    out = _inset(reach, child)
                    root[0] += cos(angle)*out
                    root = _move(root, self.up, sin(angle)*out)
                    if a["kind"] == "tentacle":
                        # Tentacles first leave along the surface normal for two
                        # segments, so a ring does not run down the body and head
                        # bunched together (their fillets fuse the labels).
                        normal = _normal(w, h, cos(angle), sin(angle), self.up)
                cap = None
                if paired and hip:
                    # The leg root narrows to half the room between the body's
                    # side and front rays at 45 degrees, so neither is covered.
                    room = .5*reach*sin(pi/4)
                    if child > room:
                        cap = room
                        root = center.copy()
                        out = _inset(reach, cap)
                        root[0] += sign*cos(angle)*out
                        root = _move(root, self.up, sin(angle)*out)
                if ring and count > 1:
                    # Neighbours in a ring must not touch at the root.
                    gap = pi*min(w, h)/count/1.1
                    if child > gap:
                        cap = gap
                if not paired and not ring and a["kind"] == "fin":
                    side = 1 if sin(a["pitch"]) >= 0 else -1
                    angle = _clear(side*pi/2, child, h)
                    reach = _reach(w, h, angle)
                    # On a parent thinner than the fin (tail tips) the root
                    # narrows to a stalk on the surface, so fins from the same
                    # station (caudal lobes) do not grow into each other.
                    if reach < 2*child:
                        cap = .45*reach
                    out = _inset(reach, cap if cap is not None else child)
                    root[0] += cos(angle)*out
                    root = _move(root, self.up, sin(angle)*out)
                heading = sign*yaw
                if ring and a["kind"] == "tentacle" and abs(normal[0]) + abs(normal[2]) > 1e-9:
                    # A ring of tentacles heads outwards from where each roots
                    # (yaw only phases the ring): a world yaw on a tilted body
                    # swirls every tentacle into its neighbour.
                    heading = atan2(normal[0], normal[2])
                self.chain(parent, root, heading, a, cap, normal,
                           "hip" if paired and hip else "shoulder" if paired and upright else None)

    def clear_ends(self, parent, u, child):
        """Keep a root clear of the parent's end-to-end children (necks,
        tails): Q1 allows borders only between a child and its parent."""
        pts = parent["points"]
        length = 0.
        for p, q in zip(pts, pts[1:]):
            dx, dy, dz = q[0]-p[0], q[1]-p[1], q[2]-p[2]
            length += sqrt(dx*dx + dy*dy + dz*dz)
        for part in self.parts:
            if part["parent"] != parent["id"]:
                continue
            r = max(part["radii"][0])
            if part["points"][0] == pts[-1]:
                u = min(u, 1 - (child + r)/length)
            elif part["points"][0] == pts[0]:
                u = max(u, (child + r)/length)
        return max(0., min(1., u))

    def digits(self, part, end, radius, length, a):
        """Digits root around the end station, inside one quadrant between its
        Q1 section rays (a root on the end point or on a ray hides the limb's
        own section), in the order of their fan so they do not cross."""
        n = a["digits"]
        u, v, t = sections.frames(part)[-1]
        outs = [_direction(1.7*((i-(n-1)/2)/max(1, n-1)), -.1) for i in range(n)]
        cu = [o[0]*u[0] + o[1]*u[1] + o[2]*u[2] for o in outs]
        cv = [o[0]*v[0] + o[1]*v[1] + o[2]*v[2] for o in outs]
        su, sv = 0., 0.
        for x, y in zip(cu, cv):
            su, sv = su + x, sv + y
        mid = atan2(sv, su)
        low = floor(mid/(pi/2))*(pi/2)
        ring = .8*radius
        r = min(.45*radius, .4*ring*(pi/2)/n)
        half = asin(min(1., 1.3*r/ring))
        span = max(0., pi/2 - 2*half)
        rel = [atan2(sin(atan2(y, x) - mid), cos(atan2(y, x) - mid)) for x, y in zip(cu, cv)]
        slot = [0]*n
        for j, i in enumerate(sorted(range(n), key=lambda i: rel[i])):
            slot[i] = j
        for i in range(n):
            angle = low + half + span*(slot[i] + .5)/n if span else low + pi/4
            root = _move(_move(end, u, ring*cos(angle)), v, ring*sin(angle))
            tip = _move(root, outs[i], length*.17)
            self.add(part, [root, tip], [[r,r], [r*.6,r*.6]], a["color"], role="digit")

    def membrane(self, body, a):
        """Gliding membrane: a thin sheet out of each flank, `length` wide,
        at the dihedral `pitch` above the lateral ray, `depth` thick. Its root
        chord runs along the body from position -/+ spacing (at least 5 % of
        the body each way) and narrows by a third to the free edge, so the
        axis is straight and `up` (the chord) points forwards."""
        n = a["segments"]
        reach = max(a["spacing"], .05)
        lo, hi = max(0., a["position"]-reach), min(1., a["position"]+reach)
        center, (w, h) = _sample(body, (lo+hi)/2)
        angle = a["pitch"]
        chord = self.length*(hi-lo)/2
        root = .8*_reach(w, h, angle)
        for sign in (-1, 1):
            across = _move([sign*cos(angle), 0., 0.], self.up, sin(angle))
            points, radii = [], []
            for i in range(n+1):
                t = i/n
                points.append(_move(center, across, root + a["length"]*t))
                radii.append([chord*(1-.35*t), a["depth"]*(1-.5*t)/2])
            self.add(body, points, radii, a["color"], self.forward, role="membrane")

    def plates(self, body, a):
        """Segmented armour: `count` bands across the back, `spacing` apart
        around `position`, each `width` long, `depth` thick, wrapping `yaw`
        either side of the top (at least 0.2 rad)."""
        count, n = a["count"], a["segments"]
        wrap = max(abs(a["yaw"]), .2)
        for i in range(count):
            u = max(0., min(1., a["position"]+(i-(count-1)/2)*a["spacing"]))
            center, (w, h) = _sample(body, u)
            points, radii = [], []
            for k in range(n+1):
                s = 2*k/n-1
                angle = pi/2 + wrap*s
                out = _reach(w, h, angle) + .25*a["depth"]
                p = center.copy()
                p[0] += cos(angle)*out
                points.append(_move(p, self.up, sin(angle)*out))
                radii.append([a["width"]/2, a["depth"]*(1-.4*abs(s))/2])
            self.add(body, points, radii, a["color"], self.forward, role="plate")

    def chain(self, parent, root, yaw, a, cap=None, normal=None, upright=None):
        limb = a["kind"] == "limb"
        length, n = a["length"], a["segments"]
        points, radii = [root], []
        for i in range(n+1):
            t = i/n
            scale = 1+(a["taper"]-1)*t
            if limb and i == n:
                scale *= 1.24
            radii.append([a["width"]*scale/2, a["depth"]*scale/2])
            if not i:
                continue
            pitch = a["pitch"]
            if upright == "shoulder":
                pitch += .3  # arms held off the torso, clear of the legs
            if limb:
                # Alternate joint flexion, with zero net bend displacement.
                angle = a["bend"] * cos(tau*(i-.5)/n)
                direction = _direction(yaw, pitch)
                # Rotate the vertical component towards +Z.
                y, z = direction[1:]
                direction[1:] = [y*cos(angle)+z*sin(angle), z*cos(angle)-y*sin(angle)]
            else:
                pitch += a["bend"]*(2*(i-.5)/n-1)
                direction = _direction(yaw, pitch)
            if i == 1 and limb and normal is not None:
                # The hip segment leaves along the parent surface normal, so the
                # first half-station section stands clear of the body on all
                # four measurement rays (a leg dropping straight down from a
                # root 45 degrees below the side buried its inner ray in the body).
                if upright == "hip":
                    # Halfway between the normal and the course: the normal of
                    # an upright torso is level and the leg drops down, a full
                    # turn at one knot squashed the next section.
                    d = [x+y for x, y in zip(normal, direction)]
                    k = sqrt(d[0]*d[0] + d[1]*d[1] + d[2]*d[2])
                    direction = [x/k for x in d]
                else:
                    direction = normal
            elif i == 1 and a["kind"] == "tentacle" and normal is not None:
                # A tentacle leaves halfway between the normal and its course:
                # the full turn at one knot squashed the next section.
                d = [x+y for x, y in zip(normal, direction)]
                k = sqrt(d[0]*d[0] + d[1]*d[1] + d[2]*d[2])
                direction = [x/k for x in d]
            points.append(_move(points[-1], direction, length/n))
        if cap is not None and max(radii[0]) > cap:
            k = cap/max(radii[0])
            radii[0] = [r*k for r in radii[0]]
        across = [cos(yaw), 0., -sin(yaw)]
        part = self.add(parent, points, radii, a["color"], None if limb else across, role=a["kind"])
        if a["digits"]:
            self.digits(part, points[-1], min(radii[-1]), length, a)
        if self.v["cover"] == "feathers" and a["kind"] in ("wing", "tail"):
            for i in range(1, n+1):
                p, (width, depth) = _sample(part, i/n)
                r = length*.40/n  # 0.8 of the spacing: neighbouring feathers do not overlap
                if a["kind"] == "tail":
                    # A fan from the tail's end section: feathers rooted along the flat
                    # tail lay inside it and over each other's roots (hidden, no patch).
                    p, (width, depth) = _sample(part, 1.)
                    s = 2*(i-1)/(n-1)-1 if n > 1 else 0.
                    p = _move(p, across, .8*width*s)
                    fan = s*.52
                    if n > 1:
                        r = min(r, .64*width/(n-1))
                else:
                    if _buried(parent, p):
                        continue  # inside the body: its root would interleave body, wing and feather labels
                    fan = -.3*sin(yaw)
                tip = _move(p, _direction(pi+fan, 0), width+length*.18)
                self.add(part, [p, tip], [[r,depth], [r*.32,depth*.4]], self.v["accent"], role="feather")

    def finish(self):
        weight = 1-self.v["plant"]
        for part in self.parts:
            for field in ("points", "radii"):
                part[field] = [[x*weight for x in row] for row in part[field]]
        return {"parts": self.parts}


def build(vector, seed):
    """Construct only the animal contribution to a C17 Plan."""
    v = traits.validate(vector)
    plan = _Plan(v, traits.validate_seed(seed))
    if v["plant"] < 1:
        body = plan.trunk()
        head = plan.axial(body)
        plan.sensors(head)
        for a in v["appendages"]:
            plan.appendages(body, head, a)
    return plan.finish()
