"""Spacecraft of the Moon that the lunar demo never had: small stations, hoppers and rovers, and what is left of the crashed ones.

    python3 tools/craft/skins.py luna_9 [model ...]          # painted, docs/craft.md

Sizes come from the sources named in examples/craft/moon.json; where nothing was published a part follows photographs and the card
says so. Nobody has seen the wrecks from near: they are laid out for the kind of craft and the kind of fall.
The larger landers and rovers are built by tools/reproduce/lunar/hardware and only painted here.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import math
import random

import bmesh
from mathutils import noise

import instruments
import landers
import rovers
from kit import TAU, Craft, V, aim, move, polar, turn

X, Y, Z = V((1, 0, 0)), V((0, 1, 0)), V((0, 0, 1))


# --- standing craft -----------------------------------------------------------
def station(name, booms):
    """The automatic lunar station of Luna 9 and 13: an egg 58 cm across that four petals set upright."""
    m = Craft(name)
    R, y = .29, .27
    shell = [(R * math.sin(t), y - R * .92 * math.cos(t)) for t in [TAU / 4 * k / 10 for k in range(11)]]
    m.lathe("alloy", shell, 56, crease=60)
    m.lathe("darkgrey", [(R, y), (R + .008, y), (R + .008, y + .022), (R - .01, y + .03)], 56)
    m.bolts("steel", (0, y + .024, 0), Y, R - .006, 28, .004)
    # The deck under the petals: thermal blanket, hatch, plugs.
    m.lathe("cream", [(R - .01, y + .03), (.20, y + .075), (.10, y + .095), (0, y + .10)], 56, crease=60)
    m.lathe("grey", [(.085, y + .094), (.085, y + .115), (.07, y + .12), (0, y + .12)], 40)
    for i in range(6):
        a = TAU * i / 6 + .3
        m.tube("dark", polar(.17, a, y + .08), polar(.17, a, y + .105), .013, n=14)
        m.pipe("webbing", [polar(.17, a, y + .105), polar(.13, a + .2, y + .135), polar(.08, a + .3, y + .115)], .004, 6, bend=.03)
    # Petals: quarters of the upper shell, hinged at the equator and lying on the ground.
    for i in range(4):
        a = TAU * (i + .5) / 4
        with m.at(turn(a, "Y") @ move(0, y + .01, R + .012) @ turn(3.02, "X")):
            for lift, material in ((0, "alloy"), (.007, "white")):
                bm = bmesh.new()
                rows = []
                for j in range(13):
                    t = j / 12 * TAU / 4
                    wide = (TAU / 8 - .03) * (1 - .25 * (j / 12) ** 3)
                    r = (R - lift) * math.cos(t * .93)
                    rows.append([bm.verts.new((r * math.sin(wide * u / 6), (R * 1.08 - lift) * math.sin(t), r * math.cos(wide * u / 6) - R)) for u in range(-6, 7)])
                for p, q in zip(rows, rows[1:]):
                    for u in range(12):
                        f = (p[u], p[u + 1], q[u + 1], q[u])
                        bm.faces.new(f if lift == 0 else f[::-1])
                m.add(material, bm, 60.)
            for s in (-1, 1):
                m.pipe("steel", [(s * R * .70 * math.cos(t * .93), R * 1.08 * math.sin(t), R * .72 * math.cos(t * .93) - R) for t in [k / 8 * 1.45 for k in range(9)]], .005, 6)
        m.tube("steel", polar(R + .012, a, y + .01) - V((math.cos(a), 0, -math.sin(a))) * .06, polar(R + .012, a, y + .01) + V((math.cos(a), 0, -math.sin(a))) * .06, .011, n=14)
    # Four whips of 75 cm with the brightness standards that hang from them.
    for i in range(4):
        a = TAU * (i + .5) / 4
        foot = polar(.21, a, y + .075)
        m.tube("darkgrey", foot, foot + polar(.02, a, .05), .012, n=14)
        tip = foot + polar(.26, a, .70)
        m.pipe("steel", [foot + (tip - foot) * t + polar(.05 * t * t, a) for t in (0, .25, .5, .75, 1)], .0035, 6)
        if i < 3:
            q = foot + (tip - foot) * .62
            m.pipe("webbing", [q, q - Y * .16], .0018, 5)
            m.tube("white", q - Y * .22, q - Y * .16, .014, n=14)
            for k in (.175, .195):
                m.tube("black", q - Y * (k + .008), q - Y * k, .0146, n=14)
    # The camera: a pressurised tube with a turning head and a slit for the mirror.
    m.tube("alloy", (0, y + .12, 0), (0, y + .30, 0), .040, n=30)
    m.tube("darkgrey", (0, y + .30, 0), (0, y + .325, 0), .045, n=30)
    m.tube("alloy", (0, y + .325, 0), (0, y + .40, 0), .038, n=30)
    m.box("black", (0, y + .362, .034), (.012, .024, .007), .003)
    m.lathe("alloy", [(.038, y + .40), (.030, y + .414), (0, y + .418)], 30)
    for i in range(3):                                  # two-faced mirrors give strips of stereo view
        a = TAU * i / 3 + .2
        q = polar(.15, a, y + .20)
        m.pipe("steel", [polar(.16, a, y + .08), q], .004, 6)
        m.box("steel", q + Y * .035, (.018, .04, .003), .001, turn(a + .4, "Y"))
    if booms:
        for s in (-1, 1):
            root = V((s * .27, y + .05, .05))
            end = V((s * 1.55, .10, .55))
            elbow = (root + end) / 2 + Y * .16
            m.pipe("alloy", [root, elbow, end], .012, 10, bend=.2)
            for t in (.3, .5, .7):
                q = root + (end - root) * t + Y * .16 * (1 - abs(2 * t - 1))
                m.pipe("steel", [q + Y * .02, q - Y * .02], .017, 8)
            m.pipe("webbing", [root - Y * .02, elbow - Y * .035, end + Y * .02], .004, 6, bend=.2)
            if s < 0:                                   # penetrometer: a tube with a powder charge that drives a cone in
                m.tube("darkgrey", end - Y * .06, end + Y * .09, .030, n=24)
                m.lathe("steel", [(.045, .0), (.045, .012), (.03, .016), (0, .016)], 28, (end.x, .03, end.z))
                m.tube("steel", (end.x, -.03, end.z), end, .009, n=12)
                m.tube("orange", end + Y * .09, end + Y * .11, .02, n=16)
            else:                                       # densitometer: gamma source and three counters in a flat case
                m.box("grey", (end.x, .038, end.z), (.075, .034, .045), .010)
                m.box("steel", (end.x, .075, end.z), (.03, .008, .03), .004)
                m.box("yellow", (end.x + .05, .0735, end.z), (.014, .0015, .014), 0)
    return m


def wheel(m, c, side, R, w, spokes, cleats, material="alloy", cleat=.006):
    c = V(c)
    m.lathe(material, [(R - .006, -w), (R, -w), (R, w), (R - .006, w)], 40, c, X)
    for s in (-1, 1):
        m.ring(material, c + X * s * w, R - .004, .004, X, 36, 6)
    m.lathe("darkgrey", [(0, w * .7), (R * .24, w * .7), (R * .28, w * .4), (R * .28, -w * .5), (0, -w * .5)], 24, c, X * side)
    for i in range(spokes):
        a = TAU * i / spokes
        for s in (-.5, .5):
            m.pipe(material, [rovers.around(c, R * .25, a, s * w), rovers.around(c, R * .62, a + .16, s * w), rovers.around(c, R - .005, a, s * w)], .004, 6, flat=(w * .22, .0025))
    for i in range(cleats):
        with m.at(move(c) @ turn(TAU * i / cleats, "X")):
            m.box(material, (0, R + cleat / 2, 0), (w, cleat / 2 + .001, .0016), .0007, segments=1)


def lev_1():
    """LEV-1: 26 x 30 x 30 cm folded, 2.1 kg; hops on a sprung pad and steers with two wheels."""
    m = Craft("lev_1")
    m.lathe("alloy", [(0, 0), (.085, 0), (.09, .006), (.09, .012), (.03, .018), (0, .018)], 40)
    for i in range(3):
        a = TAU * i / 3
        m.tube("steel", polar(.035, a, .015), polar(.035, a, .085), .005, n=10)
    m.pipe("steel", [polar(.024, k * TAU / 10, .02 + .06 * k / 50) for k in range(51)], .0022, 6)
    m.box("grey", (0, .092, 0), (.10, .008, .10), .004)
    m.quilt("amber", (.088, .058, .095), (0, .158, 0), cell=.02, puff=.004, crumple=.004, round_=.015)
    with m.at(move(0, .232, 0)):
        m.solar(.115, .12, 4, 5, back="white", gap=.003, thick=.005)
    for s in (-1, 1):
        wheel(m, (s * .135, .083, 0), s, .078, .012, 6, 24, "alloy", .005)
        m.tube("dark", (s * .085, .10, 0), (s * .125, .085, 0), .014, n=16)
        with m.at(move(0, .15, s * .102) @ turn(s * TAU / 4, "X")):
            m.solar(.07, .035, 4, 2, back="white", gap=.003, thick=.003)
        m.box("darkgrey", (.03, .205, s * .108), (.014, .012, .012), .003)      # cameras fore and aft
        m.lathe("glass", [(0, .003), (.007, 0)], 14, (.03, .205, s * .1205), (0, 0, s))
    for x, z, h in ((-.09, -.09, .13), (.09, -.09, .10)):
        m.tube("white", (x, .235, z), (x, .25, z), .008, n=12)
        m.pipe("steel", [(x, .25, z), (x, .25 + h, z)], .0018, 6)
    m.lathe("white", [(0, 0), (.022, 0), (.022, .008), (.012, .012), (0, .012)], 24, (.07, .238, .08))
    return m


def lev_2(name="lev_2"):
    """SORA-Q: a ball of 78 mm that opens, its two halves become wheels."""
    m = Craft(name)
    R, gap = .039, .021
    for s in (-1, 1):
        profile = [(R * math.cos(t), gap + R * math.sin(t)) for t in [TAU / 4 * k / 12 for k in range(13)]]
        inner = [(r * .93, h - .0015) for r, h in profile][::-1]
        m.lathe("alloy", profile, 56, (0, R, 0), X * s, 50.)
        m.lathe("darkgrey", inner, 56, (0, R, 0), X * s, 60.)
        m.lathe("alloy", [(R * .93, gap - .0015), (R, gap)], 56, (0, R, 0), X * s)
        for i in range(12):                             # grooves grip the sand
            a = TAU * i / 12
            m.pipe("darkgrey", [rovers.around((0, R, 0), R * math.cos(t) + .0010, a, s * (gap + R * math.sin(t))) for t in [.95 * k / 10 for k in range(11)]], .0009, 5)
        m.tube("dark", (0, R, 0), (s * gap, R, 0), .009, n=20)
    m.box("dark", (0, R, 0), (.0165, .015, .019), .003)
    m.box("orange", (0, R + .017, -.004), (.010, .0022, .012), .001)
    m.pipe("grey", [(0, R + .012, .004), (0, R + .024, .014)], .003, 8)
    m.box("darkgrey", (0, R + .028, .018), (.009, .0075, .007), .002)
    m.lathe("glass", [(0, .002), (.0045, 0)], 16, (0, R + .028, .0252), Z)
    m.pipe("alloy", [(0, R - .006, -.016), (0, .014, -.045), (0, .003, -.062)], .003, 8, bend=.01, flat=(.007, .0012))
    return m


def box_rover(name, half, wheel_r, wheel_w, base, track, skin, deck):
    """The common part of the small four-wheeled rovers."""
    m = Craft(name)
    hx, hy, hz = half
    y = wheel_r + .02 + hy
    if skin in ("gold", "silverfoil"):
        m.quilt(skin, half, (0, y, 0), cell=.022, puff=.004, crumple=.005, round_=.018)
    else:
        m.box(skin, (0, y, 0), half, .012)
        for s in (-1, 1):
            m.box("darkgrey", (s * (hx + .001), y, 0), (.003, hy * .6, hz * .75), .002)
    m.box(deck, (0, y + hy + .010, 0), (hx, .005, hz), .002)
    for s in (-1, 1):
        m.pipe("alloy", [(s * (hx + .018), wheel_r + .03, base), (s * (hx + .018), y, .35 * base), (s * (hx + .018), y, -.35 * base), (s * (hx + .018), wheel_r + .03, -base)],
               .009, 8, bend=.04, flat=(.006, .011))
        m.tube("grey", (s * (hx - .002), y, 0), (s * (hx + .03), y, 0), .018, n=20)
        for z in (-base, base):
            m.tube("dark", (s * (hx + .012), wheel_r + .012, z), (s * track, wheel_r, z), .016, n=16)
            wheel(m, (s * track, wheel_r, z), s, wheel_r, wheel_w, 8, 18)
    return m, y


def jinchan():
    """The small rover of Chang'e 6, about 5 kg. Its size was not published: taken from the photographs beside people."""
    m, y = box_rover("jinchan", (.11, .055, .17), .062, .026, .125, .165, "gold", "alloy")
    with m.at(move(0, y + .068, -.03)):
        m.solar(.105, .12, 4, 5, back="white", gap=.003, thick=.004)
    for x in (-.045, .045):
        m.box("darkgrey", (x, y + .035, .176), (.018, .016, .014), .004)
        m.tube("dark", (x, y + .035, .188), (x, y + .035, .202), .010, n=18)
        m.lathe("glass", [(0, .002), (.008, 0)], 16, (x, y + .035, .2025), Z)
    m.box("red", (0, y - .02, .1755), (.03, .02, .008), .001)
    for s in (-1, 1):
        m.pipe("steel", [(s * .085, y + .062, -.15), (s * .10, y + .24, -.17)], .002, 6)
        m.tube("white", (s * .085, y + .058, -.15), (s * .085, y + .075, -.15), .008, n=12)
    return m


def mapp():
    """MAPP of Lunar Outpost: 45 x 38 x 40 cm, 10 kg, four wheels."""
    m, y = box_rover("mapp", (.115, .065, .185), .078, .032, .142, .158, "white", "dark")
    with m.at(move(0, .295, -.02)):
        m.solar(.125, .165, 4, 6, back="grey", gap=.003, thick=.005)
    for s in (-1, 1):
        m.pipe("alloy", [(s * .09, y + .065, -.12), (s * .10, .285, -.14)], .006, 8)
        m.pipe("alloy", [(s * .09, y + .065, .10), (s * .10, .285, .10)], .006, 8)
        m.box("darkgrey", (s * .05, y + .02, .190), (.022, .018, .014), .004)
        m.lathe("glass", [(0, .003), (.012, 0)], 18, (s * .05, y + .02, .2045), Z)
        m.pipe("steel", [(s * .105, .30, -.17), (s * .105, .40, -.17)], .003, 8)
        m.tube("white", (s * .105, .34, -.17), (s * .105, .40, -.17), .006, n=12)
    m.box("black", (0, y - .03, .188), (.03, .015, .010), .003)
    m.box("orange", (0, y + .045, .1865), (.07, .006, .001), 0)
    m.box("silverfoil", (0, y, -.188), (.08, .045, .004), .002)
    return m


def yaoki():
    """YAOKI of Dymon: half a kilogram, two wheels, runs whichever way up it lands."""
    m = Craft("yaoki")
    R = .05
    m.box("white", (0, R, 0), (.040, .020, .040), .008)
    m.box("alloy", (0, R, .02), (.043, .010, .026), .004)
    for s in (-1, 1):
        m.lathe("white", [(R - .004, -.016), (R, -.014), (R, .010), (R - .008, .017), (R * .45, .020), (R * .4, .024), (0, .024)], 48, (s * .058, R, 0), X * s)
        m.lathe("grey", [(0, -.004), (R - .008, -.004), (R - .004, -.016)], 48, (s * .058, R, 0), X * s)
        for i in range(14):
            with m.at(move(s * .058, R, 0) @ turn(TAU * i / 14, "X")):
                m.box("white", (s * -.001, R + .002, 0), (.013, .003, .0022), .001, segments=1)
        for i in range(5):
            q = rovers.around((s * .058, R, 0), R * .68, TAU * i / 5, s * .0185)
            m.tube("dark", q, q + X * s * .0012, .008, n=18, bevel=.05)
    m.box("dark", (0, R, .049), (.020, .012, .004), .002)
    m.lathe("glass", [(0, .003), (.007, 0)], 18, (0, R, .0535), Z)
    m.pipe("alloy", [(0, R, -.036), (0, R - .012, -.075), (0, .006, -.098)], .003, 8, bend=.02, flat=(.012, .0015))
    m.box("red", (.018, R + .0205, -.015), (.006, .0006, .006), 0)
    return m


def grace():
    """Micro Nova hopper: about 70 cm high, a small cousin of Athena; four legs, tanks and nozzles in an open frame."""
    m = Craft("grace")
    hexagon = [polar(.20, TAU * k / 6) for k in range(6)]
    for y0 in (.24, .52):
        m.prism("alloy", [(p.x, p.z) for p in hexagon], y0, y0 + .014, .004)
    for i, p in enumerate(hexagon):
        q = hexagon[(i + 1) % 6]
        m.pipe("alloy", [p + Y * .25, p + Y * .52], .009, 8)
        m.pipe("steel", [p + Y * .25, q + Y * .52], .004, 6)
    for i in range(3):
        a = TAU * i / 3 + .5
        m.ball("titanium" if i else "alloy", polar(.095, a, .385), .080, 28)
        m.pipe("steel", [polar(.095, a, .30), polar(.05, a, .27), (0, .245, 0)], .004, 6, bend=.02)
    m.quilt("silverfoil", (.115, .06, .115), (0, .60, 0), cell=.025, puff=.004, crumple=.005, round_=.02)
    for i in range(6):
        a = TAU * (i + .5) / 6
        with m.at(turn(a, "Y") @ move(0, .385, .180) @ turn(TAU / 4, "X")):
            if i % 2 == 0:
                m.solar(.085, .115, 3, 4, back="white", gap=.003, thick=.003)
    m.nozzle((0, .235, 0), .014, .045, .085, "dark", rings=2)
    for i in range(4):
        a = TAU * (i + .5) / 4
        hip, foot = polar(.19, a, .27), polar(.33, a, .02)
        m.tube("alloy", hip, foot + Y * .02, .013, .010, n=16)
        m.tube("steel", polar(.19, a, .52), hip * .45 + foot * .55, .006, n=10)
        m.lathe("alloy", [(0, -.002), (.045, -.002), (.05, .006), (.05, .012), (.02, .018), (0, .02)], 28, (foot.x, 0, foot.z))
        landers.thruster(m, tuple(polar(.205, a, .50)), polar(1, a), .018)
    m.box("darkgrey", (.06, .68, .06), (.03, .025, .035), .006)
    m.lathe("glass", [(0, .003), (.016, 0)], 20, (.06, .68, .0955), Z)
    m.box("gold", (-.07, .285, .13), (.045, .03, .03), .006)
    m.tube("dark", (.09, .66, -.07), (.09, .70, -.07), .02, n=18)
    m.pipe("steel", [(-.08, .66, -.08), (-.08, .80, -.08)], .003, 6)
    return m


# --- wrecks -------------------------------------------------------------------
class Scrap:
    """Torn sheets, bent struts, shards of tanks and rags of foil, each lying on flat ground."""

    def __init__(self, name, seed):
        self.m, self.rng = Craft(name), random.Random(seed)

    def ground(self, r0, r1):
        r = math.sqrt(self.rng.uniform(r0 * r0, r1 * r1))
        return polar(r, self.rng.uniform(0, TAU))

    def lay(self, material, points, faces, at, crease=30.):
        """Turns a piece at random, lets it lie on its lowest point a little sunk in the soil."""
        r = self.rng
        rot = turn(r.uniform(0, TAU), "Y") @ turn(r.gauss(0, .30), "X") @ turn(r.gauss(0, .30), "Z")
        p = [rot @ V(q) for q in points]
        low = min(q.y for q in p)
        high = max(q.y for q in p)
        sink = low + (high - low) * r.uniform(.05, .22)
        bm = bmesh.new()
        v = [bm.verts.new(q + at - Y * sink) for q in p]
        for f in faces:
            bm.faces.new([v[i] for i in f])
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
        self.m.add(material, bm, crease)

    def sheet(self, material, w, d, at, bend=.5, dent=.12, thick=.004, back=None, curl=0.):
        """A torn panel: ragged rim, one or two folds, dents. `curl`: radius of the tank or barrel it was a part of."""
        r = self.rng
        n = 14
        s = V((r.uniform(0, 99), r.uniform(0, 99), r.uniform(0, 99)))
        fold, way, where = r.uniform(-1, 1) * bend, r.uniform(0, TAU), r.uniform(-.2, .2)
        size = max(w, d)

        def point(i, j):
            u, v = i / n - .5, j / n - .5
            ragged = 1 + .22 * noise.noise(s + V((math.cos(math.atan2(v, u)) * 2.2, math.sin(math.atan2(v, u)) * 2.2, 0)))
            x, z = u * w * ragged, v * d * ragged
            q = V((x, 0, z)) * (4.5 / size)
            y = dent * size * (noise.noise(q + s) * .55 + .28 * (1 - 3 * abs(noise.noise(q * 1.7 + s))) + .12 * noise.noise(q * 4 + s))
            t = (x * math.cos(way) + z * math.sin(way)) / size - where
            y += max(0, t) * fold * size * 1.4
            if curl:
                y += math.sqrt(max(curl * curl - x * x, (curl * .3) ** 2)) - curl
            return V((x, y, z))
        top = [point(i, j) for j in range(n + 1) for i in range(n + 1)]
        low = [p - Y * thick for p in top]
        a = lambda i, j: j * (n + 1) + i
        N = len(top)
        up, down, rim = [], [], []
        for j in range(n):
            for i in range(n):
                up.append((a(i, j), a(i + 1, j), a(i + 1, j + 1), a(i, j + 1)))
                down.append(tuple(N + k for k in up[-1][::-1]))
        for i in range(n):
            for p, q in ((a(i, 0), a(i + 1, 0)), (a(i + 1, n), a(i, n)), (a(0, i + 1), a(0, i)), (a(n, i), a(n, i + 1))):
                rim.append((p, q, N + q, N + p))
        self.lay(material, top + low, up + down + rim, at)

    def strut(self, material, length, r, at):
        g = self.rng
        way = g.uniform(0, TAU)
        d, side = V((math.cos(way), 0, math.sin(way))), V((-math.sin(way), 0, math.cos(way)))
        kink = g.uniform(-.30, .30) * length
        p = [at - d * length / 2 + Y * r * .6, at + side * kink * .8 + Y * (r + abs(kink) * g.uniform(.0, .5)), at + d * length / 2 + side * kink * .3 + Y * r * .5]
        self.m.pipe(material, p, r, 10, bend=length * .12)
        if g.random() < .5:
            self.m.lathe("steel", [(0, -.02), (r * 1.7, -.02), (r * 1.7, .02), (0, .02)], 16, p[0], d)

    def rag(self, material, size, at):
        """A ball of torn blanket."""
        r = self.rng
        with self.m.at(move(at + Y * size * .16) @ turn(r.uniform(0, TAU), "Y") @ turn(r.gauss(0, .3), "X")):
            self.m.quilt(material, (size * r.uniform(.4, .6), size * r.uniform(.12, .22), size * r.uniform(.3, .5)),
                         cell=size / 16, puff=size * .06, crumple=size * .06, seed=r.uniform(0, 50), round_=size * .2)

    def bottle(self, material, r0, at):
        """A small tank, dented on one side."""
        bm = bmesh.new()
        bmesh.ops.create_uvsphere(bm, u_segments=32, v_segments=20, radius=r0)
        s, way = V((self.rng.uniform(0, 50), 3, 5)), V((self.rng.gauss(0, 1), .6, self.rng.gauss(0, 1))).normalized()
        for v in bm.verts:
            n = v.co.normalized()
            hit = max(0., n.dot(way) - .55) / .45
            v.co -= n * r0 * (.55 * hit * hit + .05 * abs(noise.noise(n * 3 + s)))
        self.m.add(material, bm, 60., move(at + Y * r0 * .72))
        self.m.tube("steel", at + Y * r0 * .7 + X * r0 * .95, at + Y * r0 * .7 + X * r0 * 1.25, r0 * .12, n=12)

    def wire(self, size, at):
        r = self.rng
        p = [at + V((r.gauss(0, size * .4), .006 + abs(r.gauss(0, size * .10)), r.gauss(0, size * .4))) for _ in range(6)]
        self.m.pipe("webbing", p, .004, 6, bend=size * .2)


def wreck_probe():
    """What a probe of a few hundred kilograms leaves at 2.6 km/s: nearly nothing whole, small torn pieces."""
    s = Scrap("wreck_probe", 7)
    for k in range(9):
        w = s.rng.uniform(.16, .52)
        s.sheet(("alloy", "alloy", "white", "darkgrey", "grey")[k % 5], w, w * s.rng.uniform(.4, .9), s.ground(.1, 1.7), .7, .16)
    for k in range(3):
        s.sheet("cells", .34, .22, s.ground(.3, 1.8), .3, .05, .005)
    for k in range(7):
        s.strut(("alloy", "steel", "titanium")[k % 3], s.rng.uniform(.25, .8), s.rng.uniform(.008, .016), s.ground(.1, 1.8))
    for k in range(4):
        s.rag(("silverfoil", "gold", "blackfoil")[k % 3], s.rng.uniform(.14, .30), s.ground(.2, 1.7))
    s.bottle("titanium", .11, V((.45, 0, -.35)))
    for k in range(4):
        s.wire(.3, s.ground(.2, 1.2))
    return s.m


def wreck_small():
    """The same for a satellite of a few tens of kilograms."""
    s = Scrap("wreck_small", 21)
    for k in range(6):
        w = s.rng.uniform(.07, .22)
        s.sheet(("alloy", "grey", "alloy", "darkgrey")[k % 4], w, w * s.rng.uniform(.5, .9), s.ground(.03, .6), .7, .16, .003)
    for k in range(2):
        s.sheet("cells", .17, .11, s.ground(.1, .6), .3, .05, .003)
    for k in range(4):
        s.strut("alloy", s.rng.uniform(.12, .34), .006, s.ground(.05, .6))
    for k in range(3):
        s.rag(("gold", "silverfoil")[k % 2], s.rng.uniform(.08, .15), s.ground(.1, .6))
    s.wire(.14, s.ground(.05, .3))
    return s.m


def wreck_stage():
    """A rocket stage: skins of tanks 4 to 7 m across, stringers, a pressure bottle, the throat of the engine."""
    s = Scrap("wreck_stage", 11)
    for k in range(9):
        w = s.rng.uniform(.7, 2.1)
        s.sheet(("alloy", "white", "alloy", "steel")[k % 4], w, w * s.rng.uniform(.45, .9), s.ground(.3, 4.2), .55, .11, .008, curl=3.3)
    for k in range(9):
        s.strut(("alloy", "steel")[k % 2], s.rng.uniform(.6, 2.2), s.rng.uniform(.016, .035), s.ground(.3, 4.3))
    for at in ((1.2, 0, .8), (-1.9, 0, 1.7)):
        s.bottle("titanium", .30, V(at))
    for k in range(5):
        s.rag(("cream", "amber", "silverfoil")[k % 3], s.rng.uniform(.3, .6), s.ground(.4, 4))
    with s.m.at(move(-.6, .20, -.9) @ turn(1.35, "X") @ turn(.5, "Z")):
        s.m.nozzle((0, .2, 0), .13, .36, .55, "dark", rings=3)
    for k in range(4):
        s.wire(.8, s.ground(.3, 3))
    return s.m


def wreck_lander():
    """A lander that fell slowly enough for large pieces: a crushed body on its side, legs torn off, tanks."""
    s = Scrap("wreck_lander", 5)
    m = s.m
    with m.at(move(0, .24, 0) @ turn(.22, "X") @ turn(-.30, "Z")):
        ring = [polar(.85 * (1 + .16 * noise.noise(V((k * .9, 2, 0)))), TAU * k / 8, 0) for k in range(8)]
        top = [polar(.62 * (1 + .30 * noise.noise(V((k * .8, 9, 0)))), TAU * k / 8 + .12, 0) for k in range(8)]
        m.blanket("gold", [(p.x, p.z) for p in ring], -.18, .42, [(p.x + .14, p.z - .1) for p in top], cell=.035, puff=.02, crumple=.036, seed=3, round_=.06)
        for k in range(8):
            m.pipe("alloy", [ring[k] + Y * -.18, ring[(k + 1) % 8] + Y * -.17], .022, 8)
        for k in (1, 4, 6):
            m.pipe("alloy", [top[k] + V((.14, .38, -.1)), top[k] * 1.1 + V((.2, .72, 0)), top[k] * 1.6 + V((.3, .80, .2))], .018, 8, bend=.1)
    for k in range(3):
        at = s.ground(1.3, 2.4)
        s.strut("alloy", s.rng.uniform(.9, 1.4), .030, at)
        m.lathe("alloy", [(0, 0), (.14, 0), (.16, .03), (.15, .05), (.03, .06), (0, .06)], 32, at + V((.35, .05, .2)), V((s.rng.gauss(0, .5), 1, s.rng.gauss(0, .5))))
    s.bottle("titanium", .24, V((1.25, 0, .45)))
    s.bottle("titanium", .20, V((-.95, 0, 1.15)))
    for k in range(7):
        w = s.rng.uniform(.3, .85)
        s.sheet(("white", "alloy", "grey")[k % 3], w, w * s.rng.uniform(.5, .9), s.ground(1.0, 2.8), .5, .12)
    for k in range(3):
        s.sheet("cells", .75, .5, s.ground(1.1, 2.6), .3, .05, .008)
    for k in range(5):
        s.strut("steel", s.rng.uniform(.3, .9), .012, s.ground(.9, 2.7))
    for k in range(4):
        s.rag(("gold", "blackfoil")[k % 2], s.rng.uniform(.2, .42), s.ground(1.0, 2.6))
    for k in range(4):
        s.wire(.5, s.ground(.8, 1.8))
    return m


def wreck_rover(name, body, wheel_r, wheel_w, half, seed, mast):
    """A small rover that fell with its lander: the crushed body, wheels thrown off, a panel."""
    s = Scrap(name, seed)
    m, r = s.m, s.rng
    with m.at(move(0, half[1] * .8, 0) @ turn(.18, "X") @ turn(.42, "Z")):
        m.quilt(body, half, cell=.02, puff=.010, crumple=.013, seed=seed, round_=.03)
        m.box("darkgrey", (half[0] * .3, half[1] + .012, 0), (half[0] * .5, .012, half[2] * .5), .004, turn(.12, "X"))
    for k in range(4):
        at = polar(r.uniform(.32, .75), TAU * k / 4 + r.uniform(-.4, .4))
        lie = turn(r.uniform(0, TAU), "Y") @ turn(TAU / 4 + r.gauss(0, .12), "Z") if k else turn(.7, "Y") @ turn(.35, "Z")
        with m.at(move(at + Y * (wheel_w * .8 if k else wheel_r * .82)) @ lie):
            wheel(m, (0, 0, 0), 1, wheel_r, wheel_w, 7, 14)
    for k in range(5):
        w = r.uniform(.08, .22)
        s.sheet(("alloy", "white", "darkgrey")[k % 3], w, w * .7, s.ground(.3, .9), .6, .13, .003)
    s.sheet("cells", .30, .22, V((-.42, 0, -.30)), .3, .05, .004)
    for k in range(5):
        s.strut("alloy", r.uniform(.15, .40), .007, s.ground(.25, .9))
    if mast:
        m.pipe("white", [(.30, .02, -.42), (.48, .035, -.10), (.55, .02, .16)], .011, 10, bend=.06)
        m.box("darkgrey", (.57, .035, .20), (.04, .025, .03), .006, turn(.5, "Y"))
    s.rag(body if body != "white" else "silverfoil", .14, V((.25, 0, .40)))
    for k in range(2):
        s.wire(.2, s.ground(.2, .5))
    return m


def wreck_ball():
    """SORA-Q that fell with Hakuto-R 1: two halves of the shell and what was between them."""
    s = Scrap("wreck_ball", 3)
    m, R = s.m, .039
    for at, tilt in (((.09, .012, .02), 2.6), ((-.07, .022, -.05), .5)):
        with m.at(move(at) @ turn(tilt, "X") @ turn(.4, "Z")):
            p = [(R * math.cos(t), R * math.sin(t)) for t in [TAU / 4 * k / 12 for k in range(13)]]
            m.lathe("alloy", p, 48, crease=50.)
            m.lathe("darkgrey", [(q * .93, h - .0015) for q, h in p][::-1], 48, crease=60.)
    m.box("dark", (.0, .010, .07), (.016, .011, .018), .003, turn(.6, "Y") @ turn(.2, "X"))
    m.box("orange", (-.03, .004, .06), (.010, .002, .012), .001, turn(1.1, "Y"))
    for k in range(4):
        s.sheet("alloy", .035, .022, s.ground(.05, .16), .6, .14, .001)
    return m


NEW = dict(luna_9=lambda: station("luna_9", False), luna_13=lambda: station("luna_13", True), lev_1=lev_1, lev_2=lev_2, jinchan=jinchan, mapp=mapp, yaoki=yaoki, grace=grace,
           wreck_probe=wreck_probe, wreck_small=wreck_small, wreck_stage=wreck_stage, wreck_lander=wreck_lander, wreck_ball=wreck_ball,
           rashid=lambda: wreck_rover("rashid", "gold", .10, .04, (.19, .10, .24), 31, True),
           tenacious=lambda: wreck_rover("tenacious", "white", .08, .035, (.11, .06, .20), 47, False))
OLD = {**rovers.CRAFT, **landers.CRAFT, **instruments.CRAFT}
CRAFT = {**OLD, **NEW}
