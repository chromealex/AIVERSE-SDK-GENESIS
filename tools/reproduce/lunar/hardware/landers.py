"""Uncrewed landers. Sizes follow the published dimensions, small parts are illustrative."""
# GPU-TWIN: exempt — offline asset authoring only.
import math

from kit import TAU, Craft, V, aim, move, polar, turn, vec

Y = V((0, 1, 0))


def octagon(r, n=8, phase=TAU / 16):
    return [(r * math.sin(phase + TAU * i / n), r * math.cos(phase + TAU * i / n)) for i in range(n)]


def square(x, z=None):
    z = x if z is None else z
    return [(-x, -z), (x, -z), (x, z), (-x, z)]


def legs(m, count, phase, hinge, stay, spread, pad, radius, strut, **options):
    """`hinge` and `stay` are (radius, height). Stays meet the hull at +/- spread."""
    for i in range(count):
        a = phase + TAU * i / count
        m.leg(polar(hinge[0], a, hinge[1]), [polar(stay[0], a + s * spread, stay[1]) for s in (-1, 1)],
              polar(pad, a), radius, strut, **options)


def thruster(m, c, axis, size=.05, count=1):
    c, d = vec(c), vec(axis).normalized()
    m.box("grey", c - d * size * .5, (size * .7,) * 3, .006, aim(d))
    m.nozzle(c, size * .25, size * .6, size * 1.5, "steel", d, 18, 1)


# --- Luna 16 to 24 --------------------------------------------------------
def luna_stage(m, carrier):
    """E-8 descent stage: four spherical tanks joined in a square, engine in the middle."""
    for i in range(4):
        a = TAU / 8 + TAU * i / 4
        c = polar(.75, a, .95)
        m.ball("magnesium", c, .475, 40)
        for axis in (Y, polar(1, a)):
            m.ring("steel", c, .478, .010, axis, 48, 6)
        m.lathe("grey", [(0, .02), (.09, .02), (.11, 0), (.11, -.02)], 24, c + Y * .47)
        m.pipe("steel", [c + Y * .5, polar(.55, a, 1.52 if carrier else 1.36), polar(.25, a, 1.30)], .014, 8, bend=.06)
        # Upright helium bottles and attitude jets between the tanks.
        b = polar(1.10, a + TAU / 8 * .72, 1.05)
        m.lathe("grey", [(0, -.24), (.06, -.23), (.105, -.17), (.11, -.12), (.11, .12), (.105, .17), (.06, .23), (0, .24)], 28, b, crease=50)
        for y in (-.10, .10):
            m.ring("steel", b + Y * y, .113, .007, n=28, m=5)
        m.pipe("steel", [b + Y * .24, b + Y * .32, polar(.6, a + .4, 1.38)], .008, 6, bend=.05)
        e = polar(1.10, a + TAU / 8, .82)
        for s in (-1, 1):
            thruster(m, e + polar(.0, 0) + Y * .0, polar(1, a + TAU / 8 + s * .7), .05)
    # Octagonal frame above and below the tanks.
    for r, y, w in ((1.12, 1.36, .030), (1.06, .55, .024)):
        ring = [V((x, y, z)) for x, z in octagon(r)]
        m.pipe("alloy", ring, w, 10, True, bend=.05)
    for i in range(8):
        a = TAU / 16 + TAU * i / 8
        m.pipe("alloy", [polar(1.12, a, 1.36), polar(1.06, a + TAU / 8 * (1 if i % 2 else -1), .55)], .016, 8)
        m.pipe("alloy", [polar(1.12, a, 1.36), polar(1.06, a, .55)], .018, 8)
        m.box("steel", polar(1.12, a, 1.36), (.035, .04, .035), .008, turn(a, "Y"))
    # Main engine and two verniers.
    m.nozzle((0, .82, 0), .085, .28, .42, "dark")
    m.lathe("steel", [(0, 0), (.16, 0), (.19, .05), (.19, .22), (.13, .30), (0, .30)], 32, (0, .92, 0))
    for x in (-.42, .42):
        m.nozzle((x * .8, .74, 0), .03, .08, .20, "steel")
    m.lathe("silverfoil", [(.33, .70), (.62, .60), (.64, .61), (.34, .72)], 40, crease=50)
    legs(m, 4, TAU / 8, (1.20, 1.36), (1.06, .60), .36, 2.2, .32, .048, wrap="magnesium", sleeve="grey")
    # Instrument containers and radio altimeter.
    for sx in (-1, 1):
        m.quilt("silverfoil", (.09, .20, .34), (sx * 1.20, 1.03, 0), cell=.06, puff=.010, crumple=.010, seed=sx + 2)
        m.box("white", (sx * 1.30, 1.05, 0), (.012, .15, .26), .008)
    m.lathe("white", [(0, 0), (.16, 0), (.17, .012), (.17, .05), (0, .05)], 32, (0, .47, .72), V((0, -1, .25)))
    m.pipe("steel", [(0, .50, .70), (0, .62, .95), (0, .60, 1.05)], .012, 6)


def luna_rover():
    m = Craft("luna_rover")
    luna_stage(m, True)
    # Carrier frame. Paired wheelways fold down at both ends.
    for x in (-.80, .80):
        for dx in (-.17, .17):
            m.pipe("magnesium", [(x + dx, 1.47, -1.05), (x + dx, 1.47, 1.05)], .022, 8, flat=(.016, .038))
        for j in range(-10, 11):
            m.box("alloy", (x, 1.49, j * .10), (.165, .006, .014), .003, segments=1)
        for z in (-.6, .6):
            m.pipe("magnesium", [(x, 1.44, z), (x * .78, 1.36, z * 1.35)], .020, 8)
        for side in (-1, 1):
            def rail(u, t):
                return V((x + u, 1.488 - 1.478 * t, side * (1.05 + 1.95 * t)))
            for u in (-.18, .18):
                for t0, t1 in ((0, .5), (.5, 1)):
                    m.pipe("magnesium", [rail(u, t0), rail(u, t1)], .02, 8, flat=(.012, .034))
                for t in (.004, .5):
                    p = rail(u, t)
                    m.tube("steel", p - V((.022, 0, 0)), p + V((.022, 0, 0)), .046, n=20)
                m.pipe("steel", [rail(u, .12) - Y * .02, rail(u, .30) - Y * .14, rail(u, .48) - Y * .02], .009, 6)
            for k in range(1, 34):
                m.pipe("alloy", [rail(-.18, k / 34), rail(.18, k / 34)], .010, 6, flat=(.014, .006))
            m.box("grey", rail(0, .985), (.20, .008, .05), .006, turn(side * .65, "X"))
    for side in (-1, 1):
        for t in (.10, .5, .93):
            y, z = 1.488 - 1.478 * t, side * (1.05 + 1.95 * t)
            m.pipe("magnesium", [(-.62, y, z), (.62, y, z)], .013, 8)
        for z in (.25, .8):
            m.pipe("magnesium", [(-.98, 1.47, side * z), (.98, 1.47, side * z)], .024, 8)
    # Television cameras and whip antennas on the frame.
    for side in (-1, 1):
        m.quilt("silverfoil", (.13, .15, .13), (side * 1.13, 1.22, .55), cell=.05, puff=.008, crumple=.010, seed=side + 5)
        m.pipe("alloy", [(side * 1.12, 1.36, .55), (side * 1.36, 1.68, .55)], .014, 8)
        m.lathe("white", [(0, 0), (.035, 0), (.05, .03), (.05, .08), (.03, .11), (0, .11)], 20, (side * 1.36, 1.67, .55))
        m.tube("magnesium", (side * 1.13, 1.40, .55), (side * 1.13, 1.42, .72), .045, n=20)
        m.lathe("glass", [(0, .003), (.034, 0)], 18, (side * 1.13, 1.42, .722), (0, 0, 1))
    return m


def luna_return():
    m = Craft("luna_return")
    luna_stage(m, False)
    # What stays on the Moon: descent stage with the launch pad, drill mast and arm.
    m.prism("magnesium", octagon(1.02), 1.40, 1.47, .012)
    m.lathe("grey", [(.40, 1.47), (.42, 1.47), (.42, 1.58), (.46, 1.60), (.46, 1.62), (.38, 1.62), (.38, 1.47)], 48)
    for i in range(8):
        a = TAU * i / 8
        m.box("steel", polar(.72, a, 1.476), (.012, .010, .24), .004, turn(a, "Y"))
    m.lathe("dark", [(0, 1.48), (.37, 1.48)], 40)
    m.bolts("steel", (0, 1.62, 0), Y, .42, 12, .014)
    # Sampling boom, elbow and the drill head on the ground.
    base = V((.80, 1.50, .80))
    m.tube("grey", base - Y * .05, base + Y * .14, .085, n=28)
    tip = V((1.75, .42, 1.75))
    side = (tip - base).cross(Y).normalized()
    for s in (-.07, .07):
        m.pipe("alloy", [base + Y * .10 + side * s, tip + Y * .2 + side * s * .5], .018, 8)
    for k in range(7):
        t0, t1 = k / 7, (k + 1) / 7
        a, b = base + Y * .10, tip + Y * .2
        w = lambda t: .07 * (1 - .5 * t)
        m.pipe("alloy", [a + (b - a) * t0 + side * w(t0), a + (b - a) * t1 - side * w(t1)], .007, 6)
    m.lathe("magnesium", [(0, 0), (.055, 0), (.075, .03), (.075, .34), (.055, .40), (0, .40)], 28, tip - Y * .34)
    m.ring("steel", tip - Y * .10, .078, .008, n=28)
    m.tube("steel", tip - Y * .44, tip - Y * .33, .022, n=14)
    m.box("dark", tip + side * .10 - Y * .08, (.05, .08, .05), .012)
    # Two telephotometers, antennas.
    for sx in (-1, 1):
        p = V((sx * .74, 1.47, -.55))
        m.lathe("magnesium", [(0, 0), (.07, 0), (.08, .02), (.08, .20), (.055, .25), (0, .25)], 28, p)
        m.tube("dark", p + V((0, .16, .05)), p + V((0, .16, .11)), .032, n=18)
        m.pipe("steel", [p + V((sx * .15, 0, -.1)), p + V((sx * .25, 1.0, -.15))], .006, 6)
    return m


# --- Surveyor ---------------------------------------------------------------
def surveyor():
    m = Craft("surveyor")
    third = TAU / 3
    for i in range(3):
        a, c = third * i, third * (i + 1)
        low, nxt = polar(.95, a, .85), polar(.95, c, .85)
        top, topn = polar(.46, a, 1.95), polar(.46, c, 1.95)
        m.pipe("white", [low, nxt], .024, 10)
        m.pipe("white", [low, top], .021, 10)
        m.pipe("white", [top, topn], .016, 8)
        m.pipe("white", [low, topn], .013, 8)
        m.pipe("white", [top, V((0, 2.75, 0))], .015, 8)
        m.pipe("white", [polar(.475, a + third / 2, .85), top], .011, 8)
        m.ball("grey", low, .045, 18)
        # Leg with its shock absorber and the crushable block.
        mount = [low + (polar(.95, g, .85) - low) * .24 for g in (c, a - third)]
        m.leg(low, mount, polar(2.15, a), .30, .040, outer="white", inner="alloy")
        m.pipe("white", [polar(.60, a, 1.58), polar(1.50, a, .57)], .020, 9)
        m.tube("alloy", polar(.80, a, 1.35), polar(1.22, a, .88), .030, n=16)
        block = polar(1.0, a, .60)
        m.lathe("alloy", [(0, -.10), (.075, -.10), (.08, -.09), (.08, .06), (0, .06)], 6, block, crease=20)
        m.pipe("white", [low, block + Y * .06], .016, 8)
        # Vernier engine, its two tanks and lines.
        v = polar(.75, a + third / 2, .78)
        m.nozzle(v, .025, .065, .19, "steel", rings=2)
        m.lathe("grey", [(0, 0), (.05, 0), (.055, .02), (.055, .09), (0, .10)], 22, v + Y * .04)
        for s in (-1, 1):
            t = polar(.60, a + third / 2 + s * .36, 1.12)
            m.ball("silverfoil", t, .145, 28)
            m.ring("steel", t, .148, .006, n=32, m=5)
            m.pipe("steel", [t - Y * .14, t - Y * .22, v + Y * .12], .007, 6, bend=.05)
            m.pipe("white", [t + Y * .14, polar(.52, a + third / 2, 1.60)], .008, 6)
    # Hole of the retro-rocket, dropped before landing, and the mast.
    m.ring("alloy", (0, .82, 0), .47, .012, n=48)
    m.pipe("white", [(0, 1.95, 0), (0, 3.28, 0)], .030, 14)
    # Two electronics compartments with louvred white tops.
    for c, h, seed in ((V((.62, 1.14, -.30)), (.25, .20, .20), 1), (V((-.60, 1.14, .36)), (.21, .19, .20), 6)):
        m.quilt("silverfoil", h, c, cell=.05, puff=.008, crumple=.010, seed=seed)
        m.box("white", c + Y * (h[1] + .018), (h[0], .010, h[2]), .006)
        n = 6
        for i in range(n):
            for j in range(2):
                m.box("alloy", c + V((-h[0] + (i + .5) * 2 * h[0] / n, h[1] + .031, (j - .5) * h[2])),
                      (h[0] / n - .006, .002, h[2] * .5 - .008), .001, turn(.10, "Z"))
        for s in (-1, 1):
            m.pipe("white", [c - Y * h[1], polar(.7, math.atan2(c.x, c.z) + s * .35, .85)], .012, 7)
    # Planar array antenna and solar panel turn on the mast.
    with m.at(move(0, 3.28, 0) @ turn(.55, "Z")):
        m.tube("grey", (-.10, 0, 0), (.10, 0, 0), .045, n=20)
        with m.at(move(.62, .06, 0)):
            m.solar(.50, .56, 9, 12, back="white", gap=.004, thick=.008)
        m.box("white", (-.58, .05, 0), (.49, .012, .49), .008)
        for i in range(14):
            m.box("alloy", (-.58 - .455 + .07 * i, .064, 0), (.024, .0015, .47), .001, segments=1)
        for s in (-1, 1):
            m.pipe("white", [(0, 0, 0), (s * .30, .03, .25)], .012, 7)
            m.pipe("white", [(0, 0, 0), (s * .30, .03, -.25)], .012, 7)
    # Omnidirectional antennas on folding booms.
    for s in (-1, 1):
        p = V((s * 1.15, 2.28, -.42))
        m.pipe("white", [(s * .18, 2.30, -.02), p], .012, 8)
        m.pipe("white", [(s * .30, 1.95, .10), p * .8 + V((0, .455, 0))], .008, 6)
        m.lathe("white", [(0, -.02), (.028, -.02), (.028, .05), (.055, .13), (.055, .15), (0, .15)], 20, p)
    # Television camera: a leaning drum with a turning mirror hood.
    o, d = V((-.30, 1.02, .72)), V((-.12, 1, .22)).normalized()
    m.lathe("white", [(0, 0), (.095, 0), (.10, .01), (.10, .34), (.11, .35), (.11, .39), (.095, .40), (.095, .55), (.07, .60), (0, .60)], 32, o, d)
    for t in (.10, .22):
        m.ring("grey", o + d * t, .102, .006, d, 32, 5)
    m.box("dark", o + d * .48 + V((-.02, 0, .09)), (.055, .055, .02), .008, turn(.15, "X"))
    m.box("white", o + d * .56 + V((-.03, .02, .12)), (.07, .008, .07), .004, turn(-.35, "X"))
    m.pipe("white", [o + d * .05, (-.42, .85, .52)], .014, 7)
    m.pipe("white", [o + d * .30, (-.25, 1.35, .30)], .012, 7)
    # Surface sampler of Surveyor 3 and 7: scissor arm and scoop.
    a, b = V((.34, .92, .62)), V((.86, .42, 1.42))
    side = (b - a).cross(Y).normalized()
    up = side.cross((b - a).normalized())
    m.box("white", a, (.06, .07, .06), .010)
    for k in range(6):
        p, q = a + (b - a) * k / 6, a + (b - a) * (k + 1) / 6
        for s in (-1, 1):
            m.pipe("alloy", [p + up * .045 * s, q - up * .045 * s], .006, 6)
    m.box("grey", b + V((.03, -.02, .06)), (.030, .028, .065), .008, turn(.6, "Y"))
    m.box("steel", b + V((.07, -.035, .13)), (.028, .004, .03), .002, turn(.6, "Y"))
    return m


# --- Chang'e -----------------------------------------------------------------
def change_stage(m, top="white"):
    out = octagon(1.38)
    m.blanket("gold", out, .92, 2.08, cell=.085, puff=.014, crumple=.017, seed=1, caps=(True, False))
    m.prism(top, [(x * .985, z * .985) for x, z in out], 2.085, 2.135, .010)
    for i in range(8):
        a, b = V((out[i][0], 0, out[i][1])), V((out[(i + 1) % 8][0], 0, out[(i + 1) % 8][1]))
        n = (a + b).normalized()
        m.pipe("alloy", [a * 1.004 + Y * 2.07, b * 1.004 + Y * 2.07], .014, 7)
        yaw = turn(math.atan2(n.x, n.z), "Y")
        mid = (a + b) / 2
        if i % 2 == 0:
            m.box("white", mid + n * .030 + Y * 1.55, (.33, .34, .010), .006, yaw)     # radiator
            for k in range(5):
                m.box("alloy", mid + n * .043 + Y * (1.29 + .13 * k), (.32, .004, .003), .001, yaw, 1)
        else:
            m.box("silverfoil", mid + n * .024 + Y * 1.86, (.24, .10, .010), .006, yaw)
            thruster(m, mid + n * .09 + Y * 1.05, n * .6 - Y, .055)
            thruster(m, mid + n * .09 + Y * 1.20, n, .045)
    m.nozzle((0, .86, 0), .13, .40, .50, "dark")
    m.lathe("silverfoil", [(.22, .90), (.60, .86), (.62, .88), (.24, .93)], 44, crease=50)
    for i in range(4):
        a = TAU * i / 4
        m.ball("silverfoil", polar(.80, a, .92), .24, 28)
    legs(m, 4, TAU / 8, (1.30, 1.92), (1.26, 1.0), .36, 2.6, .40, .060, wrap="gold", inner="alloy")
    # Landing radar, descent camera.
    m.box("grey", (-.55, .84, -.55), (.16, .04, .16), .012, turn(.25, "X"))
    m.tube("dark", (.55, .88, .55), (.55, .80, .55), .05, n=20)


def change_lander():
    m = Craft("change_lander")
    change_stage(m)
    # Rover deck with twin rails.
    for x in (-.62, .62):
        for u in (-.14, .14):
            m.pipe("alloy", [(x + u, 2.17, -1.15), (x + u, 2.17, 1.22)], .016, 8, flat=(.012, .024))
        for k in range(9):
            m.box("grey", (x, 2.16, -1.05 + .27 * k), (.15, .008, .025), .004)
    # Solar wings stand up on both sides.
    for s in (-1, 1):
        with m.at(move(s * 1.52, 2.86, -.05) @ turn(-s * 1.45, "Z")):
            m.solar(.70, .92, 7, 10, back="gold")
        for z in (-.5, .4):
            m.pipe("alloy", [(s * 1.30, 2.10, z), (s * 1.46, 2.20, z)], .024, 10)
            m.tube("steel", (s * 1.44, 2.19, z - .06), (s * 1.44, 2.19, z + .06), .034, n=16)
    # Terrain and panoramic camera on the mast.
    m.lathe("grey", [(0, 2.13), (.12, 2.13), (.13, 2.15), (.09, 2.22), (.045, 2.26)], 30, (0, 0, -.95))
    m.pipe("white", [(0, 2.24, -.95), (0, 3.10, -.95)], .032, 16)
    for s in (-1, 1):
        m.pipe("alloy", [(0, 2.72, -.95), (s * .34, 2.14, -1.02)], .013, 7)
    m.tube("grey", (0, 3.08, -.95), (0, 3.18, -.95), .06, n=22)
    m.box("white", (0, 3.27, -.94), (.20, .085, .10), .018)
    for x in (-.10, .10):
        m.tube("dark", (x, 3.27, -.85), (x, 3.27, -.79), .042, .048, 26)
        m.lathe("glass", [(0, .004), (.036, 0)], 20, (x, 3.27, -.789), (0, 0, 1))
    m.box("alloy", (0, 3.365, -.93), (.215, .005, .125), .003)
    # High-gain dish, optical telescope, ultraviolet camera, generators.
    m.pipe("alloy", [(.95, 2.12, -.62), (.95, 2.38, -.62)], .024, 10)
    m.dish("white", (.95, 2.42, -.60), V((.30, .80, -.45)), .30, .085, ribs=0, back="grey", feed=.21)
    m.tube("white", (-.98, 2.13, .20), (-.98, 2.55, .20), .11, n=30)
    m.lathe("glass", [(0, 0), (.09, .004)], 26, (-.98, 2.548, .20))
    m.box("grey", (-.98, 2.17, .20), (.16, .035, .16), .012)
    m.ball("gold", (.98, 2.30, .35), .16, 28)
    m.tube("grey", (.98, 2.13, .35), (.98, 2.2, .35), .09, n=22)
    m.lathe("darkgrey", [(0, 0), (.09, 0), (.10, .015), (.10, .30), (0, .31)], 26, (-1.0, 2.13, -.45))
    for i in range(10):
        m.box("dark", V((-1.0, 2.29, -.45)) + polar(.125, TAU * i / 10), (.003, .12, .03), .002, turn(TAU * i / 10, "Y"), 1)
    # Transfer mechanism lowered in front with its twin wheelways.
    for x in (-.62, .62):
        m.pipe("alloy", [(x, 2.10, 1.27), (x, .56, 1.74)], .030, 10, flat=(.026, .042))
        m.pipe("alloy", [(x, 1.32, 1.26), (x, .80, 1.67)], .020, 8)
        m.tube("steel", (x - .06, 2.10, 1.27), (x + .06, 2.10, 1.27), .05, n=20)

        def fork(u, t):
            return V((x + u, .56 - .55 * t, 1.74 + 1.66 * t))
        for u in (-.14, .14):
            m.pipe("alloy", [fork(u, 0), fork(u, 1)], .016, 8, flat=(.010, .026))
        for j in range(1, 27):
            m.pipe("alloy", [fork(-.14, j / 27), fork(.14, j / 27)], .008, 6, flat=(.012, .005))
        m.tube("steel", (x - .17, .56, 1.74), (x + .17, .56, 1.74), .034, n=18)
    m.pipe("alloy", [(-.78, .56, 1.74), (.78, .56, 1.74)], .024, 10)
    m.pipe("alloy", [(-.62, 1.30, 1.51), (.62, 1.30, 1.51)], .018, 8)
    # Flag on the hull, whip antennas.
    n = polar(1, TAU / 8 * 2)
    m.box("red", n * 1.345 + Y * 1.96, (.13, .085, .004), .002, turn(TAU / 4, "Y"))
    for x, z in ((.55, -1.12), (-.45, 1.10)):
        m.pipe("steel", [(x, 2.13, z), (x * 1.15, 2.85, z * 1.05)], .006, 6)
    return m


def change_return():
    m = Craft("change_return")
    change_stage(m, "gold")
    # The ascender has left. Its support cone and blast deflector remain.
    m.lathe("alloy", [(.86, 2.13), (.88, 2.13), (.70, 2.42), (.70, 2.45), (.66, 2.45), (.66, 2.41), (.83, 2.13)], 56, crease=40)
    m.lathe("titanium", [(0, 2.40), (.10, 2.36), (.30, 2.22), (.60, 2.15), (.80, 2.14)], 48, crease=60)
    for i in range(4):
        a = TAU / 8 + TAU * i / 4
        m.pipe("alloy", [polar(1.10, a - .22, 2.14), polar(.70, a, 2.60), polar(1.10, a + .22, 2.14)], .020, 9, bend=.03)
        m.box("steel", polar(.70, a, 2.62), (.045, .035, .045), .010, turn(a, "Y"))
    m.bolts("steel", (0, 2.45, 0), Y, .68, 24, .012)
    # Two flat solar wings.
    for s in (-1, 1):
        with m.at(move(s * 2.32, 2.02, 0) @ turn(s * .04, "Z")):
            for u in (-.44, .44):
                with m.at(move(u, 0, 0)):
                    m.solar(.42, .74, 4, 8, back="amber")
        for z in (-.35, .35):
            m.pipe("alloy", [(s * 1.32, 2.02, z), (s * 1.48, 2.00, z)], .022, 9)
            m.tube("steel", (s * 1.46, 2.00, z - .05), (s * 1.46, 2.00, z + .05), .030, n=16)
    # Sampling arm folded over the edge, drill mast, flag.
    m.tube("grey", (-.95, 2.13, -.55), (-.95, 2.34, -.55), .085, n=26)
    m.pipe("white", [(-.95, 2.36, -.55), (-1.75, 2.62, -1.25)], .042, 14)
    m.ball("grey", (-1.75, 2.62, -1.25), .062, 20)
    m.pipe("white", [(-1.75, 2.62, -1.25), (-2.05, 1.05, -1.75)], .036, 14)
    m.lathe("alloy", [(0, 0), (.05, 0), (.065, .02), (.065, .18), (.03, .24), (0, .24)], 24, (-2.05, .82, -1.75))
    m.box("darkgrey", (-1.99, 1.10, -1.68), (.05, .06, .05), .012)
    for x in (.62, .78):
        m.pipe("alloy", [(x, 1.05, -1.42), (x, 2.75, -1.42)], .016, 8)
    for k in range(9):
        m.pipe("alloy", [(.62, 1.10 + .2 * k, -1.42), (.78, 1.20 + .2 * k, -1.42)], .007, 6)
    m.tube("steel", (.70, .35, -1.42), (.70, 2.6, -1.42), .018, n=12)
    m.box("grey", (.70, 1.95, -1.42), (.10, .13, .07), .014)
    m.pipe("alloy", [(.92, 2.12, .85), (1.45, 2.55, 1.30), (1.45, 3.20, 1.30)], .014, 8, bend=.05)
    flag = [V((1.45 + .60 * u, 3.19 - .38 * v + .008 * math.sin(9 * u), 1.30 + .018 * math.sin(7 * u + 3 * v))) for u in (0, .25, .5, .75, 1) for v in (0, 1)]
    for k in range(4):
        m.sheet("red", [flag[2 * k], flag[2 * k + 2], flag[2 * k + 3], flag[2 * k + 1]], .002)
    m.pipe("alloy", [(1.45, 3.195, 1.30), (2.05, 3.195, 1.31)], .007, 6)
    # Cameras and dish.
    m.pipe("white", [(-.55, 2.13, 1.0), (-.55, 2.55, 1.0)], .024, 12)
    m.box("white", (-.55, 2.62, 1.02), (.12, .06, .08), .014)
    for x in (-.61, -.49):
        m.tube("dark", (x, 2.62, 1.09), (x, 2.62, 1.14), .028, n=20)
    m.pipe("alloy", [(1.02, 2.12, -.45), (1.02, 2.40, -.45)], .022, 10)
    m.dish("white", (1.02, 2.43, -.45), V((.35, .85, -.3)), .27, .075, back="grey", feed=.19)
    return m


# --- Vikram, SLIM, Nova-C, Blue Ghost ------------------------------------------
def vikram():
    m = Craft("vikram")
    m.blanket("gold", square(.98), .92, 2.02, cell=.08, puff=.012, crumple=.014, seed=7, caps=(True, False))
    m.box("alloy", (0, 2.045, 0), (.99, .022, .99), .008)
    for f in range(4):
        yaw = turn(TAU * f / 4, "Y")
        with m.at(yaw):
            # Panels hang on three sides. The front opened as the ramp.
            if f:
                with m.at(move(0, 1.50, 1.035) @ turn(TAU / 4, "X")):
                    m.solar(.86, .47, 9, 5, back="gold", frame="alloy")
            else:
                m.box("dark", (0, 1.38, .985), (.42, .32, .030), .010)
                m.pipe("alloy", [(-.44, 1.05, 1.03), (.44, 1.05, 1.03), (.44, 1.72, 1.03), (-.44, 1.72, 1.03)], .016, 8, True)
            for x in (-.93, .93):
                m.box("alloy", (x, 1.47, .995), (.020, .55, .020), .006)
    # Ramp of the rover: two honeycomb leaves with side rails.
    a, b = V((0, .98, 1.05)), V((0, .015, 2.62))
    pitch = math.atan2(a.y - b.y, b.z - a.z)
    for t0, t1 in ((.0, .49), (.51, 1)):
        c = a + (b - a) * (t0 + t1) / 2
        m.box("alloy", c, (.39, .008, .5 * (t1 - t0) * (b - a).length), .004, turn(pitch, "X"))
    for x in (-.40, .40):
        m.pipe("alloy", [a + V((x, .03, 0)), b + V((x, .03, 0))], .012, 7)
    for k in range(1, 22):
        c = a + (b - a) * k / 22 + V((0, .011, 0))
        m.box("grey", c, (.37, .003, .006), .001, turn(pitch, "X"), 1)
    for x in (-.41, .41):
        m.tube("steel", (x - .04, .50, 1.83), (x + .04, .50, 1.83), .026, n=16)
        m.tube("steel", (x - .05, .98, 1.05), (x + .05, .98, 1.05), .032, n=16)
    # Five engines were fitted, four carried the landing.
    for i in range(4):
        m.nozzle(polar(.62, TAU / 8 + TAU * i / 4, .90), .045, .125, .26, "dark")
    for i in range(4):
        a4 = TAU * i / 4
        thruster(m, polar(1.06, a4 + .42, 1.02), polar(1, a4 + .42) - Y * .4, .045)
        m.ball("silverfoil", polar(.42, a4, .92), .24, 26)
    legs(m, 4, TAU / 8, (1.30, 1.42), (1.24, .98), .34, 1.95, .30, .055, wrap="alloy", inner="steel")
    # Deck: gimballed antenna, thermal probe, seismometer box, plasma probe, laser mirrors.
    m.tube("grey", (.52, 2.06, .40), (.52, 2.18, .40), .06, n=24)
    m.dish("white", (.52, 2.22, .40), V((.25, .85, .30)), .26, .07, back="grey", feed=.18)
    m.quilt("silverfoil", (.16, .10, .20), (-.52, 2.17, -.45), cell=.05, puff=.008, crumple=.009, seed=3)
    m.quilt("gold", (.20, .07, .16), (.45, 2.14, -.50), cell=.05, puff=.008, crumple=.009, seed=9)
    m.pipe("white", [(-.80, 2.06, .20), (-.80, 2.62, .20)], .016, 10)
    m.ball("alloy", (-.80, 2.65, .20), .035, 20)
    m.lathe("alloy", [(0, 0), (.026, 0), (.026, .008), (.016, .024), (0, .026)], 24, (-.10, 2.068, .78))
    m.pipe("white", [(-.45, 2.06, .62), (-.45, 2.55, .62)], .020, 12)
    m.box("darkgrey", (-.45, 2.59, .64), (.07, .045, .06), .012)
    m.tube("dark", (-.45, 2.59, .70), (-.45, 2.59, .74), .026, n=18)
    m.pipe("white", [(1.02, 1.25, -.35), (1.30, .55, -.35), (1.30, .02, -.35)], .012, 8, bend=.04)
    for x, c in ((-.63, "orange"), (-.56, "white"), (-.49, "green")):
        m.box(c, (x + .3, 1.90, 1.0), (.035, .05, .012), .002)
    for x in (.2, -.25):
        m.pipe("steel", [(x, 2.06, -.85), (x * 1.3, 2.75, -.95)], .006, 6)
    return m


def slim():
    m = Craft("slim")
    base = .21
    hull = [(-.72, -.80), (.72, -.80), (.85, -.62), (.85, .62), (.72, .80), (-.72, .80), (-.85, .62), (-.85, -.62)]
    top = [(x * .93, z * .93) for x, z in hull]
    m.blanket("gold", hull, base, 1.10, cell=.07, puff=.013, crumple=.016, seed=4, caps=(True, False))
    m.blanket("blackfoil", [(x * .985, z * .985) for x, z in hull], 1.12, 2.24, top, cell=.07, puff=.013, crumple=.016, seed=13, caps=(False, False))
    m.prism("alloy", [(x * 1.01, z * 1.01) for x, z in hull], 1.085, 1.135, .010)
    m.prism("alloy", top, 2.24, 2.285, .010)
    # The fuel and oxidiser tank is the main structure. Its dome shows on the top.
    m.lathe("titanium", [(.50, 2.285), (.49, 2.32), (.40, 2.39), (.22, 2.44), (0, 2.455)], 48, crease=60)
    # Thin-film cells on the upper and back faces.
    with m.at(move(0, 1.70, -.825) @ turn(-TAU / 4 + .05, "X")):
        m.solar(.62, .48, 8, 6, back="amber", thick=.006)
    for s in (-1, 1):
        with m.at(move(s * .875, 1.70, 0) @ turn(-s * (TAU / 4 - .05), "Z")):
            m.solar(.48, .52, 6, 7, back="amber", thick=.006)
    for x in (-.35, .35):
        m.nozzle((x, base + .02, 0), .05, .15, .20, "dark")
    for i in range(4):
        x, z = (1 if i & 1 else -1), (1 if i & 2 else -1)
        for k in range(3):
            thruster(m, (x * (.52 + .09 * k), .30, z * .86), V((x * .15, -.2, z)), .034)
        # Printed aluminium lattice pads crush on contact.
        c = V((x * .70, 0, z * .65))
        dome = lambda t, a: c + polar(.115 * math.cos(t), a, .13 * math.sin(t) + .0)
        for j in range(12):
            a = TAU * j / 12
            for w in (-1, 1):
                m.pipe("alloy", [dome(t * TAU / 4 / 5, a + w * t * .16) for t in range(6)], .005, 5)
        for t in (0, .35, .8):
            m.ring("alloy", c + Y * .13 * math.sin(t) + Y * (.005 if t == 0 else 0), .115 * math.cos(t), .005, n=24, m=5)
        m.tube("grey", c + Y * .12, c + Y * .24, .035, n=18)
    c = V((0, 0, .82))
    for j in range(12):
        a = TAU * j / 12
        for w in (-1, 1):
            m.pipe("alloy", [c + polar(.11 * math.cos(t * TAU / 20), a + w * t * .16, .20 * math.sin(t * TAU / 20)) for t in range(6)], .005, 5)
    m.ring("alloy", c + Y * .005, .11, .005, n=24, m=5)
    m.pipe("alloy", [c + Y * .20, (0, .42, .80)], .030, 10)
    # Spectral camera with its mirror, navigation cameras, antennas, laser reflector.
    m.box("darkgrey", (.45, 2.33, .42), (.12, .05, .10), .012)
    m.tube("dark", (.45, 2.37, .42), (.45, 2.58, .42), .055, n=26)
    m.box("dark", (.45, 2.62, .43), (.05, .05, .065), .012)
    for x in (-.3, .3):
        m.box("darkgrey", (x, 1.45, .81), (.06, .06, .05), .010)
        m.tube("dark", (x, 1.45, .85), (x, 1.42, .92), .034, n=22)
        m.lathe("glass", [(0, .003), (.028, 0)], 16, (x, 1.42, .921), (0, -.35, 1))
    for x, z in ((-.5, .45), (.0, -.62)):
        m.lathe("white", [(0, 0), (.055, 0), (.06, .008), (.06, .03), (.03, .05), (0, .055)], 24, (x, 2.285, z))
    m.lathe("alloy", [(0, 0), (.026, 0), (.026, .008), (.016, .024), (0, .026)], 24, (-.10, 2.285, .62))
    return m


def nova_c():
    m = Craft("nova_c")
    six = TAU / 6
    hexagon = octagon(.80, 6, six / 2)
    m.blanket("silverfoil", hexagon, 1.12, 2.55, cell=.085, puff=.014, crumple=.018, seed=2, caps=(True, False))
    m.blanket("gold", [(x * .97, z * .97) for x, z in hexagon], 2.60, 3.06, cell=.075, puff=.012, crumple=.014, seed=12, caps=(False, False))
    for y, r in ((1.12, .84), (2.575, .835), (3.08, .83), (4.05, .83)):
        m.prism("alloy", octagon(r, 6, six / 2), y - .022, y + .022, .008)
    # Upper bay with body-mounted panels, one side carries the radiator.
    m.prism("darkgrey", octagon(.76, 6, six / 2), 3.08, 4.05, .01)
    for i in range(6):
        a = six * i
        with m.at(turn(a, "Y") @ move(0, 3.565, .70) @ turn(TAU / 4, "X")):
            if i in (0, 1, 2, 5):
                m.solar(.375, .45, 5, 7, back="grey", thick=.008)
            else:
                m.box("white", (0, 0, 0), (.375, .012, .45), .005)
                for k in range(6):
                    m.box("alloy", (0, .014, -.36 + .144 * k), (.36, .003, .006), .001, segments=1)
    # Methane and oxygen tanks bulge out of the two bays.
    for y in (1.62, 2.18):
        for i in range(3):
            c = polar(.60, six * (2 * i + (0 if y < 2 else 1)), y)
            m.ball("silverfoil", c, .235, 26, (1, 1, .75) if False else (1, 1, 1))
            m.ring("steel", c, .238, .006, n=30, m=5)
    for i in range(3):
        c = polar(.82, six * (2 * i + .5), 1.36)
        m.lathe("black", [(0, -.26), (.05, -.25), (.09, -.19), (.09, .19), (.05, .25), (0, .26)], 26, c, crease=50)
        for t in (-.12, .12):
            m.ring("alloy", c + Y * t, .092, .006, n=26, m=5)
    m.nozzle((0, 1.06, 0), .085, .30, .56, "titanium", rings=4)
    m.lathe("silverfoil", [(.14, 1.08), (.50, .98), (.52, 1.0), (.16, 1.11)], 40, crease=50)
    for i in range(6):
        a = six * i
        hinge, pad = polar(.86, a, 2.10), polar(2.40, a)
        m.leg(hinge, [polar(.84, a + s * .34, 1.16) for s in (-1, 1)], pad, .25, .042, outer="black", inner="alloy", wrap="black", knee=.40)
    # Attitude jets on four corners, cameras, landing sensors.
    for i in range(4):
        a = six * (i + .5) + (six if i > 1 else 0)
        p = polar(.87, a, 2.90)
        m.box("grey", p, (.05, .07, .05), .010, turn(a, "Y"))
        for d in (Y, -Y, polar(1, a + 1.2), polar(1, a - 1.2)):
            m.nozzle(p + d * .06, .010, .026, .055, "steel", d, 14, 0)
    for a in (.35, 2.45):
        p = polar(.80, a, 2.72)
        m.box("darkgrey", p, (.06, .05, .06), .010, turn(a, "Y"))
        m.tube("dark", p + polar(.05, a), p + polar(.11, a), .028, n=18)
    # Top deck: panel, domes of the antennas, high-gain dish on the side, payloads.
    m.lathe("white", [(0, 4.072), (.60, 4.072), (.60, 4.10), (0, 4.10)], 6, crease=20)
    m.lathe("white", [(.17, 4.10), (.17, 4.16), (.15, 4.24), (.09, 4.30), (0, 4.32)], 32, (.25, 0, .15), crease=60)
    m.tube("grey", (-.30, 4.10, .20), (-.30, 4.24, .20), .07, n=24)
    m.box("darkgrey", (-.18, 4.14, -.32), (.14, .05, .10), .012)
    for x, z in ((.45, -.30), (-.50, -.10)):
        m.pipe("steel", [(x, 4.10, z), (x * 1.1, 4.60, z)], .007, 6)
    m.pipe("alloy", [(.62, 2.95, .55), (.86, 3.0, .74)], .022, 10)
    m.dish("white", (.90, 3.02, .78), V((.6, .45, .62)), .30, .08, back="grey", feed=.20)
    return m


def blue_ghost():
    m = Craft("blue_ghost")
    out = octagon(1.50)
    m.blanket("gold", out, .72, 1.52, octagon(1.42), cell=.085, puff=.014, crumple=.018, seed=6, caps=(True, False))
    m.prism("alloy", octagon(1.46), 1.52, 1.575, .010)
    m.prism("white", octagon(1.40), 1.575, 1.60, .006)
    m.ring("alloy", (0, .72, 0), 1.44, .024, n=8 * 6)
    # Upper frame with a large flat array and three hinged side panels.
    for i in range(8):
        a = TAU / 16 + TAU * i / 8
        m.pipe("alloy", [polar(1.30, a, 1.60), polar(.98, a + (TAU / 16 if i % 2 else -TAU / 16), 1.98)], .018, 8)
    with m.at(move(0, 2.0, 0)):
        m.solar(.82, .82, 11, 11, back="grey")
    for i in (0, 1, 3):
        with m.at(turn(TAU * i / 4, "Y") @ move(0, 1.12, 1.44) @ turn(TAU / 4 - .08, "X")):
            m.solar(.48, .33, 7, 5, back="gold", thick=.008)
    # Payloads on the deck: electric dust shield, drill box, telescopes, X-ray imager.
    for (x, z), h, c in (((.95, .55), .16, "white"), ((-.95, .60), .13, "silverfoil"), ((.98, -.55), .12, "white"), ((-.98, -.50), .17, "grey")):
        m.quilt(c, (.13, h, .15), (x, 1.61 + h, z), cell=.05, puff=.006, crumple=.006, seed=x * 7) if c == "silverfoil" else \
            m.box(c, (x, 1.61 + h, z), (.13, h, .15), .016)
        m.box("darkgrey", (x, 1.62 + 2 * h, z), (.08, .015, .09), .006)
    m.tube("dark", (.95, 1.94, .55), (.99, 2.12, .60), .065, n=26)
    # Gimballed X-band antenna on its mast, cameras.
    m.pipe("alloy", [(-.92, 1.60, -.88), (-.92, 2.55, -.88)], .028, 14)
    m.box("grey", (-.92, 2.58, -.88), (.055, .055, .055), .012)
    m.dish("white", (-.92, 2.66, -.88), V((-.25, .75, .5)), .27, .075, back="grey", feed=.18)
    for a in (.0, 2.1, 4.2):
        p = polar(1.40, a + .33, 1.66)
        m.box("darkgrey", p, (.05, .045, .06), .010, turn(a + .33, "Y"))
        m.tube("dark", p + polar(.055, a + .33), p + polar(.10, a + .33), .026, n=18)
    # One main engine ring and eight thrusters below, spherical tanks.
    m.nozzle((0, .72, 0), .08, .25, .36, "titanium")
    for i in range(8):
        a = TAU * i / 8
        m.nozzle(polar(.62, a, .70), .025, .07, .15, "dark", rings=1)
    for i in range(4):
        m.ball("silverfoil", polar(.92, TAU * i / 4, .74), .27, 28)
    legs(m, 4, TAU / 8, (1.46, 1.40), (1.42, .78), .30, 2.3, .30, .055, wrap="gold", inner="alloy")
    # Pneumatic drill and sampler on a leg, retroreflector.
    m.pipe("alloy", [(1.55, .85, 0), (1.72, .85, 0), (1.72, .04, 0)], .022, 10, bend=.05)
    m.tube("grey", (1.72, .10, 0), (1.72, .42, 0), .055, n=22)
    m.lathe("alloy", [(0, 0), (.05, 0), (.05, .03), (0, .035)], 28, (-.45, 1.60, 1.05))
    return m


CRAFT = dict(luna_rover=luna_rover, luna_return=luna_return, surveyor=surveyor, change_lander=change_lander,
             change_return=change_return, vikram=vikram, slim=slim, nova_c=nova_c, blue_ghost=blue_ghost)
