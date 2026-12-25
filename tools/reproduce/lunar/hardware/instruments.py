"""Apollo surface experiments."""
# GPU-TWIN: exempt — offline asset authoring only.
import math

from kit import TAU, Craft, V, aim, move, polar, turn, vec

Y = V((0, 1, 0))


def ribbon(m, points, width=.016, material="alloy"):
    """Flat cable lying on the soil."""
    m.pipe(material, points, width, 4, bend=.12, flat=(width, .0015))


def alsep():
    """Central station with raised sunshield, helical antenna and the SNAP-27 generator."""
    m = Craft("alsep")
    m.box("white", (0, .012, 0), (.35, .012, .22), .005)
    m.quilt("silverfoil", (.335, .105, .205), (0, .13, 0), cell=.045, puff=.008, crumple=.010, seed=2)
    for x in (-.345, .345):
        for z in (-.215, .215):
            m.pipe("alloy", [(x, .01, z), (x, .60, z)], .008, 8)
    # Sunshield on extenders, reflector curtains on three sides.
    m.box("white", (0, .615, 0), (.40, .014, .27), .006)
    for x in (-.2, 0, .2):
        m.box("alloy", (x, .632, 0), (.006, .004, .26), .002)
    for z in (-.262, .262):
        m.box("alloy", (0, .634, z), (.39, .005, .008), .002)
    for i in range(18):
        a, b = -.33 + .0388 * i, -.33 + .0388 * (i + 1)
        d = .008 if i % 2 else -.008
        m.sheet("silverfoil", [(a, .27, d - .212), (b, .27, -d - .212), (b, .60, -d - .212), (a, .60, d - .212)], .0015)
    for x in (-.345, .345):
        for i in range(10):
            a, b = -.20 + .04 * i, -.20 + .04 * (i + 1)
            d = .007 if i % 2 else -.007
            m.sheet("silverfoil", [(x + d, .27, a), (x - d, .27, b), (x - d, .60, b), (x + d, .60, a)], .0015)
    m.box("alloy", (0, .255, 0), (.31, .006, .19), .003)
    for i in range(6):
        m.box("steel", (-.26 + .104 * i, .264, 0), (.045, .002, .17), .001)
    # Connectors with their cables on the front face.
    for i in range(5):
        x = -.24 + .12 * i
        m.tube("dark", (x, .07, .21), (x, .07, .245), .018, n=18)
        m.ring("alloy", (x, .07, .245), .018, .003, (0, 0, 1), 18, 5)
        ribbon(m, [(x, .06, .25), (x, .006, .32), (x * 1.5, .006, .55 + .05 * i), (x * 3.2, .006, .85)], .012, "cream" if i % 2 else "alloy")
    # Antenna aiming mechanism and the axial helix.
    m.pipe("alloy", [(.20, .62, .10), (.20, .92, .10)], .014, 12)
    m.box("grey", (.20, .95, .10), (.035, .045, .035), .010)
    d = V((.25, .9, .28)).normalized()
    o = V((.20, 1.0, .10))
    side = d.cross(Y).normalized()
    up = side.cross(d)
    m.lathe("alloy", [(0, 0), (.055, 0), (.055, .006), (0, .006)], 28, o, d)
    m.tube("white", o, o + d * .58, .008, n=8)
    m.pipe("copper", [o + d * (.02 + .54 * k / 120) + (side * math.cos(TAU * k / 14) + up * math.sin(TAU * k / 14)) * .024 for k in range(121)], .003, 5)
    # Radioisotope generator on its pallet with eight fins.
    g = V((2.2, 0, .4))
    m.box("alloy", g + Y * .025, (.24, .012, .24), .008)
    for x, z in ((-.15, -.15), (.15, -.15), (0, .20)):
        m.lathe("grey", [(0, 0), (.035, 0), (.035, .012), (0, .014)], 18, g + V((x, 0, z)))
    m.lathe("dark", [(0, .04), (.085, .04), (.10, .06), (.10, .43), (.085, .46), (0, .46)], 40, g)
    for i in range(8):
        a = TAU * i / 8
        m.box("dark", g + polar(.155, a, .25), (.0025, .19, .057), .002, turn(a, "Y"), 1)
        m.box("dark", g + polar(.212, a, .25), (.012, .19, .002), .001, turn(a, "Y"), 1)
    m.lathe("steel", [(0, .46), (.05, .46), (.05, .475), (.02, .49), (0, .49)], 28, g)
    m.bolts("steel", g + Y * .458, Y, .07, 8, .005)
    ribbon(m, [(.36, .06, 0), (.46, .006, .02), (1.0, .006, .22), (1.6, .006, .12), (2.05, .006, .28), (2.12, .04, .32)], .018)
    return m


def pse():
    """Passive seismometer under its aluminised skirt."""
    m = Craft("pse")
    bm_rows = 9
    n = 72
    profile = []
    for k in range(bm_rows + 1):
        r = .215 + (.755 - .215) * k / bm_rows
        profile.append((r, .028 * (1 - k / bm_rows) ** 2 + .003))
    # Creased skirt: every sector is a slightly raised facet.
    for i in range(n):
        a, b = TAU * i / n, TAU * (i + 1) / n
        for (r0, y0), (r1, y1) in zip(profile, profile[1:]):
            h = lambda r, q, y: y + .006 * math.sin(9 * r * 7 + 5 * q) * math.sin(q * 11) * min(1, (r - .2) * 9) * (.75 - r > -.001) + (.004 if round(q * n / TAU) % 2 else 0)
            p = [polar(r0, a, h(r0, a, y0)), polar(r0, b, h(r0, b, y0)), polar(r1, b, h(r1, b, y1)), polar(r1, a, h(r1, a, y1))]
            m.sheet("silverfoil", p, .0012)
    for i in range(4):
        m.lathe("alloy", [(0, 0), (.03, 0), (.03, .012), (0, .014)], 14, polar(.75, TAU * i / 4))
    m.lathe("silverfoil", [(.0, .0), (.232, .0), (.236, .02), (.236, .05), (.222, .07), (.218, .30), (.205, .335), (.0, .345)], 56, crease=30)
    for y in (.06, .19, .315):
        m.ring("alloy", (0, y, 0), .222, .005, n=56, m=6)
    m.lathe("white", [(0, .345), (.17, .345), (.175, .355), (.165, .372), (0, .376)], 48)
    m.lathe("dark", [(0, .376), (.05, .376), (.05, .400), (.04, .405), (0, .405)], 28)
    m.pipe("steel", [(.09, .375, 0), (.09, .43, 0)], .005, 8)
    m.bolts("steel", (0, .371, 0), Y, .145, 12, .005)
    ribbon(m, [(.20, .09, .03), (.34, .035, .05), (.80, .007, .12), (1.2, .006, .02), (1.6, .006, .30)], .016)
    return m


def lrrr():
    """Apollo 11 and 14 retroreflector: 100 recessed corner cubes on a tilted panel."""
    m = Craft("lrrr")
    feet = [V((-.21, 0, -.121)), V((.21, 0, -.121)), V((0, 0, .242))]
    for f in feet:
        m.lathe("alloy", [(0, 0), (.030, 0), (.030, .008), (.012, .016), (0, .016)], 20, f)
        m.pipe("alloy", [f + Y * .012, (f.x * .75, .20, f.z * .75)], .010, 10)
        m.pipe("alloy", [(f.x * .75, .20, f.z * .75), (0, .26, 0)], .009, 8)
    m.lathe("grey", [(0, .20), (.05, .20), (.05, .27), (.035, .29), (0, .29)], 28)
    for x in (-.17, .17):
        m.pipe("alloy", [(x * .4, .26, 0), (x, .30, -.03), (x, .385, .02)], .010, 8, bend=.03)
        m.tube("steel", (x - .015, .385, .02), (x + .015, .385, .02), .022, n=20)
    with m.at(move(0, .40, 0) @ turn(.35, "X")):
        m.box("alloy", (0, -.012, 0), (.230, .024, .230), .006)
        for k in range(11):
            u = -.2275 + .0455 * k
            m.box("alloy", (u, .018, 0), (.0035, .008, .2275), .0015, segments=1)
            m.box("alloy", (0, .018, u), (.2275, .008, .0035), .0015, segments=1)
        for i in range(10):
            for j in range(10):
                c = V((-.20475 + .0455 * i, .012, -.20475 + .0455 * j))
                m.lathe("alloy", [(.0225, .012), (.0195, .011), (.0190, .001)], 14, c, crease=50)
                m.lathe("glass", [(0, -.009), (.019, .0012)], 3, c, crease=5, start=.5 * ((i + j) % 2))
        for s in (-1, 1):
            m.box("grey", (s * .236, .002, 0), (.006, .022, .20), .003)
        m.box("steel", (.0, .030, .236), (.03, .012, .008), .003)
        m.pipe("steel", [(-.2, .02, .236), (-.2, .09, .236)], .004, 6)
    return m


def sep():
    """Surface Electrical Properties transmitter of Apollo 17 and its crossed dipoles."""
    m = Craft("sep")
    for x in (-.25, .25):
        for z in (-.20, .20):
            m.lathe("alloy", [(0, 0), (.03, 0), (.03, .01), (0, .014)], 16, (x, 0, z))
            m.pipe("alloy", [(x, .01, z), (x * .8, .16, z * .8)], .010, 8)
    m.quilt("white", (.17, .11, .14), (0, .26, 0), cell=.05, puff=.006, crumple=.006, seed=3)
    m.box("alloy", (0, .385, 0), (.18, .010, .15), .005)
    m.box("darkgrey", (0, .27, .155), (.10, .06, .012), .006)
    for i in range(3):
        m.tube("alloy", (-.06 + .06 * i, .28, .165), (-.06 + .06 * i, .28, .18), .010, n=14)
    # Folding solar panel above.
    m.pipe("alloy", [(0, .39, -.10), (0, .52, -.14)], .012, 8)
    for x in (-.17, .17):
        with m.at(move(x, .53, -.04) @ turn(.35, "X") @ turn(-.10 if x > 0 else .10, "Z")):
            m.solar(.16, .22, 4, 6, back="white", gap=.004, thick=.006)
    # Antenna wires with reels, laid out along both axes.
    for i in range(4):
        a = TAU * i / 4
        m.pipe("orange", [polar(.18, a, .20), polar(.36, a, .008)] + [polar(.36 + 34.6 * k / 24, a + .004 * math.sin(2.1 * k + i), .006) for k in range(1, 25)], .0035, 5)
        end = polar(35, a, .03)
        m.lathe("cream", [(0, -.03), (.07, -.03), (.07, -.022), (.03, -.02), (.03, .02), (.07, .022), (.07, .03), (0, .03)], 24, end)
    return m


CRAFT = dict(alsep=alsep, pse=pse, lrrr=lrrr, sep=sep)
