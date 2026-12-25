"""Spacecraft that reached Venus. Overall sizes follow published figures, small parts are illustrative."""
# GPU-TWIN: exempt — offline asset authoring only.
import math

from kit import TAU, Craft, V, aim, move, polar, turn, vec

Y = V((0, 1, 0))


def helix(m, material, c, radius, height, turns, r=.008, top=None, axis=Y, steps=18):
    """An antenna wound round a cylinder or a cone."""
    top = radius if top is None else top
    n = int(turns * steps)
    rot = move(c) @ aim(axis)
    m.pipe(material, [rot @ polar(radius + (top - radius) * i / n, TAU * turns * i / n, height * i / n) for i in range(n + 1)], r, 7)


def wing(m, centre, hx, hz, cols, rows, rot, **options):
    """A panel of solar cells with a ribbed back."""
    with m.at(move(centre) @ rot):
        m.solar(hx, hz, cols, rows, **options)
        for k in range(1, 4):
            m.box("alloy", (0, -.030, -hz + 2 * hz * k / 4), (hx, .008, .010), .003, segments=1)
        for x in (-hx * .5, hx * .5):
            m.box("alloy", (x, -.034, 0), (.012, .010, hz), .003, segments=1)


def spider(m, material, c, a, b, radius, r=.010, n=3, phase=0.):
    """A tripod from a ring to a point."""
    for i in range(n):
        m.pipe(material, [vec(c) + polar(radius, phase + TAU * i / n, a), vec(c) + Y * b], r, 7)


# --- the first capsules ----------------------------------------------------
def shell(m, r, squash=1., dark="dark"):
    """An entry capsule: charred ablator below, a lid above, a seam with clamps."""
    low = [(r * math.sin(a), r - r * math.cos(a)) for a in [math.pi / 2 * 1.12 * k / 16 for k in range(17)]]
    m.lathe(dark, low, 64, crease=60)
    y0 = low[-1][1]
    high = [(r * .985 * math.cos(a), y0 + r * squash * math.sin(a)) for a in [math.pi / 2 * k / 14 for k in range(13)]]
    m.lathe("cream", high, 64, crease=60)
    m.ring("steel", (0, y0, 0), r * .995, .016, n=64)
    m.ring("alloy", (0, y0 + .045, 0), r * .985, .008, n=64)
    for i in range(16):
        a = TAU * i / 16
        m.box("steel", polar(r * 1.0, a, y0 + .012), (.018, .040, .012), .004, turn(a, "Y"))
    return y0, high[-1]


def venera_4():
    m = Craft("venera_4")
    r = .515
    y0, (rt, yt) = shell(m, r)
    m.lathe("steel", [(rt + .015, yt - .02), (rt + .02, yt + .025), (rt - .01, yt + .04), (0, yt + .045)], 40)
    m.bolts("alloy", (0, yt + .035, 0), Y, rt - .02, 12, .008)
    # The parachute hatch and the antenna of the radio altimeter.
    m.lathe("alloy", [(0, .06), (.085, .055), (.10, .03), (.10, 0)], 32, (0, yt + .035, 0))
    for i in range(2):
        a = TAU * i / 2 + .6
        m.pipe("steel", [polar(.16, a, yt + .02), polar(.20, a, yt + .13), polar(.34, a, yt + .13)], .009, 8, bend=.04)
    for k in range(5):
        a = TAU * k / 5
        m.pipe("darkgrey", [polar(r * 1.004 * math.sin(t), a + .08 * math.sin(9 * t + k), r - r * 1.004 * math.cos(t)) for t in [.5 + .13 * j for j in range(9)]], .004, 5)
    return m


def venera_7():
    """The egg of Venera 7 and 8, with the lid shot off and the antenna out."""
    m = Craft("venera_7")
    r = .47
    body = [(0, 0)] + [(r * math.sin(a), .46 - .46 * math.cos(a)) for a in [math.pi / 2 * k / 14 for k in range(1, 15)]]
    body += [(r * .995, .56), (r * .95, .70), (r * .87, .80), (r * .80, .84)]
    m.lathe("darkgrey", body, 64, crease=50)
    m.ring("steel", (0, .50, 0), r * 1.0, .014, n=64)
    m.lathe("alloy", [(r * .82, .82), (r * .82, .87), (r * .74, .885), (r * .72, .86)], 56)
    m.lathe("silverfoil", [(r * .74, .865), (r * .5, .84), (.10, .835), (0, .835)], 48, crease=60)
    for i in range(12):
        m.box("steel", polar(r * .80, TAU * i / 12, .855), (.016, .022, .012), .004, turn(TAU * i / 12, "Y"))
    # Aerials: the main spiral on its hub and the second one that Venera 8 threw out on a cable.
    m.lathe("white", [(.13, .835), (.13, .95), (.11, .965), (0, .97)], 36)
    for i in range(6):
        a = TAU * i / 6
        m.pipe("copper", [polar(.02 + .10 * k / 8, a + k * .32, .975) for k in range(9)], .005, 6)
    m.pipe("webbing", [(.18, .86, .12), (.40, .84, .30), (.52, .45, .42), (.60, .03, .52), (.75, .015, .66), (.86, .03, .70)], .007, 7, bend=.10)
    with m.at(move(.92, .0, .74)):
        m.lathe("white", [(0, 0), (.13, 0), (.14, .012), (.14, .05), (.12, .06), (0, .062)], 36)
        m.pipe("copper", [polar(.012 * k ** .9, k * .5, .067) for k in range(14)], .004, 6)
    for i in range(3):
        a = TAU * i / 3 + .4
        m.lathe("alloy", [(0, .05), (.028, .045), (.03, 0)], 18, polar(.24, a, .84))
    return m


# --- the big landers -------------------------------------------------------
def lander(name, teeth=False, drill=False, camera=True, caps=True, vega=False):
    """Venera 9 to 14 and the Vegas: ring, titanium ball, drag plate, mast."""
    m = Craft(name)
    R, c = .93, V((0, .93, 0))                             # crush ring, centre of the ball
    m.lathe("grey", [(R + .115 * math.cos(a), .115 + .115 * math.sin(a)) for a in [TAU * k / 20 for k in range(21)]], 96, crease=60)
    for y, r in ((.205, R + .06), (.205, R - .06)):
        m.ring("steel", (0, y, 0), r, .007, n=80, m=6)
    for i in range(36):                                    # holes that let the dense gas in
        a = TAU * (i + .5) / 36
        m.lathe("dark", [(0, .003), (.020, .002), (.021, -.004)], 14, polar(R + .112, a, .125), polar(1, a))
    if teeth:
        for i in range(48):
            a, b = TAU * i / 48, TAU * (i + .5) / 48
            m.sheet("alloy", [polar(R + .10, a - .045, .16), polar(R + .10, a + .045, .16), polar(R + .20, a, .20)], .005)
    # Struts in threes from the ring to the ball, with dampers.
    for i in range(6):
        a = TAU * i / 6 + TAU / 12
        top = c + polar(.43, a, -.16)
        for s in (-1, 0, 1):
            foot = polar(R - .02 * abs(s), a + s * .32, .20)
            m.pipe("alloy", [foot, top], .015, 9)
            m.tube("steel", foot + (top - foot) * .12, foot + (top - foot) * .44, .023, n=14)
            m.ball("steel", foot, .026, 12)
        m.box("steel", top, (.045, .05, .025), .008, turn(a, "Y"))
    # The insulated pressure ball and its equator flange.
    m.lathe("cream", [(.475 * math.sin(a), -.475 * math.cos(a)) for a in [math.pi * k / 26 for k in range(27)]], 64, c, crease=60)
    m.ring("titanium", c, .482, .020, n=72)
    m.ring("titanium", c + Y * .03, .478, .010, n=72)
    m.bolts("steel", c + Y * .036, Y, .470, 36, .008)
    for k in range(6):
        a = TAU * k / 6
        m.pipe("webbing", [c + V((.479 * math.sin(t) * math.sin(a), -.479 * math.cos(t), .479 * math.sin(t) * math.cos(a))) for t in [.35 + .13 * j for j in range(20)]], .005, 5)
    # Neck, drag plate with a rolled rim, parachute drum.
    m.lathe("alloy", [(.30, 1.30), (.27, 1.36), (.27, 1.50)], 48)
    plate = 1.05
    m.lathe("alloy", [(.24, 1.500), (.60, 1.485), (plate - .06, 1.44), (plate, 1.42), (plate + .012, 1.435), (plate, 1.452),
                      (plate - .06, 1.466), (.60, 1.512), (.24, 1.528)], 96, crease=40)
    m.ring("steel", (0, 1.436, 0), plate, .014, n=96)
    for i in range(12):
        a = TAU * i / 12
        m.pipe("steel", [polar(.27, a, 1.40), polar(.62, a, 1.475), polar(plate - .08, a, 1.435)], .009, 6)
    m.lathe("cream", [(.30, 1.52), (.30, 1.76), (.27, 1.79), (.20, 1.80)], 56)
    for y in (1.56, 1.66, 1.745):
        m.ring("steel", (0, y, 0), .303, .007, n=56, m=6)
    for i in range(8):
        m.box("grey", polar(.305, TAU * i / 8, 1.61), (.030, .050, .012), .005, turn(TAU * i / 8, "Y"))
    # The spiral aerial on its cone.
    m.lathe("white", [(.19, 1.795), (.16, 1.83), (.135, 2.08), (.12, 2.10), (0, 2.105)], 48)
    helix(m, "copper", (0, 1.83, 0), .166, .25, 4.5, .007, top=.142)
    if vega:
        m.lathe("cream", [(.22, .0), (.24, .02), (.24, .20), (.20, .23), (0, .235)], 40, (.55, 1.52, 0))
        m.lathe("steel", [(0, 0), (.12, 0), (.12, .30), (.09, .33), (0, .33)], 28, (-.55, 1.52, .15))
        m.lathe("steel", [(0, 0), (.12, 0), (.12, .30), (.09, .33), (0, .33)], 28, (-.55, 1.52, -.17))
    # Instruments under the plate: boxes, gas inlets, a light sensor.
    for i, (a, w, h, d, stuff) in enumerate(((.9, .10, .13, .09, "white"), (1.9, .08, .10, .08, "grey"), (2.7, .11, .08, .10, "alloy"),
                                             (4.0, .09, .14, .08, "white"), (5.0, .08, .09, .10, "alloy"), (5.7, .10, .11, .07, "grey"))):
        p = polar(.63, a, 1.36 - h)
        m.box(stuff, p, (w, h, d), .012, turn(a, "Y"))
        m.pipe("steel", [p + Y * h, polar(.63, a, 1.47)], .012, 7)
        m.pipe("webbing", [p - Y * h * .6, polar(.56, a + .1, 1.02), polar(.47, a + .12, 1.0)], .009, 6, bend=.05)
        m.bolts("steel", p + polar(d, a) + V((0, 0, 0)), polar(1, a), .05, 6, .006)
    for x in (-.07, .07):
        m.tube("steel", (x, 1.36, .30), (x, 1.36, .52), .018, n=14)
    # Two panoramic cameras behind windows, on opposite sides, looking down.
    if camera:
        for s in (1, -1):
            a = TAU / 4 * s
            p = c + polar(.44, a, .10)
            d = polar(1, a, -.42).normalized()
            m.tube("white", p, p + d * .20, .10, n=36)
            m.ring("steel", p + d * .20, .10, .010, d, 36)
            m.tube("titanium", p + d * .19, p + d * .275, .068, n=32)
            m.lathe("glass", [(0, .004), (.040, .003), (.05, 0)], 28, p + d * .276, d)
            m.box("white", p + Y * .12, (.07, .035, .10), .008, turn(a, "Y"))
            if caps:                                       # the half-round lens cap lies where it fell
                q = polar(1.32, a + .06 * s, 0)
                m.lathe("alloy", [(.10, 0), (.10, .035), (.085, .075), (.05, .10), (0, .108)], 32, q, V((.12 * s, 1, .08)), arc=TAU)
                m.ring("steel", q + Y * .008, .10, .008, n=32)
    # Lamps on the ring.
    for i in range(4):
        a = TAU * i / 4 + .5 + (.55 if i % 2 else 0)
        p = polar(R - .04, a, .40)
        m.pipe("steel", [polar(R - .03, a, .21), p], .011, 7)
        m.lathe("alloy", [(0, 0), (.035, .01), (.05, .06), (.052, .062), (.034, .02), (0, .012)], 24, p, polar(1, a, -.7))
    # The densitometer or, on the last ones, a folding lattice probe for the strength of the soil.
    if drill:
        a = .18
        for s in (-1, 1):
            m.pipe("alloy", [polar(R - .02, a + s * .05, .24), polar(R + .28, a + s * .035, .24), polar(R + .52, a + s * .01, .03)], .008, 7)
        for k in range(6):
            t = k / 5
            y = .24 if t < .5 else .24 - (t - .5) * .42
            m.pipe("steel", [polar(R + .5 * t, a - .05 + .04 * t, y), polar(R + .5 * min(1, t + .1), a + .05 - .04 * t, y)], .005, 5)
        m.box("steel", polar(R + .52, a, .025), (.05, .018, .07), .005, turn(a, "Y"))
        for x in (0, 1):                                   # striped scale for the cameras
            for k in range(8):
                m.box("white" if k % 2 else "black", polar(R - .10 + .035 * k, 1.42 + 3.05 * x, .245), (.02, .006, .017), .001, turn(1.42 + 3.05 * x, "Y"), 1)
        m.tube("grey", polar(.60, 3.6, .95), polar(.60, 3.6, .14), .075, n=28)
        m.ring("steel", polar(.60, 3.6, .80), .078, .010, n=28)
        m.tube("steel", polar(.60, 3.6, .16), polar(.60, 3.6, -.01), .026, n=18)
        m.pipe("steel", [polar(.60, 3.6, .7), polar(.72, 3.75, .60), polar(.50, 3.8, .80)], .012, 7, bend=.05)
    else:
        a = .1
        p = polar(R + .34, a, .035)
        m.pipe("alloy", [polar(R - .02, a, .26), polar(R + .16, a, .36), p], .013, 8, bend=.06)
        m.box("steel", p, (.17, .030, .045), .012, turn(a, "Y"))
    # Anemometers on the plate.
    for s in (-1, 1):
        p = polar(.80, .5 + s * 1.2, 1.48)
        m.tube("steel", p, p + Y * .16, .009, n=10)
        for k in range(4):
            q = p + Y * .16 + polar(.055, TAU * k / 4)
            m.pipe("alloy", [p + Y * .16, q], .004, 5)
            m.ball("alloy", q, .019, 12)
    return m


def vega_balloon():
    """Helium balloon and gondola. The origin is the bottom of the gondola."""
    m = Craft("vega_balloon")
    r, top = 1.72, 1.2 + 13 + 1.72
    prof = []
    for k in range(33):
        a = math.pi * k / 32
        prof.append((r * math.sin(a), top - r * math.cos(a) * (1.0 if a > math.pi / 2 else 1.10)))
    m.lathe("white", prof, 72, crease=80)
    for i in range(14):                                    # welded gores
        a = TAU * i / 14
        m.pipe("cream", [polar(1.001 * pr + .002, a, y) for pr, y in prof[1:-1]], .006, 5)
    m.lathe("grey", [(0, -.05), (.13, -.05), (.15, 0), (.12, .06)], 32, (0, top + r - .02, 0))
    y0 = 1.2 + 13 - .18
    m.lathe("grey", [(.03, -.02), (.10, 0), (.15, .09), (.13, .12)], 32, (0, y0, 0))
    m.tube("webbing", (0, 1.16, 0), (0, y0, 0), .008, n=8, caps=False)
    # Gondola: cone aerial, electronics, batteries with the nephelometer.
    m.lathe("white", [(0, .37), (.025, .365), (.07, .02), (.07, 0)], 32, (0, .80, 0))
    helix(m, "copper", (0, .82, 0), .072, .34, 6, .004, top=.028)
    m.box("white", (0, .545, 0), (.0725, .204, .065), .008)
    m.box("white", (0, .085, 0), (.0725, .045, .075), .008)
    for x in (-.05, .05):
        for z in (-.045, .045):
            m.pipe("webbing", [(x, .13, z), (x, .342, z)], .004, 6)
            m.pipe("webbing", [(x, .748, z), (x * .5, .80, z * .5)], .004, 6)
    m.box("steel", (.10, .15, 0), (.028, .032, .010), .003)
    m.pipe("alloy", [(-.07, .66, 0), (-.30, .66, 0)], .006, 7)
    m.pipe("alloy", [(-.07, .56, 0), (-.34, .56, 0)], .005, 7)
    m.ring("alloy", (-.36, .56, 0), .035, .003, (0, 0, 1), 20, 5)
    for k in range(3):
        m.sheet("white", [(-.30, .66, 0), (-.30 + .05 * math.cos(k * 2.1), .66 + .05 * math.sin(k * 2.1), .015), (-.30 + .05 * math.cos(k * 2.1 + .5), .66 + .05 * math.sin(k * 2.1 + .5), -.01)], .002)
    m.bolts("steel", (0, .545, .066), (0, 0, 1), .05, 8, .004)
    return m


# --- Pioneer Venus ----------------------------------------------------------
def pioneer_probe(name, radius, ball, bare):
    m = Craft(name)
    nose = .30 * radius
    half = math.radians(45)
    h = (radius - nose * math.cos(half)) / math.tan(half)
    y0 = nose - nose * math.sin(half)
    if bare:                                               # the large probe dropped its shield: only the ball came down
        c = V((0, ball * 1.18, 0))
        m.lathe("titanium", [(ball * math.sin(a), -ball * math.cos(a)) for a in [math.pi * k / 28 for k in range(29)]], 64, c, crease=60)
        m.lathe("alloy", [(ball * 1.32, -.02), (ball * 1.36, 0), (ball * 1.32, .02), (ball * .99, .015)], 72, c)
        m.lathe("alloy", [(ball * .99, -.015), (ball * 1.32, -.02)], 72, c)
        for i in range(12):
            a = TAU * i / 12
            m.sheet("alloy", [c + polar(ball * 1.0, a, .01), c + polar(ball * 1.32, a, .012), c + polar(ball * 1.30, a, .10), c + polar(ball * .97, a, .16)], .004)
        for i, a in enumerate((.3, 1.3, 2.4, 3.5, 4.6, 5.6)):
            d = polar(1, a, (-.5, .2, -.3, .3, -.6, .1)[i]).normalized()
            m.lathe("steel", [(.055, -.02), (.055, .022), (.040, .03), (.036, .012)], 26, c + d * ball, d)
            m.lathe("glass", [(0, .014), (.036, .012)], 22, c + d * ball, d)
            m.bolts("steel", c + d * (ball + .02), d, .047, 8, .005)
        m.lathe("white", [(.17, 0), (.17, .05), (.13, .09), (0, .10)], 40, c + Y * ball * .93)
        m.tube("steel", c + polar(ball, .8, .06), c + polar(ball * 1.5, .8, .05), .014, n=12)
        return m
    prof = [(nose * math.sin(half) * k / 6 if k else 0, nose - nose * math.cos(math.asin(min(1, k / 6 * math.sin(half))))) for k in range(7)]
    prof += [(nose * math.cos(half) + (radius - nose * math.cos(half)) * t, y0 + h * t) for t in (.15, .4, .7, 1)]
    prof += [(radius * 1.01, y0 + h + .015), (radius * .985, y0 + h + .03)]
    m.lathe("dark", prof, 72, crease=50)
    y = y0 + h
    c = V((0, y - ball * .20, 0))
    m.lathe("titanium", [(ball * math.sin(a), -ball * math.cos(a)) for a in [math.pi * k / 24 for k in range(8, 25)]], 56, c, crease=60)
    m.lathe("silverfoil", [(radius * .975, y + .02), (radius * .8, y - .03), (ball * .97, y - .02)], 64, crease=50)
    m.ring("steel", c + Y * .03, ball * 1.0, .010, n=56)
    m.lathe("white", [(.11, 0), (.11, .06), (.08, .10), (0, .105)], 32, c + Y * ball * .92)
    for i in range(3):                                     # doors that opened at 70 km, and the vanes that keep it spinning
        a = TAU * i / 3
        m.box("alloy", c + polar(ball * .95, a, ball * .50), (.05, .06, .03), .008, turn(a, "Y"))
        m.pipe("steel", [c + polar(ball * .95, a, ball * .55), c + polar(ball * 1.25, a, ball * .85)], .010, 7)
        m.sheet("alloy", [polar(ball * 1.0, a + .5, y), polar(radius * .92, a + .5, y), polar(radius * .85, a + .55, y + .06), polar(ball * 1.0, a + .55, y + .06)], .004)
    m.bolts("steel", (0, y + .02, 0), Y, radius * .94, 18, .007)
    return m


def drum(m, r, y0, y1, cells=True, n=30):
    """A spinning drum covered with cells."""
    m.lathe("grey", [(0, y0), (r - .02, y0), (r - .02, y1), (0, y1)], 64)
    w, rows = TAU * r / n, max(3, round((y1 - y0) / .14))
    d = (y1 - y0) / rows
    for i in range(n):
        a = TAU * i / n
        if i % 10 == 9 or not cells:
            m.box("alloy", polar(r - .012, a, (y0 + y1) / 2), (w * .47, (y1 - y0) / 2 - .01, .008), .003, turn(a, "Y"), 1)
            continue
        for j in range(rows):
            m.box("cells", polar(r - .006, a, y0 + d * (j + .5)), (w * .47, d * .47, .004), 0, turn(a, "Y"))
    for y in (y0, y1):
        m.ring("alloy", (0, y, 0), r - .006, .014, n=64, m=6)


def pioneer_orbiter():
    m = Craft("pioneer_venus_orbiter")
    drum(m, 1.27, -.60, .60)
    m.lathe("silverfoil", [(0, .615), (1.23, .605)], 64)
    m.lathe("blackfoil", [(1.23, -.605), (0, -.615)], 64)
    m.tube("steel", (0, .60, 0), (0, 1.25, 0), .11, n=28)
    m.dish("white", (0, 1.62, .06), (0, 0, 1), .545, .17, ribs=8, feed=.36)
    m.pipe("alloy", [(0, 1.22, 0), (0, 1.60, .04)], .035, 10)
    for k in range(4):
        m.tube("white", (0, 2.18 + .20 * k, 0), (0, 2.36 + .20 * k, 0), .042, n=20)
        m.ring("copper", (0, 2.27 + .20 * k, 0), .045, .006, n=20, m=5)
    m.pipe("alloy", [(0, 1.62, 0), (0, 2.18, 0)], .020, 9)
    m.pipe("alloy", [(1.0, .60, 0), (1.35, .68, 0), (5.9, .68, 0)], .018, 8)
    m.quilt("silverfoil", (.10, .07, .07), (5.95, .68, 0))
    m.quilt("silverfoil", (.10, .07, .07), (4.35, .68, 0))
    m.nozzle((0, -.60, 0), .07, .24, .30)
    for i in range(6):
        a = TAU * i / 6 + .3
        m.quilt("silverfoil", (.13, .10, .11), polar(.80, a, .71), seed=i)
        m.tube("dark", polar(.80, a, .80), polar(.80, a, .90), .045, n=18)
    return m


def pioneer_bus():
    m = Craft("pioneer_venus_bus")
    drum(m, 1.27, -.60, .10)
    m.lathe("silverfoil", [(0, .115), (1.23, .105)], 64)
    m.lathe("steel", [(.62, .10), (.62, .22), (.58, .24), (.40, .24)], 56)
    for i in range(3):
        c = polar(.88, TAU * i / 3 + .5, .16)
        m.ring("alloy", c, .34, .016, n=40)
        for k in range(3):
            m.box("steel", c + polar(.34, TAU * k / 3), (.03, .04, .03), .005)
        m.quilt("silverfoil", (.12, .08, .09), polar(.86, TAU * i / 3 + 1.55, .20), seed=i)
    m.lathe("blackfoil", [(1.23, -.605), (0, -.615)], 64)
    return m


# --- Soviet buses -------------------------------------------------------------
def early_bus(name, capsule=True):
    """Venera 2 to 8: pressurised cylinder, two panels, an umbrella dish."""
    m = Craft(name)
    m.lathe("grey", [(0, -.62), (.40, -.60), (.52, -.52), (.55, -.45), (.55, .55), (.50, .64), (.30, .70), (0, .72)], 64, crease=40)
    for y in (-.45, -.10, .25, .55):
        m.ring("steel", (0, y, 0), .555, .012, n=64)
    m.quilt("silverfoil", (.24, .30, .06), (0, .05, -.60))
    for s in (-1, 1):
        wing(m, (s * 1.22, .05, 0), .60, .88, 9, 12, turn(math.pi / 2, "X"))
        m.pipe("alloy", [(s * .55, .30, 0), (s * .66, .30, 0)], .025, 9)
        m.pipe("alloy", [(s * .55, -.20, 0), (s * .66, -.20, 0)], .025, 9)
        m.lathe("alloy", [(.26 * math.sin(a), .26 * math.cos(a)) for a in [math.pi / 2 * k / 9 for k in range(10)]], 40, (s * 1.92, .05, 0), (s, 0, 0), 60)
        for k in range(7):
            m.ring("steel", (s * 1.90, .05, 0), .04 + .032 * k, .005, (1, 0, 0), 36, 5)
    m.dish("copper", (0, .05, .56), (0, 0, 1), 1.0, .30, ribs=16, feed=.62)
    m.lathe("steel", [(0, .02), (.12, .02), (.15, 0), (.15, -.04)], 28, (0, .05, .60), (0, 0, 1))
    for x in (-.2, 0, .2):
        m.tube("dark", (x, .42, -.55), (x, .42, -.72), .045, n=18)
    m.pipe("alloy", [(.40, .60, .2), (.8, 1.5, .4), (1.0, 2.2, .5)], .010, 7)
    # Course engine on top, capsule below.
    m.lathe("steel", [(.30, .70), (.30, .86), (.22, .95), (0, .96)], 40)
    m.nozzle((0, .95, 0), .04, .12, .18, axis=(0, 1, 0))
    for i in range(4):
        m.ball("steel", polar(.40, TAU * i / 4 + .4, .80), .10, 20)
    if capsule:
        c = V((0, -1.10, 0))
        m.lathe("dark", [(.515 * math.sin(a), -.515 * math.cos(a)) for a in [math.pi * k / 26 for k in range(27)]], 56, c, crease=60)
        m.ring("steel", c + Y * .10, .505, .020, n=56)
        spider(m, "steel", c, .30, .50, .42, .014, 8)
    else:
        m.lathe("grey", [(.52, -.55), (.55, -.70), (.55, -1.25), (.45, -1.42), (0, -1.45)], 56, crease=40)
        for i in range(5):
            m.lathe("glass", [(0, .01), (.05, 0)], 20, polar(.30 if i else 0, TAU * i / 4, -1.452), -Y)
    return m


def venera_1():
    m = Craft("venera_1")
    m.lathe("alloy", [(0, -.76), (.40, -.74), (.525, -.62), (.525, .55), (.50, .60)], 64, crease=40)
    m.lathe("alloy", [(.50, .60)] + [(.50 * math.cos(a), .60 + .62 * math.sin(a)) for a in [math.pi / 2 * k / 10 for k in range(1, 11)]], 64, crease=60)
    for y in (-.62, -.2, .2, .55):
        m.ring("steel", (0, y, 0), .53, .012, n=64)
    for i in range(20):                                    # louvres of the heat control
        a = TAU * i / 20
        m.box("white" if i % 2 else "blackfoil", polar(.53, a, .38), (.075, .13, .004), .002, turn(a, "Y"), 1)
    for s in (-1, 1):
        wing(m, (s * 1.10, -.05, 0), .50, .45, 8, 8, turn(math.pi / 2, "X"))
        m.pipe("alloy", [(s * .52, 0, 0), (s * .62, 0, 0)], .03, 10)
    m.dish("copper", (0, 0, -.55), (0, 0, -1), 1.0, .30, ribs=16, feed=.6)
    m.pipe("alloy", [(.3, .9, .2), (.55, 1.9, .5), (.75, 2.7, .7)], .010, 7)
    m.pipe("alloy", [(-.3, -.70, .3), (-.8, -1.4, .9)], .012, 7)
    m.box("steel", (-.82, -1.43, .92), (.05, .05, .05), .008)
    for x in (-.15, .15):
        m.lathe("glass", [(0, .02), (.055, 0)], 20, (x, .10, .53), (0, 0, 1))
    return m


def big_bus(name, load=None, radar=False):
    """Venera 9 to 16 and Vega: propellant column, instrument ring, two wide panels."""
    m = Craft(name)
    m.lathe("grey", [(0, -1.10), (.35, -1.06), (.55, -.92), (.55, 1.00), (.48, 1.12)], 64, crease=40)
    for y in (-.8, -.2, .4, .95):
        m.ring("steel", (0, y, 0), .555, .013, n=64)
    m.lathe("silverfoil", [(1.0 + .235 * math.cos(a) * .78, -.95 + .22 * math.sin(a)) for a in [TAU * k / 18 for k in range(19)]], 80, crease=60)
    for i in range(10):
        a = TAU * i / 10
        m.quilt("silverfoil", (.13, .12, .08), polar(1.06, a, -.68), seed=i, cell=.05) if i % 2 else m.box("white", polar(1.05, a, -.66), (.10, .11, .08), .012, turn(a, "Y"))
        m.pipe("alloy", [polar(1.0, a, -.75), polar(.55, a + .2, .10)], .015, 7)
    m.nozzle((0, -1.08, 0), .10, .30, .40)
    wide = 1.05 * (2 if radar else 1)
    for s in (-1, 1):
        wing(m, (s * (1.10 + wide), .10, 0), wide, .625, 24 if radar else 12, 8, turn(math.pi / 2, "X"))
        for y in (-.35, .55):
            m.pipe("alloy", [(s * .55, .10 + (y - .10) * .6, 0), (s * 1.12, y, 0)], .025, 9)
        for z in (-.09, .09):                              # radiators and gas bottles behind
            m.tube("alloy", (s * .72, -.35, z * 2), (s * .72, .55, z * 2), .05, n=18)
    m.dish("alloy", (0, .10, -.62), (0, 0, -1), 1.3 if radar else .8, .40 if radar else .24, ribs=20, feed=.9 if radar else .5)
    for i, x in enumerate((-.42, 0, .42)):
        m.tube("white", (x, -.45, .60), (x, -.45, .78), .05, n=20)
        helix(m, "copper", (x, -.45, .74), .06, .34, 4, .006, axis=V((0, 0, 1)))
    m.pipe("alloy", [(.9, -.9, .5), (2.2, -1.0, 1.6)], .013, 7)
    m.quilt("silverfoil", (.06, .06, .06), (2.24, -1.0, 1.64), cell=.04)
    if load == "ball":                                     # the lander rides on top in its heat shield
        c = V((0, 2.22, 0))
        m.lathe("dark", [(1.2 * math.sin(a), -1.2 * math.cos(a)) for a in [math.pi * k / 36 for k in range(37)]], 80, c, crease=60)
        m.ring("steel", c, 1.20, .025, n=80)
        for i in range(12):
            a = TAU * i / 12
            m.pipe("steel", [polar(.52, a, 1.08), c + polar(.72, a + .13, -.96)], .018, 8)
    else:
        m.lathe("steel", [(.48, 1.12), (.62, 1.22), (.62, 1.26), (.40, 1.28), (0, 1.28)], 56)
        for i in range(12):
            a = TAU * i / 12
            m.pipe("steel", [polar(.52, a, 1.08), polar(.70, a + .13, 1.34)], .016, 8)
        if not radar:
            m.ring("steel", (0, 1.34, 0), .70, .020, n=56)
    if radar:
        # The side-looking radar: a trough of 6 by 1.4 metres, and the altimeter dish.
        for i in range(12):
            x = -2.75 + .5 * i
            m.sheet("alloy", [(x - .245, 1.55 + .30 * ((k - 3.5) / 3.5) ** 2 * .5, (k - 3.5) * .20) for k in (0, 7)][:1] +
                    [(x + .245, 1.70, -.70), (x + .245, 1.55, 0), (x - .245, 1.55, 0)], .010)
            m.sheet("alloy", [(x - .245, 1.55, 0), (x + .245, 1.55, 0), (x + .245, 1.70, .70), (x - .245, 1.70, .70)], .010)
        for z, y in ((-.70, 1.70), (0, 1.54), (.70, 1.70)):
            m.pipe("steel", [(-3.0, y, z), (3.0, y, z)], .020, 8)
        for x in (-2.4, -1.2, 0, 1.2, 2.4):
            m.pipe("steel", [(x, 1.52, 0), (x * .25, 1.26, 0)], .018, 8)
            m.pipe("steel", [(x, 1.70, .7), (x, 2.05, 0), (x, 1.70, -.7)], .009, 6)
        m.pipe("copper", [(-3.0, 2.05, 0), (3.0, 2.05, 0)], .022, 8)
        m.dish("alloy", (.0, 1.32, .95), (0, 1, .25), .5, .15, ribs=12, feed=.32)
    return m


# --- Mariners -------------------------------------------------------------------
def prism(m, sides, r, y0, y1, material="silverfoil", bay="white"):
    for i in range(sides):
        a = TAU * (i + .5) / sides
        w = r * math.sin(math.pi / sides)
        c = polar(r * math.cos(math.pi / sides) - .05, a, (y0 + y1) / 2)
        m.box(bay if i % 2 else material, c, (w * .94, (y1 - y0) / 2, .05), .010, turn(a, "Y"))
        m.bolts("steel", c + polar(.05, a), polar(1, a), min(w, (y1 - y0) / 2) * .8, 8, .006)
        for y in (y0, y1):
            m.pipe("alloy", [polar(r, a - math.pi / sides, y), polar(r, a + math.pi / sides, y)], .014, 7)
        m.pipe("alloy", [polar(r, a - math.pi / sides, y0), polar(r, a - math.pi / sides, y1)], .014, 7)
    m.lathe("blackfoil", [(r * .86, y0 + .01), (0, y0)], sides * 4)
    m.lathe("silverfoil", [(0, y1), (r * .86, y1 - .01)], sides * 4)


def mariner_2():
    m = Craft("mariner_2")
    prism(m, 6, .52, -.18, .18)
    # An open tower with the omni aerial on top.
    n = 6
    for i in range(3):
        a, b = TAU * i / 3, TAU * (i + 1) / 3
        m.pipe("alloy", [polar(.42, a, .18), polar(.12, a, 1.75)], .013, 7)
        for k in range(n):
            t, u = k / n, (k + 1) / n
            p = lambda s, q: polar(.42 - .30 * s, q, .18 + 1.57 * s)
            m.pipe("alloy", [p(t, a), p(u, b)], .007, 6)
            m.pipe("alloy", [p(t, a), p(t, b)], .007, 6)
    m.tube("white", (0, 1.75, 0), (0, 2.30, 0), .10, n=28)
    m.ball("silverfoil", (0, .95, 0), .13, 24)
    m.dish("alloy", (0, -.42, .20), (0, -.4, 1), .61, .16, ribs=12, feed=.42)
    m.pipe("alloy", [(0, -.18, 0), (0, -.42, .20)], .03, 9)
    for s in (-1, 1):
        wing(m, (s * 1.42, .18, 0), .76, .38, 14, 7, turn(0, "Y"))
        for z in (-.25, .25):
            m.pipe("alloy", [(s * .45, .16, z), (s * .70, .17, z)], .018, 8)
    wing(m, (2.34, .18, 0), .12, .38, 1, 1, turn(0, "Y"), back="silverfoil")
    # Microwave radiometer: a small dish that scanned the disc.
    m.dish("white", (0, .42, -.40), (0, .1, -1), .245, .07, feed=.16)
    m.box("silverfoil", (0, .42, -.32), (.10, .08, .07), .01)
    m.nozzle((0, -.20, 0), .03, .09, .14)
    return m


def mariner_5():
    m = Craft("mariner_5")
    prism(m, 8, .69, -.23, .23)
    for i in range(4):
        a = TAU * i / 4
        with m.at(turn(a, "Y") @ move(0, .23, 1.50)):
            wing(m, (0, 0, 0), .45, .72, 7, 11, turn(0, "Y"))
        for s in (-1, 1):
            m.pipe("alloy", [polar(.66, a + s * .3, .23), polar(.82, a + s * .28, .23)], .018, 7)
    m.dish("silverfoil", (.18, .42, 0), (.45, 1, 0), .585, .12, ribs=8, feed=.40)
    m.tube("alloy", (-.32, .23, 0), (-.32, 2.35, 0), .05, n=24)
    m.ball("white", (-.32, 1.70, 0), .15, 24)
    m.lathe("white", [(.05, 0), (.12, .05), (.12, .08), (0, .09)], 28, (-.32, 2.34, 0))
    m.lathe("silverfoil", [(.60, .24), (.0, .30)], 8)
    m.nozzle((.62, 0, .32), .02, .06, .10, axis=(1, 0, .5))
    for i in range(4):
        m.quilt("silverfoil", (.09, .07, .09), polar(.42, TAU * i / 4 + .7, -.31), seed=i, cell=.05)
        m.tube("dark", polar(.42, TAU * i / 4 + .7, -.38), polar(.42, TAU * i / 4 + .7, -.46), .04, n=18)
    return m


def mariner_10():
    m = Craft("mariner_10")
    prism(m, 8, .695, -.23, .23)
    m.lathe("white", [(.95, .52), (.92, .50), (.45, .36), (0, .34)], 8, crease=20)
    for s in (-1, 1):
        wing(m, (s * 2.42, .05, 0), 1.35, .485, 20, 7, turn(.55 * s, "X"))
        m.pipe("alloy", [(s * .66, .05, 0), (s * 1.08, .05, 0)], .035, 10)
    m.pipe("alloy", [(0, -.05, -.65), (0, -.30, -1.15)], .025, 9)
    m.dish("alloy", (0, -.34, -1.20), (0, -.5, -1), .685, .18, ribs=12, feed=.48)
    # Twin telescopes on the scan platform.
    m.pipe("steel", [(0, -.23, .30), (0, -.52, .42)], .05, 12)
    for s in (-1, 1):
        p = V((s * .19, -.62, .30))
        m.tube("white", p, p + V((0, -.10, .78)), .115, n=32)
        m.tube("blackfoil", p + V((0, -.10, .78)), p + V((0, -.128, 1.0)), .12, .125, n=32, caps=False)
        m.lathe("glass", [(0, 0), (.105, 0)], 28, p + V((0, -.103, .80)), (0, -.128, 1))
        m.box("silverfoil", p + V((0, .01, -.06)), (.10, .09, .10), .012)
    m.box("silverfoil", (0, -.55, .55), (.07, .08, .16), .01)
    m.pipe("alloy", [(.45, .15, .5), (2.6, .55, 3.6), (4.2, .85, 5.9)], .015, 7)
    for t in (.62, 1):
        m.quilt("silverfoil", (.05, .05, .05), (.45 + 3.75 * t, .15 + .70 * t, .5 + 5.4 * t), cell=.04)
    m.pipe("alloy", [(-.5, .1, .4), (-1.6, -.1, 2.0)], .013, 7)
    m.tube("white", (-1.6, -.1, 2.0), (-1.9, -.15, 2.45), .05, n=20)
    m.nozzle((0, .30, 0), .03, .08, .14, axis=(0, 1, 0))
    return m


# --- the radar mapper and the last orbiters ------------------------------------------
def magellan():
    m = Craft("magellan")
    m.dish("white", (0, 1.55, 0), (0, 1, 0), 1.85, .62, ribs=0, n=80, back="blackfoil", feed=1.22)
    m.lathe("grey", [(.42, 2.75), (.42, 2.80), (0, 2.82)], 40)
    spider(m, "white", (0, 0, 0), 2.02, 2.78, 1.30, .022, 3)
    m.lathe("white", [(.75, 1.50), (1.05, 1.62), (1.10, 1.60), (.80, 1.46)], 64)
    m.quilt("white", (.80, .52, .62), (0, .92, 0), cell=.10, puff=.02, crumple=.012)
    prism(m, 10, .95, -.02, .42, "blackfoil", "white")
    for k in range(9):
        m.box("alloy", (0, .52 + .10 * k, .655), (.45, .035, .006), .002, turn(-.35, "X"), 1)
    # Altimeter horn beside the dish.
    m.prism("white", [(-.16, -.16), (.16, -.16), (.16, .16), (-.16, .16)], 0, 1.45, top=[(-.42, -.30), (.42, -.30), (.42, .30), (-.42, .30)], local=move(1.42, 1.0, 0) @ turn(-.42, "Z"))
    for i in range(6):
        a, b = TAU * i / 6, TAU * (i + 1) / 6
        m.pipe("steel", [polar(.90, a, 0), polar(.62, (a + b) / 2, -.85)], .020, 8)
        m.pipe("steel", [polar(.90, b, 0), polar(.62, (a + b) / 2, -.85)], .020, 8)
    m.ring("steel", (0, -.85, 0), .62, .025, n=56)
    m.ball("silverfoil", (0, -.42, 0), .52, 40)
    for i in range(4):
        a = TAU * i / 4 + TAU / 8
        q = polar(1.55, a, -.55)
        m.pipe("steel", [polar(.92, a, 0), q], .022, 8)
        m.pipe("steel", [polar(.62, a, -.85), q], .022, 8)
        m.box("blackfoil", q, (.11, .13, .11), .02, turn(a, "Y"))
        for s in (-1, 1):
            m.nozzle(q + polar(.06, a + s * 1.5, -.10), .02, .07, .13, axis=(0, -1, 0), n=20, rings=1)
    for s in (-1, 1):
        m.pipe("alloy", [(s * .95, .22, 0), (s * 2.05, .22, 0)], .035, 10)
        wing(m, (s * 3.35, .22, 0), 1.25, 1.25, 12, 12, turn(.5, "X"))
    return m


def venus_express():
    m = Craft("venus_express")
    m.quilt("gold", (.75, .70, .90), (0, 0, 0), cell=.075, puff=.014, crumple=.010)
    m.dish("white", (.80, .05, 0), (1, 0, 0), .65, .16, feed=.34)
    m.dish("white", (0, .73, -.45), (0, 1, 0), .15, .04, feed=.1)
    m.nozzle((0, -.72, 0), .05, .19, .32)
    m.lathe("steel", [(.47, -.70), (.47, -.76), (.44, -.77)], 56)
    for x in (-.60, .60):
        for z in (-.75, .75):
            m.nozzle((x, -.72, z), .010, .03, .06, axis=(0, -1, 0), n=16, rings=1)
    for s in (-1, 1):                                      # two panels to a wing, half mirror and half cells
        m.pipe("alloy", [(0, 0, s * .90), (0, 0, s * 1.35)], .030, 9)
        for x in (-.35, .35):
            m.pipe("alloy", [(0, 0, s * 1.05), (x, 0, s * 1.48)], .018, 7)
        for k in range(2):
            wing(m, (0, 0, s * (2.0 + 1.06 * k)), .47, .50, 6, 7, turn(-.6, "Z"))
    m.pipe("alloy", [(-.4, .72, .3), (-.75, 1.62, .45)], .014, 7)
    m.box("white", (-.75, 1.62, .45), (.06, .06, .05), .008)
    for i, (x, z, r) in enumerate(((-.42, .20, .09), (-.12, .42, .07), (.22, .35, .08), (.45, .05, .06), (-.10, -.05, .05))):
        m.tube("dark" if i % 2 else "blackfoil", (x, .70, z), (x, .86, z), r, n=24)
        m.lathe("glass", [(0, .004), (r * .75, 0)], 20, (x, .858, z))
    m.box("blackfoil", (-.76, 0, .1), (.012, .45, .55), .004)
    return m


def akatsuki():
    m = Craft("akatsuki")
    m.quilt("gold", (.52, .70, .72), (0, 0, 0), cell=.07, puff=.012, crumple=.010)
    m.lathe("white", [(0, .03), (.44, .03), (.45, .02), (.45, -.02), (0, -.03)], 64, (.56, .20, 0), (1, 0, 0))   # flat slot aerial
    for k in range(1, 9):
        m.ring("grey", (.592, .20, 0), .05 * k, .003, (1, 0, 0), 56, 4)
    m.nozzle((0, -.70, 0), .05, .15, .26, "copper")
    for s in (-1, 1):
        m.pipe("alloy", [(0, .05, s * .72), (0, .05, s * 1.05)], .025, 9)
        wing(m, (0, .05, s * 1.62), .50, .56, 7, 8, turn(-.5, "Z"))
    for i, (y, z, r) in enumerate(((.35, .35, .08), (.35, -.35, .07), (-.30, .40, .06), (-.35, -.30, .075), (.0, .05, .055))):
        m.tube("blackfoil", (-.52, y, z), (-.70, y, z), r, r * 1.15, n=24)
        m.lathe("glass", [(0, .004), (r * .8, 0)], 20, (-.698, y, z), (-1, 0, 0))
    m.tube("white", (.54, -.35, .35), (.80, -.35, .35), .06, .09, n=24)
    for x in (-.45, .45):
        for z in (-.62, .62):
            m.nozzle((x, -.70, z), .010, .028, .05, axis=(0, -1, 0), n=16, rings=1)
    return m


def ikaros():
    m = Craft("ikaros")
    drum(m, .80, -.20, .20, n=30)
    m.lathe("silverfoil", [(0, .215), (.77, .205)], 56)
    m.lathe("blackfoil", [(.77, -.205), (0, -.215)], 56)
    half = 14.1 / 2                                        # a square of 14 by 14 metres, four trapezoid petals
    n = 14
    for q in range(4):
        with m.at(turn(TAU * q / 4, "Y")):
            def p(u, t):
                w = .75 + (half - .75) * t
                sag = -.10 * math.sin(math.pi * t) * (1 - .4 * abs(u)) + .025 * math.sin(9 * t + 7 * u) * t
                return V((u * w, sag, w))
            for j in range(n):
                for i in range(n):
                    u0, u1, t0, t1 = -1 + 2 * i / n, -1 + 2 * (i + 1) / n, j / n, (j + 1) / n
                    stuff = "cells" if j == 5 and 3 <= i <= 10 else "white" if j == n - 1 and 2 <= i <= 11 else "silverfoil"
                    m.sheet(stuff, [p(u0, t0), p(u1, t0), p(u1, t1), p(u0, t1)], .003)
            m.pipe("webbing", [polar(.8, TAU / 8, 0), p(1, 1)], .010, 5)
            m.box("steel", p(1, 1) + V((.05, 0, .05)), (.05, .04, .05), .01)
    return m


CRAFT = {
    "venera_1": venera_1,
    "venera_early_bus": lambda: early_bus("venera_early_bus"),
    "venera_2": lambda: early_bus("venera_2", capsule=False),
    "venera_4": venera_4,
    "venera_7": venera_7,
    "venera_9": lambda: lander("venera_9"),
    "venera_11": lambda: lander("venera_11", drill=True, caps=False),
    "venera_13": lambda: lander("venera_13", teeth=True, drill=True),
    "vega_lander": lambda: lander("vega_lander", teeth=True, drill=True, camera=False, vega=True),
    "vega_balloon": vega_balloon,
    "venera_orbiter": lambda: big_bus("venera_orbiter"),
    "venera_15": lambda: big_bus("venera_15", radar=True),
    "pioneer_large": lambda: pioneer_probe("pioneer_large", .75, .365, True),
    "pioneer_small": lambda: pioneer_probe("pioneer_small", .38, .235, False),
    "pioneer_venus_orbiter": pioneer_orbiter,
    "pioneer_venus_bus": pioneer_bus,
    "mariner_2": mariner_2,
    "mariner_5": mariner_5,
    "mariner_10": mariner_10,
    "magellan": magellan,
    "venus_express": venus_express,
    "akatsuki": akatsuki,
    "ikaros": ikaros,
}
