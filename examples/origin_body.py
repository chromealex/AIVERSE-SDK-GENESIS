"""Procedural anatomy of the independent-origin experiment, in metres."""
import numpy as np
from fauna_mesh import unit

X, Y, Z = np.eye(3)
PI = np.pi


def circle(n):
    return np.arange(n) * (2 * PI / n)


def blend(a, b, t):
    t = float(np.clip(t, 0, 1))
    return {a: 1-t, b: t} if 0 < t < 1 else (a if t == 0 else b)


def bezier(a, b, c, d, t):
    u = t[:, None]
    return (1-u)**3*a + 3*u*(1-u)**2*b + 3*u*u*(1-u)*c + u**3*d


def ribbon(mesh, material, path, width, thickness, across, joint, flutes=0):
    """Sweep a lamina. Its outer edges and median vein have extra relief."""
    tangent = unit(np.gradient(path, axis=0))
    up = unit(np.cross(tangent, across))
    span = np.cross(up, tangent)
    a = circle(32)
    u = np.cos(a)
    v = np.sin(a) * (1 + .21*np.exp(-30*u*u) + .09*np.cos(PI*flutes*u))
    strip = (span*np.asarray(width)[:, None])[:, None, :] * u[:, None]
    strip += (up*np.asarray(thickness)[:, None])[:, None, :] * v[:, None]
    mesh.grid(material, path[:, None, :] + strip, joint)


class Form:
    def __init__(self, mesh, traits):
        self.mesh = mesh
        self.length, self.width, self.depth, self.reach = (
            traits[k+"Mm"]*.001 for k in ("length", "width", "depth", "reach"))
        self.paired = traits["bilateral"]
        self.segments = traits["segments"]
        self.count = traits["appendages"]
        self.sensors = traits["sensors"]
        self.feed = traits["feeding"]
        self.limb = traits["limb"]
        self.rays = self.count or max(3, self.segments)
        self.scale = min(self.length, self.width, self.depth)
        self.axis = X if self.paired else Y
        self.cross = Y if self.paired else X
        self.joints = [("root", None, np.zeros(3))]
        self.interval = .76/self.segments

    def axis_point(self, u):
        s = np.sin(PI*(np.asarray(u)-.5))
        if self.paired:
            spine = .11*self.depth*s*(1-s*s)
            return s[..., None]*X*self.length*.5 + spine[..., None]*Y
        return s[..., None]*Y*self.depth*.5

    def skin(self, u, a):
        # Longitude a starts underneath so the UV seam avoids the dorsal markings.
        u, a = np.broadcast_arrays(u, a)
        s, c = np.sin(PI*(u-.5)), np.sin(PI*u)
        groove = np.exp(-13*np.sin(PI*(u-.12)/self.interval)**2)
        relief = 1 - (.07 if self.segments > 1 else 0)*groove*c
        if self.paired:
            r = c**.84 * relief * (1 + .21*s)
            r *= 1 + .036*np.cos(6*a)*c + .05*np.cos(a)*s
            h = -np.cos(a)*r*self.depth*.5
            z = np.sin(a)*r*self.width*.5
            return self.axis_point(u) + h[..., None]*Y + z[..., None]*Z
        lobes = np.cos(self.rays*a)
        r = c**.78 * (.96 - .17*s) * relief
        r *= 1 + .13*c*c*lobes + .026*np.cos(3*self.rays*a)*c
        y = self.depth*(s*.50 + .088*lobes*c**4)
        return (np.cos(a)*r*self.length*.5)[..., None]*X + y[..., None]*Y + (np.sin(a)*r*self.width*.5)[..., None]*Z

    def normal(self, u, a):
        du = self.skin(u+.0001, a) - self.skin(u-.0001, a)
        da = self.skin(u, a+.0001) - self.skin(u, a-.0001)
        return unit(np.cross(du, da))

    def skin_joint(self, u):
        if not self.paired:
            return "core"
        p = np.clip((u-.12)/self.interval-.5, 0, self.segments-1)
        k = int(p)
        return blend(f"section{k}", f"section{k+1}", p-k)

    def anchor(self, u):
        if not self.paired:
            return "core"
        k = int(np.clip((u-.12)/self.interval, 0, self.segments-1))
        return f"section{k}"

    def shell(self):
        if self.paired:
            prev = "root"
            for i in range(self.segments):
                u = .12 + (i+.5)*self.interval
                name = self.anchor(u)
                self.joints.append((name, prev, self.axis_point(u)))
                prev = name
        else:
            self.joints.append(("core", "root", np.zeros(3)))
        u = np.linspace(.001, .999, 112 + 10*self.segments)
        p = self.skin(u[:, None], circle(112))
        self.bottom = p[..., 1].min()
        self.mesh.grid("body", p, [self.skin_joint(t) for t in u])
        # Each shield is a raised fold traced on the underlying shell. Adjacent
        # folds are separated by a flexible strip of exposed skin.
        if self.paired:
            for i in range(self.segments):
                u = .12 + (i+.5)*self.interval
                self.shield(u, .47*self.interval, PI, 1.01, self.anchor(u))
                for sign in (-1, 1):
                    self.pore(u, PI + sign*1.25, self.anchor(u))
        else:
            for a in circle(self.rays):
                self.shield(.676, .246, a, .79*PI/self.rays, "core")
                self.pore(.515, a + PI/self.rays, "core")

    def shield(self, middle, extent, angle, spread, joint):
        t = np.linspace(-.999, .999, 29)[:, None]
        b = circle(48)
        w = (1-t*t)**.48
        offset = w*np.cos(b)
        u = middle + extent*t + .075*extent*offset**2
        a = angle + spread*offset*(1 - .18*t)
        p = self.skin(u, a)
        # Radial from the axis keeps the crest smooth over the segmentation.
        n = unit(p-self.axis_point(u))
        ridge = np.exp(-95*offset**2)
        shell = w*np.sin(b) * (1 + .46*ridge + .075*np.cos(22*offset))
        height = self.scale*(.043*shell + .006)
        self.mesh.grid("plate", p + n*height[..., None], joint)
        u = middle + extent*t[:, 0]*.97
        p = self.skin(u, angle)
        n = unit(p-self.axis_point(u))
        h = self.scale*(.066*np.sqrt(1-(t[:, 0]*.97)**2)+.0045)
        self.mesh.tube("accent", p + n*h[:, None], self.scale*(.002+.01*w[:, 0]), joint, sides=10)

    def pore(self, u, a, joint):
        p, n = self.skin(u, a), self.normal(u, a)
        r = min(.063*self.scale, .13*self.length/(self.segments if self.paired else self.rays))
        up = unit(np.cross(n, self.axis))
        basis = np.stack((n, up, np.cross(n, up)), axis=1)
        self.mesh.ellipsoid("accent", p, [r*.37, r*1.25, r*.8], joint, basis)
        self.mesh.ellipsoid("dark", p+n*r*.26, [r*.2, r*.94, r*.45], joint, basis)

    def eyes(self):
        count = self.sensors
        for i in range(count):
            if self.paired:
                # A median sensor can coexist with opposed lateral pairs.
                if count % 2 and i == count-1:
                    u, a = .846, PI
                else:
                    k = i//2
                    u = .834 - .063*k
                    a = PI + (-1)**i*(1.17+.18*(k % 2))
            else:
                u, a = .765, 2*PI*i/count
            p, n = self.skin(u, a), self.normal(u, a)
            r = self.scale * (.094 if count < 4 else .066)
            if self.paired and count >= 4:
                r = min(r, .044*self.length)
            eye = f"sensor{i}"
            start = p - .53*r*n
            self.joints.append((eye, self.anchor(u), start))
            h = r*(1.72 if self.limb in ("filament", "pad") else .92)
            center = p+n*h
            t = np.linspace(0, 1, 19)
            stalk = start + t[:, None]*(center-start)
            self.mesh.tube("plate", stalk, r*(1.46 - .43*t + .058*np.cos(16*t)), eye)
            self.mesh.ellipsoid("accent", center, [1.045*r]*3, eye)
            lens = center + .29*r*n
            self.mesh.ellipsoid("eye", lens, [.948*r]*3, eye)
            light = unit(n + .38*Y - .15*X)
            self.mesh.ellipsoid("glint", lens + .934*r*light, [.104*r]*3, eye)

    def mantle(self):
        # A continuous pleated surface follows the margin of an absorptive
        # body. Its free edge is wider than its attachment to the dermis.
        folds = self.rays * max(3, 24//self.rays) if not self.paired else 18
        a = circle(12*folds)
        t = np.linspace(-1, 1, 31)[:, None]
        u = .372+.072*t
        p = self.skin(u, a)
        outward = unit(p-self.axis_point(u))
        wave = folds*a + .73*np.sin(self.rays*a) + .77*t
        flare = (1-t*t)**.62
        extent = flare*(.202+.037*np.cos(wave)+.038*np.cos(self.rays*a))-.019
        p += outward*(self.scale*extent)[..., None]
        p += self.axis*(.022*self.scale*flare*np.sin(wave))[..., None]
        self.mesh.grid("membrane", p, [self.skin_joint(v) for v in u[:, 0]])
        # Margin scallops transition from heavy folds to a fine beaded rim.
        for k in range(0, len(a), 12):
            path = p[12:22, k]
            width = self.scale*np.linspace(.015, .003, len(path))
            self.mesh.tube("accent", path, width, self.anchor(.372), sides=9)

    def mouth(self):
        pole = self.axis_point(1.)
        joint = "intake"
        axis = self.axis
        self.joints.append((joint, self.anchor(1.), pole))
        r = self.scale*(.19 if self.feed in ("filter", "absorb") else .15)
        a = circle(56)
        radial = np.cos(a)[:, None]*self.cross + np.sin(a)[:, None]*Z
        # The inward curl surrounds a dark recessed surface at the pole.
        t = np.linspace(-1.3, 2.85, 24)[:, None]
        lobes = 4 if self.paired else self.rays
        width = r*(.90 + .255*np.cos(t)) * (1+.075*np.cos(lobes*a))
        lip = pole + radial*width[..., None] + r*(.30+.68*np.sin(t))[..., None]*axis
        self.mesh.grid("ventral", lip, joint)
        self.mesh.ellipsoid("dark", pole+.49*r*axis, [.25*r, .79*r, .79*r], joint,
                            np.stack((axis, self.cross, Z), axis=1))
        n = {"filter": 18, "graze": 4, "absorb": 12, "hunt": 2}[self.feed]
        if not self.paired:
            n = self.rays*{"filter": 3, "absorb": 4}.get(self.feed, 1)
        t = np.linspace(0, 1, 21)
        for a in circle(n):
            d = self.cross*np.cos(a)+Z*np.sin(a)
            across = -self.cross*np.sin(a)+Z*np.cos(a)
            start = pole + r*(d*.91 + axis*.63)
            if self.feed == "filter":
                path = bezier(start, start+.72*r*axis, start+r*(2.5*axis+.27*d),
                              start+r*(2.65*axis+1.1*d), t)
                self.mesh.tube("membrane", path, r*(.071-.058*t), joint, sides=10)
                # The comb teeth remain separated at the end of each tuft.
                for k in (6, 9, 12, 15, 18):
                    end = path[k]+r*(.46*d+.33*axis)
                    self.mesh.tube("accent", [path[k], end], r*np.array([.032, .007]), joint, sides=7)
            elif self.feed == "hunt":
                path = bezier(start, start+r*(2.2*axis+.85*d), start+r*(3.25*axis-.28*d),
                              start+r*(3*axis-.88*d), t)
                ribbon(self.mesh, "plate", path, r*(.44-.425*t), r*(.32-.30*t), across, joint)
                for k in (6, 9, 12, 15):
                    end = path[k]+r*((.36-.012*k)*axis-.46*d)
                    self.mesh.tube("ventral", [path[k], end], r*np.array([.10, .009]), joint)
            elif self.feed == "graze":
                path = bezier(start, start+r*axis*.6, start+r*(1.1*axis-.08*d),
                              start+r*(1.33*axis-.52*d), t)
                w = r*(.52+.22*np.sin(PI*t)-.18*t)
                ribbon(self.mesh, "plate", path, w, r*(.22-.19*t), across, joint, flutes=5)
            else:
                h = 1.03+.23*np.cos(3*a)
                path = bezier(start, start+r*(.38*d+.28*axis),
                              start+r*(.69*d+.74*h*axis), start+r*(.44*d+h*axis), t)
                w = r*(.19+.078*np.sin(PI*t)-.157*t)
                ribbon(self.mesh, "membrane", path, w, .71*w, across, joint)
                self.mesh.ellipsoid("accent", path[-1], [.081*r]*3, joint)

    def supports(self, base, out, sweep, radius, parent, index):
        """Two articulated spans, with the ground contact shared by all tips."""
        reach, r = self.reach, radius
        pad = self.limb == "pad"
        outward = out*(.37 if pad else .62)*reach
        high = reach*(.05 if pad else .27)
        bend = base + .79*outward + high*Y + .15*reach*sweep
        foot = base + outward + .19*reach*sweep
        foot[1] = self.bottom - reach*(.38 if pad else .67) + .4*r
        upper, lower = f"arm{index}", f"tip{index}"
        self.joints.extend([(upper, parent, base), (lower, upper, bend)])
        t = np.linspace(0, 1, 29)
        arc = Y*reach*(.012 if pad else .047)
        first = bezier(base, base+.33*(bend-base)+arc, bend-.33*(bend-base)+arc, bend, t)
        second = bezier(bend, bend+.13*outward-.18*reach*Y,
                        foot-.17*outward+.23*reach*Y, foot, t)
        self.mesh.tube("membrane", first, r*(1.32-.53*t+.145*np.sin(PI*t)), upper, sides=24)
        self.mesh.tube("plate", second, r*(.81-.44*t+.16*np.sin(2*PI*t)+.042*np.sin(40*t)), lower, sides=24)
        self.mesh.ellipsoid("accent", bend, [.88*r]*3, lower)
        self.mesh.ellipsoid("plate", base, [1.42*r]*3, upper)
        if pad:
            basis = np.stack((out, Y, sweep), axis=1)
            self.mesh.ellipsoid("ventral", foot, r*np.array([1.45, .4, 1.15]), lower, basis)
            for k in (-1, 0, 1):
                p = foot + r*(1.07*out+.62*k*sweep)
                self.mesh.ellipsoid("accent", p, r*np.array([.71, .31, .33]), lower, basis)
        else:
            for d in (-1, 1):
                end = foot+r*(1.45*out+.41*d*sweep-.35*Y)
                path = bezier(foot, foot+.42*r*out, end-.31*r*out, end, t)
                self.mesh.tube("dark", path, r*(.38-.33*t), lower, sides=12)

    def soft_arm(self, base, out, sweep, radius, parent, index):
        t = np.linspace(0, 1, 43)
        reach, r = self.reach, radius
        across = unit(sweep)
        if self.limb == "paddle":
            path = bezier(base, base+.28*reach*out, base+reach*(.54*out+.24*sweep-.33*Y),
                          base+reach*(.82*out+.49*sweep-.18*Y), t)
        else:
            path = base + reach*(t[:, None]*out*.86 +
                       (.16*np.sin(1.84*PI*t))[:, None]*Y +
                       (.19*np.sin(PI*t))[:, None]*sweep)
        upper, lower = f"arm{index}", f"tip{index}"
        self.joints.extend([(upper, parent, base), (lower, upper, path[21])])
        joints = [blend(upper, lower, (v-.36)/.28) for v in t]
        self.mesh.ellipsoid("plate", base, [1.17*r]*3, upper)
        if self.limb == "paddle":
            w = r*(.69*(1-t) + 2.24*np.sin(PI*t**1.45)**.75 + .06)
            d = r*(.54-.52*t)
            ribbon(self.mesh, "membrane", path, w, d, across, joints, flutes=6)
            # Raised rays on the blade follow its curvature and taper to the edge.
            normal = unit(np.cross(np.gradient(path, axis=0), across))
            span = np.cross(normal, unit(np.gradient(path, axis=0)))
            for f in (-.68, 0., .68):
                rib = path + span*(w*f)[:, None] + normal*(d*np.sqrt(1-f*f))[:, None]
                self.mesh.tube("accent", rib, r*(.11-.095*t), joints, sides=9)
        else:
            width = r*(1.08-t)*(1+.058*np.cos(66*t))
            self.mesh.tube("membrane", path, width, joints, sides=20)
            for k in range(9, 40, 4):
                for sign in (-1, 1):
                    end = path[k]+reach*(.14*out+sign*.092*sweep)
                    twig = bezier(path[k], path[k]+.067*reach*sign*sweep, end-.08*reach*out, end, t[::6])
                    self.mesh.tube("accent", twig, r*(.23-.208*t[::6]), joints[k], sides=8)

    def appendages(self):
        if self.count == 0:
            return
        for i in range(self.count):
            if self.paired:
                pairs = self.count//2
                f = (i//2)/(pairs-1)-.5 if pairs > 1 else 0
                sign = (-1)**i
                u, a = .5+.51*f, sign*1.25
                out = sign*Z
                sweep = X if f > .11 and self.limb == "strut" else -X
                gap = self.length*.67/pairs
            else:
                u, a = .44, i*2*PI/self.count
                out = np.cos(a)*X + np.sin(a)*Z
                sweep = -np.sin(a)*X + np.cos(a)*Z
                gap = self.width*PI/self.count
            thickness = {"pad": .24, "strut": .136, "paddle": .104, "filament": .064}[self.limb]
            r = min(self.scale*.155, self.reach*thickness, gap*(.174 if self.limb=="paddle" else .28))
            base = self.skin(u, a) - .42*r*out
            method = self.supports if self.limb in ("pad", "strut") else self.soft_arm
            method(base, out, sweep, r, self.anchor(u), i)


# GPU-TWIN: exempt — offline asset construction outside the simulation loop.
def build(mesh, traits):
    """Populate an empty Mesh and return parent-first metric joint pivots."""
    form = Form(mesh, traits)
    form.shell()
    if form.feed == 'absorb':
        form.mantle()
    form.eyes()
    form.mouth()
    form.appendages()
    arrays = [p for group in mesh.parts.values() for p, *_ in group]
    low = np.min([p.min(axis=0) for p in arrays], axis=0)
    high = np.max([p.max(axis=0) for p in arrays], axis=0)
    offset = .5*(low + high)
    offset[1] = low[1]
    for p in arrays:
        p -= offset
    return [(name, parent, pivot-offset) for name, parent, pivot in form.joints]
