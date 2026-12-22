"""Lunar Roving Vehicle, Lunokhod, Yutu, Pragyan and the Lunokhod carrier's ramps."""
# GPU-TWIN: exempt — offline asset authoring only.
import math

from kit import TAU, Craft, V, aim, move, polar, turn, vec

X = V((1, 0, 0))


def around(c, radius, angle, x=0.):
    """A point on a wheel: angle 0 is the top, growing towards +Z."""
    return vec(c) + V((x, radius * math.cos(angle), radius * math.sin(angle)))


def wire_wheel(m, c, side):
    """81.8 cm woven wheel: zinc-coated wire, titanium chevrons, spun hub, inner frame."""
    c, R, w = vec(c), .409, .115

    def tyre(a, x, lift=0.):
        t = x / w
        return around(c, R - .034 * t * t - .030 * t ** 6 + lift, a, x)
    strands = 44
    for way in (-1, 1):
        for i in range(strands):
            a0 = TAU * i / strands
            m.pipe("alloy", [tyre(a0 + way * .26 * k / 6, -w + 2 * w * k / 6) for k in range(7)], .0021, 3)
    for x in (-w, w):
        m.ring("alloy", c + X * x, R - .066, .008, X, 40, 7)
    # Chevrons cover half of the contact area.
    n = 26
    for i in range(n):
        a = TAU * i / n
        for s in (-1, 1):
            p = [tyre(a + .13 * k / 4, s * (.006 + .092 * k / 4), .002) for k in range(5)]
            m.pipe("titanium", p, .01, 4, flat=(.0125, .0016))
    # Bump-stop frame and hub.
    for x in (-.05, .05):
        m.ring("steel", c + X * x, .255, .007, X, 28, 5)
    for i in range(16):
        a = TAU * i / 16
        m.pipe("steel", [around(c, .10, a, side * .03), around(c, .255, a + .1, -.05 if i % 2 else .05)], .005, 5)
    m.lathe("alloy", [(.0, .045), (.045, .045), (.055, .03), (.12, .012), (.21, .0), (.335, -.03), (.342, -.034),
                      (.342, -.042), (.21, -.012), (.0, -.012)], 40, c + X * side * .085, X * side)
    m.lathe("steel", [(0, .10), (.03, .10), (.04, .09), (.04, .02)], 20, c + X * side * .06, X * side)
    m.bolts("steel", c + X * side * .118, X * side, .075, 10, .006)


def lrv():
    m = Craft("lrv")
    # Three hinged chassis sections of 2219 aluminium tube.
    rail, y = .038, .50
    for x in (-.56, .56):
        m.pipe("alloy", [(x, y, -1.42), (x, y, 1.42)], .03, 8, flat=(.025, rail))
    for z in (-1.42, -1.0, -.52, -.05, .52, 1.0, 1.42):
        m.pipe("alloy", [(-.56, y, z), (.56, y, z)], .02, 8, flat=(.02, .03))
    for z in (-.52, .52):
        for x in (-.56, .56):
            m.box("steel", (x, y, z), (.034, .05, .05), .01)
    # Beaded floor panels.
    for x in (-.28, .28):
        for z0, z1 in ((-.50, -.07), (-.03, .50)):
            m.box("alloy", (x, .535, (z0 + z1) / 2), (.265, .004, (z1 - z0) / 2), .002)
            for k in range(8):
                m.box("alloy", (x - .225 + .064 * k, .541, (z0 + z1) / 2), (.009, .004, (z1 - z0) / 2 - .03), .003)
    for sx in (-1, 1):
        for sz in (-1, 1):
            c = V((sx * .915, .409, sz * 1.145))
            wire_wheel(m, c, sx)
            # Traction drive, steering arm, parallel wishbones and the damper.
            m.tube("dark", c - X * sx * .20, c - X * sx * .05, .10, n=28)
            m.ring("alloy", c - X * sx * .13, .102, .006, X, 28, 5)
            for z in (-.17, .17):
                for dy, r in ((-.09, .016), (.085, .014)):
                    m.pipe("alloy", [(sx * .56, y + dy * .55, c.z + z), c + V((-sx * .17, dy, z * .22))], r, 8)
            m.tube("steel", (sx * .53, y + .06, c.z + .05), c + V((-sx * .20, .05, .05)), .018, n=10)
            m.tube("dark", (sx * .50, y - .03, c.z), (sx * .57, y - .03, c.z), .05, n=18)
            m.pipe("dark", [(sx * .45, y, c.z - .1), (sx * .60, y + .10, c.z - .06), c + V((-sx * .15, .08, -.03))], .006, 5, bend=.05)
            # Fibreglass fender with rolled edges.
            a0, a1 = (-1.0, 1.15) if sz > 0 else (-1.15, 1.0)
            steps = 20
            for k in range(steps):
                a, b = a0 + (a1 - a0) * k / steps, a0 + (a1 - a0) * (k + 1) / steps
                r = .465
                m.sheet("orange", [around(c, r, a, -.135), around(c, r, a, .135), around(c, r, b, .135), around(c, r, b, -.135)], .003)
            for x in (-.135, .135):
                m.pipe("orange", [around(c, .461, a0 + (a1 - a0) * k / steps, x) for k in range(steps + 1)], .006, 5)
            for a in (a0 + .5, a1 - .5):
                m.pipe("alloy", [c - X * sx * .12, around(c, .458, a, -sx * .10)], .007, 6)
    # Folding seats: bent tube, nylon webbing, belts and footrests.
    for x in (-.34, .34):
        m.pipe("alloy", [(x - .23, .72, -.13), (x + .23, .72, -.13), (x + .23, .74, .30), (x - .23, .74, .30)], .0125, 8, True, .05)
        back = [(x - .23, .73, -.15), (x - .22, 1.18, -.28), (x + .22, 1.18, -.28), (x + .23, .73, -.15)]
        m.pipe("alloy", back, .0125, 8, bend=.06)
        for k in range(8):
            u = -.195 + .0557 * k
            m.pipe("webbing", [(x + u, .733, -.13), (x + u, .722, .08), (x + u, .748, .30)], .01, 4, bend=.08, flat=(.021, .0015))
        for k in range(7):
            z = -.09 + .058 * k
            m.pipe("webbing", [(x - .225, .738, z), (x, .727, z), (x + .225, .738, z)], .01, 4, bend=.1, flat=(.021, .0015))
            t = .12 + .13 * k
            m.pipe("webbing", [(x - .222, .73 + .45 * t, -.15 - .13 * t), (x + .222, .73 + .45 * t, -.15 - .13 * t)], .01, 4, flat=(.022, .0015))
        for dx in (-.21, .21):
            for z in (-.12, .28):
                m.pipe("alloy", [(x + dx, .725, z), (x + dx * .9, .54, z * .9)], .010, 7)
            m.pipe("alloy", [(x + dx, .74, .29), (x + dx, .60, .62), (x + dx, .55, .84)], .009, 7, bend=.05)
        m.box("alloy", (x, .575, .73), (.205, .004, .11), .003, turn(-.45, "X"))
        for k in range(4):
            m.box("steel", (x, .583 + .012 * k, .66 + .045 * k), (.19, .003, .006), .002)
        m.pipe("cream", [(x - .2, .75, .02), (x, .80, .08), (x + .2, .75, .02)], .01, 4, bend=.15, flat=(.019, .002))
    m.box("cream", (0, .80, .02), (.055, .012, .16), .008)
    # Control and display console, hand controller on the armrest.
    m.pipe("alloy", [(0, .54, .60), (0, .84, .66), (0, 1.02, .70)], .022, 10, bend=.08)
    with m.at(move(0, 1.06, .72) @ turn(-.42, "X")):
        m.box("darkgrey", (0, 0, 0), (.21, .15, .055), .014)
        m.box("dark", (0, 0, -.056), (.195, .135, .004), .003)
        for x, yy, r in ((-.12, .075, .032), (0, .075, .036), (.12, .075, .032), (-.06, -.005, .022), (.06, -.005, .022)):
            m.lathe("white", [(0, 0), (r, 0), (r, .004), (0, .004)], 20, (x, yy, -.0615), (0, 0, -1))
            m.ring("alloy", (x, yy, -.063), r + .003, .0035, (0, 0, 1), 20, 5)
            m.box("black", (x, yy + r * .3, -.0668), (.0015, r * .55, .0008), 0)
        for i in range(9):
            m.tube("alloy", (-.16 + .04 * i, -.055, -.058), (-.16 + .04 * i, -.05, -.078), .004, n=6)
            m.tube("alloy", (-.16 + .04 * i, -.10, -.058), (-.16 + .04 * i, -.095, -.078), .004, n=6)
        m.quilt("silverfoil", (.215, .155, .02), (0, 0, .062), cell=.03, puff=.004, crumple=.004)
    m.pipe("alloy", [(0, .56, .28), (0, .80, .28)], .018, 8)
    m.box("dark", (0, .83, .29), (.045, .03, .07), .012)
    m.pipe("dark", [(0, .85, .32), (0, .92, .33)], .010, 8)
    m.pipe("dark", [(-.06, .92, .33), (.06, .92, .33)], .013, 10)
    # Forward deck: two batteries and electronics under blankets with mirrors.
    m.quilt("silverfoil", (.44, .075, .21), (0, .62, 1.18), cell=.045, puff=.008, crumple=.009, seed=3)
    for x in (-.22, .22):
        m.box("alloy", (x, .706, 1.18), (.17, .006, .15), .003)
        for i in range(4):
            m.box("steel", (x - .126 + .084 * i, .714, 1.18), (.038, .002, .14), .001)
        m.box("cream", (x, .725, 1.02), (.17, .012, .025), .008)
    # LCRU on the nose with its radiator, blanket and low-gain antenna.
    m.quilt("gold", (.21, .125, .125), (.02, .80, 1.55), cell=.04, puff=.006, crumple=.008, seed=8)
    m.box("alloy", (.02, .934, 1.55), (.18, .004, .10), .002)
    for z in (1.45, 1.65):
        m.pipe("alloy", [(-.20, .56, z - .1), (.24, .56, z - .1)], .014, 7)
    for x in (-.17, .21):
        m.pipe("alloy", [(x, .52, 1.42), (x, .56, 1.66), (x, .67, 1.68)], .012, 7, bend=.05)
    m.pipe("alloy", [(.40, .55, 1.40), (.40, 1.62, 1.40)], .011, 8)
    m.lathe("white", [(0, 0), (.02, 0), (.045, .04), (.045, .16), (.02, .19), (0, .19)], 20, (.40, 1.60, 1.40))
    # Umbrella high-gain antenna: gold mesh on ribs, sighting scope.
    m.pipe("alloy", [(-.42, .52, 1.42), (-.42, 1.30, 1.42)], .018, 10)
    m.tube("dark", (-.42, 1.26, 1.42), (-.42, 1.40, 1.42), .035, n=18)
    axis = V((-.25, .80, -.45)).normalized()
    c = V((-.42, 1.43, 1.42))
    m.dish("gold", c, axis, .485, .15, ribs=12, feed=.33)
    m.tube("dark", c - axis * .02 + X * .10, c + axis * .16 + X * .10, .014, n=12)
    # Ground-controlled television assembly.
    m.pipe("alloy", [(0, .54, 1.62), (0, .54, 1.78), (0, 1.12, 1.78)], .016, 8, bend=.04)
    m.box("dark", (0, 1.15, 1.78), (.055, .045, .055), .012)
    m.quilt("silverfoil", (.06, .055, .15), (0, 1.26, 1.80), cell=.035, puff=.004, crumple=.005, seed=5)
    m.tube("dark", (0, 1.265, 1.95), (0, 1.265, 2.05), .036, .044, 24)
    m.lathe("glass", [(0, .004), (.02, .003), (.034, 0)], 20, (0, 1.265, 2.05), (0, 0, 1))
    m.box("alloy", (0, 1.335, 1.84), (.055, .003, .16), .002)
    # Aft pallet with tools, bags and the gravimeter.
    m.pipe("alloy", [(-.44, .56, -1.44), (-.44, 1.10, -1.44), (.44, 1.10, -1.44), (.44, .56, -1.44)], .014, 8, bend=.05)
    m.box("alloy", (0, .57, -1.28), (.44, .005, .18), .003)
    for z in (-1.44, -1.12):
        m.pipe("alloy", [(-.44, .82, z), (.44, .82, z)], .010, 7)
    for x in (-.44, .44):
        m.pipe("alloy", [(x, .82, -1.44), (x, .82, -1.12), (x, .56, -1.12)], .010, 7, bend=.03)
    for k, (x, h, end) in enumerate(((-.36, 1.36, "scoop"), (-.27, 1.42, "tongs"), (-.18, 1.30, "rake"), (.36, 1.38, "tube"))):
        z = -1.40
        m.pipe("alloy", [(x, .60, z), (x + .01, h, z - .03)], .0075, 7)
        if end == "scoop":
            m.box("alloy", (x + .01, h + .05, z - .03), (.03, .055, .016), .008)
        elif end == "tongs":
            for s in (-1, 1):
                m.pipe("steel", [(x + .01, h, z - .03), (x + .01 + s * .035, h + .06, z - .03), (x + .01 + s * .012, h + .12, z - .03)], .004, 5, bend=.03)
        elif end == "rake":
            m.pipe("steel", [(x - .10, h, z - .03), (x + .12, h, z - .03)], .006, 6)
            for i in range(10):
                m.pipe("steel", [(x - .10 + .0244 * i, h, z - .03), (x - .10 + .0244 * i, h + .07, z - .055)], .003, 4)
        else:
            m.tube("alloy", (x + .01, h - .02, z - .03), (x + .01, h + .22, z - .03), .02, n=14)
    m.quilt("cream", (.14, .13, .09), (.02, .71, -1.28), cell=.035, puff=.014, crumple=.012, seed=11)
    m.quilt("cream", (.09, .10, .08), (.27, .68, -1.27), cell=.035, puff=.012, crumple=.012, seed=14)
    m.box("white", (-.28, .67, -1.27), (.09, .09, .10), .014)
    m.box("orange", (-.02, .95, -1.40), (.08, .10, .03), .012)
    # Cable harness.
    m.pipe("dark", [(-.50, .55, -.9), (-.50, .55, .2), (-.45, .56, .9), (-.30, .60, 1.0)], .008, 6, bend=.1)
    m.pipe("white", [(.50, .55, -.8), (.50, .55, .4), (.42, .56, 1.0), (.2, .7, 1.42)], .007, 6, bend=.1)
    return m


def spoked_wheel(m, c, side, R, w, spokes, cleats, hub="dark", rims=3, cleat=.010, mesh=20):
    """Open rim of hoops, woven mesh and cleats, as on Lunokhod and Yutu."""
    c = vec(c)
    r = R - cleat
    for k in range(rims):
        x = w * (k / (rims - 1) - .5)
        m.pipe("titanium", [around(c, r, TAU * i / 36, x) for i in range(36)], .006, 4, True, flat=(.008, .003))
        for i in range(spokes):
            a = TAU * (i + .5 * (k % 2)) / spokes
            m.pipe("alloy", [around(c, R * .20, a, x * .55), around(c, r, a, x)], .0022 + .01 * R, 5)
    for way in (-1, 1):
        for i in range(mesh):
            a = TAU * i / mesh
            m.pipe("alloy", [around(c, r - .002, a + way * w / R * .5 * (k / 3 - .5) * 2, w * (k / 3 - .5)) for k in range(4)], .0015, 3)
    for i in range(cleats):
        a = TAU * i / cleats
        with m.at(move(c) @ turn(a, "X")):
            m.box("titanium", (0, r + cleat * .5, 0), (w * .5 + .004, cleat * .5, .0035), .0015, segments=1)
    m.tube(hub, c - X * w * .42, c + X * w * .42, R * .24, n=24)
    m.lathe("alloy", [(0, .02), (R * .14, .02), (R * .20, .008), (R * .27, 0)], 24, c + X * side * w * .42, X * side)
    m.bolts("steel", c + X * side * (w * .42 + .008), X * side, R * .20, 8, .004)


def lunokhod():
    m = Craft("lunokhod")
    # Pressurised magnesium tub, wide lid flange, thermal cloth below.
    tub = [(.0, .43), (.50, .44), (.66, .50), (.78, .62), (.90, .82), (1.0, 1.05), (1.05, 1.20), (1.075, 1.235)]
    m.lathe("magnesium", tub, 72, crease=50)
    m.lathe("alloy", [(1.075, 1.235), (1.10, 1.24), (1.10, 1.275), (1.06, 1.285), (.98, 1.285), (.0, 1.31)], 72, crease=40)
    m.ring("steel", (0, 1.18, 0), 1.046, .012, n=72)
    m.ring("steel", (0, .82, 0), .905, .008, n=72)
    for i in range(24):
        a = TAU * i / 24
        m.box("steel", polar(1.088, a, 1.225), (.012, .035, .018), .004, turn(a, "Y"))
        m.pipe("grey", [polar(r + .004, a, h) for r, h in tub[3:]], .005, 4)
    # The polished radiator on the top.
    for i in range(8):
        a = TAU * i / 8
        m.pipe("steel", [polar(.16, a, 1.312), polar(.97, a, 1.292)], .005, 4)
    m.ring("steel", (0, 1.305, 0), .55, .005, n=48, m=5)
    # Lid opened back over the rear, solar cells on the inner side.
    hinge = V((0, 1.27, -1.06))
    with m.at(move(hinge) @ turn(-1.92, "X")):
        # Closed, the lid would extend towards +Z from the hinge.
        m.lathe("magnesium", [(0, .10), (.55, .092), (.90, .06), (1.045, .012), (1.06, -.01), (1.045, -.02), (.0, -.02)], 64, (0, 0, 1.06), crease=35)
        m.ring("alloy", (0, -.008, 1.06), 1.055, .014, n=64)
        s = .1435
        for i in range(-7, 7):
            for j in range(-7, 7):
                x, z = (i + .5) * s, (j + .5) * s
                if math.hypot(abs(x) + s / 2, abs(z) + s / 2) < 1.03:
                    m.box("cells", (x, -.0235, 1.06 + z), (s * .485, .0025, s * .485), 0)
        for x in (-.35, .35):
            m.box("steel", (x, -.01, .03), (.05, .03, .05), .01)
    for x in (-.35, .35):
        m.tube("steel", (x - .06, 1.27, -1.07), (x + .06, 1.27, -1.07), .028, n=14)
    m.tube("steel", (.62, 1.22, -.88), (.60, 1.52, -1.26), .016, n=10)
    # Chassis beam, suspension arms, drive hubs, eight wheels.
    m.prism("magnesium", [(-.42, -1.18), (.42, -1.18), (.52, -.9), (.52, .9), (.42, 1.18), (-.42, 1.18), (-.52, .9), (-.52, -.9)], .36, .46, .02)
    for sx in (-1, 1):
        for z in (-1.11, -.37, .37, 1.11):
            c = V((sx * .8, .255, z))
            spoked_wheel(m, c, sx, .255, .20, 16, 28, rims=3, cleat=.013, mesh=22)
            m.lathe("magnesium", [(0, 0), (.075, 0), (.082, .02), (.082, .13), (.06, .17), (0, .17)], 24, c - X * sx * .09, X * -sx)
            m.pipe("magnesium", [c - X * sx * .20, (sx * .56, .33, z + .06), (sx * .48, .42, z + .15)], .030, 8, bend=.06, flat=(.024, .04))
            m.tube("steel", (sx * .44, .42, z + .15), (sx * .58, .42, z + .15), .04, n=16)
            # Mud guards of the outer wheels.
            m.pipe("dark", [c + V((-sx * .12, .03, 0)), (sx * .55, .46, z - .05), (sx * .45, .47, z - .12)], .009, 6, bend=.06)
        m.pipe("magnesium", [(sx * .50, .40, -1.2), (sx * .50, .40, 1.2)], .03, 8, flat=(.025, .04))
    # Two forward television cameras in hooded ports.
    for x in (-.25, .25):
        d = V((x * .10, -.12, 1)).normalized()
        o = V((x, 1.03, .90))
        m.tube("magnesium", o, o + d * .16, .105, .095, 32)
        m.tube("dark", o + d * .10, o + d * .205, .075, .080, 32)
        m.lathe("glass", [(0, .008), (.04, .006), (.066, 0)], 28, o + d * .206, d)
        m.ring("alloy", o + d * .205, .076, .007, d, 32, 6)
        m.box("alloy", o + d * .20 + V((0, .115, .02)), (.09, .004, .06), .003, turn(.12, "X"))
    # French retroreflector: 14 prisms in two rows, tilted up in front.
    with m.at(move(0, .86, 1.02) @ turn(.62, "X")):
        m.box("white", (0, 0, 0), (.235, .10, .045), .012)
        for i in range(7):
            for j in range(2):
                p = V((-.186 + .062 * i + (.0 if j else .0), -.036 + .072 * j, .046))
                m.lathe("glass", [(0, -.012), (.026, .0005)], 6, p, (0, 0, 1), 10)
                m.ring("alloy", p, .029, .0035, (0, 0, 1), 6, 4)
    m.pipe("steel", [(-.15, .80, .85), (-.15, .84, 1.0)], .012, 6)
    m.pipe("steel", [(.15, .80, .85), (.15, .84, 1.0)], .012, 6)
    # Panoramic cameras on both sides, sun sensor.
    for sx in (-1, 1):
        for z in (.42, -.42):
            p = V((sx * .93, 1.02, z))
            m.lathe("magnesium", [(0, 0), (.06, 0), (.065, .02), (.065, .12), (.05, .15), (0, .15)], 24, p, X * sx + UP_ * .12)
            m.tube("dark", p + X * sx * .13, p + X * sx * .19, .038, n=20)
            m.lathe("glass", [(0, .003), (.028, 0)], 16, p + X * sx * .191, X * sx)
    # RIFMA spectrometer and the soil penetrometer under the nose.
    m.box("darkgrey", (.0, .50, 1.10), (.12, .07, .10), .015)
    m.tube("alloy", (.22, .30, -1.05), (.22, .62, -1.05), .03, n=16)
    m.lathe("steel", [(0, 0), (.022, .06), (.022, .10)], 16, (.22, .20, -1.05))
    # Directional spiral antenna on its two-axis mount.
    m.pipe("magnesium", [(-.52, 1.27, .62), (-.52, 1.52, .62)], .026, 12)
    m.ball("grey", (-.52, 1.54, .62), .05, 20)
    d = V((-.35, .62, .55)).normalized()
    o = V((-.52, 1.57, .62))
    m.lathe("magnesium", [(.03, 0), (.045, .02), (.13, .16), (.135, .165), (.125, .165), (.035, .03), (0, .03)], 32, o, d)
    helix = []
    side, up = d.cross(V((0, 1, 0))).normalized(), None
    up = side.cross(d)
    for k in range(97):
        a, t = TAU * k / 16, k / 96
        r = .055 - .028 * t
        helix.append(o + d * (.06 + .50 * t) + side * r * math.cos(a) + up * r * math.sin(a))
    m.pipe("copper", helix, .0045, 5)
    m.tube("white", o, o + d * .58, .010, n=8)
    # Whip antennas.
    for x, z, h, lean in ((.60, .50, 1.05, .08), (.42, .74, .75, .10), (-.70, -.10, .9, -.12)):
        m.tube("white", (x, 1.28, z), (x, 1.34, z), .022, n=12)
        m.pipe("steel", [(x, 1.33, z), (x + lean, 1.30 + h, z)], .006, 6)
    # Polonium heat source behind, with its reflector.
    m.lathe("darkgrey", [(0, 0), (.10, 0), (.115, .015), (.115, .20), (.10, .215), (0, .215)], 32, (0, .92, -1.02), (0, 0, -1))
    for i in range(12):
        a = TAU * i / 12
        with m.at(move(0, .92, -1.13) @ turn(a, "Z")):
            m.box("dark", (0, .145, 0), (.004, .035, .09), .002, segments=1)
    m.lathe("alloy", [(.10, 0), (.20, .04), (.24, .10), (.236, .10), (.19, .045), (.10, .008)], 36, (0, .92, -1.00), (0, 0, -1))
    # The ninth wheel measured the distance.
    c = V((0, .13, -1.48))
    m.pipe("alloy", [around(c, .124, TAU * i / 28) for i in range(28)], .006, 6, True, flat=(.018, .005))
    for i in range(20):
        with m.at(move(c) @ turn(TAU * i / 20, "X")):
            m.box("titanium", (0, .127, 0), (.02, .004, .003), .001, segments=1)
    for i in range(6):
        m.pipe("alloy", [around(c, .02, TAU * i / 6), around(c, .122, TAU * i / 6)], .004, 5)
    m.tube("dark", c - X * .035, c + X * .035, .026, n=16)
    for x in (-.034, .034):
        m.pipe("magnesium", [c + X * x, (x * 2, .40, -1.15)], .010, 7)
    return m


UP_ = V((0, 1, 0))


def yutu():
    m = Craft("yutu")
    hull = [(-.46, -.72), (.46, -.72), (.50, -.60), (.50, .62), (.42, .76), (-.42, .76), (-.50, .62), (-.50, -.60)]
    m.blanket("gold", hull, .36, .84, cell=.05, puff=.010, crumple=.010, seed=2)
    m.prism("white", [(x * .99, z * .985) for x, z in hull], .845, .872, .008)
    for z in (-.4, 0, .4):
        m.box("alloy", (0, .876, z), (.47, .004, .012), .002)
    m.bolts("steel", (0, .873, 0), (0, 1, 0), .42, 16, .005)
    # Six mesh wheels, rocker and bogie.
    for sx in (-1, 1):
        for z in (-.55, 0, .55):
            spoked_wheel(m, (sx * .62, .15, z), sx, .15, .14, 12, 24, rims=2, cleat=.012, mesh=16)
            m.tube("darkgrey", (sx * .505, .15, z), (sx * .56, .15, z), .042, n=20)
        pivot = V((sx * .53, .46, .12))
        low = V((sx * .53, .33, -.27))
        m.pipe("alloy", [(sx * .53, .15, .55), (sx * .53, .36, .52), pivot, low], .02, 10, bend=.08, flat=(.016, .026))
        m.pipe("alloy", [(sx * .53, .15, 0), (sx * .53, .30, -.06), low], .018, 10, bend=.06, flat=(.014, .022))
        m.pipe("alloy", [(sx * .53, .15, -.55), (sx * .53, .30, -.48), low], .018, 10, bend=.06, flat=(.014, .022))
        for p in (pivot, low):
            m.tube("grey", p - X * sx * .04, p + X * sx * .03, .038, n=20)
    # Two wings of solar cells hinged on the deck edges.
    for sx in (-1, 1):
        with m.at(move(sx * .50, .885, 0) @ turn(sx * .38, "Z")):
            with m.at(move(sx * .47, 0, -.02)):
                m.solar(.44, .64, 6, 9, back="cream")
            for z in (-.45, .40):
                m.tube("steel", (0, 0, z - .05), (0, 0, z + .05), .018, n=12)
                m.box("alloy", (sx * .03, -.004, z), (.035, .008, .03), .004)
    # Camera mast: panoramic pair, navigation pair, high-gain dish on top.
    m.tube("grey", (0, .87, .58), (0, .95, .58), .055, n=24)
    m.pipe("white", [(0, .94, .58), (0, 1.40, .58)], .030, 16)
    m.pipe("dark", [(.035, .90, .57), (.035, 1.15, .565), (.03, 1.38, .56)], .006, 5, bend=.1)
    m.box("white", (0, 1.46, .59), (.23, .05, .055), .014)
    for x, r in ((-.165, .034), (.165, .034), (-.07, .020), (.07, .020)):
        m.tube("dark", (x, 1.462, .64), (x, 1.462, .70), r, r * 1.12, 24)
        m.lathe("glass", [(0, .004), (r * .8, 0)], 20, (x, 1.462, .701), (0, 0, 1))
    m.tube("alloy", (0, 1.50, .58), (0, 1.58, .58), .022, n=14)
    m.dish("white", (0, 1.60, .56), (0, .70, -.55), .16, .045, back="grey", feed=.11)
    # Robotic arm with the APXS sensor head, hazard cameras.
    m.tube("grey", (.28, .60, .77), (.28, .60, .83), .035, n=18)
    m.pipe("alloy", [(.28, .60, .82), (.28, .74, .98), (.28, .44, 1.10)], .016, 10, bend=.02)
    m.ball("grey", (.28, .735, .975), .026, 16)
    m.lathe("darkgrey", [(0, 0), (.035, 0), (.04, .01), (.04, .07), (.02, .09), (0, .09)], 20, (.28, .36, 1.10))
    for x in (-.22, -.12):
        m.box("darkgrey", (x, .52, .785), (.03, .025, .02), .006)
        m.tube("dark", (x, .52, .80), (x, .52, .82), .014, n=16)
    # Radar antennas behind, whip antennas, the flag.
    for x in (-.25, .25):
        m.pipe("steel", [(x, .55, -.73), (x, .42, -1.18)], .008, 7)
    m.pipe("steel", [(.36, .87, -.60), (.36, 1.32, -.66)], .005, 6)
    m.box("red", (-.27, .70, .785), (.075, .05, .002), .001)
    m.box("yellow", (-.325, .728, .7875), (.011, .011, .0008), 0)
    return m


def pragyan():
    m = Craft("pragyan")
    m.quilt("gold", (.205, .115, .335), (0, .345, 0), cell=.032, puff=.006, crumple=.006, seed=4)
    m.box("alloy", (0, .468, 0), (.205, .005, .335), .003)
    for z in (-.2, 0, .2):
        m.box("steel", (0, .474, z), (.19, .002, .006), .001)
    for sx in (-1, 1):
        for z in (-.29, 0, .29):
            c = V((sx * .29, .085, z))
            r, w = .078, .080
            m.lathe("alloy", [(r - .004, -w / 2), (r, -w / 2), (r, w / 2), (r - .004, w / 2)], 36, c, X)
            for x in (-w / 2, w / 2):
                m.ring("steel", c + X * x, r - .003, .0028, X, 32, 5)
            m.lathe("alloy", [(0, .012), (.02, .012), (.026, .004), (r - .003, -.006)], 36, c + X * sx * .024, X * sx)
            for i in range(8):
                a = TAU * i / 8
                m.tube("dark", around(c, .05, a, sx * .019), around(c, .05, a, sx * .0215), .010, n=12, bevel=.05)
            for i in range(20):
                with m.at(move(c) @ turn(TAU * i / 20, "X")):
                    m.box("steel", (0, .0815, 0), (.040, .0035, .0016), .0008, segments=1)
            m.tube("dark", c - X * sx * .075, c - X * sx * .02, .022, n=18)
        pivot, low = V((sx * .228, .33, .07)), V((sx * .228, .215, -.145))
        m.pipe("alloy", [(sx * .228, .085, .29), (sx * .228, .25, .26), pivot, low], .012, 8, bend=.05, flat=(.007, .013))
        m.pipe("alloy", [(sx * .228, .085, 0), (sx * .228, .19, -.05), low], .012, 8, bend=.04, flat=(.007, .012))
        m.pipe("alloy", [(sx * .228, .085, -.29), (sx * .228, .19, -.24), low], .012, 8, bend=.04, flat=(.007, .012))
        for p in (pivot, low):
            m.tube("grey", p - X * sx * .02, p + X * sx * .014, .019, n=18)
    # One panel stands on the long side during the drive.
    with m.at(move(-.215, .478, 0) @ turn(1.35, "Z")):
        with m.at(move(.21, 0, 0)):
            m.solar(.205, .35, 4, 8, back="cream", gap=.004, thick=.008)
        for z in (-.22, .22):
            m.tube("steel", (0, 0, z - .025), (0, 0, z + .025), .010, n=12)
    m.pipe("steel", [(-.16, .47, .30), (-.185, .66, .30)], .005, 6)
    # Navigation cameras, spectrometers, antennas, wheel cables.
    for x in (-.11, .11):
        m.box("darkgrey", (x, .505, .315), (.028, .028, .03), .007)
        m.tube("dark", (x, .507, .343), (x, .507, .362), .015, n=18)
        m.lathe("glass", [(0, .003), (.012, 0)], 16, (x, .507, .3625), (0, 0, 1))
    m.box("darkgrey", (0, .30, .36), (.05, .035, .025), .007)
    m.tube("dark", (0, .255, .36), (0, .275, .36), .02, n=16)
    m.box("grey", (.06, .29, -.36), (.045, .04, .025), .007)
    m.pipe("alloy", [(-.09, .30, -.35), (-.09, .20, -.40), (-.09, .15, -.40)], .008, 7, bend=.02)
    m.tube("dark", (-.09, .11, -.40), (-.09, .155, -.40), .022, n=16)
    for x, h in ((.15, .30), (.05, .22)):
        m.tube("white", (x, .47, -.29), (x, .49, -.29), .010, n=10)
        m.pipe("steel", [(x, .488, -.29), (x, .47 + h, -.29)], .0032, 6)
    m.box("orange", (.12, .4775, .12), (.05, .001, .012), 0)
    m.box("white", (.12, .4775, .095), (.05, .001, .012), 0)
    m.box("green", (.12, .4775, .07), (.05, .001, .012), 0)
    return m


CRAFT = dict(lrv=lrv, lunokhod=lunokhod, yutu=yutu, pragyan=pragyan)
