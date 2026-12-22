"""Landers, rovers, wrecks and orbiters of Mars (docs/craft.md, docs/craft-mars.md).

Sizes come from mission press kits and papers; what is a guess is said in modelNote of examples/craft/mars.json.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import math
import random

import bmesh
from mathutils import Matrix, noise

import kit
from kit import TAU, WHITE, FOIL, GREY, Craft, V, aim, move, polar, turn, vec

X, Y, Z = V((1, 0, 0)), V((0, 1, 0)), V((0, 0, 1))
PI = math.pi
kit.MATERIALS.update({
    "tan": (WHITE, (.42, .27, .15)),            # SLA-561V ablator and PICA after entry
    "char": (WHITE, (.10, .075, .06)),
    "chute": (WHITE, (.86, .84, .80)),          # nylon and polyester, already dusted
    "chuteorange": (WHITE, (.74, .24, .07)),
    "bag": (WHITE, (.62, .55, .46)),            # Vectran airbags under dust
    "beige": (WHITE, (.72, .66, .55)),
    "chinagold": (FOIL, (.92, .52, .14)),
    "blast": (GREY, (.10, .09, .09)),
})


def oct_(n, r, start=0.):
    return [(r * math.sin(start + TAU * i / n), r * math.cos(start + TAU * i / n)) for i in range(n)]


def hoop(c, R, a, x=0.):
    return vec(c) + V((x, R * math.cos(a), R * math.sin(a)))


# --- shared pieces ------------------------------------------------------------
def wheel(m, c, side, R, w, cleats=24, spokes=6, tread="steel", spoke="alloy", chevron=.0, curved=False, crown=.06):
    """A machined drum with grousers, flexure spokes and a hub."""
    c = vec(c)
    prof = [(R * (1 - crown), -w / 2), (R * .985, -w * .38), (R, -w * .15), (R, w * .15), (R * .985, w * .38), (R * (1 - crown), w / 2)]
    inner = [(r - R * .035, y * .97) for r, y in prof][::-1]
    m.lathe(tread, [*prof, *inner, prof[0]], 48, c, X, 30.)
    for i in range(cleats):
        a = TAU * i / cleats
        pts = []
        for k in range(7):
            u = k / 6 - .5
            bend = chevron * (abs(u) * 2 if chevron > 0 else math.sin(u * TAU) * .8)
            pts.append(hoop(c, R * (1.012 - crown * (2 * u) ** 4), a + bend, u * w * .96))
        m.pipe(tread, pts, .005, 4, flat=(R * .012, R * .022))
    for i in range(spokes):
        a = TAU * i / spokes
        sweep = .55 if curved else .16
        pts = [hoop(c, R * (.20 + .76 * k / 6), a + sweep * math.sin(k / 6 * PI * .5), side * w * (.16 - .10 * k / 6)) for k in range(7)]
        m.pipe(spoke, pts, .004, 6, flat=(w * .12, R * .016))
    m.tube("steel", c - X * w * .32, c + X * w * .32, R * .19, n=24)
    m.lathe("alloy", [(0, .03 * R), (R * .10, .03 * R), (R * .22, 0), (R * .22, -.05 * R), (0, -.05 * R)], 24, c + X * side * w * .33, X * side)
    m.bolts("steel", c + X * side * w * .34, X * side, R * .14, 6, R * .025)


def camera(m, c, d, size=.05, eye=.45, body="white"):
    """A box camera with a hooded lens looking along d."""
    c, d = vec(c), vec(d).normalized()
    rot = aim(d)
    m.box(body, c, (size, size * 1.3, size * .8), size * .18, rot)
    m.tube("dark", c + d * size * 1.2, c + d * size * 1.8, size * eye, size * eye * 1.1, 20)
    m.lathe("glass", [(0, .004), (size * eye * .6, .003), (size * eye * .9, 0)], 18, c + d * size * 1.8, d)


def fittings(m, at, across, up, w, h, seed, boxes=5, cables=5, keep=None):
    """Harness and small units on a bare plate: `at` its middle, `across` and `up` its axes, w and h half sizes.
    The sort of thing that is there; which box stands where is not taken from a drawing."""
    rng, at, a, b = random.Random(seed), vec(at), vec(across).normalized(), vec(up).normalized()
    n = a.cross(b)
    free = keep or (lambda x, y: True)
    put = lambda x, y, z=0.: at + a * x + b * y + n * z
    rot = Matrix((a, b, n)).transposed().to_4x4()
    ends = []
    for _ in range(400):
        x, y = rng.uniform(-.86, .86) * w, rng.uniform(-.86, .86) * h
        if len(ends) >= boxes:
            break
        if not free(x, y) or any(math.hypot(x - q[0], y - q[1]) < .34 * min(w, h) for q in ends):
            continue
        sx, sy, sz = rng.uniform(.05, .13) * min(w, h), rng.uniform(.05, .13) * min(w, h), rng.uniform(.03, .08) * min(w, h)
        m.box(rng.choice(["alloy", "white", "dark", "alloy"]), put(x, y, sz), (sx, sy, sz), .004, rot)
        for i in (-1, 1):
            for j in (-1, 1):
                m.tube("steel", put(x + i * sx * 1.15, y + j * sy * .7), put(x + i * sx * 1.15, y + j * sy * .7, .006), .005, n=8)
        ends.append((x, y, sz))
    for k in range(cables if len(ends) > 1 else 0):       # bundles held down by clamps, turning square corners
        p, q = rng.sample(ends, 2)
        c = (p[0], q[1]) if rng.random() < .5 else (q[0], p[1])
        r = rng.uniform(.004, .007)
        pts = [put(p[0], p[1], p[2])] + [put(p[0] + (c[0] - p[0]) * t, p[1] + (c[1] - p[1]) * t, r) for t in (.35, .9)] + [put(c[0] + (q[0] - c[0]) * t, c[1] + (q[1] - c[1]) * t, r) for t in (.1, .65)] + [put(q[0], q[1], q[2])]
        m.pipe(rng.choice(["cream", "dark", "orange", "cream"]), pts, r, 7, bend=.03)
        for t in pts[1:-1]:
            m.box("steel", t + n * r * .6, (r * 2.2, r * 1.2, r * .9), .001, rot)


def shell(m, R, h, r_top, material="tan", inside="silverfoil", at=None, broken=0., seed=1, lip=.05, n=0):
    """A backshell or heat shield: a cone frustum with rounded shoulder, both skins."""
    prof = [(r_top * k / 5, h - .02 * R * (k / 5) ** 2) for k in range(6)]
    prof += [(r_top + (R - r_top) * k / 8, (h - .02 * R) * (1 - k / 8) + .06 * R * math.sin(PI * k / 8) * .25) for k in range(1, 9)]
    prof += [(R * 1.0, -lip * R * .5), (R * .97, -lip * R)]
    rng = random.Random(seed)
    n = n or (144 if broken else 64)
    if broken:                          # finer cells, so that a torn edge is ragged and not square
        prof = [(a[0] + (b[0] - a[0]) * k / 4, a[1] + (b[1] - a[1]) * k / 4) for a, b in zip(prof, prof[1:]) for k in range(4)] + prof[-1:]
    with m.at(at or move(0, 0, 0)):
        for mat, off in ((material, 0.), (inside, -.018 * R)):
            bm = bmesh.new()
            rings = []
            for r, y in prof:
                r2, y2 = (max(r + off * .4, 1e-3) if r > 0 else 0), y + off
                rings.append([bm.verts.new(polar(r2, TAU * i / n, y2)) for i in range(n)] if r2 > 1e-5 else [bm.verts.new((0, y2, 0))])
            whole = {}                  # how far a point is from the tear: below nought it is torn away
            tear = lambda p: .55 - broken - noise.noise(p * (2.1 / R) + V((seed, 0, 0))) - .30 * noise.noise(p * (9 / R)) - .12 * noise.noise(p * (31 / R)) - .10 * noise.noise(p * (70 / R))
            for v in bm.verts:
                whole[v] = tear(v.co - Y * off) if broken else 1.
            cuts = {}
            for a, b in zip(rings, rings[1:]):
                for i in range(n):
                    j = (i + 1) % n
                    q = [a[i % len(a)], b[i], b[j], a[j % len(a)]]
                    q = [v for k, v in enumerate(q) if v not in q[:k]]
                    left = []           # the part of the cell on this side of the tear
                    for v, w in zip(q, q[1:] + q[:1]):
                        if whole[v] >= 0:
                            left.append(v)
                        if (whole[v] >= 0) != (whole[w] >= 0):
                            key = frozenset((v, w))
                            if key not in cuts:
                                cuts[key] = bm.verts.new(v.co.lerp(w.co, whole[v] / (whole[v] - whole[w])))
                            left.append(cuts[key])
                    if len(left) > 2:
                        bm.faces.new(left if off == 0. else left[::-1])
            bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context="VERTS")
            if broken:
                for v in bm.verts:
                    v.co += V((1, 1, 1)) * 0 + noise.noise_vector(v.co * (1.7 / R) + V((0, seed, 0))) * R * .16 * broken
            m.add(mat, bm, 40.)
    return rng


def canopy(m, D, start, along, seed=0, bands=("chute", "chuteorange"), settle=.35):
    """A collapsed parachute: a crumpled, half-folded disc lying on the ground. The lines are too thin to be drawn."""
    start, along = vec(start), vec(along).normalized()
    across = along.cross(Y)
    skirt = start + along * D * 1.15
    n, rings = 144, 34
    grid = []
    for j in range(rings + 1):
        t = j / rings
        row = []
        for i in range(n):
            a = TAU * i / n
            pull = 1 + .22 * noise.noise(V((math.cos(a) * 1.3, math.sin(a) * 1.3, seed * 1.7)))
            u, v = math.cos(a) * t * D * .30 * pull, math.sin(a) * t * D * .24 * pull
            p = skirt + along * (D * .34 + u) + across * v
            q = V((p.x, p.z, seed * 3.1)) * (3.2 / D * 5)
            fold = abs(noise.noise(q * .55)) * 1.5 + abs(noise.noise(q * 1.7)) * .6 + abs(noise.noise(q * 4.3)) * .22
            ray = .5 + .5 * math.sin(a * 24 + noise.noise(q * .4) * 5)
            p += along * noise.noise(q * .8) * D * .05 + across * noise.noise(q * .8 + V((9, 0, 0))) * D * .05
            heap = .5 + 1.3 * max(0, noise.noise(q * .22 + V((0, 4, 0))))
            p.y = .015 + settle * heap * (fold * .62 + ray * .24 * t) * min(1, (1.02 - t) * 7)
            row.append(p)
        grid.append(row)
    for j in range(rings):
        t = (j + .5) / rings
        if .60 < t < .66:               # the gap between disc and band
            continue
        faces = {}
        for i in range(n):
            k = (i + 1) % n
            gore = i * 24 // n
            mat = bands[1] if (gore % 4 == 1 if t < .6 else gore % 2) else bands[0]
            faces.setdefault(mat, []).append((grid[j][i], grid[j][k], grid[j + 1][k], grid[j + 1][i]))
        for mat, quads in faces.items():
            CLOTH.setdefault((id(m), mat), []).extend(quads)
    for (key, mat), quads in list(CLOTH.items()):
        bm = bmesh.new()
        seen = {}
        for q in quads:
            vs = [seen.setdefault(tuple(round(c, 5) for c in p), None) or seen.__setitem__(tuple(round(c, 5) for c in p), bm.verts.new(p)) or seen[tuple(round(c, 5) for c in p)] for p in q]
            vs = [v for k, v in enumerate(vs) if v not in vs[:k]]
            if len(vs) > 2:
                f = bm.faces.new(vs)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
        if sum(f.normal.y for f in bm.faces) < 0:
            bmesh.ops.reverse_faces(bm, faces=bm.faces[:])
        m.add(mat, bm, 75.)
    CLOTH.clear()


CLOTH = {}


def rubble(m, count, spread, size, materials, seed, squash=.4, away=None):
    """Torn sheet and broken structure thrown about."""
    rng = random.Random(seed)
    for i in range(count):
        r, a = spread * rng.random() ** 1.6, rng.random() * TAU
        if away is not None:
            a = away + rng.gauss(0, .38)
            r = spread * rng.random() ** 1.2
        s = size * (.25 + rng.random() ** 2 * 1.2) * (1 - .5 * r / spread)
        bm = bmesh.new()
        bmesh.ops.create_icosphere(bm, subdivisions=2, radius=s) if rng.random() < .35 else bmesh.ops.create_grid(bm, x_segments=5, y_segments=4, size=s)
        for v in bm.verts:
            v.co = V((v.co.x, v.co.y * rng.uniform(.96, 1.04), v.co.z * squash)) + noise.noise_vector(v.co * (1.6 / s) + V((i, seed, 0))) * s * .45
        if len(bm.faces) < 40:          # a sheet has two sides
            both = bmesh.ops.duplicate(bm, geom=bm.faces[:])["geom"]
            bmesh.ops.reverse_faces(bm, faces=[g for g in both if isinstance(g, bmesh.types.BMFace)])
        rot = turn(rng.random() * TAU, "Y") @ turn(rng.uniform(-1.9, -1.2), "X")
        m.add(rng.choice(materials), bm, 30., move(polar(r, a, s * rng.uniform(.05, .35))) @ rot)


# --- Soviet landers, 1971-1974 ---------------------------------------------------
def mars3():
    """The automatic station of Mars 2, 3, 6 and 7: a 1.2 m ball on four opened petals."""
    m = Craft("mars3")
    R = .52
    m.lathe("beige", [(0, .13), (.28, .15), (.46, .28), (R, .50), (.50, .66), (.44, .80), (.36, .88)], 64)
    m.lathe("alloy", [(.36, .88), (.385, .885), (.385, .915), (.30, .93), (0, .94)], 48)
    m.ring("steel", (0, .50, 0), R + .004, .014, n=64)
    for i in range(16):
        a = TAU * i / 16
        m.box("steel", polar(R + .012, a, .50), (.014, .028, .012), .003, turn(a, "Y"))
    # Petals set the ball upright: curved shells of foam and glass cloth, metal ribs inside.
    for i in range(4):
        a = TAU * (i + .5) / 4
        with m.at(turn(a, "Y") @ move(0, .15, .40) @ turn(.24, "X")):
            n, k = 14, 9
            for mat, off in (("cream", 0.), ("alloy", .022)):
                bm = bmesh.new()
                rows = []
                for j in range(k + 1):
                    t = j / k
                    w = .40 * math.sin(PI * (.30 + .62 * t)) ** .7
                    rows.append([bm.verts.new((w * (2 * s / n - 1), off + .10 * t * t + .10 * (2 * s / n - 1) ** 2, .02 + .62 * t)) for s in range(n + 1)])
                for j in range(k):
                    for s in range(n):
                        q = (rows[j][s], rows[j + 1][s], rows[j + 1][s + 1], rows[j][s + 1])
                        bm.faces.new(q if off else q[::-1])
                m.add(mat, bm, 60.)
            for x in (-.18, 0, .18):
                m.pipe("steel", [(x, .035 + .5 * x * x, .05), (x * 1.05, .06 + .5 * x * x, .35), (x * .9, .125 + .4 * x * x, .60)], .010, 6)
            m.tube("steel", (-.14, .03, .0), (.14, .03, .0), .022, n=14)
        m.pipe("steel", [polar(.44, a, .40), polar(.72, a, .24)], .012, 7)
    # Two cycloramic television heads, whip antennas, instruments on booms.
    for x in (-.13, .13):
        m.tube("alloy", (x, .93, .06), (x, 1.13, .06), .038, n=20)
        m.lathe("dark", [(.039, 0), (.041, .02), (.041, .06), (.039, .08)], 24, (x, 1.02, .06), arc=PI * 1.2, start=-PI * .6)
        m.ball("alloy", (x, 1.135, .06), .038, 18, (1, .5, 1))
    for i in range(4):
        a = TAU * i / 4 + .2
        b = polar(.30, a, .92)
        m.tube("steel", b, b + V((0, .05, 0)), .016, n=10)
        m.pipe("steel", [b, polar(.42, a, 1.25), polar(.62, a, 1.62)], .0045, 5, bend=.2)
    m.pipe("alloy", [(-.30, .90, -.10), (-.52, 1.05, -.18), (-.66, 1.32, -.20)], .010, 7, bend=.1)
    m.lathe("alloy", [(0, 0), (.055, 0), (.055, .012), (0, .012)], 20, (-.66, 1.32, -.20))
    m.box("white", (.24, .97, -.14), (.09, .04, .07), .01)
    m.box("dark", (0, .965, -.22), (.05, .03, .04), .008)
    m.pipe("alloy", [(.28, .86, .24), (.50, .62, .52), (.62, .10, .74)], .011, 7, bend=.08)
    m.box("steel", (.62, .06, .74), (.05, .04, .06), .01)
    return m


def prop_m():
    """The walking rover of Mars 2 and 3: 4.5 kg, 215 x 160 x 60 mm, two skis, a 15 m cable."""
    m = Craft("prop_m")
    m.box("alloy", (0, .115, 0), (.08, .030, .1075), .010)
    m.quilt("cream", (.078, .012, .104), (0, .150, 0), cell=.02, puff=.002, crumple=.002, round_=.012)
    for s in (-1, 1):
        m.pipe("alloy", [(s * .100, .035, -.135), (s * .100, .010, -.11), (s * .100, .008, .11), (s * .100, .040, .145)], .01, 8, bend=.03, flat=(.018, .004))
        for z in (-.045, .045):
            m.pipe("steel", [(s * .082, .115, z), (s * .100, .012, z)], .006, 7)
        m.tube("steel", (s * .078, .115, 0), (s * .094, .115, 0), .022, n=18)
    m.pipe("steel", [(-.075, .10, .108), (-.09, .07, .165), (.09, .07, .165), (.075, .10, .108)], .004, 6, bend=.02)
    m.tube("dark", (.03, .10, -.108), (.03, .10, -.135), .012, n=12)
    m.pipe("dark", [(.03, .10, -.13), (.05, .012, -.24), (-.10, .008, -.55), (.12, .008, -.95), (-.05, .008, -1.5)], .0025, 5, bend=.2)
    m.tube("steel", (-.035, .085, .02), (-.035, .035, .02), .012, .009, 12)
    m.lathe("steel", [(0, 0), (.006, .02), (.006, .03)], 10, (-.035, .012, .02))
    return m


# --- small and lost ones ------------------------------------------------------------
def beagle2():
    """Beagle 2 with the fourth panel closed: that is what kept its antenna covered."""
    m = Craft("beagle2")
    R = .325
    m.lathe("tan", [(0, .0), (.16, .004), (.27, .045), (R, .10), (R, .125), (R - .012, .125), (R - .014, .11), (0, .11)], 64)
    m.ring("alloy", (0, .124, 0), R - .006, .006, n=64)
    for i, r in enumerate((.10, .19, .26)):
        for k in range(3 + 2 * i):
            a = TAU * k / (3 + 2 * i) + i
            m.box(("alloy", "gold", "dark")[(i + k) % 3], polar(r, a, .125), (.032, .018 + .007 * (k % 3), .024), .005, turn(a, "Y"))
    m.pipe("white", [polar(.29, .3 * i, .13) for i in range(16)], .004, 5)
    # The lid with its solar panels: three unfolded in a fan, one still lying over them.
    hinge = V((0, .11, -.33))

    def disc(c, up=1, tilt=0.):
        with m.at(move(c) @ turn(tilt, "X")):
            m.lathe("beige", [(0, -.012), (.285, -.012), (.29, -.006), (.29, 0), (0, 0)], 56)
            s = .052
            for i in range(-6, 6):
                for j in range(-6, 6):
                    x, z = (i + .5) * s, (j + .5) * s
                    if math.hypot(abs(x) + s / 2, abs(z) + s / 2) < .285:
                        m.box("cells", (x, .002 * up, z), (s * .47, .0015, s * .47), 0)
    m.lathe("tan", [(0, .0), (.16, .004), (.27, .04), (.318, .07), (.318, .09), (0, .09)], 64, (0, .01, -.67))
    disc((0, .106, -.67))
    for a in (-1.15, 1.15):
        c = V((0, 0, -.67)) + polar(.62, PI + a) * 1.0
        disc((c.x, .055, c.z), tilt=.03)
        m.tube("steel", V((0, .10, -.67)) + polar(.30, PI + a), V((0, .075, -.67)) + polar(.335, PI + a), .018, n=12)
    with m.at(move(0, .135, -.665)):
        m.lathe("beige", [(0, .02), (.27, .02), (.285, .013), (.285, .004), (0, .004)], 56)
    m.tube("steel", hinge - X * .09, hinge + X * .09, .016, n=14)
    # The arm with its instrument head stays folded.
    m.pipe("alloy", [(.12, .15, .16), (.10, .185, -.05), (-.10, .185, -.02), (-.09, .165, .12)], .011, 8, bend=.03)
    for p, r in (((.12, .15, .16), .02), ((.10, .185, -.05), .018), ((-.10, .185, -.02), .018)):
        m.tube("dark", vec(p) - Y * .02, vec(p) + Y * .02, r, n=16)
    m.box("gold", (-.09, .17, .13), (.045, .028, .045), .008)
    for x in (-.11, -.07):
        m.tube("dark", (x, .17, .175), (x, .17, .195), .009, n=12)
    return m


def ds2():
    """One of the two Deep Space 2 probes: the aftbody at the surface, its shell shattered on impact."""
    m = Craft("ds2")
    m.lathe("alloy", [(0, .012), (.060, .012), (.068, .02), (.068, .075), (.060, .085), (0, .085)], 40)
    m.ring("gold", (0, .05, 0), .069, .003, n=40)
    m.tube("steel", (0, .08, 0), (0, .205, 0), .0035, n=8)
    for i in range(3):
        a = TAU * i / 3
        m.pipe("steel", [(0, .195, 0), polar(.03, a, .222)], .0018, 5)
    m.box("cells", (.03, .087, 0), (.018, .002, .018), 0)
    m.box("dark", (-.03, .089, .01), (.012, .005, .014), .002)
    rubble(m, 26, .75, .055, ["cream", "tan", "beige"], 5, .3)
    return m


# --- parachutes, shields, wrecks ----------------------------------------------------
def aeroshell(name, D, shell_d, h, top, material="tan", seed=3, tilt=.12, broken=.1):
    def build():
        m = Craft(name)
        R = shell_d / 2
        shell(m, R, h, top, material, at=move(0, R * math.sin(tilt) * .92, 0) @ turn(tilt, "X"), broken=broken, seed=seed)
        with m.at(move(0, R * math.sin(tilt) * .92, 0) @ turn(tilt, "X")):
            m.lathe("alloy", [(top * .55, h - .03), (top * .60, h + .07), (top * .52, h + .07), (top * .5, h - .03)], 32)
            for i in range(8):
                m.box("steel", polar(R * .985, TAU * i / 8, .02), (.03, .05, .02), .006, turn(TAU * i / 8, "Y"))
        rubble(m, 18, R * 2.3, .16, [material, "silverfoil", "char"], seed + 5, .3)
        return m
    return build


def parachute(name, D, seed, bands=("chute", "chuteorange")):
    """The canopy stands by itself, so that it lies on its own piece of ground: its middle is 1.49 D along the lines from the shell."""
    def build():
        m = Craft(name)
        canopy(m, D, (0, .25, -1.49 * D), (0, 0, 1), seed, bands, .60)
        return m
    return build


def heatshield(name, D, h, seed, broken=.24, tilt=.3, mats=("char", "silverfoil")):
    def build():
        m = Craft(name)
        R = D / 2
        # It fell nose down and burst: the shell lies open like a bowl with a torn rim.
        shell(m, R, h, R * .12, mats[0], mats[1], at=move(0, h * .93 + R * math.sin(tilt) * .25, 0) @ turn(PI + tilt, "X"), broken=broken, seed=seed)
        with m.at(move(R * 1.5, .08, R * .7) @ turn(.5, "Y")):
            shell(m, R * .5, h * .4, R * .1, mats[0], mats[1], at=turn(.16, "Z"), broken=.42, seed=seed + 9)
        rubble(m, 46, R * 2.6, R * .17, [mats[0], mats[1], "tan", "tan"], seed + 2, .3)
        return m
    return build


def skycrane_wreck():
    """The descent stage after its fly-away: tanks, a bent frame and engines strewn away from the rover."""
    m = Craft("skycrane_wreck")
    for i, (x, z, r) in enumerate(((-.5, .3, .30), (.55, .1, .28), (.1, 1.2, .29))):
        bm = bmesh.new()
        bmesh.ops.create_uvsphere(bm, u_segments=36, v_segments=24, radius=r)
        for v in bm.verts:          # dented by the fall
            d = noise.noise(v.co * 3.1 + V((i * 5, 0, 0)))
            v.co *= 1 - .42 * max(0, d) - (.25 if v.co.y > r * .55 and i == 1 else 0)
        m.add("titanium", bm, 50., move(x, r * .72, z))
        m.ring("steel", (x, r * .7, z), r * 1.0, .012, (.2, 1, .1), 36, 6)
    rng = random.Random(8)
    for i in range(22):
        p = polar(rng.random() * 2.4, rng.random() * TAU, .05 + rng.random() * .25)
        d = V((rng.uniform(-1, 1), rng.uniform(-.1, .35), rng.uniform(-1, 1))) * .75
        q = p + d + V((0, .1, 0))
        q.y = max(q.y, .03)
        m.pipe(rng.choice(["alloy", "alloy", "steel", "dark"]), [p, (p + q) / 2 + V((0, rng.uniform(-.02, .12), 0)), q], rng.uniform(.012, .03), 7, bend=.12)
    for i in range(5):
        a = 1.3 * i
        with m.at(move(polar(1.0 + .35 * i, a, .12)) @ aim((math.sin(a), .25, math.cos(a)))):
            m.nozzle((0, .15, 0), .035, .13, .26, "blast")
    rubble(m, 90, 4.2, .22, ["alloy", "silverfoil", "gold", "dark", "blast", "white"], 3, .3)
    return m


def schiaparelli():
    """Schiaparelli hit at 540 km/h with full tanks: a shallow pit, torn foil and ring."""
    m = Craft("schiaparelli")
    shell(m, .82, .28, .25, "char", "silverfoil", at=move(.4, .22, .2) @ turn(PI + .5, "X"), broken=.38, seed=4)
    for i in range(7):
        a = TAU * i / 7
        m.pipe("alloy", [polar(.55, a, .06), polar(.70, a + .45, .16), polar(.60, a + .8, .05)], .022, 7, bend=.1)
    for i, p in enumerate(((-.4, .1, -.3), (.1, .1, -.6), (-.7, .08, .4))):
        bm = bmesh.new()
        bmesh.ops.create_uvsphere(bm, u_segments=28, v_segments=18, radius=.17)
        for v in bm.verts:
            v.co *= 1 - .8 * max(0, noise.noise(v.co * 6 + V((i * 3, 0, 0))))
        m.add("titanium", bm, 40., move(p))
    rubble(m, 110, 4.5, .20, ["char", "silverfoil", "alloy", "gold", "blast", "white"], 11, .3)
    return m


def mpl_wreck():
    """No picture of the wreck exists: broken legs, panels and tanks as after a fall from 40 m."""
    m = Craft("mpl_wreck")
    with m.at(move(0, .42, 0) @ turn(.34, "Z") @ turn(.2, "X")):
        m.prism("alloy", oct_(8, .75, PI / 8), -.1, .02, .02)
        m.blanket("gold", oct_(8, .52, PI / 8), .02, .34, cell=.06, puff=.01, crumple=.02, seed=2)
        for s in (-1, 1):
            with m.at(move(s * 1.15, .0, 0) @ turn(s * -.35, "Z")):
                m.solar(.42, .55, 7, 9)
    for i, a in enumerate((.3, 2.2, 4.4)):
        m.pipe("alloy", [polar(.55, a, .35), polar(1.1, a, .18), polar(1.45, a + .2, .04)], .024, 9, bend=.1)
        m.lathe("alloy", [(0, 0), (.13, .01), (.15, .04), (.05, .05), (0, .05)], 28, polar(1.5, a + .2, .01), (.3, 1, .1))
    for x in (-.35, .4):
        m.ball("titanium", (x, .22, .72), .20, 28, (1, .84, 1))
    rubble(m, 60, 3.6, .17, ["alloy", "gold", "silverfoil", "white", "dark"], 21, .3)
    return m


def mars2_wreck():
    m = Craft("mars2_wreck")
    shell(m, 1.45, .75, .25, "char", "alloy", at=move(.5, .55, -.6) @ turn(PI + .6, "X"), broken=.34, seed=6)
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=48, v_segments=30, radius=.55)
    for v in bm.verts:
        v.co *= 1 - .7 * max(0, noise.noise(v.co * 2.4 + V((3, 1, 0))))
    m.add("beige", bm, 45., move(-.7, .33, .5))
    m.ring("steel", (-.7, .33, .5), .54, .016, (.3, 1, .2), 48)
    for i in range(3):
        a = 2.1 * i
        m.pipe("steel", [polar(.9, a, .05), polar(1.5, a + .3, .18), polar(2.1, a + .2, .03)], .012, 6, bend=.15)
    rubble(m, 100, 5., .24, ["beige", "char", "alloy", "cream", "steel"], 14, .3)
    return m


# --- Tianwen-1 ------------------------------------------------------------------------
def tianwen_lander():
    m = Craft("tianwen_lander")
    m.blanket("chinagold", oct_(8, 1.05, PI / 8), .62, 1.32, cell=.08, puff=.012, crumple=.012, seed=4, round_=.06)
    m.prism("alloy", oct_(8, 1.13, PI / 8), 1.33, 1.38, .012)
    m.prism("alloy", oct_(8, 1.10, PI / 8), .56, .61, .012)
    m.nozzle((0, .62, 0), .09, .34, .34, "dark")
    for i in range(4):
        a = PI / 4 + TAU * i / 4
        hinge = polar(1.02, a, 1.18)
        m.leg(hinge, [polar(.95, a - .38, .66), polar(.95, a + .38, .66)], polar(1.95, a, 0.), .24, .055, wrap="chinagold")
        m.box("steel", polar(1.08, a, 1.0), (.09, .22, .05), .02, turn(a, "Y"))
    # Two rails reach the ground in front: the rover rolled down them.
    for s in (-1, 1):
        top, foot = V((s * .78, 1.40, 1.0)), V((s * .78, .03, 3.35))
        for x in (-.13, .13):
            m.pipe("alloy", [(s * .78 + x, 1.40, -.95), top + X * x, foot + X * x], .018, 8, bend=.06, flat=(.012, .028))
        for k in range(26):
            t = k / 25
            p = top.lerp(foot, t)
            m.box("steel", p, (.13, .006, .014), .003, turn(.53, "X"))
        for k in range(9):
            m.box("steel", (s * .78, 1.40, -.9 + .22 * k), (.13, .006, .014), .003)
    # The flag, the olympic mascots' plate and the camera mast stay behind.
    m.pipe("alloy", [(-1.12, .95, .35), (-1.20, .95, .35), (-1.20, 1.22, .35)], .010, 7)
    fittings(m, (0, 1.382, .02), X, Z * -1, .58, .62, 21, 11, 12, lambda x, y: math.hypot(x, y) > .16)
    m.sheet("red", [(-1.21, .82, .10), (-1.21, .82, .58), (-1.21, 1.14, .58), (-1.21, 1.14, .10)], .004)
    for x, z in ((-.3, -.5), (.35, -.45)):
        m.tube("titanium", (x, 1.38, z), (x, 1.52, z), .12, n=30)
    m.box("white", (0, 1.43, -.6), (.12, .05, .08), .01)
    m.tube("white", (.3, 1.38, .45), (.3, 1.66, .45), .02, n=12)
    m.lathe("white", [(0, 0), (.05, 0), (.06, .04), (.02, .10), (0, .10)], 20, (.3, 1.66, .45))
    return m


def zhurong():
    """240 kg, 2.6 x 3.0 x 1.85 m with the four butterfly panels open."""
    m = Craft("zhurong")
    m.box("chinagold", (0, .66, 0), (.43, .17, .66), .03)
    m.quilt("chinagold", (.42, .16, .65), (0, .66, 0), cell=.06, puff=.012, crumple=.010, seed=6)
    m.box("alloy", (0, .845, 0), (.46, .012, .70), .008)
    for x, z in ((-.2, .1), (.2, .1)):          # n-undecane heat collectors under round windows
        m.lathe("dark", [(0, .02), (.13, .02), (.14, .01), (.14, 0)], 40, (x, .857, z))
        m.ring("steel", (x, .872, z), .142, .008, n=40)
    # Butterfly wings: two at the front, two swept back.
    panels = [((.55, .10), (1.42, .62), (1.50, .05), (1.22, -.28), (.50, -.12)), ((.50, -.20), (1.18, -.38), (1.38, -.92), (.98, -1.30), (.46, -.78))]
    for s in (-1, 1):
        for q in panels:
            pts = [V((s * x, .90, z)) for x, z in q]
            m.sheet("grey", pts, .022, .004)
            cx, cz = sum(x for x, _ in q) / 5, sum(z for _, z in q) / 5
            n = 15
            for i in range(n):
                for j in range(n):
                    x, z = .42 + 1.12 * (i + .5) / n, -1.34 + 2.0 * (j + .5) / n
                    ok = True
                    for (ax, az), (bx, bz) in zip(q, q[1:] + q[:1]):
                        side = (bx - ax) * (z - az) - (bz - az) * (x - ax)
                        ref = (bx - ax) * (cz - az) - (bz - az) * (cx - ax)
                        if side * ref <= 0 or abs(side) / math.hypot(bx - ax, bz - az) < .055:
                            ok = False
                    if ok:
                        m.box("cells", (s * x, .9125, z), (.0345, .002, .0635), 0)
            m.pipe("alloy", [*pts], .010, 6, True)
        for z in (.0, -.5):
            m.tube("steel", (s * .44, .87, z - .05), (s * .44, .87, z + .05), .025, n=14)
            m.tube("steel", (s * .44, .87, z), (s * .54, .895, z), .018, n=10)
    # Six wheels on an active suspension.
    for s in (-1, 1):
        cs = [V((s * .74, .15, z)) for z in (.78, -.06, -.82)]
        for c in cs:
            wheel(m, c, s, .15, .20, 20, 8, "alloy", chevron=.10, crown=.02)
            m.tube("dark", c - X * s * .20, c - X * s * .09, .055, n=20)
            m.tube("white", c - X * s * .19 + Y * .03, c - X * s * .19 + Y * .30, .038, n=16)
            m.tube("alloy", c - X * s * .19 + Y * .29, c - X * s * .19 + Y * .37, .052, n=18)
        a, b, d = (c - X * s * .19 + Y * .34 for c in cs)
        pivot = V((s * .50, .62, .16))
        m.pipe("alloy", [a, pivot + V((0, -.02, .18)), pivot], .03, 9, bend=.12, flat=(.024, .036))
        m.pipe("alloy", [pivot, (b + d) / 2 + Y * .06], .03, 9, flat=(.024, .036))
        m.pipe("alloy", [b, (b + d) / 2 + Y * .07, d], .028, 9, bend=.12, flat=(.022, .034))
        m.tube("steel", pivot - X * s * .10, pivot + X * s * .035, .06, n=22)
        m.tube("steel", (b + d) / 2 + V((-s * .03, .06, 0)), (b + d) / 2 + V((s * .03, .06, 0)), .045, n=20)
    # Mast, eyes and the dish behind it.
    m.tube("white", (0, .85, .52), (0, 1.52, .52), .036, .030, 20)
    m.ring("steel", (0, 1.0, .52), .040, .006)
    m.box("white", (0, 1.58, .53), (.20, .045, .05), .014)
    for x in (-.135, .135):
        m.tube("white", (x, 1.60, .50), (x, 1.60, .61), .043, n=22)
        m.lathe("glass", [(0, .006), (.022, .004), (.034, 0)], 20, (x, 1.60, .612), Z)
    m.box("white", (0, 1.66, .53), (.055, .04, .07), .012)
    m.tube("dark", (0, 1.66, .60), (0, 1.66, .63), .026, n=18)
    m.tube("white", (0, .85, -.42), (0, 1.16, -.42), .025, n=14)
    m.dish("white", (0, 1.18, -.42), (0, .82, -.45), .18, .045, back="gold", feed=.11)
    for x in (-.34, .34):
        m.pipe("steel", [(x, .85, .68), (x * 1.02, .62, .86), (x * 1.02, .34, .98)], .011, 7, bend=.05)     # radar antennas
        m.tube("white", (x * 1.02, .36, .97), (x * 1.02, .30, 1.0), .018, n=12)
        camera(m, (x * .45, .72, .69), (0, -.35, 1), .03, .5, "dark")
    fittings(m, (0, .859, -.25), X, Z * -1, .36, .34, 22, 7, 8, lambda x, y: math.hypot(x, y - .17) > .10)
    m.sheet("red", [(.20, .66, .683), (.37, .66, .683), (.37, .77, .683), (.20, .77, .683)], .003)
    m.pipe("alloy", [(-.38, .86, -.6), (-.38, 1.45, -.66)], .006, 6)                                         # weather mast
    m.box("white", (-.38, 1.47, -.66), (.03, .02, .03), .005)
    return m


# --- NASA rovers and landers -----------------------------------------------------------
def rocker(m, s, front, middle, rear, pivot, bogie, r, material="alloy"):
    """Rocker-bogie: the rocker carries the front wheel, the bogie the other two."""
    m.pipe(material, [front, front.lerp(pivot, .25) + Y * .10, pivot], r, 10, bend=.16, flat=(r * .9, r * 1.35))
    m.pipe(material, [pivot, bogie], r, 10, flat=(r * .9, r * 1.35))
    m.pipe(material, [middle, bogie + V((0, .03, .02)), bogie], r, 10, bend=.08, flat=(r * .8, r * 1.2))
    m.pipe(material, [bogie, bogie + V((0, .02, -.04)), rear], r, 10, bend=.08, flat=(r * .8, r * 1.2))
    for p, k in ((pivot, 2.4), (bogie, 2.0)):
        m.tube("steel", p - X * s * r * 1.9, p + X * s * r * 1.6, r * k, n=26)
        m.lathe("alloy", [(0, .012), (r * 1.4, .01), (r * 1.9, 0)], 24, p + X * s * r * 1.6, X * s)
        m.bolts("dark", p + X * s * r * 1.62, X * s, r * 1.6, 8, r * .16)


def big_rover(name):
    """Curiosity and Perseverance: one chassis 3 m long, different wheels, arms, eyes."""
    percy = name == "perseverance"
    m = Craft(name)
    R, w = (.2625, .30) if percy else (.25, .40)
    top = 1.10
    # Warm electronics box with its belly pan and deck.
    outline = [(-.56, -.86), (.56, -.86), (.60, -.78), (.60, .78), (.54, .90), (-.54, .90), (-.60, .78), (-.60, -.78)]
    m.prism("white", outline, .66, top, .025)
    m.prism("white", [(x * 1.06, z * 1.03) for x, z in outline], top, top + .022, .008)
    m.prism("alloy", [(x * .90, z * .93) for x, z in outline], .60, .665, .02)
    for i in range(7):
        m.box("alloy", (0, .592, -.7 + .23 * i), (.50, .010, .012), .004)
    rng = random.Random(4 if percy else 7)
    for i in range(26):                              # deck fittings: boxes, connectors, filler ports
        x, z = rng.uniform(-.5, .5), rng.uniform(-.75, .62)
        h = rng.uniform(.012, .045)
        m.box(rng.choice(["white", "alloy", "white", "darkgrey"]), (x, top + .022 + h, z), (rng.uniform(.025, .085), h, rng.uniform(.025, .085)), .006)
    for i in range(6):
        x = rng.uniform(-.45, .45)
        m.pipe(rng.choice(["alloy", "gold", "white"]), [(x, top + .03, -.75), (x + rng.uniform(-.12, .12), top + .035, -.1), (rng.uniform(-.45, .45), top + .03, .6)], .007, 6, bend=.12)
    for k in range(40):
        a = k / 40
        m.tube("steel", (-.60 + 1.2 * a, top + .02, .82), (-.60 + 1.2 * a, top + .028, .82), .007, n=6)
    # Wheels, steering and suspension.
    for s in (-1, 1):
        cs = [V((s * (1.16 if i != 1 else 1.22), R, z)) for i, z in enumerate((1.12, .02, -1.10))]
        for i, c in enumerate(cs):
            wheel(m, c, s, R, w, 48 if percy else 24, 6, "alloy", "titanium", .055 if percy else .10, curved=True, crown=.035)
            m.tube("alloy", c - X * s * (w * .5 + .13), c - X * s * w * .2, .072, n=26)
            knee = c - X * s * (w * .5 + .09)
            m.tube("alloy", knee, knee + Y * .30, .045, n=16)
            if i != 1:                                # corner wheels steer
                m.tube("white", knee + Y * .27, knee + Y * .46, .068, n=26)
                m.ring("steel", knee + Y * .37, .071, .007, n=26)
        up = [c - X * s * (w * .5 + .09) + Y * (.42 if i != 1 else .30) for i, c in enumerate(cs)]
        rocker(m, s, up[0], up[1], up[2], V((s * .80, .84, .20)), V((s * .90, .64, -.55)), .040, "alloy" if percy else "alloy")
        m.pipe("dark", [up[0] + X * s * .02, V((s * .84, .92, .22)), V((s * .62, 1.0, .1))], .011, 6, bend=.12)
        m.pipe("steel", [(s * .80, .86, .20), (s * .72, top + .06, .16), (0, top + .075, .14)], .018, 8, bend=.08)    # differential
    # MMRTG with its fins, tilted out of the tail.
    with m.at(move(0, 1.02, -1.22) @ turn(-1.04 - PI / 2, "X")):
        m.tube("white", (0, -.33, 0), (0, .33, 0), .135, n=40)
        for i in range(8):
            a = TAU * i / 8 + .2
            with m.at(turn(a, "Y")):
                m.box("white", (0, 0, .22), (.006, .30, .10), .002)
                m.pipe("alloy", [(0, -.28, .315), (0, .28, .315)], .008, 6)
        for y in (-.33, .33):
            m.ring("alloy", (0, y, 0), .13, .012, n=40)
    for s in (-1, 1):                                # heat exchanger plates on both sides of the generator
        m.sheet("white", [(s * .44, .80, -.92), (s * .50, .84, -1.52), (s * .50, 1.36, -1.42), (s * .44, 1.26, -.90)], .014, .003)
        m.pipe("alloy", [(s * .43, 1.0, -.88), (s * .49, 1.06, -1.46)], .012, 7)
    # Mast.
    mx, mz = (.40, .72)
    m.tube("white", (mx, top + .02, mz), (mx, top + .14, mz), .085, n=30)
    m.tube("white", (mx, top + .12, mz), (mx, 1.86, mz), .050, n=26)
    for y in (1.35, 1.6):
        m.ring("steel", (mx, y, mz), .053, .006, n=26)
    m.pipe("dark", [(mx + .06, top + .05, mz), (mx + .058, 1.4, mz), (mx + .05, 1.86, mz)], .010, 6)
    m.tube("alloy", (mx, 1.84, mz), (mx, 1.93, mz), .072, n=28)
    m.box("white", (mx, 2.045, mz - .01), (.19, .115, .17), .026)                    # ChemCam or SuperCam
    m.tube("white", (mx, 2.06, mz + .15), (mx, 2.06, mz + .20), .082, n=36)
    m.lathe("glass", [(0, .008), (.05, .006), (.066, 0)], 32, (mx, 2.06, mz + .202), Z)
    m.box("white", (mx, 1.905, mz + .06), (.27, .035, .06), .01)
    for x in (-.21, -.125, .125, .21):
        big = abs(x) < .15
        m.box("white" if big else "dark", (mx + x, 1.915, mz + .11), (.034, .04, .05), .008)
        m.tube("dark", (mx + x, 1.915, mz + .155), (mx + x, 1.915, mz + .178), .024 if big else .014, n=18)
    for i, a in enumerate((.9, -1.2)):                                              # wind sensors
        d = V((math.sin(a), 0, math.cos(a)))
        m.tube("dark", V((mx, 1.62 - .1 * i, mz)), V((mx, 1.62 - .1 * i, mz)) + d * .19, .013, n=12)
    # High-gain antenna, low-gain and UHF.
    m.tube("white", (-.38, top, -.30), (-.38, top + .16, -.30), .04, n=18)
    with m.at(move(-.38, top + .30, -.28) @ turn(.75, "X")):
        m.prism("white", oct_(6, .16), -.015, .015, .008)
        m.prism("dark", oct_(6, .145), .015, .019, .001)
    m.tube("white", (.42, top, -.62), (.42, top + .30, -.62), .055, n=24)
    m.lathe("white", [(.055, 0), (.05, .03), (.02, .05), (0, .05)], 24, (.42, top + .30, -.62))
    m.tube("white", (-.18, top, -.66), (-.18, top + .11, -.66), .03, n=16)
    # Hazard cameras front and back.
    for z, d in ((.905, 1), (-.87, -1)):
        for x in (-.12, .12):
            camera(m, (x, .74 if d > 0 else .82, z + d * .03), (0, -.45, d), .026, .5, "dark")
    # The arm: shoulder at the front, elbow out, the turret near the ground.
    sh = V((-.40, .78, .93))
    el, wr = sh + V((.12, .52, .62)), sh + V((.42, .05, 1.10))
    m.tube("white", sh - Y * .12, sh + Y * .12, .075, n=28)
    m.tube("white", sh + V((-.09, .02, .05)), sh + V((.10, .02, .05)), .066, n=28)
    m.tube("alloy", sh + V((.02, .04, .08)), el, .045, n=22)
    m.tube("white", el - X * .10, el + X * .11, .066, n=28)
    m.tube("alloy", el, wr, .040, n=22)
    m.pipe("dark", [sh + V((.06, .08, .1)), (sh + el) / 2 + V((.05, .07, 0)), el + V((.0, .075, 0)), (el + wr) / 2 + V((.0, .06, .03)), wr + V((0, .06, 0))], .011, 6, bend=.1)
    m.tube("white", wr - X * .08, wr + X * .08, .058, n=26)
    t = wr + V((.02, -.02, .15))
    m.tube("alloy", wr, t, .05, n=20)
    m.tube("white", t - Z * .09, t + Z * .10, .15, n=36)
    tools = 5
    for i in range(tools):
        a = TAU * i / tools + .3
        d = V((math.sin(a), math.cos(a), 0))
        c = t + d * .20
        kind = i if percy else i + 1
        if kind % 3 == 0:                            # drill
            m.tube("alloy", c - Z * .13, c + Z * .16, .062, n=24)
            m.tube("steel", c + Z * .16, c + Z * .30, .012, .008, 12)
            for q in (-.055, .055):
                m.tube("steel", c + d.cross(Z) * q + Z * .10, c + d.cross(Z) * q + Z * .27, .008, n=8)
        elif kind % 3 == 1:
            m.box("white", c + Z * .03, (.075, .085, .11), .014, turn(-a, "Z"))
            m.tube("dark", c + Z * .14, c + Z * .17, .045, n=24)
        else:
            m.tube("gold" if percy else "alloy", c - Z * .05, c + Z * .13, .055, n=24)
            m.lathe("glass", [(0, .006), (.03, .004), (.04, 0)], 20, c + Z * .13, Z)
    if percy:
        # Bit carousel, the calibration plate, the empty helicopter bracket.
        m.tube("white", (-.10, .82, .90), (-.10, .82, .99), .16, n=40)
        m.tube("dark", (-.10, .82, .985), (-.10, .82, .996), .11, n=36)
        m.box("darkgrey", (.18, .86, .925), (.11, .05, .012), .004)
        m.box("alloy", (0, .575, .10), (.24, .02, .30), .01)
    else:
        # Inlets of the laboratories, spare drill bits, the sample tray.
        for x, z in ((-.10, .66), (.06, .66), (.06, .52)):
            m.tube("alloy", (x, top + .02, z), (x, top + .075, z), .048, n=24)
            m.lathe("white", [(0, .02), (.05, .015), (.055, 0)], 24, (x, top + .075, z))
        for x in (-.02, .10):
            m.box("alloy", (x, .92, .925), (.045, .06, .03), .008)
            m.tube("steel", (x, .92, .955), (x, .92, 1.0), .013, n=10)
        m.box("white", (.30, .82, .92), (.06, .08, .03), .01)
    return m


def ingenuity():
    """1.8 kg, rotors 1.21 m across. Every blade tip broke on the last landing, one blade was thrown off."""
    m = Craft("ingenuity")
    m.box("silverfoil", (0, .195, 0), (.068, .080, .098), .012)
    m.quilt("silverfoil", (.066, .078, .095), (0, .195, 0), cell=.022, puff=.003, crumple=.004, seed=4, round_=.02)
    m.box("dark", (0, .112, 0), (.058, .006, .085), .003)
    m.tube("dark", (0, .108, .04), (0, .098, .04), .012, n=14)
    camera(m, (0, .19, .101), (0, -.4, 1), .012, .5, "dark")
    m.tube("alloy", (0, .27, 0), (0, .46, 0), .012, n=16)
    for y, tilt, blades in ((.315, .012, ((0., .50), (PI, .52))), (.415, -.012, ((1.1, .50),))):
        m.tube("steel", (0, y - .018, 0), (0, y + .018, 0), .026, n=22)
        m.tube("alloy", (0, y - .034, 0), (0, y - .024, 0), .040, n=24)
        for a, length in blades:
            with m.at(move(0, y, 0) @ turn(a, "Y")):
                m.tube("alloy", (0, 0, .015), (0, 0, .075), .010, n=12)
                bm = bmesh.new()
                rows = []
                n = 18
                for k in range(n + 1):
                    t = k / n
                    z = .065 + (length - .065) * t
                    c = .030 + .052 * math.sin(PI * min(1, t * .9 + .18)) ** .8 * (1 - .35 * t)
                    pitch = .30 - .24 * t
                    if t > .9:                      # snapped tip
                        c *= 1 - .25 * noise.noise(V((t * 40, a, 0)))
                    row = []
                    for q in range(12):
                        u = TAU * q / 12
                        x, h = math.cos(u) * c * .5, math.sin(u) * c * .045 * (1 + .5 * math.cos(u))
                        jag = noise.noise(V((q * 2.3, a * 5, 1))) * .05 if k == n else 0
                        row.append(bm.verts.new((x * math.cos(pitch) - h * math.sin(pitch), x * math.sin(pitch) + h * math.cos(pitch) + tilt * t, z + jag)))
                    rows.append(row)
                for r0, r1 in zip(rows, rows[1:]):
                    for q in range(12):
                        bm.faces.new((r0[q], r0[(q + 1) % 12], r1[(q + 1) % 12], r1[q]))
                bm.faces.new(rows[0][::-1])
                bm.faces.new(rows[-1])
                bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
                m.add("dark", bm, 50.)
    m.box("alloy", (0, .495, 0), (.085, .004, .0825), .002)
    for i in range(4):
        for j in range(4):
            m.box("cells", (-.062 + .0413 * i, .5005, -.060 + .040 * j), (.0195, .001, .0190), 0)
    m.tube("dark", (0, .46, 0), (0, .492, 0), .016, n=14)
    m.pipe("steel", [(.05, .50, -.05), (.05, .56, -.05)], .0015, 5)
    for i in range(4):                               # carbon legs, 38 cm long, with spring shoes
        a = PI / 4 + TAU * i / 4
        m.pipe("dark", [polar(.055, a, .262), polar(.10, a, .250), polar(.300, a, .010)], .0045, 8, bend=.03)
        m.ball("dark", polar(.300, a, .009), .009, 12)
        m.tube("steel", polar(.05, a, .258), polar(.075, a, .256), .009, n=10)
    return m


def mer():
    """Spirit and Opportunity: 1.6 m long, the solar deck 1.4 m wide, the mast 1.5 m high."""
    m = Craft("mer")
    m.prism("gold", [(-.22, -.35), (.22, -.35), (.28, -.1), (.28, .32), (.18, .42), (-.18, .42), (-.28, .32), (-.28, -.1)], .33, .60, .02)
    deck, y = [], .635
    main = [(-.33, .55), (.33, .55), (.40, .12), (.38, -.55), (-.38, -.55), (-.40, .12)]
    wings = [[(.41, .12), (.33, .55), (.66, .42), (.86, .02), (.70, -.22), (.40, -.18)], [(.39, -.22), (.70, -.26), (.80, -.62), (.52, -.86), (.38, -.60)],
             [(-.40, .12), (-.33, .55), (-.66, .42), (-.86, .02), (-.70, -.22), (-.39, -.18)], [(-.39, -.22), (-.70, -.26), (-.80, -.62), (-.52, -.86), (-.38, -.60)],
             [(-.36, -.58), (.36, -.58), (.30, -.92), (-.30, -.92)]]
    for q in [main, *wings]:
        pts = [V((x, y, z)) for x, z in q]
        n = (pts[1] - pts[0]).cross(pts[2] - pts[0])
        m.sheet("beige", pts if n.y > 0 else pts[::-1], .018, .003)
        m.pipe("alloy", pts, .006, 5, True)
        cx, cz = sum(x for x, _ in q) / len(q), sum(z for _, z in q) / len(q)
        for i in range(27):
            for j in range(26):
                x, z = -.87 + .0665 * i, -.92 + .0585 * j
                ok = True
                for (ax, az), (bx, bz) in zip(q, q[1:] + q[:1]):
                    e = (bx - ax) * (z - az) - (bz - az) * (x - ax)
                    ref = (bx - ax) * (cz - az) - (bz - az) * (cx - ax)
                    if e * ref <= 0 or abs(e) / math.hypot(bx - ax, bz - az) < .036:
                        ok = False
                if ok and math.hypot(x - .0, z - .47) > .10 and math.hypot(x + .24, z + .30) > .09:
                    m.box("cells", (x, y + .0105, z), (.031, .0015, .027), 0)
    for s in (-1, 1):
        cs = [V((s * .50, .125, z)) for z in (.62, .0, -.55)]
        for c in cs:
            wheel(m, c, s, .125, .16, 30, 8, "dark", "orange", .0, curved=True, crown=.10)
            m.tube("alloy", c - X * s * .17, c - X * s * .05, .045, n=18)
        up = [c - X * s * .13 + Y * (.27 if i != 1 else .15) for i, c in enumerate(cs)]
        for c, u in zip(cs, up):
            m.tube("alloy", c - X * s * .13, u, .028, n=14)
        rocker(m, s, up[0], up[1], up[2], V((s * .33, .46, .16)), V((s * .39, .34, -.27)), .019)
    # Mast with two pairs of eyes, dish, low-gain and UHF antennas.
    m.tube("white", (0, y, .47), (0, y + .10, .47), .055, n=24)
    m.tube("white", (0, y + .08, .47), (0, 1.36, .47), .030, n=20)
    m.tube("dark", (0, 1.34, .47), (0, 1.40, .47), .042, n=22)
    m.box("white", (0, 1.44, .48), (.175, .030, .035), .010)
    for x in (-.15, -.10, .10, .15):
        big = abs(x) > .12
        m.box("white", (x, 1.44, .50), (.022, .030, .035), .006)
        m.tube("dark", (x, 1.44, .53), (x, 1.44, .555 if big else .545), .015 if big else .012, n=14)
    m.tube("white", (.26, y, -.32), (.26, y + .16, -.32), .018, n=12)
    with m.at(move(.26, y + .22, -.30) @ turn(.8, "X")):
        m.lathe("white", [(0, 0), (.13, 0), (.14, .008), (.14, .02), (0, .024)], 40)
        m.ring("dark", (0, .024, 0), .10, .003, n=36)
    m.tube("white", (-.24, y, -.30), (-.24, y + .40, -.30), .012, n=12)
    m.tube("white", (-.24, y + .38, -.30), (-.24, y + .52, -.30), .022, n=14)
    m.pipe("steel", [(-.10, y, -.70), (-.10, y + .20, -.70)], .004, 6)
    m.tube("steel", (.09, y + .01, -.12), (.09, y + .055, -.12), .004, n=8)          # the sundial
    m.lathe("alloy", [(0, 0), (.042, 0), (.042, .012), (0, .012)], 28, (.09, y + .01, -.12))
    for x in (-.09, .09):
        camera(m, (x, .56, .45), (0, -.45, 1), .020, .5, "dark")
        camera(m, (x, .54, -.40), (0, -.45, -1), .020, .5, "dark")
    # Arm folded out in front.
    sh = V((.13, .42, .43))
    el, wr = V((.20, .52, .72)), V((.02, .30, .86))
    for a, b, r in ((sh, el, .017), (el, wr, .015)):
        m.tube("alloy", a, b, r, n=14)
    for p in (sh, el, wr):
        m.tube("white", p - X * .035, p + X * .035, .030, n=18)
    for i, mat in enumerate(("gold", "alloy", "dark", "alloy")):
        a = TAU * i / 4
        d = V((math.cos(a), math.sin(a), 0))
        m.tube(mat, wr + d * .055 - Z * .02, wr + d * .055 + Z * .09, .032, n=18)
    return m


def airbag(m, length, z, seed, local):
    """A deflated bag: a slumped roll of Vectran with deep soft folds."""
    n, k = 72, 26
    bm = bmesh.new()
    rows = []
    for i in range(n + 1):
        t = i / n
        end = max(.03, math.sin(PI * t)) ** .45
        lobe = 1 + .20 * math.sin(t * 3 * TAU + seed)
        row = []
        for j in range(k):
            a = TAU * j / k
            d = V((0, math.sin(a) * .115 * end * lobe, math.cos(a) * .20 * end * lobe))
            p = V(((t - .5) * length, .115, z)) + d
            q = p * 5 + V((seed * 3.1, 0, seed))
            f = noise.noise(q) + .6 * (1 - 3 * abs(noise.noise(q * 1.9))) + .35 * (1 - 3 * abs(noise.noise(q * 4.1)))
            p += d.normalized() * .036 * f * end
            p.y = max(p.y, .004)
            row.append(bm.verts.new(p))
        rows.append(row)
    for r0, r1 in zip(rows, rows[1:]):
        for j in range(k):
            bm.faces.new((r0[j], r1[j], r1[(j + 1) % k], r0[(j + 1) % k]))
    bm.faces.new(rows[0])
    bm.faces.new(rows[-1][::-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    m.add("bag", bm, 70., local)


def tetra_lander(name, side, cells):
    """Pathfinder's and the MERs' tetrahedron, opened, with airbags gathered under the petals."""
    def build():
        m = Craft(name)
        r0 = side / math.sqrt(3)
        tri = lambda k=1.: [polar(r0 * k, TAU * i / 3) for i in range(3)]
        y = .28
        rng = random.Random(3)

        def panel(cut=.12):
            t = tri()
            out = []
            for i in range(3):
                a, b, c = t[i], t[(i - 1) % 3], t[(i + 1) % 3]
                out += [a.lerp(b, cut), a.lerp(c, cut)]
            return out
        base = panel()
        m.prism("beige", [(p.x, p.z) for p in base], y - .05, y, .012)
        inr = r0 * .5
        frames = [move(0, 0, 0)]
        for i in range(3):
            a = TAU * i / 3 + PI
            frames.append(move(polar(inr, a, y)) @ turn(a, "Y") @ turn(.05 + .04 * i, "X") @ move(0, -y, inr + .03) @ turn(PI, "Y"))
        for f, frame in enumerate(frames):
            with m.at(frame):
                if f:
                    m.prism("beige", [(p.x, p.z) for p in base], y - .04, y, .012)
                    for q in (-.3, .3):
                        m.tube("steel", (q * side - .06, y, -inr), (q * side + .06, y, -inr), .025, n=14)
                m.pipe("alloy", [p + Y * (y + .004) for p in base], .014, 7, True)
                if f and cells:
                    s = .072
                    for i in range(-14, 15):
                        for j in range(-14, 15):
                            p = V((i * s, 0, j * s))
                            if all((-p.dot(polar(1, TAU * k / 3 + PI)) + inr) > .09 for k in range(3)) and all(p.dot(polar(1, TAU * k / 3)) < r0 * .80 for k in range(3)):
                                m.box("cells", (p.x, y + .004, p.z), (s * .46, .002, s * .46), 0)
                elif f:
                    for i in range(9):
                        p = V((rng.uniform(-.3, .3), 0, rng.uniform(-.25, .3)))
                        m.box(rng.choice(["alloy", "gold", "dark"]), (p.x, y + .02, p.z), (rng.uniform(.03, .1), .02, rng.uniform(.03, .08)), .006)
                # Deflated airbags spill out from under the edges.
                for k in range(3):
                    if f and k == 0:
                        continue
                    a = TAU * k / 3 + PI
                    if not f:
                        continue
                    airbag(m, side * .98, inr + .06, f * 7 + k * 3, turn(a, "Y"))
        return m, y
    return build


def pathfinder():
    m, y = tetra_lander("pathfinder", 1.45, True)()
    m.blanket("gold", oct_(6, .33), y, y + .26, cell=.05, puff=.01, crumple=.01, seed=9)
    m.prism("white", oct_(6, .34), y + .27, y + .29, .006)
    m.tube("white", (0, y + .29, .05), (0, y + 1.0, .05), .045, n=22)        # IMP camera on its lattice mast
    for i in range(6):
        m.ring("steel", (0, y + .36 + .11 * i, .05), .047, .006, n=22)
    m.tube("dark", (0, y + 1.0, .05), (0, y + 1.06, .05), .07, n=26)
    m.tube("white", (-.12, y + 1.11, .05), (.12, y + 1.11, .05), .055, n=28)
    for x in (-.075, .075):
        m.tube("dark", (x, y + 1.11, .10), (x, y + 1.11, .118), .016, n=14)
    with m.at(move(.20, y + .42, -.12) @ turn(.6, "X")):
        m.lathe("white", [(0, 0), (.14, 0), (.145, .02), (0, .024)], 40)
    m.tube("white", (.20, y + .28, -.12), (.20, y + .42, -.12), .02, n=12)
    m.tube("white", (-.22, y + .28, -.10), (-.22, y + .72, -.10), .016, n=12)
    m.pipe("alloy", [polar(1.05, PI / 3 + .3, y), polar(1.05, PI / 3 + .3, y + 1.08)], .010, 8)   # weather mast
    for k in range(3):
        c = polar(1.05, PI / 3 + .3, y + .45 + .28 * k)
        m.lathe("orange", [(0, .06), (.05, 0), (.048, 0), (0, .055)], 18, c + X * .05)
    fittings(m, (0, y + .004, .42), X, Z * -1, .30, .10, 31, 4, 4)
    for s in (-1, 1):                                                        # rover ramps
        m.pipe("alloy", [(s * .16 + .55, y + .02, .55), (s * .16 + .95, .02, 1.35)], .01, 6, flat=(.05, .004))
    return m


def mer_lander():
    m, y = tetra_lander("mer_lander", 1.75, False)()
    m.prism("dark", oct_(6, .40), y, y + .05, .01)                           # the empty nest of the rover
    for i in range(3):
        a = TAU * i / 3 + PI
        m.box("alloy", polar(.42, a, y + .08), (.07, .06, .04), .01, turn(a, "Y"))
        m.pipe("steel", [polar(.42, a, y + .13), polar(.28, a + .5, y + .10)], .012, 7)
    for i in range(3):                                                       # cut cables and units round the nest
        a = TAU * i / 3
        fittings(m, polar(.62, a, y + .004), polar(1, a + PI / 2), polar(1, a), .26, .16, 40 + i, 3, 3)
    m.pipe("white", [(-.3, y + .02, -.2), (0, y + .07, -.35), (.3, y + .02, -.15)], .014, 7, bend=.1)
    for s in (-1, 1):
        m.pipe("cream", [(s * .28, y + .04, .7), (s * .30, .16, 1.25), (s * .30, .02, 1.7)], .01, 6, bend=.2, flat=(.10, .004))
    return m


def sojourner():
    """10.6 kg, 65 x 48 x 30 cm."""
    m = Craft("sojourner")
    m.box("gold", (0, .175, 0), (.115, .055, .19), .012)
    m.quilt("gold", (.112, .052, .185), (0, .175, 0), cell=.035, puff=.004, crumple=.004, round_=.02)
    m.box("beige", (0, .262, -.01), (.175, .008, .30), .004)
    for i in range(13):
        for j in range(18):
            m.box("cells", (-.160 + .0267 * i, .2715, -.29 + .0325 * j), (.0123, .0012, .0150), 0)
    for s in (-1, 1):
        cs = [V((s * .205, .065, z)) for z in (.245, .0, -.245)]
        for c in cs:
            m.lathe("alloy", [(.060, -.036), (.0635, -.034), (.0635, .034), (.060, .036), (.060, -.036)], 40, c, X, 30.)
            for i in range(24):                      # stainless cleats
                a = TAU * i / 24
                for x in (-.018, .018):
                    p = hoop(c, .068, a + (.13 if x > 0 else 0), x)
                    m.box("steel", p, (.013, .0055, .0012), 0, turn(a + (.13 if x > 0 else 0), "X"))
            for i in range(5):
                a = TAU * i / 5
                m.pipe("alloy", [hoop(c, .012, a, 0), hoop(c, .061, a, 0)], .003, 5, flat=(.010, .002))
            m.tube("dark", c - X * s * .06, c - X * s * .0, .018, n=16)
            m.tube("alloy", c - X * s * .052, c - X * s * .052 + Y * .10, .009, n=10)
        up = [c - X * s * .052 + Y * .10 for c in cs]
        rocker(m, -s, up[2], up[1], up[0], V((s * .135, .185, -.06)), V((s * .145, .165, .12)), .0075)
    for x in (-.045, .045):
        camera(m, (x, .215, .195), (0, -.2, 1), .012, .5, "dark")
    m.box("dark", (0, .165, .197), (.05, .012, .006), .002)
    m.tube("steel", (-.13, .27, .24), (-.13, .55, .24), .004, n=10)
    m.tube("white", (-.13, .30, .24), (-.13, .34, .24), .008, n=12)
    m.box("alloy", (0, .155, -.235), (.035, .035, .03), .006)                # APXS on its spring arm
    m.tube("gold", (0, .155, -.26), (0, .155, -.31), .026, n=18)
    return m


def viking():
    m = Craft("viking")
    body = [polar(.80, TAU * i / 6 + (.27 if i % 2 else -.27)) for i in range(6)]
    pts = sorted(((p.x, p.z) for p in body), key=lambda q: math.atan2(q[0], q[1]))
    m.prism("grey", pts, .60, 1.05, .03)
    m.prism("white", [(x * 1.02, z * 1.02) for x, z in pts], 1.05, 1.075, .008)
    for i in range(6):
        a = pts[i]
        b = pts[(i + 1) % 6]
        for t in (.25, .5, .75):
            x, z = a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t
            m.pipe("grey", [(x * 1.01, .63, z * 1.01), (x * 1.01, 1.03, z * 1.01)], .010, 6)
    for i in range(3):                               # three legs, honeycomb pads 30 cm across
        a = TAU * i / 3 + PI / 3
        foot = polar(1.22, a, 0)
        m.leg(polar(.76, a, .92), [polar(.62, a - .5, .64), polar(.62, a + .5, .64)], foot, .155, .033, outer="grey", inner="alloy")
        e = polar(.60, a + PI / 3, .60)              # throttled engines with 18 nozzles each
        m.tube("grey", e + Y * .08, e - Y * .10, .12, .16, 30)
        for k in range(18):
            q = e + polar(.045 if k < 6 else .115, TAU * k / (6 if k < 6 else 12), -.10)
            m.tube("dark", q, q - Y * .05, .012, .020, 10)
        t = polar(.98, a + PI / 3, .82)
        m.ball("cream", t, .285, 32)
        m.ring("grey", t, .288, .008, n=36)
    for x in (-.34, .34):                            # two nuclear generators under wind covers
        m.prism("white", [(x - .27, -.24), (x + .27, -.24), (x + .27, .24), (x - .27, .24)], 1.075, 1.36, .07,
                top=[(x - .20, -.17), (x + .20, -.17), (x + .20, .17), (x - .20, .17)])
    # Two facsimile cameras, 0.8 m apart.
    for x in (-.41, .41):
        c = V((x, 1.075, .52))
        m.tube("white", c, c + Y * .30, .055, n=24)
        m.tube("grey", c + Y * .28, c + Y * .52, .125, n=36)
        m.box("dark", c + V((0, .40, .115)), (.014, .075, .018), .004)
        m.box("dark", c + V((0, .40, .128)), (.035, .095, .008), .003)
        m.lathe("white", [(0, .03), (.10, .02), (.128, 0)], 36, c + Y * .52)
    m.tube("grey", (-.10, 1.07, -.52), (-.10, 1.85, -.52), .035, n=20)       # high-gain dish 76 cm
    m.box("dark", (-.10, 1.88, -.52), (.06, .06, .06), .01)
    m.dish("white", (-.10, 1.92, -.47), (-.2, .62, .55), .38, .085, back="grey", feed=.23)
    m.pipe("alloy", [(.55, 1.07, -.38), (1.05, 1.50, -.62), (1.18, 1.62, -.68)], .014, 8, bend=.1)     # weather boom
    m.box("white", (1.18, 1.62, -.68), (.05, .05, .05), .01)
    for i in range(3):
        m.tube("steel", (1.18, 1.62, -.68), V((1.18, 1.62, -.68)) + polar(.09, TAU * i / 3), .006, n=8)
    m.tube("white", (.12, 1.07, .42), (.12, 1.26, .42), .10, n=28)           # seismometer, inlets
    m.box("grey", (-.10, 1.16, .30), (.07, .09, .07), .012)
    m.lathe("alloy", [(.02, 0), (.075, .09), (.08, .09), (.03, 0)], 24, (-.10, 1.25, .30))
    # Sampling arm: a furlable tube, collector head on the ground, the trench beside it.
    m.box("grey", (.10, .98, .66), (.09, .10, .12), .014)
    m.pipe("alloy", [(.10, .98, .76), (.10, .60, 1.75), (.10, .20, 2.55)], .017, 10, flat=(.022, .012))
    m.box("alloy", (.10, .13, 2.66), (.045, .035, .12), .008, turn(.5, "X"))
    m.box("steel", (.10, .06, 2.78), (.040, .008, .06), .003, turn(.5, "X"))
    m.sheet("red", [(-.42, 1.38, -.02), (-.42, 1.38, .16), (-.42, 1.48, .16), (-.42, 1.48, -.02)], .002)
    m.sheet("blue", [(.42, .72, .575), (.58, .72, .46), (.58, .82, .46), (.42, .82, .575)], .002)
    return m


def fan_wing(m, c, R, segments, tilt=0., back="grey"):
    """The round folding panels of Phoenix and InSight."""
    with m.at(move(c) @ turn(tilt, "Z")):
        rim = [polar(R, TAU * (i + .5) / segments) for i in range(segments)]
        m.prism(back, [(p.x, p.z) for p in rim], -.012, 0., .003)
        for i in range(segments):
            a, b = rim[i], rim[(i + 1) % segments]
            m.pipe("alloy", [(0, .004, 0), a + Y * .004], .008, 5)
            m.pipe("alloy", [a + Y * .004, b + Y * .004], .010, 5)
            for j in range(9):
                u = (.16 + .80 * (j + .5) / 9)
                w = .80 / 9 * .47
                k = max(1, round(u * 5))
                for q in range(k):
                    s, e = (q + .06) / k, (q + .94) / k
                    lo, hi = u - w, u + w
                    pa = [a.lerp(b, .035 + .93 * s) * lo, a.lerp(b, .035 + .93 * e) * lo, a.lerp(b, .035 + .93 * e) * hi, a.lerp(b, .035 + .93 * s) * hi]
                    m.sheet("cells", [p + Y * .003 for p in pa][::-1], .003)
        m.lathe("alloy", [(0, .03), (.07, .03), (.09, .01), (.09, 0)], 28)


def hex_lander(name):
    """Phoenix, and InSight on the same bus: deck 1.5 m, two round panels, the span near 6 m."""
    insight = name == "insight"
    m = Craft(name)
    R, wing = (.78, 1.075) if insight else (.75, .90)
    y = .92 if insight else .88
    m.prism("alloy", oct_(12, R), y - .03, y, .008)
    m.blanket("blackfoil" if not insight else "alloy", oct_(8, .60, PI / 8), .50, y - .04, cell=.07, puff=.01, crumple=.010, seed=3)
    m.prism("white" if insight else "alloy", oct_(12, R * .99), y, y + .010, .003)
    for i in range(3):
        a = TAU * i / 3 + PI
        m.leg(polar(.66, a, y - .08), [polar(.52, a - .5, .54), polar(.52, a + .5, .54)], polar(1.02, a, 0), .145, .028, outer="alloy", inner="steel")
    for i in range(12):                              # pulsed thrusters
        a = TAU * i / 12 + .1
        m.nozzle(polar(.50, a, .50), .010, .038, .07, "dark", rings=1, n=16)
    for x in (-.32, .32):
        m.ball("titanium" if insight else "gold", (x, .60, 0), .24, 30, (1, .85, 1))
    for s in (-1, 1):
        c = V((s * (R + wing + .10), y + .06, 0))
        fan_wing(m, c, wing, 10, 0.)
        m.pipe("alloy", [(s * R * .95, y, 0), (s * (R + .12), y + .05, 0), c], .022, 9, flat=(.016, .024))
        m.pipe("alloy", [(s * R * .8, y - .25, 0), (s * (R + .35), y + .03, 0)], .012, 7)
    rng = random.Random(9 if insight else 12)
    for i in range(18):
        p = polar(rng.uniform(.1, .62), rng.random() * TAU)
        h = rng.uniform(.02, .07)
        m.box(rng.choice(["white", "alloy", "gold", "darkgrey"]), (p.x, y + .01 + h, p.z), (rng.uniform(.03, .10), h, rng.uniform(.03, .10)), .008)
    sh = V((.38, y + .05, .50))
    if insight:
        el, wr = V((.42, y + .95, .85)), V((.28, y + .35, 1.65))
        # The seismometer under its shield, the mole's stand and tethers.
        c = V((-.35, 0, 2.05))
        m.lathe("white", [(.02, .34), (.05, .34), (.12, .32), (.24, .20), (.33, .10), (.335, .09), (.32, .09)], 56, c)
        m.lathe("beige", [(.32, .10), (.34, .06), (.37, .008), (.345, .004)], 56, c, crease=50)
        m.ring("alloy", c + Y * .35, .03, .007, n=20)
        m.pipe("beige", [c + V((.05, .012, -.34)), (-.22, .012, 1.3), (-.12, .20, .95), (-.10, y - .05, .74)], .008, 6, bend=.1, flat=(.028, .004))
        h = V((.75, 0, 1.75))
        for x in (-.12, .12):
            m.pipe("alloy", [h + V((x, .01, -.17)), h + V((x, .30, -.05)), h + V((x, .30, .05)), h + V((x, .01, .17))], .010, 7, bend=.03)
            m.box("alloy", h + V((x, .008, 0)), (.028, .006, .20), .003)
        m.tube("white", h + V((0, .02, 0)), h + V((0, .40, 0)), .030, n=20)
        m.box("alloy", h + V((0, .30, 0)), (.12, .012, .05), .004)
        m.pipe("orange", [h + V((0, .30, -.05)), (.62, .012, 1.3), (.45, .2, .95), (.36, y - .04, .70)], .006, 6, bend=.12, flat=(.020, .002))
        with m.at(move(wr + V((0, -.30, .06)))):     # the grapple hangs on a cord
            m.pipe("dark", [(0, .28, 0), (0, .06, 0)], .003, 5)
            for i in range(5):
                a = TAU * i / 5
                m.pipe("alloy", [(0, .06, 0), polar(.045, a, .02), polar(.03, a, -.04)], .004, 6, bend=.015)
        m.lathe("white", [(0, .20), (.08, .19), (.12, .13), (.13, 0)], 40, (-.05, y + .01, -.05))    # RISE horns, wind sensors
        for s in (-1, 1):
            m.pipe("alloy", [(s * .52, y, -.18), (s * .52, y + .32, -.24)], .012, 7)
            m.tube("dark", (s * .52, y + .32, -.24), (s * .66, y + .32, -.20), .013, n=10)
            m.lathe("white", [(.03, 0), (.075, .13), (.078, .13), (.035, 0)], 28, (s * .30, y + .06, -.40), (s * .6, .5, -.4))
    else:
        el, wr = V((.55, y + .62, 1.10)), V((.42, .30, 1.95))
        # Stereo imager, weather mast with lidar, the ovens with their doors, the wet laboratory.
        m.tube("white", (-.38, y, .30), (-.38, y + .82, .30), .040, n=22)
        m.box("white", (-.38, y + .90, .30), (.13, .06, .075), .016)
        for x in (-.075, .075):
            m.tube("dark", (-.38 + x, y + .90, .37), (-.38 + x, y + .90, .40), .026, n=18)
        m.tube("alloy", (-.45, y, -.38), (-.45, y + 1.15, -.38), .013, n=12)
        for k in range(3):
            m.box("white", (-.45, y + .3 + .35 * k, -.38), (.02, .03, .02), .005)
        m.pipe("steel", [(-.45, y + 1.15, -.38), (-.45, y + 1.24, -.38)], .003, 5)
        m.box("white", (.10, y + .12, -.38), (.14, .11, .12), .015)
        m.tube("dark", (.10, y + .23, -.38), (.10, y + .28, -.38), .06, n=26)
        for i in range(4):
            with m.at(move(-.02 + .10 * i, y + .15, .16) @ turn(.55, "X")):
                m.box("alloy", (0, 0, 0), (.044, .006, .15), .003)
        m.box("gold", (.13, y + .08, .13), (.21, .07, .14), .012)
        m.box("white", (.13, y + .08, .47), (.16, .07, .10), .012)
        m.tube("white", (.52, y, -.20), (.52, y + .30, -.20), .05, n=24)
        fittings(m, (-.10, y + .012, .02), X, Z * -1, .46, .42, 23, 6, 8)
        # The disc with names for later visitors.
        m.lathe("silverfoil", [(0, 0), (.06, 0), (.06, .003), (0, .003)], 32, (-.12, y + .012, .55))
        m.sheet("blue", [(-.30, y + .012, .52), (-.30, y + .012, .60), (-.18, y + .012, .60), (-.18, y + .012, .52)], .002)
    for a, b, r in ((sh, el, .028), (el, wr, .024)):
        m.tube("alloy", a, b, r, n=18)
    for p in (sh, el, wr):
        m.tube("white", p - X * .06, p + X * .06, .046, n=24)
    m.pipe("dark", [sh + X * .04, (sh + el) / 2 + X * .05, el + X * .06, (el + wr) / 2 + X * .05, wr + X * .04], .008, 6, bend=.1)
    s = wr + V((0, -.08, .08))
    m.box("alloy", s, (.045, .035, .07), .008, turn(.7, "X"))
    m.box("steel", s + V((0, -.05, .05)), (.045, .004, .035), .002, turn(.7, "X"))
    for x in (-.03, .03):
        m.tube("steel", wr + V((x, 0, 0)), s + V((x, 0, 0)), .008, n=8)
    return m


# --- orbiters and flybys: the origin is the centre of the body --------------------------
def bus(m, n, r, h, material="alloy", louvers=True):
    m.prism(material, oct_(n, r, PI / n), -h / 2, h / 2, .015)
    if louvers:
        for i in range(n):
            a = TAU * i / n + TAU / n
            with m.at(turn(a, "Y") @ move(0, 0, r * math.cos(PI / n) + .006)):
                w = r * math.sin(PI / n) * .72
                for k in range(8):
                    m.box("silverfoil" if i % 2 else "steel", (0, -h * .34 + h * .68 * k / 7, 0), (w, h * .034, .008), .003, turn(.3, "X"))


def wings4(m, count, r, length, width, cols, rows, y, vanes=0., up=0., start=0.):
    for i in range(count):
        with m.at(turn(TAU * i / count + start, "Y") @ move(0, y, r) @ turn(up, "X")):
            m.pipe("alloy", [(0, 0, -.2), (0, 0, .06)], .02, 8)
            with m.at(move(0, 0, length / 2 + .06)):
                m.solar(width / 2, length / 2, cols, rows, back="silverfoil")
            if vanes:
                m.sheet("silverfoil", [(-width * .3, 0, length + .08), (width * .3, 0, length + .08), (width * .42, .05, length + .08 + vanes), (-width * .42, .05, length + .08 + vanes)], .004)


def mariner4():
    m = Craft("mariner4")
    bus(m, 8, .635, .457, "magnesium")
    wings4(m, 4, .55, 1.76, .90, 14, 28, .10, .55, start=PI / 4)
    m.dish("white", (0, .30, 0), Y, .53, .16, feed=.36)
    m.tube("white", (.35, .23, .2), (.35, 2.35, .2), .049, n=22)
    m.box("dark", (.35, 1.4, .27), (.07, .08, .05), .01)
    m.box("white", (0, -.30, .15), (.13, .10, .16), .015)
    m.tube("dark", (0, -.38, .20), (0, -.56, .20), .06, n=24)
    return m


def mariner67():
    m = Craft("mariner67")
    bus(m, 8, .69, .457, "magnesium")
    wings4(m, 4, .62, 2.15, .90, 14, 34, .10, start=PI / 4)
    m.dish("white", (0, .32, 0), Y, .51, .16, feed=.36)
    m.tube("white", (.42, .23, .2), (.42, 2.05, .2), .049, n=22)
    m.box("silverfoil", (0, -.42, 0), (.30, .16, .24), .02)
    m.tube("white", (-.12, -.50, .1), (-.12, -.95, .3), .10, n=26)
    m.tube("dark", (.14, -.50, .1), (.14, -.72, .2), .06, n=22)
    return m


def mariner9():
    m = Craft("mariner9")
    bus(m, 8, .69, .457, "magnesium")
    wings4(m, 4, .62, 2.15, .90, 14, 34, .16, start=PI / 4)
    m.blanket("cream", oct_(8, .48), .24, .82, cell=.08, puff=.02, crumple=.02, seed=5)
    for x in (-.27, .27):
        m.ball("titanium", (x, .72, 0), .30, 30)
    m.nozzle((0, .98, 0), .06, .22, .42, "dark", axis=(0, 1, 0))
    m.dish("white", (.78, .10, .20), (.8, .5, .2), .50, .15, feed=.34)
    m.tube("white", (-.55, .23, .3), (-.55, 1.65, .3), .049, n=22)
    m.box("silverfoil", (0, -.42, 0), (.34, .17, .26), .02)                          # scan platform
    m.tube("white", (-.14, -.52, .1), (-.14, -1.05, .28), .11, n=26)
    m.tube("dark", (.14, -.52, .1), (.14, -.78, .19), .06, n=22)
    m.box("gold", (.32, -.62, .0), (.10, .12, .12), .02)
    return m


def viking_orbiter():
    m = Craft("viking_orbiter")
    bus(m, 8, 1.20, .457, "magnesium")
    wings4(m, 4, 1.1, 3.1, 1.23, 16, 40, .10)
    m.blanket("cream", oct_(12, .78), .24, 1.70, cell=.12, puff=.02, crumple=.02, seed=7)
    m.nozzle((0, 1.75, 0), .07, .24, .50, "dark", axis=(0, 1, 0))
    m.dish("white", (1.35, .35, .3), (.9, .35, .2), .735, .20, feed=.48)
    m.box("silverfoil", (0, -.55, .55), (.42, .26, .30), .03)
    for x in (-.20, .20):
        m.tube("white", (x, -.75, .55), (x, -1.20, .62), .13, n=26)
    m.tube("white", (-.9, .23, .5), (-.9, 2.1, .5), .05, n=18)
    for i in range(4):                                                               # lander adapter truss
        a = TAU * i / 4 + .4
        m.pipe("alloy", [polar(.95, a, -.23), polar(.70, a + .4, -.75), polar(.95, a + .8, -.23)], .022, 8)
    return m


def soviet_orbiter(name, lander):
    """The M-71 and M-73 bus: a 1.8 m tank between two panels, dish 2.5 m."""
    def build():
        m = Craft(name)
        m.lathe("cream", [(0, -.98), (.45, -.96), (.80, -.72), (.90, -.40), (.90, .75), (.80, 1.0), (.55, 1.12), (0, 1.12)], 56)
        for y in (-.40, .15, .75):
            m.ring("alloy", (0, y, 0), .905, .014, n=56)
        m.lathe("grey", [(.90, -.62), (1.12, -.70), (1.14, -1.02), (.95, -1.12), (.5, -1.14), (.5, -1.0)], 56)       # instrument torus
        m.nozzle((0, -1.10, 0), .10, .30, .45, "dark")
        for s in (-1, 1):
            with m.at(move(s * 1.95, .25, 0) @ turn(PI / 2, "X")):
                m.solar(.92, 1.15, 14, 18, back="alloy")
            for y in (-.4, .8):
                m.pipe("alloy", [(s * .88, y, 0), (s * 1.06, y, 0)], .03, 9)
        m.dish("alloy", (0, .25, -.95), (0, .25, -1), 1.25, .34, ribs=16, back="grey", feed=.85)
        for s in (-1, 1):
            m.tube("alloy", (s * 1.6, 1.42, .1), (s * 1.6, 1.42, .55), .10, .16, 24)
        for i in range(5):
            a = -.8 + .4 * i
            m.tube("dark", polar(1.05, a, -.85), polar(1.30, a, -.85), .07, n=20)
        m.pipe("alloy", [(.4, -.9, 1.0), (.4, -.6, 2.3)], .012, 7)
        if lander:                                                                     # the capsule under its cone
            m.lathe("white", [(.75, 1.10), (1.45, 1.32), (1.46, 1.36), (1.40, 1.40), (.50, 2.30), (.25, 2.42), (0, 2.45)], 64)
            m.ring("steel", (0, 1.36, 0), 1.45, .02, n=64)
        else:
            m.lathe("white", [(.70, 1.10), (.70, 1.45), (.55, 1.62), (0, 1.66)], 48)
        return m
    return build


def phobos2():
    m = Craft("phobos2")
    m.lathe("chinagold", [(.35, -.55), (1.15, -.45), (1.25, -.15), (1.15, .15), (.35, .25)], 56)
    m.tube("cream", (0, -.4, 0), (0, 1.55, 0), .42, n=44)
    for i in range(4):
        m.ball("beige", polar(.92, TAU * i / 4 + PI / 4, -.62), .37, 28)
        m.ball("beige", polar(.62, TAU * i / 4, -.95), .30, 26)
    m.nozzle((0, -1.15, 0), .09, .26, .40, "dark")
    for s in (-1, 1):
        with m.at(move(s * 2.55, .1, 0) @ turn(PI / 2, "X")):
            m.solar(1.05, .72, 18, 12, back="alloy")
        m.pipe("alloy", [(s * 1.1, .1, 0), (s * 1.55, .1, 0)], .035, 9)
    m.dish("white", (0, 1.55, 0), (0, .5, -1), .82, .22, back="grey", feed=.55)
    m.box("gold", (0, 1.05, .45), (.38, .25, .18), .02)
    for x in (-.2, .1, .28):
        m.tube("dark", (x, 1.05, .62), (x, 1.05, .82), .06, n=20)
    m.pipe("alloy", [(.8, .1, .9), (1.6, .3, 2.6)], .012, 7)
    return m


def mgs():
    m = Craft("mgs")
    m.box("blackfoil", (0, 0, 0), (.60, .38, .60), .02)
    m.quilt("blackfoil", (.59, .37, .59), (0, 0, 0), cell=.09, puff=.01, crumple=.012, seed=3)
    m.quilt("gold", (.42, .32, .42), (0, .72, 0), cell=.08, puff=.01, crumple=.012, seed=4)
    m.nozzle((0, 1.06, 0), .07, .30, .45, "dark", axis=(0, 1, 0))
    for s in (-1, 1):
        for k in range(2):
            with m.at(move(s * (1.70 + 1.80 * k), .45, 0) @ turn(PI * .47, "X")):
                m.solar(.88, .95, 14, 18, back="dark")
        m.pipe("alloy", [(s * .6, .3, 0), (s * .84, .45, 0)], .035, 9)
        with m.at(move(s * 4.80, .45, 0) @ turn(PI * .47, "X")):                       # drag flap
            m.solar(.40, .95, 2, 3, back="gold")
    m.pipe("alloy", [(0, .3, -.6), (0, .9, -1.8)], .03, 9)
    m.dish("white", (0, 1.0, -1.85), (0, .4, -1), .75, .20, back="grey", feed=.50)
    m.tube("white", (-.25, -.36, .1), (-.25, -.98, .1), .20, n=32)                     # MOC
    m.tube("gold", (.25, -.36, .1), (.25, -.78, .1), .25, n=32)                        # MOLA
    m.box("white", (.1, -.50, -.35), (.18, .14, .12), .02)
    return m


def mco():
    m = Craft("mco")
    m.quilt("blackfoil", (.65, .95, .60), (0, 0, 0), cell=.10, puff=.012, crumple=.012, seed=2)
    m.nozzle((0, -1.0, 0), .07, .28, .42, "dark")
    for k in range(3):
        with m.at(move(1.75 + 1.75 * k, .3, 0) @ turn(PI * .47, "X")):
            m.solar(.84, 1.0, 14, 18, back="dark")
    m.pipe("alloy", [(.6, .3, 0), (.95, .3, 0)], .04, 9)
    m.pipe("alloy", [(-.2, .9, 0), (-.5, 1.35, 0)], .03, 9)
    m.dish("white", (-.5, 1.4, 0), (-.4, 1, 0), .65, .17, back="grey", feed=.43)
    fittings(m, (0, 0, .625), X, Y, .56, .84, 24, 8, 8, lambda x, y: y > .42 or y < -.05)
    fittings(m, (0, 0, -.625), X * -1, Y, .56, .84, 25, 9, 9)
    m.box("white", (0, .2, .70), (.2, .14, .12), .02)
    m.tube("dark", (.3, -.3, .62), (.3, -.3, .80), .05, n=18)
    return m


def odyssey():
    m = Craft("odyssey")
    m.quilt("gold", (.85, .85, 1.1), (0, 0, 0), cell=.12, puff=.012, crumple=.012, seed=8)
    m.nozzle((0, 0, -1.15), .07, .28, .42, "dark", axis=(0, 0, -1))
    for k in range(3):
        with m.at(move(1.95 + 1.72 * k, .55, .1) @ turn(.25, "Z")):
            m.solar(.83, .98, 14, 18, back="dark")
    m.pipe("alloy", [(.8, .5, .1), (1.15, .5, .1)], .04, 9)
    m.pipe("alloy", [(-.3, .85, -.4), (-.9, 1.9, -.7)], .03, 9)
    m.dish("white", (-.92, 1.95, -.72), (-.5, 1, -.3), .65, .17, back="grey", feed=.43)
    m.pipe("alloy", [(-.8, -.2, .9), (-3.4, -.35, 4.7)], .022, 8)                       # gamma spectrometer on its 6.2 m boom
    m.tube("white", (-3.4, -.55, 4.7), (-3.4, -.10, 4.7), .22, n=30)
    m.box("white", (.25, -.98, .5), (.28, .16, .36), .02)                              # THEMIS
    m.tube("dark", (.25, -1.12, .5), (.25, -1.24, .5), .10, n=24)
    m.tube("white", (-.45, -.85, .3), (-.45, -1.25, .3), .09, n=20)
    return m


def maven():
    m = Craft("maven")
    m.quilt("gold", (1.14, 1.05, 1.14), (0, 0, 0), cell=.13, puff=.012, crumple=.013, seed=5)
    m.nozzle((0, -1.08, 0), .06, .20, .30, "dark")
    m.dish("white", (0, 1.08, 0), Y, 1.0, .27, back="grey", feed=.68)
    for s in (-1, 1):                                                                  # gull wings
        with m.at(move(s * 1.2, .95, 0) @ turn(s * -.0, "Z")):
            for k in range(2):
                with m.at(move(s * (1.25 + 2.02 * k), 0, 0)):
                    m.solar(.98, 1.14, 16, 20, back="dark")
            with m.at(move(s * 4.28, 0, 0) @ turn(s * .35, "Z") @ move(s * .72, 0, 0)):
                m.solar(.70, 1.14, 11, 20, back="dark")
            m.pipe("alloy", [(s * 5.55, .4, 0), (s * 5.95, .55, 0)], .02, 7)
        m.pipe("steel", [(s * .9, .6, 1.1), (s * 3.9, .9, 6.9)], .010, 6)                  # Langmuir probe booms
    m.pipe("alloy", [(0, -.6, 1.1), (0, -1.0, 2.6)], .03, 9)
    m.quilt("gold", (.38, .30, .30), (0, -1.1, 2.85), cell=.07, puff=.008, crumple=.01, seed=6)
    m.tube("dark", (.1, -1.4, 2.85), (.1, -1.52, 2.85), .10, n=22)
    m.pipe("alloy", [(-1.1, .2, -.6), (-2.9, .3, -1.0)], .018, 7)
    m.box("white", (-2.95, .3, -1.0), (.11, .09, .11), .015)
    return m


def mom():
    m = Craft("mangalyaan")
    m.quilt("gold", (.75, .75, .75), (0, 0, 0), cell=.09, puff=.012, crumple=.013, seed=9)
    m.nozzle((0, -.76, 0), .06, .22, .38, "dark")
    for k in range(3):
        with m.at(move(1.72 + 1.45 * k, .1, 0) @ turn(PI * .47, "X")):
            m.solar(.70, .90, 11, 14, back="dark")
    m.pipe("alloy", [(.74, .1, 0), (1.02, .1, 0)], .035, 9)
    m.dish("cream", (-.76, .1, 0), (-1, .1, 0), 1.1, .28, back="grey", feed=.70)
    m.tube("dark", (.2, .1, .75), (.2, .1, 1.0), .09, n=24)
    m.box("white", (-.3, .2, .80), (.16, .12, .10), .015)
    m.lathe("white", [(0, 0), (.06, 0), (.10, .16), (0, .16)], 20, (0, .76, 0))
    return m


def tianwen_orbiter():
    m = Craft("tianwen_orbiter")
    m.quilt("gold", (1.0, 1.45, 1.0), (0, 0, 0), cell=.13, puff=.012, crumple=.014, seed=12)
    m.nozzle((0, -1.46, 0), .10, .34, .52, "dark")                                       # 3000 N engine
    m.dish("white", (0, .55, 1.02), (0, .35, 1), 1.25, .32, back="grey", feed=.80)       # 2.5 m antenna
    for s in (-1, 1):
        m.pipe("alloy", [(s * 1.0, .1, 0), (s * 1.5, .1, 0)], .04, 10)
        for k in range(3):
            with m.at(move(s * (2.45 + 1.95 * k), .1, 0) @ turn(PI * .44, "X")):
                m.solar(.94, 1.05, 14, 16, back="dark")
    m.lathe("alloy", [(.55, 0), (.70, 0), (.70, .10), (.55, .10)], 40, (0, 1.45, 0))      # ring that held the capsule
    m.tube("dark", (.45, .2, -1.0), (.45, .2, -1.45), .20, n=28)                         # high resolution camera
    m.tube("grey", (-.35, .3, -1.0), (-.35, .3, -1.20), .10, n=22)
    m.pipe("steel", [(.9, -1.2, .9), (3.9, -3.2, 3.6)], .012, 6)                         # radar and magnetometer booms
    m.pipe("steel", [(-.9, -1.2, .9), (-3.9, -3.2, 3.6)], .012, 6)
    m.pipe("alloy", [(.9, 1.2, -.9), (1.9, 2.0, -3.0)], .016, 7)
    for x in (-.7, .7):
        for z in (-.7, .7):
            m.nozzle((x, -1.46, z), .02, .05, .10, "dark")
    return m


CRAFT = {
    "mars3": mars3, "prop_m": prop_m, "mars2_wreck": mars2_wreck, "viking": viking, "pathfinder": pathfinder, "sojourner": sojourner,
    "mpl_wreck": mpl_wreck, "ds2": ds2, "beagle2": beagle2, "mer": mer, "mer_lander": mer_lander, "phoenix": lambda: hex_lander("phoenix"),
    "curiosity": lambda: big_rover("curiosity"), "schiaparelli": schiaparelli, "insight": lambda: hex_lander("insight"),
    "perseverance": lambda: big_rover("perseverance"), "ingenuity": ingenuity, "zhurong": zhurong, "tianwen_lander": tianwen_lander,
    "skycrane_wreck": skycrane_wreck,
    "aeroshell_m20": aeroshell("aeroshell_m20", 0, 4.5, 1.9, .75, "beige", seed=8, broken=.22),
    "aeroshell_phoenix": aeroshell("aeroshell_phoenix", 0, 2.65, 1.1, .42, "tan", seed=6),
    "aeroshell_tianwen": aeroshell("aeroshell_tianwen", 0, 3.4, 1.9, .55, "beige", 7),
    "chute_m20": parachute("chute_m20", 21.5, 8), "chute_phoenix": parachute("chute_phoenix", 11.8, 6), "chute_tianwen": parachute("chute_tianwen", 16., 7),
    "heatshield_mer": heatshield("heatshield_mer", 2.65, .55, 4),
    "mariner4": mariner4, "mariner67": mariner67, "mariner9": mariner9, "viking_orbiter": viking_orbiter,
    "mars_orbiter_71": soviet_orbiter("mars_orbiter_71", True), "mars_orbiter_73": soviet_orbiter("mars_orbiter_73", False),
    "phobos2": phobos2, "mgs": mgs, "mco": mco, "odyssey_model": odyssey, "maven_model": maven, "mangalyaan": mom, "tianwen_orbiter": tianwen_orbiter,
}
