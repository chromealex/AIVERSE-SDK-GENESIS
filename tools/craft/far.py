"""Spacecraft of the bodies beyond Mars, of Mercury, the Sun, asteroids and comets, modelled in Blender (docs/craft.md).

Metres, +Y up, +Z forward. What stood on a surface has its origin on the ground; what flies has it in the middle of the body.
Sizes come from the agencies' data sheets; small fittings are placed by photographs. NASA's own models: nasa.mjs.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import math

import bmesh
from mathutils import Matrix, Vector

from kit import TAU, UP, Craft, aim, move, polar, turn

V, Y = Vector, UP
X, Z = V((1, 0, 0)), V((0, 0, 1))


def ngon(r, n, start=.5):
    return [(r * math.sin(TAU * (i + start) / n), r * math.cos(TAU * (i + start) / n)) for i in range(n)]


def frame(at, along, normal):
    """Local X along a wing, local Y its lit side."""
    x, y = V(along).normalized(), V(normal).normalized()
    return move(at) @ Matrix((x, y, x.cross(y))).transposed().to_4x4()


def wing(m, root, along, normal, sizes, width, cells=(6, 10), gap=.05, arm=.4, back="darkgrey", side=0., yoke="grey"):
    """A solar wing: a yoke, then hinged panels of the given lengths. `side` adds a panel on both flanks of that index."""
    with m.at(frame(root, along, normal)):
        w = width / 2
        m.tube(yoke, (0, 0, 0), (arm * .35, 0, 0), .035, n=14)
        for s in (-1, 1):
            m.pipe(yoke, [(arm * .3, 0, 0), (arm, 0, s * w * .55)], .018, 8)
        x = arm
        for i, length in enumerate(sizes):
            with m.at(move(x + length / 2, 0, 0)):
                m.solar(length / 2, w, *cells, back=back, gap=.008, thick=.011)
                for s in (-1, 1):
                    m.box("steel", (-length / 2 - gap / 2, -.012, s * w * .6), (gap * .7, .012, .03), .004)
                if side and i == int(side):
                    for s in (-1, 1):
                        with m.at(move(0, 0, s * (width + gap))):
                            m.solar(length / 2, w, *cells, back=back, gap=.008, thick=.011)
                            for t in (-.6, .6):
                                m.box("steel", (t * length / 2, -.012, -s * (w + gap / 2)), (.03, .012, gap * .7), .004)
            x += length + gap


def fan(m, root, along, normal, r, n=10, arm=.5, back="grey"):
    """A round folding array: triangular gores between spars."""
    with m.at(frame(root, along, normal)):
        m.tube("alloy", (0, 0, 0), (arm, 0, 0), .05, n=16)
        with m.at(move(arm + r, 0, 0)):
            rim = [polar(r, TAU * (i + .5) / n) for i in range(n)]
            for i in range(n):
                a, b = rim[i], rim[(i + 1) % n]
                rows = 11
                for k in range(1, rows):
                    t0, t1 = k / rows + .006, (k + 1) / rows - .004
                    q = [a * t0, b * t0, b * t1, a * t1]
                    mid = (a + b) / 2 * (t0 + t1) / 2
                    q = [mid + (p - mid) * V((.985, 1, .985)) + Y * .008 for p in q]
                    m.sheet("cells", q, .003)
                m.sheet(back, [V(), a, b], .006)
                m.pipe("alloy", [V(), a], .014, 6)
                m.pipe("alloy", [a, b], .012, 6)
            m.tube("alloy", (0, -.06, 0), (0, .06, 0), .10, n=24)


def body(m, half, centre=(0, 0, 0), skin="gold", cell=.09, seed=1., trim=True):
    """A bus under its blanket, with bright corner fittings and a separation ring below."""
    m.quilt(skin, half, centre, cell=cell, puff=.012, crumple=.012, seed=seed, round_=.06)
    if trim:
        c = V(centre)
        for sx in (-1, 1):
            for sz in (-1, 1):
                for sy in (-1, 1):
                    m.box("alloy", c + V((sx * half[0], sy * half[1], sz * half[2])) * .97, (.045, .045, .045), .01)


def thruster(m, at, axis, size=.03):
    m.box("alloy", at, (size * 1.1,) * 3, .006)
    m.nozzle(V(at) + V(axis) * size, size * .28, size * .8, size * 2.2, "steel", axis, 16, 1)


def corners(m, half, size=.03, y=0.):
    for sx in (-1, 1):
        for sz in (-1, 1):
            p = V((sx * half[0], y, sz * half[2]))
            thruster(m, p + V((sx * .04, 0, 0)), (sx, 0, 0), size)
            thruster(m, p + V((0, -.08, sz * .04)), (0, 0, sz), size)


def camera(m, at, axis, length, r, skin="blackfoil", hood="black"):
    """A telescope: tube, baffle, dark throat."""
    a, d = V(at), V(axis).normalized()
    m.lathe(skin, [(0, 0), (r * 1.1, 0), (r * 1.15, length * .08), (r * 1.15, length * .6), (r, length * .64), (r, length), (r * .9, length), (r * .88, length * .5)], 32, a, d)
    m.lathe("glass", [(0, length * .52), (r * .88, length * .5)], 28, a, d)
    m.ring(hood, a + d * length, r * .96, r * .05, d, 32, 6)


def radiator(m, at, half, normal, slats=0):
    with m.at(move(at) @ aim(normal)):
        m.box("white", (0, .012, 0), (half[0], .012, half[1]), .006)
        for i in range(slats):
            z = -half[1] + (i + .5) * 2 * half[1] / slats
            m.box("alloy", (0, .045, z), (half[0] * .97, .002, half[1] / slats * .8), .001, turn(.6, "X"))


def mast(m, a, b, r=.02, mat="white", tip=True, bays=0):
    """A boom, a tube or an open lattice, with its sensor."""
    a, b = V(a), V(b)
    if bays:
        d = (b - a).normalized()
        side = d.cross(Y if abs(d.y) < .9 else X).normalized()
        up = d.cross(side)
        legs = [side * math.cos(TAU * k / 3) * r + up * math.sin(TAU * k / 3) * r for k in range(3)]
        for q in legs:
            m.pipe(mat, [a + q, b + q], r * .09, 6)
        for i in range(bays):
            p, q = a + (b - a) * (i / bays), a + (b - a) * ((i + 1) / bays)
            for k in range(3):
                m.pipe(mat, [p + legs[k], p + legs[(k + 1) % 3]], r * .06, 5)
                m.pipe(mat, [p + legs[k], q + legs[(k + 1) % 3]], r * .05, 5)
    else:
        m.tube(mat, a, b, r, n=14)
    if tip:
        m.ball("silverfoil", b, max(.05, r * 1.6), 18)


def drum(m, r, y0, y1, n=32, rows=6, cols=3, ends="alloy"):
    """A spinning body covered with cells."""
    m.lathe("darkgrey", [(0, y0), (r - .01, y0), (r - .01, y1), (0, y1)], 64)
    for k in range(n):
        a = TAU * (k + .5) / n
        with m.at(turn(a, "Y") @ move(0, (y0 + y1) / 2, r * math.cos(math.pi / n)) @ turn(math.pi / 2, "X")):
            w, h = r * math.sin(math.pi / n) - .004, (y1 - y0) / 2 - .03
            for i in range(cols):
                for j in range(rows):
                    m.box("cells", (-w + (i + .5) * 2 * w / cols, .002, -h + (j + .5) * 2 * h / rows), (w / cols - .003, .002, h / rows - .003), 0)
    for y in (y0, y1):
        m.ring(ends, (0, y, 0), r, .014, n=64)


# --- Mercury ------------------------------------------------------------------
def bepicolombo():
    m = Craft("bepicolombo")
    body(m, (1.10, .85, 1.15), skin="white", cell=.10, seed=3)
    radiator(m, (-1.13, .15, 0), (1.05, 1.7), (-1, 0, 0), 20)                          # louvres hide the hot planet from the radiator
    with m.at(frame((1.12, .2, 0), X, (0, .55, .83))):
        m.tube("alloy", (0, 0, 0), (.9, 0, 0), .05, n=16)
        x = .9
        for length in (2.0, 2.0, 2.0):
            with m.at(move(x + length / 2, 0, 0)):
                m.solar(length / 2, .55, 14, 8, back="white", gap=.01)
                for k in range(7):                                                       # mirrors between the rows of cells
                    m.box("alloy", (-length / 2 + (k + .5) * length / 7, .004, 0), (.035, .002, .54), 0)
            x += length + .06
    m.tube("titanium", (0, .85, -.6), (0, 1.35, -.6), .07, n=20)
    m.dish("titanium", (0, 1.35, -.6), (0, .8, -.6), .50, .14, 6, feed=.30)
    mast(m, (.8, .85, 1.0), (.8, 1.1, 3.85), .035, "titanium")
    for k, (x, z, r) in enumerate(((-.55, .3, .13), (-.1, .45, .09), (.35, .35, .15), (.0, -.35, .10), (.6, -.3, .07))):
        camera(m, (x, -.80, z), (0, -1, 0), .30, r, "white")
    m.ring("alloy", (0, .87, .25), .47, .02, n=48)
    corners(m, (1.1, .85, 1.15), .035, -.6)
    return m


def mio():
    m = Craft("mio")
    drum(m, .95, -.32, .32, 8, 8, 9, "alloy")
    for k in range(8):                                                                   # half of the skin is mirror
        a = TAU * (k + .5) / 8
        with m.at(turn(a, "Y") @ move(0, 0, .95 * math.cos(math.pi / 8)) @ turn(math.pi / 2, "X")):
            for j in range(4):
                m.box("alloy", (0, .005, -.24 + j * .16), (.35, .002, .034), 0)
    m.blanket("silverfoil", ngon(.93, 8), .32, .36, cell=.07, seed=1)
    m.blanket("silverfoil", ngon(.93, 8), -.36, -.32, cell=.07, seed=4)
    m.tube("titanium", (0, .36, 0), (0, .62, 0), .10, n=24)
    m.lathe("titanium", [(0, 0), (.40, 0), (.40, .05), (0, .05)], 48, (0, .62, 0))
    m.tube("titanium", (0, -.36, 0), (0, -.95, 0), .035, n=16)
    for a in (.4, .4 + math.pi):
        mast(m, polar(.93, a, -.1), polar(4.4, a, -.1), .05, "alloy", bays=18)
        m.pipe("steel", [polar(.93, a + 1.57, .1), polar(6.5, a + 1.57, .1)], .004, 5)
        m.ball("alloy", polar(6.5, a + 1.57, .1), .05, 14)
    return m


# --- Jupiter, Saturn, Titan -------------------------------------------------------
def galileo_probe():
    """Two minutes after the entry: the main parachute is open, the aft cover is gone with the pilot parachute, and the heat shield
    has just fallen off. The origin is in the middle of the whole train."""
    m = Craft("galileo-probe")
    with m.at(move(0, -1.5, 0)):
        # Descent module: 66 cm wide, a drum with round shoulders, insulation, three spin vanes and the instruments' ports.
        m.lathe("gold", [(0, -.27), (.10, -.265), (.21, -.225), (.29, -.13), (.325, -.02)], 72, crease=25)
        m.lathe("alloy", [(.325, -.02), (.338, -.015), (.338, .025), (.325, .03)], 72)
        m.lathe("gold", [(.325, .03), (.315, .12), (.27, .20), (.20, .235)], 72)
        m.lathe("alloy", [(.20, .235), (.20, .25), (0, .255)], 48)
        m.bolts("steel", (0, .005, 0), Y, .345, 24, .007)
        for k in range(24):                                                                  # vanes that spin it
            a = TAU * k / 24
            m.box("alloy", polar(.335, a, -.075), (.003, .030, .030), .001, turn(a + .3, "Y") @ turn(-.6, "X"))
        for k in range(3):                                                                   # fittings that held the shells
            a = TAU * k / 3
            m.box("grey", polar(.355, a, .005), (.030, .030, .022), .005, turn(a, "Y"))
            m.tube("steel", polar(.17, a, .24), polar(.10, a, .46), .006, n=10)
        camera(m, (.20, .05, .25), (.62, .05, .78), .05, .022, "black")
        m.tube("black", (-.24, -.02, .24), (-.29, -.02, .29), .026, n=20)
        m.tube("alloy", (.29, -.04, -.12), (.47, -.04, -.19), .006, n=10)                    # temperature sensor on its arm
        m.ring("alloy", (.47, -.04, -.19), .028, .004, (.3, 0, 1), 24, 6)
        m.tube("white", (0, .25, .06), (0, .30, .06), .045, n=24)                            # antenna towards the orbiter
        # Swivel, bridle and lines to the main parachute: a flat conical canopy of ribbons, 2.5 m across as built.
        m.tube("steel", (0, .45, 0), (0, .56, 0), .022, n=16)
        gores, D, skirt, top = 20, 2.5, 5.2, 6.02
        rim = lambda k, r, y: polar(r, TAU * k / gores, y)
        for k in range(gores):
            m.pipe("cream", [(0, .55, 0), rim(k, .035, .95), rim(k, D * .43, skirt)], .0035, 5)
        rings = 9
        for q in range(rings):
            t0, t1 = .10 + .90 * q / rings, .10 + .90 * (q + .80) / rings                    # slots between the ribbons let the gas through
            shape = lambda t: (D * .43 * math.sin(t * 1.52) / math.sin(1.52), skirt + (top - skirt) * (1 - t ** 2.3))
            prof = [shape(t0 + (t1 - t0) * e / 3) for e in range(4)]
            for k in range(gores):
                pts = []
                for r, y in prof:
                    for e in range(7):
                        f = e / 6
                        puff = 1 + .055 * math.sin(math.pi * f) * (r / (D * .43))
                        pts.append(polar(r * puff, TAU * (k + f) / gores, y + .02 * math.sin(math.pi * f)))
                bm = bmesh.new()
                vs = [bm.verts.new(p) for p in pts] + [bm.verts.new(p + V((0, -.004, 0))) for p in pts]
                w = 7
                for side, flip in ((0, True), (len(pts), False)):
                    for a in range(3):
                        for e in range(6):
                            c = [side + a * w + e, side + a * w + e + 1, side + (a + 1) * w + e + 1, side + (a + 1) * w + e]
                            bm.faces.new([vs[i] for i in (c[::-1] if flip else c)])
                bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
                m.add("white" if k % 5 else "cream", bm, 50.)
        for k in range(gores):
            m.pipe("cream", [polar(shape(.10 + .90 * e / 12)[0], TAU * k / gores, shape(.10 + .90 * e / 12)[1] + .004) for e in range(13)], .004, 5)
        # The heat shield, 1.26 m wide, burnt through the entry, a little below and tumbling away.
        with m.at(move(.55, -3.1, .35) @ turn(.42, "Z") @ turn(.25, "X")):
            m.lathe("black", [(0, -.36), (.10, -.345), (.20, -.27), (.60, .10), (.632, .14), (.63, .17), (.60, .185)], 72, crease=25)
            m.lathe("webbing", [(.60, .185), (.585, .16), (.555, .095), (.18, -.235), (.09, -.30), (0, -.31)], 72, crease=25)
            m.ring("alloy", (0, .18, 0), .605, .009, n=72)
            for k in range(3):
                a = TAU * k / 3
                m.box("grey", polar(.545, a, .13), (.035, .035, .02), .005, turn(a, "Y"))
    return m


def huygens():
    """After the parachute descent, without the heat shield: a 1.3 m drum on the ice."""
    m = Craft("huygens")
    m.lathe("gold", [(0, .05), (.22, .06), (.46, .13), (.60, .24), (.645, .33), (.65, .36)], 72, crease=25)
    m.lathe("alloy", [(.65, .36), (.665, .37), (.665, .43), (.65, .44)], 72)
    m.lathe("gold", [(.65, .44), (.60, .55), (.52, .64), (.50, .65)], 72)
    m.lathe("alloy", [(.51, .65), (.51, .67), (0, .675)], 64)
    for k in range(36):                                                                  # vanes that spun the probe
        a = TAU * k / 36
        m.box("alloy", polar(.62, a, .28), (.003, .045, .055), .002, turn(a + .35, "Y") @ turn(-.7, "X"))
    for k in range(3):
        a = TAU * k / 3 + .3
        m.box("grey", polar(.655, a, .40), (.06, .05, .03), .008, turn(a, "Y"))
    m.box("white", (.16, .75, .05), (.17, .075, .13), .015)                              # parachute box
    m.box("black", (-.20, .72, -.12), (.10, .04, .12), .012)
    for s in (-1, 1):
        m.pipe("steel", [(s * .30, .67, -.28), (s * .30, .92, -.28)], .006, 8)
        m.tube("white", (s * .33, .67, .26), (s * .33, .83, .26), .035, n=18)
    m.tube("steel", (0, .06, 0), (0, -.05, 0), .014, .010, 12)                           # penetrometer
    camera(m, (0, .33, .62), (0, -.25, 1), .13, .045, "black")                            # DISR
    m.tube("alloy", (.55, .32, .33), (.74, .30, .44), .012, n=10)
    m.tube("alloy", (-.55, .32, .33), (-.70, .30, .42), .016, n=10)
    return m


# --- Asteroids and comets ---------------------------------------------------------
def philae():
    m = Craft("philae")
    deck = .62
    hexa = [(-.42, -.50), (.42, -.50), (.52, -.18), (.52, .18), (.42, .50), (-.42, .50)]
    m.prism("darkgrey", hexa, deck, deck + .56, .012)
    for i in range(5):                                                                    # cells on five faces and the lid
        a, b = V((hexa[i][0], 0, hexa[i][1])), V((hexa[i + 1][0], 0, hexa[i + 1][1]))
        n = (b - a).cross(Y)
        n = -n if n.dot((a + b) / 2) < 0 else n
        with m.at(frame((a + b) / 2 + n.normalized() * .012 + Y * (deck + .28), b - a, n)):
            m.solar((b - a).length / 2 - .015, .25, max(2, round((b - a).length / .11)), 5, gap=.006)
    with m.at(move(.02, deck + .575, 0)):
        m.solar(.36, .40, 7, 8, gap=.006)
    m.quilt("gold", (.10, .20, .36), (-.50, deck + .24, 0), cell=.05, crumple=.008, seed=2)      # the instrument balcony
    m.box("white", (-.62, deck + .12, .20), (.05, .10, .06), .01)
    m.tube("alloy", (-.60, deck + .4, -.2), (-.60, .10, -.2), .035, n=16)                         # drill
    m.tube("steel", (-.60, .12, -.2), (-.60, -.02, -.2), .012, .006, 12)
    m.tube("alloy", (-.62, deck + .3, .05), (-.62, deck - .15, .05), .03, n=14)
    m.box("silverfoil", (-.62, deck - .18, .05), (.05, .05, .05), .01)
    m.tube("grey", (0, deck, 0), (0, deck - .10, 0), .10, n=28)
    hub = V((0, deck - .12, 0))
    m.ball("alloy", hub, .085, 24)
    for k in range(3):
        a = TAU * k / 3 + math.pi / 2
        knee, foot = polar(.72, a, .42), polar(1.32, a, .10)
        for s in (-1, 1):
            q = polar(.05 * s, a + math.pi / 2)
            m.pipe("darkgrey", [hub + q, knee + q * .8], .014, 8)
        m.tube("grey", knee + Y * .05, foot + Y * .03, .022, n=14)
        m.pipe("alloy", [hub - Y * .02, foot + Y * .06], .010, 7)
        for s in (-1, 1):                                                                  # two soles and an ice screw a leg
            p = foot + polar(.11 * s, a + math.pi / 2)
            m.pipe("alloy", [foot + Y * .03, p - Y * .04], .012, 7)
            m.lathe("grey", [(0, .05), (.035, .05), (.078, .012), (.08, 0), (0, 0)], 28, p - Y * .10)
        m.tube("steel", foot, foot - Y * .11, .016, .004, 12)
    for s in (-1, 1):
        m.tube("white", (.2 * s, deck + .58, .45), (.2 * s, deck + .70, .45), .03, n=16)
        m.pipe("steel", [(.46, deck + .1, s * .40), (.95, deck + .05, s * .85)], .006, 6)
    for x, z in ((.40, .42), (.50, 0), (.40, -.42), (-.15, .5), (-.15, -.5)):                  # panorama cameras
        camera(m, (x, deck + .53, z), (x, .1, z), .06, .022, "grey")
    return m


def sampler_horn(m, top, length):
    a = V(top)
    m.lathe("silverfoil", [(.07, 0), (.08, .05), (.09, length * .55), (.085, length * .56)], 28, a, -Y)
    for k in range(9):
        m.ring("alloy", a - Y * (length * (.08 + .055 * k)), .085, .006, n=28)
    m.lathe("alloy", [(.10, length * .56), (.11, length * .60), (.20, length * .98), (.20, length), (.185, length), (.09, length * .6)], 32, a, -Y)


def hayabusa(second=False):
    m = Craft("hayabusa2" if second else "hayabusa")
    y = 1.62                                                                               # the horn touches the ground
    half = (.50, .62, .80)
    body(m, half, (0, y, 0), "blackfoil" if second else "gold", .07, 5)
    for s in (-1, 1):
        with m.at(frame((s * .52, y + .25, 0), (s, 0, 0), Y)):
            m.tube("alloy", (0, 0, 0), (.42, 0, 0), .035, n=14)
            for z in (-1, 0, 1):
                with m.at(move(.42 + .68, 0, z * 1.43)):
                    m.solar(.66, .69, 9, 10, gap=.008)
                    if z:
                        for t in (-.4, .4):
                            m.box("steel", (t, -.012, -z * .715), (.04, .014, .035), .004)
            for z in (-.7, .7):
                m.pipe("alloy", [(.35, -.02, 0), (.75, -.025, z * 1.6)], .014, 6)
    if second:
        for s in (-1, 1):                                                                  # two flat antennas
            m.lathe("white", [(0, .02), (.45, .02), (.45, .05), (0, .055)], 56, (0, y + .64, s * .47 - .05))
            m.ring("alloy", (0, y + .685, s * .47 - .05), .45, .010, n=56)
        m.tube("alloy", (.32, y + .6, .75), (.32, y + .95, .75), .025, n=14)
        m.box("white", (.32, y + 1.0, .75), (.10, .012, .10), .005)
    else:
        m.tube("alloy", (0, y + .6, 0), (0, y + .82, 0), .14, n=24)
        m.dish("white", (0, y + .80, 0), Y, .80, .22, 12, feed=.50)
    sampler_horn(m, (0, y - .62, .30), y - .62)
    for i in range(4):                                                                     # ion engines on one side
        p = V((-.2 + .4 * (i % 2), y - .17 + .40 * (i // 2), -.80))
        m.lathe("alloy", [(0, 0), (.115, 0), (.13, .03), (.13, .10), (.11, .11)], 32, p, -Z)
        m.lathe("dark", [(0, .085), (.105, .09)], 32, p, -Z)
        m.tube("steel", p + V((.13, .08, -.02)), p + V((.09, .05, -.14)), .018, n=10)
    m.lathe("amber", [(0, 0), (.20, .0), (.17, .06), (.07, .17), (0, .19)], 40, (0, y + .08, .80), Z)   # return capsule
    m.ring("alloy", (0, y + .08, .81), .21, .012, Z, 40)
    m.box("black", (.33, y - .66, -.10), (.09, .07, .09), .01)
    camera(m, (-.30, y - .60, .42), -Y, .22, .06)
    camera(m, (-.30, y - .60, .05), -Y, .16, .045)
    m.box("white", (.30, y - .66, .46), (.10, .05, .08), .01)
    for x in (-.36, .36):                                                                  # target markers
        m.ball("alloy", (x, y - .68, -.52), .05, 18)
    if second:
        m.lathe("alloy", [(0, 0), (.15, 0), (.17, .04), (.15, .13), (0, .14)], 32, (0, y - .62, -.42), -Y)
    corners(m, half, .025, y - .45)
    return m


def hayabusa2():
    return hayabusa(True)


def mascot():
    m = Craft("mascot")
    m.quilt("gold", (.135, .085, .145), (0, .093, 0), cell=.018, puff=.002, crumple=.0022, seed=3, round_=.012)
    m.box("white", (0, .184, 0), (.137, .006, .146), .003)
    for sx in (-1, 1):
        for sz in (-1, 1):
            m.box("darkgrey", (sx * .134, .093, sz * .144), (.006, .094, .006), .002)
    m.box("black", (0, .11, .148), (.05, .035, .006), .003)
    camera(m, (.09, .10, .140), (0, -.35, 1), .03, .013, "black")
    m.tube("alloy", (-.09, .10, .14), (-.09, .10, .155), .017, n=18)
    m.bolts("steel", (0, .19, 0), Y, .09, 8, .004)
    return m


def minerva():
    m = Craft("minerva-ii")
    r, h = .09, .07
    m.lathe("darkgrey", [(0, .012), (r - .003, .012), (r - .003, .012 + h), (0, .012 + h)], 16, crease=20)
    for k in range(16):
        a = TAU * (k + .5) / 16
        with m.at(turn(a, "Y") @ move(0, .012 + h / 2, (r - .003) * math.cos(math.pi / 16) + .001) @ turn(math.pi / 2, "X")):
            for j in range(2):
                m.box("cells", (0, .0006, -.017 + .034 * j), (.0155, .0006, .0155), 0)
    for y in (.012, .012 + h):
        for k in range(16):
            m.tube("steel", polar(r * .92, TAU * k / 16, y), polar(r * 1.06, TAU * k / 16, y + (.013 if y > .05 else -.013)), .0011, .0005, 5)
        for i in range(5):
            for j in range(3):
                m.box("cells", (-.048 + .024 * i, y + (.001 if y > .05 else -.001), -.03 + .03 * j), (.011, .0006, .014), 0)
    camera(m, (0, .05, r * .93), Z, .012, .008, "black")
    return m


def impactor_sci():
    m = Craft("sci")
    m.lathe("alloy", [(.150, 0), (.152, .02), (.13, .10), (.09, .20), (.06, .24), (0, .245)], 56)
    m.lathe("copper", [(0, .030), (.05, .026), (.10, .014), (.148, .002)], 56)
    m.ring("steel", (0, .004, 0), .151, .006, n=56)
    m.bolts("steel", (0, .02, 0), Y, .152, 18, .006)
    m.lathe("gold", [(.10, .24), (.13, .25), (.13, .33), (.10, .34), (0, .345)], 40)
    return m


def dart():
    m = Craft("dart")
    body(m, (.60, .62, .60), skin="gold", cell=.07, seed=7)
    for s in (-1, 1):                                                                       # roll-out arrays: two booms and a blanket
        with m.at(frame((s * .62, 0, 0), (s, 0, 0), Y)):
            m.box("alloy", (.22, 0, 0), (.06, .07, 1.2), .015)
            m.box("grey", (8.75, 0, 0), (.05, .04, 1.2), .012)
            for z in (-1.12, 1.12):
                m.tube("darkgrey", (.25, -.03, z), (8.7, -.03, z), .045, n=14)
            m.sheet("amber", [(.28, 0, -1.05), (.28, 0, 1.05), (8.7, 0, 1.05), (8.7, 0, -1.05)], .003)
            for i in range(26):
                for j in range(6):
                    m.box("cells", (.45 + i * .325, .003, -.875 + j * .35), (.155, .002, .167), 0)
    m.lathe("white", [(0, 0), (.38, 0), (.38, .025), (0, .03)], 56, (0, .63, 0))              # flat slot antenna
    for k in range(9):
        m.ring("alloy", (0, .658, 0), .04 * k + .03, .003, n=48, m=5)
    camera(m, (0, .05, .52), Z, .40, .13, "white")                                            # DRACO
    m.lathe("alloy", [(0, 0), (.21, 0), (.23, .04), (.23, .16), (.20, .18)], 44, (0, .0, -.62), -Z)
    m.lathe("dark", [(0, .15), (.195, .155)], 44, (0, 0, -.62), -Z)
    m.box("darkgrey", (0, -.72, .0), (.16, .10, .20), .015)                                    # box of LICIACube
    corners(m, (.6, .62, .6), .025, -.4)
    return m


def liciacube():
    m = Craft("liciacube")
    m.box("grey", (0, 0, 0), (.12, .058, .183), .003)
    for sx in (-1, 1):
        for sy in (-1, 1):
            m.box("alloy", (sx * .117, sy * .055, 0), (.005, .005, .185), .001)
        with m.at(frame((sx * .124, .055, 0), (sx, 0, 0), Y)):
            for k in range(3):
                with m.at(move(.055 + k * .108, 0, 0)):
                    m.solar(.050, .178, 2, 6, gap=.003, thick=.002)
    camera(m, (.05, 0, .17), Z, .035, .032, "black")
    camera(m, (-.06, .02, .175), Z, .02, .014, "black")
    for s in (-1, 1):
        m.box("white", (0, s * .060, .03), (.05, .002, .05), .001)
    return m


def giotto(name="giotto"):
    m = Craft(name)
    drum(m, .93, -.35, .42, 32, 8, 3)
    m.lathe("gold", [(.90, .42), (.62, .60), (.60, .62), (0, .62)], 64)
    with m.at(move(0, .62, 0)):                                                               # a dish tilted to the Earth, on a tripod
        for k in range(3):
            m.pipe("darkgrey", [polar(.55, TAU * k / 3, 0), polar(.30, TAU * k / 3 + .4, .42)], .022, 9)
        m.dish("white", (0, .38, 0), (0, 1, .95), .735, .20, 10, feed=.45)
        for k in range(3):
            m.pipe("darkgrey", [polar(.60, TAU * k / 3 + .5, .05), polar(.12, TAU * k / 3 + .5, 1.52)], .012, 7)
        m.tube("white", (0, 1.5, 0), (0, 1.72, 0), .05, .03, 18)
    m.lathe("blackfoil", [(.92, -.35), (.88, -.55), (.40, -.62), (0, -.62)], 64)
    m.lathe("alloy", [(0, -.86), (.93, -.86), (.93, -.855), (0, -.855)], 72)                    # the outer dust bumper, 1 mm of aluminium
    m.lathe("cream", [(0, -.64), (.93, -.64), (.93, -.61), (0, -.61)], 72)                      # and the thick inner one
    for k in range(12):
        a = TAU * k / 12
        m.tube("alloy", polar(.86, a, -.86), polar(.86, a, -.6), .010, n=8)
    m.nozzle((0, -.62, 0), .05, .16, .26, "dark")
    camera(m, (.72, -.48, .55), (.8, -.1, .6), .30, .10, "white")
    for k in range(4):
        thruster(m, polar(.95, TAU * k / 4 + .3, -.45), polar(1, TAU * k / 4 + .3), .025)
    return m


def vega_bus():
    """The flyby bus that went on to Halley after dropping its Venus lander."""
    m = Craft("vega-bus")
    m.lathe("white", [(0, -1.1), (.62, -1.1), (.70, -1.0), (.70, .7), (.55, .85), (0, .86)], 56)
    m.blanket("cream", ngon(1.02, 12), -1.45, -.85, cell=.10, crumple=.012, seed=3)
    m.lathe("grey", [(1.15, -1.45), (1.18, -1.42), (1.15, -1.38), (.9, -1.36)], 64)
    for s in (-1, 1):
        wing(m, (s * .70, 0, 0), (s, 0, 0), (0, 0, 1), (1.55, 1.55), 2.0, (12, 15), arm=.45, back="blue")
        m.pipe("grey", [(s * .7, .7, 0), (s * 1.3, .9, 0)], .02, 8)
        m.tube("white", (s * .45, .8, 0), (s * .45, 1.55, .1), .025, n=12)
    m.tube("grey", (0, .3, -.68), (0, .45, -1.05), .06, n=16)
    m.dish("white", (0, .45, -1.05), (0, .35, -1), .80, .24, 14, feed=.52)
    # Scan platform with the television cameras, under double dust shields.
    m.tube("steel", (0, -1.45, .65), (0, -1.75, .85), .07, n=18)
    m.box("silverfoil", (0, -1.95, .90), (.30, .20, .26), .03)
    for x in (-.15, .15):
        camera(m, (x, -1.93, 1.12), Z, .55, .10, "white")
    for y in (-1.52, -1.60):
        m.box("alloy", (0, y, 0), (.95, .002, .55), .001)
    for s in (-1, 1):
        mast(m, (s * .9, -1.2, -.2), (s * 2.6, -1.0, -2.6), .02, "alloy")
    for k in range(6):
        m.ball("alloy", polar(.86, TAU * k / 6, -.60), .20, 24)
    return m


def suisei(name="suisei"):
    m = Craft(name)
    drum(m, .70, -.35, .35, 28, 6, 3)
    m.lathe("gold", [(.68, .35), (.40, .42), (0, .43)], 56)
    m.lathe("silverfoil", [(0, -.43), (.40, -.42), (.68, -.35)], 56)
    m.tube("alloy", (0, .42, 0), (0, .78, 0), .10, n=24)
    m.dish("white", (-.08, .92, -.18), (0, .12, 1), .40, .13, 8, feed=.30)
    for s in (-1, 1):
        m.pipe("darkgrey", [(s * .10, .75, 0), (s * .30, 1.0, -.10)], .014, 7)
    m.tube("white", (0, 1.30, -.1), (0, 1.65, -.1), .025, n=14)
    m.pipe("darkgrey", [(0, .78, -.05), (0, 1.32, -.1)], .016, 8)
    camera(m, (.45, .05, .52), (.6, 0, .75), .22, .08, "black")
    if name == "sakigake":
        for s in (-1, 1):
            m.pipe("steel", [(s * .7, -.2, 0), (s * 5.0, -.2, 0)], .005, 6)
        mast(m, (0, -.3, -.7), (0, -.3, -2.7), .02, "alloy")
    for k in range(3):
        thruster(m, polar(.72, TAU * k / 3 + .6, -.38), polar(1, TAU * k / 3 + .6), .022)
    return m


def sakigake():
    return suisei("sakigake")


def ice():
    m = Craft("ice")
    drum(m, .87, -.79, -.12, 16, 7, 5)
    drum(m, .87, .12, .79, 16, 7, 5)
    m.lathe("silverfoil", [(.84, -.12), (.84, .12)], 48)
    m.blanket("gold", ngon(.80, 16), .79, .84, cell=.08, seed=2)
    m.blanket("gold", ngon(.80, 16), -.84, -.79, cell=.08, seed=4)
    for s in (-1, 1):
        mast(m, (s * .85, 0, 0), (s * 3.9, 0, 0), .03, "alloy")
    for k in range(4):                                                                         # the wires were 49 m long; only their roots here
        m.pipe("steel", [polar(.86, TAU * k / 4 + .8), polar(6, TAU * k / 4 + .8)], .003, 5)
        m.tube("alloy", polar(.84, TAU * k / 4 + .8), polar(1.0, TAU * k / 4 + .8), .05, n=14)
    m.tube("white", (0, .84, 0), (0, 2.45, 0), .055, n=20)
    for k in range(6):
        m.ring("alloy", (0, 1.05 + .24 * k, 0), .075, .012, n=24)
    m.pipe("steel", [(0, 2.45, 0), (0, 6, 0)], .006, 6)
    m.pipe("steel", [(0, -.84, 0), (0, -6, 0)], .006, 6)
    for k in range(5):
        m.box("black", polar(.85, TAU * k / 5, 0), (.09, .07, .02), .006, turn(TAU * k / 5, "Y"))
    return m


def change_2():
    m = Craft("change-2")
    body(m, (1.0, 1.1, .86), skin="gold", cell=.10, seed=8)
    for s in (-1, 1):
        wing(m, (s * 1.02, 0, 0), (s, 0, 0), (0, .3, 1), (2.35, 2.35, 2.35), 1.75, (12, 9), arm=.75, back="grey")
    m.nozzle((0, -1.12, 0), .06, .24, .52, "titanium")
    m.pipe("alloy", [(.6, .9, -.86), (.6, 1.25, -1.25)], .03, 10)
    m.dish("white", (.6, 1.25, -1.25), (0, .5, -1), .33, .09, 6, feed=.2)
    camera(m, (-.35, .2, .84), Z, .34, .15, "white")
    camera(m, (.25, .35, .84), Z, .20, .08)
    m.box("white", (.35, -.35, .92), (.22, .16, .06), .015)
    corners(m, (1.0, 1.1, .86), .03, -.9)
    return m


def lucy():
    m = Craft("lucy")
    body(m, (.62, .92, .62), skin="silverfoil", cell=.08, seed=6)
    for s in (-1, 1):
        fan(m, (s * .64, .55, 0), (s, 0, 0), (0, .15, -1), 3.65, 10, .55)
    m.dish("white", (0, .05, -.70), (0, 0, -1), 1.0, .24, 0, feed=.55)
    m.tube("alloy", (0, .92, .1), (0, 1.22, .1), .13, n=28)                                      # pointing platform
    m.box("silverfoil", (0, 1.32, .12), (.42, .06, .32), .02)
    camera(m, (-.20, 1.52, -.15), Z, .72, .13, "silverfoil")
    camera(m, (.20, 1.47, -.05), Z, .45, .08, "white")
    m.box("blackfoil", (.0, 1.46, .28), (.07, .08, .10), .015)
    m.box("white", (.36, 1.45, .22), (.07, .07, .10), .015)
    m.nozzle((0, -.92, 0), .05, .15, .34, "titanium")
    corners(m, (.62, .92, .62), .028, -.7)
    return m


def cross_wing(m, root, side, normal, panel, width, cells, arm, back="darkgrey"):
    wing(m, root, (side, 0, 0), normal, (panel,) * 3, width, cells, arm=arm, back=back, side=1)


def psyche_probe():
    m = Craft("psyche-probe")
    body(m, (.72, 1.1, .88), skin="silverfoil", cell=.10, seed=9)
    for s in (-1, 1):
        cross_wing(m, (s * .74, 0, 0), s, (0, 0, -1), 3.35, 2.25, (12, 8), 1.4)
    m.dish("white", (0, .1, -.96), (0, 0, -1), 1.0, .24, 0, feed=.55)
    for s in (-1, 1):                                                                           # Hall thrusters
        for z in (-.3, .3):
            p = V((s * .35, -1.10, z))
            m.lathe("alloy", [(0, 0), (.13, 0), (.14, .03), (.14, .10), (.10, .11)], 36, p, -Y)
            m.lathe("cream", [(.10, .105), (.05, .09)], 32, p, -Y)
            m.lathe("dark", [(0, .10), (.05, .10)], 24, p, -Y)
    mast(m, (.5, 1.1, .6), (.95, 3.2, .9), .03, "white")
    m.box("silverfoil", (.80, 2.5, .8), (.05, .08, .05), .015)
    mast(m, (-.5, 1.1, .6), (-.95, 3.1, .9), .03, "white", False)
    m.box("gold", (-.95, 3.12, .9), (.12, .12, .12), .02)
    for s in (-1, 1):
        camera(m, (s * .22, .55, .86), Z, .50, .10, "white")
    corners(m, (.72, 1.1, .88), .028, -.9)
    return m


def hera():
    m = Craft("hera")
    body(m, (.80, .85, .80), skin="gold", cell=.08, seed=10)
    for s in (-1, 1):
        wing(m, (s * .82, 0, 0), (s, 0, 0), (0, .1, -1), (1.38, 1.38, 1.38), 1.12, (9, 7), arm=.62)
    m.dish("white", (0, .10, -.86), (0, 0, -1), .565, .15, 0, feed=.33)
    m.box("white", (0, .90, 0), (.62, .03, .62), .01)
    camera(m, (-.3, .90, .3), Y, .30, .07)
    camera(m, (-.1, .90, .3), Y, .30, .07)
    camera(m, (.25, .90, .28), Y, .20, .10, "white")
    for x in (-.35, .35):                                                                        # two CubeSats in their boxes
        m.box("darkgrey", (x, 1.02, -.30), (.15, .10, .20), .012)
    m.ring("alloy", (0, -.88, 0), .47, .025, n=56)
    for k in range(6):
        p = polar(.30, TAU * k / 6, -.88)
        m.nozzle(p, .012, .035, .09, "steel", rings=1)
    corners(m, (.8, .85, .8), .028, -.55)
    return m


def tianwen_2():
    m = Craft("tianwen-2")
    y = 1.35
    body(m, (.72, .70, .72), (0, y, 0), "gold", .08, 11)
    for s in (-1, 1):
        fan(m, (s * .74, y + .3, 0), (s, 0, 0), (0, 1, 0), 1.9, 12, .5)
    m.lathe("cream", [(0, 0), (.36, 0), (.38, .04), (.20, .38), (.12, .44), (0, .45)], 48, (0, y + .70, .12))   # return capsule
    m.pipe("alloy", [(.0, y + .3, -.74), (0, y + .45, -1.0)], .035, 10)
    m.dish("white", (0, y + .45, -1.0), (0, .25, -1), .40, .11, 6, feed=.24)
    for k in range(4):                                                                           # arms that hold on to the rock
        a = TAU * k / 4 + math.pi / 4
        m.pipe("alloy", [polar(.75, a, y - .5), polar(1.35, a, y - .35), polar(1.25, a, .06)], .035, 10, bend=.12)
        m.lathe("steel", [(0, .10), (.05, .10), (.09, .02), (.09, 0), (0, 0)], 24, polar(1.25, a, 0))
    m.tube("alloy", (0, y - .70, 0), (0, .12, 0), .06, n=20)
    m.lathe("steel", [(.06, .12), (.14, .08), (.14, 0), (.12, 0), (.05, .09)], 32)
    camera(m, (.35, y - .68, .35), -Y, .22, .07)
    camera(m, (-.35, y - .68, .35), -Y, .16, .10, "white")
    corners(m, (.72, .7, .72), .025, y - .45)
    return m


# --- Pluto and beyond ---------------------------------------------------------------
def new_horizons():
    m = Craft("new-horizons")
    tri = [(-1.05, -.62), (-.35, -1.0), (.35, -1.0), (1.05, -.62), (.42, .92), (-.42, .92)]
    m.blanket("amber", tri, -.36, .34, cell=.07, puff=.012, crumple=.011, seed=4)
    m.dish("white", (0, .46, -.1), Y, 1.05, .28, 0, 64, feed=.62)
    m.lathe("grey", [(.30, .33), (.45, .50), (.44, .52), (.28, .36)], 48, (0, 0, -.1))
    m.dish("white", (0, 1.16, -.1), Y, .15, .04, 0, 32)
    m.tube("white", (0, 1.16, -.1), (0, 1.36, -.1), .03, n=14)
    # The generator on its own bracket, with eight fins.
    m.pipe("alloy", [(.25, .1, .9), (0, 0, 1.18), (-.25, .1, .9)], .035, 9)
    m.lathe("titanium", [(0, 0), (.12, .01), (.135, .04), (.135, 1.03), (.12, 1.06), (0, 1.07)], 40, (0, 0, 1.16), Z)
    for k in range(8):
        with m.at(move(0, 0, 1.69) @ turn(TAU * k / 8, "Z")):
            m.box("darkgrey", (0, .24, 0), (.006, .115, .50), .002)
    camera(m, (-.78, -.05, -.62), (-1, 0, -.35), .62, .15, "gold")                                 # LORRI
    camera(m, (.80, .05, -.55), (1, 0, -.4), .32, .13, "silverfoil")                               # Ralph
    m.box("white", (.55, -.42, .2), (.13, .08, .16), .015)
    m.box("black", (-.62, .05, .45), (.05, .14, .16), .012, turn(-.4, "Y"))
    m.quilt("silverfoil", (.15, .10, .13), (-.45, -.42, .1), cell=.05, crumple=.008, seed=2)
    m.box("alloy", (0, -.40, -.55), (.32, .02, .22), .006)
    for x, z in ((-.95, -.55), (.95, -.55), (.40, .85), (-.40, .85)):
        thruster(m, (x, .22, z), V((x, 0, z)).normalized(), .025)
        thruster(m, (x, -.25, z), V((x, 0, z)).normalized(), .025)
    m.ring("alloy", (0, -.38, 0), .46, .02, n=56)
    return m


# --- On the way to Jupiter ------------------------------------------------------------
def juice():
    m = Craft("juice")
    body(m, (.95, 1.45, .95), skin="blackfoil", cell=.12, seed=12)
    for s in (-1, 1):
        cross_wing(m, (s * .97, .1, 0), s, (0, 0, -1), 3.5, 2.45, (14, 10), 1.35)
    m.dish("white", (0, .1, -1.02), (0, 0, -1), 1.25, .30, 0, 64, feed=.68)
    m.tube("darkgrey", (.6, 1.45, .3), (.6, 1.75, .3), .05, n=16)
    m.dish("white", (.6, 1.75, .3), (.4, 1, -.3), .28, .07, 0, feed=.16)
    mast(m, (-.6, 1.45, .6), (-1.6, 11.6, 2.4), .05, "darkgrey")
    for t in (.72, .85):
        m.box("silverfoil", V((-.6, 1.45, .6)).lerp(V((-1.6, 11.6, 2.4)), t), (.08, .08, .08), .02)
    m.pipe("alloy", [(-8, -1.0, 1.0), (8, -1.0, 1.0)], .012, 7)                                      # radar antenna, 16 m
    m.box("alloy", (0, -1.0, .97), (.25, .08, .06), .015)
    camera(m, (-.45, .55, .94), Z, .50, .14, "blackfoil")
    camera(m, (.10, .60, .94), Z, .34, .10, "white")
    camera(m, (.50, .30, .94), Z, .28, .13, "silverfoil")
    m.box("white", (-.3, -.25, .98), (.26, .16, .05), .012)
    m.nozzle((0, -1.48, 0), .07, .27, .55, "titanium")
    for k in range(4):
        a = TAU * k / 4 + .7
        mast(m, polar(1.2, a, 1.2), polar(3.2, a, 2.1), .012, "alloy")
    corners(m, (.95, 1.45, .95), .035, -1.2)
    return m


def europa_clipper():
    m = Craft("europa-clipper")
    m.blanket("amber", ngon(.80, 20), -2.35, .55, cell=.12, crumple=.012, seed=13)                    # propulsion module
    m.quilt("silverfoil", (.78, .55, .78), (0, 1.18, 0), cell=.10, crumple=.012, seed=5, round_=.06)   # vault and instruments
    for s in (-1, 1):
        wing(m, (s * .84, -.8, 0), (s, 0, 0), (0, 0, -1), (2.45,) * 5, 4.1, (10, 16), arm=1.15, back="grey")
        for k in (1, 3):                                                                                # radar antennas on the wings
            m.tube("white", (s * (3.2 + 2.5 * k), -2.6, .12), (s * (3.2 + 2.5 * k), .2, .12), .02, n=10)
        m.pipe("white", [(s * 7.4, -2.95, .05), (s * 7.4, -11.7, .05)], .016, 7)
    m.dish("white", (0, -.75, -.86), (0, 0, -1), 1.55, .36, 0, 72, feed=.85)
    mast(m, (.5, 1.5, .7), (1.2, 2.1, 9.1), .055, "alloy", bays=34)
    for t in (.45, .72):
        m.box("silverfoil", V((.5, 1.5, .7)).lerp(V((1.2, 2.1, 9.1)), t), (.08, .08, .08), .02)
    m.box("alloy", (0, 1.78, .1), (.70, .035, .60), .012)
    camera(m, (-.35, 1.80, .1), (0, .35, 1), .55, .14, "white")
    camera(m, (.10, 1.85, .1), (0, .35, 1), .38, .10, "blackfoil")
    m.box("white", (.48, 1.95, .2), (.14, .13, .20), .02)
    radiator(m, (0, 1.15, .82), (.55, .34), Z, 12)
    m.nozzle((0, -2.38, 0), .06, .18, .36, "titanium")
    for k in range(4):
        a = TAU * k / 4 + math.pi / 4
        for j in range(3):
            m.nozzle(polar(.72, a + (j - 1) * .14, -2.38), .015, .05, .13, "steel", rings=1)
    return m


# --- The Sun ----------------------------------------------------------------------------
def solar_orbiter():
    m = Craft("solar-orbiter")
    body(m, (.95, .92, 1.0), skin="gold", cell=.10, seed=14)
    # The heat shield: black front, gap, titanium layers, doors for the telescopes.
    m.box("black", (0, 0, 1.62), (1.55, 1.2, .015), .01)
    for z in (1.56, 1.40, 1.32):
        m.box("titanium", (0, 0, z), (1.50, 1.16, .008), .006)
    for x in (-1.2, 1.2):
        for y in (-.8, .8):
            m.pipe("titanium", [(x, y, 1.6), (x * .72, y, 1.0)], .02, 8)
    for x, y, r in ((-.6, .45, .10), (-.15, .5, .14), (.45, .42, .09), (-.4, -.35, .11), (.3, -.3, .13), (.8, -.1, .06)):
        m.lathe("dark", [(0, .002), (r, .002), (r, .02), (r * 1.15, .02), (r * 1.15, 0)], 32, (x, y, 1.632), Z)
    for s in (-1, 1):
        with m.at(frame((s * .97, 0, .1), (s, 0, 0), (0, .35, 1))):
            m.tube("titanium", (0, 0, 0), (1.4, 0, 0), .05, n=16)
            for k in range(3):
                with m.at(move(1.4 + 1.05 + k * 2.16, 0, 0)):
                    m.solar(1.03, .60, 12, 7, back="white", gap=.012)
                    for j in range(6):
                        m.box("alloy", (0, .004, -.5 + j * .2), (1.02, .002, .018), 0)
    m.tube("titanium", (0, -.92, -.5), (0, -1.55, -.7), .05, n=16)
    m.dish("titanium", (0, -1.55, -.7), (0, -.3, -1), .55, .15, 6, feed=.32)
    mast(m, (0, .4, -1.0), (0, .4, -5.4), .045, "black")
    for z in (-2.4, -4.0):
        m.box("blackfoil", (0, .4, z), (.09, .09, .09), .02)
    for a in (0, 2.3, -2.3):                                                                             # radio antennas, 6.5 m
        m.pipe("titanium", [(math.sin(a) * 1.3, math.cos(a) * 1.0, 1.0), (math.sin(a) * 7.8, math.cos(a) * 7.5, 1.0)], .014, 7)
    radiator(m, (.0, .95, -.2), (.7, .6), Y, 10)
    m.nozzle((0, 0, -1.02), .03, .09, .18, "steel", -Z)
    corners(m, (.95, .92, 1.0), .03, -.7)
    return m


def helios():
    m = Craft("helios")
    m.lathe("gold", [(0, -.275), (.80, -.275), (.875, -.25), (.875, .25), (.80, .275), (0, .275)], 16, crease=20)
    for s in (-1, 1):                                                                                      # flared skirts: cells and mirrors
        for k in range(16):
            a0, a1 = TAU * k / 16, TAU * (k + 1) / 16
            rows = 10
            for j in range(rows):
                t0, t1 = j / rows + .01, (j + 1) / rows - .01
                q = [polar(.85 + .52 * t, a, s * (.30 + .76 * t)) for a, t in ((a0 + .012, t0), (a1 - .012, t0), (a1 - .012, t1), (a0 + .012, t1))]
                m.sheet("cells" if j % 2 else "alloy", q, .008)
        m.lathe("darkgrey", [(.84, s * .30), (1.36, s * 1.06)], 16, crease=20)
        m.ring("alloy", (0, s * 1.06, 0), 1.365, .012, n=16)
    m.tube("white", (0, .27, 0), (0, 1.45, 0), .14, n=28)
    m.lathe("alloy", [(.30, 1.35), (.12, 1.50), (.12, 2.30), (.30, 2.45)], 40)                               # despun reflector
    m.tube("white", (0, 1.45, 0), (0, 3.05, 0), .05, n=20)
    m.lathe("white", [(0, 0), (.07, 0), (.02, .25), (0, .25)], 20, (0, 3.05, 0))
    for a in (0, math.pi):
        mast(m, polar(.88, a, 0), polar(3.6, a, 0), .025, "alloy")
        m.pipe("steel", [polar(.88, a + 1.57, 0), polar(8, a + 1.57, 0)], .010, 6)
    m.nozzle((0, -.28, 0), .03, .10, .2, "steel")
    return m


def genesis():
    m = Craft("genesis")
    m.lathe("gold", [(0, -.32), (.95, -.32), (1.08, -.26), (1.10, .0), (1.05, .06), (0, .06)], 64)
    for s in (-1, 1):
        wing(m, (s * 1.08, 0, 0), (s, 0, 0), Y, (1.15, 1.15), 1.55, (8, 11), arm=.45, back="grey")
    m.lathe("cream", [(.76, .06), (.80, .10), (.62, .50), (.60, .50), (.60, .20), (0, .19)], 64)              # open sample capsule
    m.lathe("alloy", [(0, .30), (.50, .30), (.52, .33), (.52, .62), (.49, .62), (.49, .36), (0, .35)], 56)
    for k in range(5):                                                                                          # hexagons that caught the solar wind
        c = polar(.30, TAU * k / 5, .66 + .05 * (k % 3))
        m.lathe("alloy", [(0, 0), (.20, 0), (.20, .012), (0, .012)], 36, c)
        for i in range(-2, 3):
            for j in range(-2, 3):
                p = V((i * .072 + (j % 2) * .036, .014, j * .062))
                if p.length < .17:
                    m.lathe("glass" if (i + j + k) % 3 else "gold", [(0, 0), (.034, 0), (.034, .003), (0, .003)], 6, c + p, crease=20)
    with m.at(move(0, .15, -.85) @ turn(-1.9, "X")):
        m.lathe("cream", [(0, .42), (.25, .40), (.62, .18), (.76, .02), (.74, 0), (.60, .15), (0, .36)], 56, (0, 0, .78))
    m.pipe("alloy", [(-.2, .1, -.85), (0, .3, -1.0), (.2, .1, -.85)], .03, 8)
    corners(m, (.75, 0, .75), .025, -.25)
    m.tube("white", (.8, .06, .5), (.8, .42, .5), .03, n=14)
    return m


def euclid():
    m = Craft("euclid")
    body(m, (1.35, .55, 1.15), (0, -1.75, 0), "gold", .12, 15)
    for x in (-1, 0, 1):                                                                                          # sunshield with cells below
        for j in range(3):
            with m.at(frame((x * 1.03, -1.6 + j * 1.35, 1.42), X, Z)):
                if j < 2:
                    m.solar(.50, .65, 7, 9, gap=.01)
                else:
                    m.box("alloy", (0, 0, 0), (.50, .012, .65), .005)
    m.box("silverfoil", (0, -.25, 1.38), (1.56, 2.05, .02), .01)
    for s in (-1, 1):
        m.pipe("grey", [(s * 1.3, 1.5, 1.36), (s * .7, .6, .5)], .035, 9)
        m.pipe("grey", [(s * 1.3, -.4, 1.36), (s * .8, -1.2, .9)], .035, 9)
    m.lathe("silverfoil", [(.95, -1.2), (.98, -1.15), (.98, .35), (.82, .45), (.80, .45)], 64)                      # telescope
    m.lathe("blackfoil", [(.80, .40), (.82, .42), (.82, 2.15), (.78, 2.25), (.76, 2.25), (.76, .3), (0, .3)], 64)
    m.lathe("glass", [(0, .32), (.60, .36)], 56)
    m.ring("alloy", (0, 2.25, 0), .79, .018, n=64)
    m.pipe("alloy", [(.6, -2.3, -.6), (.8, -2.65, -.9)], .035, 9)
    m.dish("white", (.8, -2.65, -.9), (.2, -1, -.4), .35, .10, 6, feed=.2)
    corners(m, (1.35, .5, 1.15), .03, -2.0)
    return m


CRAFT = {
    "bepicolombo": bepicolombo, "mio": mio, "galileo_probe": galileo_probe, "huygens": huygens,
    "philae": philae, "hayabusa": hayabusa, "hayabusa2": hayabusa2, "mascot": mascot, "minerva_ii": minerva, "sci": impactor_sci,
    "dart": dart, "liciacube": liciacube, "giotto": giotto, "vega_bus": vega_bus, "suisei": suisei, "sakigake": sakigake, "ice": ice,
    "change_2": change_2, "lucy": lucy, "psyche_probe": psyche_probe, "hera": hera, "tianwen_2": tianwen_2, "new_horizons": new_horizons,
    "juice": juice, "europa_clipper": europa_clipper, "solar_orbiter": solar_orbiter, "helios": helios, "genesis": genesis, "euclid": euclid,
}
