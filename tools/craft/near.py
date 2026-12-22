"""Spacecraft at work round the Earth and the Moon, modelled in Blender (docs/craft.md).

Metres, +Y away from the body, +Z along the flight. Overall sizes come from the agencies' data sheets, small fittings and
the colours of blankets are placed by photographs. ISS, Hubble and LRO have worlds of their own (examples/solar).
"""
# GPU-TWIN: exempt — offline asset authoring only.
import math

from far import V, X, Y, Z, body, camera, corners, frame, mast, ngon, radiator, thruster, wing
from kit import TAU, Craft, move, polar, turn


def ring_of(m, material, z, r, wide=.03, n=64):
    m.ring(material, (0, 0, z), r, wide, Z, n)


def chandra():
    """13.8 m long, 19.5 m from wing tip to wing tip. The mirrors look along +Z."""
    m = Craft("chandra")
    # Telescope: aft cone, the bench inside its blankets with straps, the mirror barrel and the sunshade.
    m.lathe("silverfoil", [(.72, -5.0), (.80, -4.9), (1.22, .9), (1.26, 1.2)], 72, axis=Z)
    for k in range(9):
        t = k / 8
        ring_of(m, "alloy", -4.8 + 5.6 * t, .81 + .41 * t, .018)
    for k in range(6):
        a = TAU * (k + .5) / 6
        m.pipe("darkgrey", [(math.cos(a) * .815, math.sin(a) * .815, -4.8), (math.cos(a) * 1.235, math.sin(a) * 1.235, .9)], .022, 8)
    m.lathe("silverfoil", [(1.30, 3.7), (1.36, 3.75), (1.36, 5.15), (1.30, 5.2), (1.26, 5.2), (1.26, 3.6), (0, 3.6)], 72, axis=Z)
    ring_of(m, "alloy", 5.2, 1.31, .03)
    for r in (.33, .43, .52, .60):                                                       # four nested mirrors of iridium on glass
        m.lathe("steel", [(r, 3.62), (r + .012, 3.62), (r + .012, 4.0), (r, 4.0), (r, 3.62)], 64, axis=Z)
    for k in range(12):
        a = TAU * k / 12
        m.box("alloy", (math.cos(a) * .47, math.sin(a) * .47, 4.02), (.16, .008, .012), .003, turn(a, "Z"))
    with m.at(move(0, 1.36, 5.15) @ turn(-1.02, "X")):                                   # the door: it shades the mirrors from the Sun
        m.lathe("silverfoil", [(0, -.03), (1.36, -.03), (1.38, 0), (1.36, .03), (0, .03)], 64, (0, 0, 1.40))
        m.lathe("blackfoil", [(0, -.036), (1.24, -.036)][::-1], 64, (0, 0, 1.40))
        for s in (-1, 1):
            m.box("alloy", (s * .45, 0, .06), (.10, .06, .12), .012)
            m.pipe("alloy", [(s * .45, .05, .05), (s * .30, .05, 2.6)], .022, 8)
        m.ring("alloy", (0, 0, 1.40), 1.37, .022, Y, 64)
    # The bus: eight sides round the mirrors, with radiators and boxes.
    with m.at(turn(math.pi / 2, "X")):
        m.blanket("silverfoil", ngon(2.02, 8), 1.2, 3.65, cell=.16, puff=.012, crumple=.012, seed=3)
    for k in range(8):
        a = TAU * k / 8
        p = V((math.cos(a), math.sin(a), 0))
        if k not in (0, 4):
            radiator(m, p * 1.90 + Z * 2.45, (.50, .72), p, 9 if k % 2 else 0)
        m.box("alloy", V((math.cos(a + TAU / 16), math.sin(a + TAU / 16), 0)) * 2.02 + Z * 2.42, (.03, .03, 1.18), .01, turn(a + TAU / 16, "Z"))
    for k in range(4):
        a = TAU * k / 4 + .4
        p = V((math.cos(a) * 1.62, math.sin(a) * 1.62, 1.15))
        m.nozzle(p, .035, .16, .36, "titanium", -Z)
        thruster(m, p + V((.22, 0, 0)), (0, 0, -1), .035)
    for s in (-1, 1):
        wing(m, (s * 1.95, 0, 2.45), (s, 0, 0), (0, 1, 0), (2.18, 2.18, 2.18), 2.1, (9, 8), .06, 1.18, "grey")
        m.pipe("alloy", [(0, s * 1.9, 1.5), (0, s * 2.7, 1.0), (0, s * 3.0, .3)], .03, 10, bend=.2)      # low gain antennas
        m.lathe("white", [(.13, 0), (.13, .10), (.09, .20), (0, .24)], 28, (0, s * 3.0, .3), (0, s, -.2))
    # Instruments behind the focus: camera and spectrometer on their moving table.
    m.quilt("silverfoil", (1.02, .80, .82), (0, 0, -5.85), cell=.11, crumple=.012, seed=5, round_=.08)
    m.box("white", (0, .84, -5.85), (.80, .02, .62), .008)
    for i in range(12):
        m.box("alloy", (-.74 + i * .135, .90, -5.85), (.004, .05, .60), .001)
    m.box("blackfoil", (1.05, .1, -5.85), (.10, .45, .50), .02)
    m.box("gold", (-1.05, -.1, -5.8), (.12, .38, .42), .02)
    m.box("alloy", (0, 0, -6.72), (.62, .45, .06), .02)
    m.lathe("steel", [(.30, 0), (.30, .10), (.22, .14), (0, .14)], 32, (0, 0, -6.76), -Z)
    for a in (.5, 2.6):
        camera(m, (math.cos(a) * 1.45, math.sin(a) * 1.45, 3.6), Z, .55, .14, "white")
    return m


def xmm_newton():
    """10.8 m long, 16.16 m across the wings. Three telescopes look along +Z."""
    m = Craft("xmm-newton")
    m.lathe("blackfoil", [(1.02, -3.75), (1.04, -3.7), (1.04, 2.2), (1.02, 2.25)], 72, axis=Z)
    for k in range(8):
        ring_of(m, "darkgrey", -3.6 + k * .82, 1.05, .014)
    for k in range(4):
        a = TAU * (k + .5) / 4
        m.pipe("copper", [(math.cos(a) * 1.06, math.sin(a) * 1.06, -3.6), (math.cos(a) * 1.06, math.sin(a) * 1.06, 2.2)], .014, 7)
    for z in (-1.9, .2):
        m.lathe("alloy", [(.12, 0), (.12, .03), (0, .03)], 24, (1.04, 0, z), X)              # vents of the tube
    with m.at(turn(math.pi / 2, "X")):                                                       # the bus with the mirror platform
        m.blanket("amber", [(-1.70, -1.05), (-1.05, -1.60), (1.05, -1.60), (1.70, -1.05), (1.70, 1.05), (1.05, 1.60), (-1.05, 1.60), (-1.70, 1.05)],
                  2.15, 3.85, cell=.13, puff=.012, crumple=.013, seed=8)
    m.prism("alloy", ngon(1.62, 24), 3.86, 3.92, .01, local=turn(math.pi / 2, "X"))
    for k, a in enumerate((.52, 2.62, 4.71)):                                                # mirror modules of 58 shells, lids open
        c = V((math.cos(a) * .74, math.sin(a) * .74, 3.9))
        m.lathe("blackfoil", [(.40, 0), (.46, .02), (.46, .85), (.44, .90), (.41, .90), (.40, .02)], 48, c, Z)
        m.ring("alloy", c + Z * .90, .435, .016, Z, 48)
        for i in range(12):
            r = .10 + .024 * i
            m.lathe("steel", [(r, .20), (r + .005, .20), (r + .005, .45), (r, .45), (r, .20)], 40, c, Z)
        for i in range(16):
            m.box("alloy", c + V((math.cos(TAU * i / 16) * .25, math.sin(TAU * i / 16) * .25, .47)), (.15, .004, .012), .001, turn(TAU * i / 16, "Z"))
        out = V((math.cos(a), math.sin(a), 0))
        lid = c + out * .50 + Z * .92
        with m.at(frame(lid, out * .9 + Z * .45, Z * .9 - out * .45)):
            m.lathe("alloy", [(0, 0), (.45, 0), (.46, .015), (.45, .03), (0, .035)], 40, (.48, 0, 0))
            m.box("steel", (.02, 0, 0), (.05, .03, .10), .008)
    camera(m, (0, .98, 3.9), Z, .80, .17, "white")                                            # optical monitor
    for s in (-1, 1):
        camera(m, (s * .95, -.95, 3.9), Z, .34, .09, "white")
        wing(m, (s * 1.70, 0, 3.0), (s, 0, 0), (0, 1, 0), (1.94, 1.94, 1.94), 1.81, (9, 9), .07, .42, "darkgrey")
        m.pipe("alloy", [(s * 1.2, -1.45, 2.4), (s * 1.3, -2.0, 2.2)], .025, 9)
        m.lathe("white", [(.09, 0), (.09, .14), (.05, .20), (0, .22)], 24, (s * 1.3, -2.0, 2.2), (s * .2, -1, 0))
        for z in (2.4, 3.6):
            thruster(m, (s * 1.45, -1.32, z), (s * .7, -.7, 0), .04)
    n = 26                                                                                    # sunshield: a half shell over the mirrors
    arc = [V((math.cos(.35 + (math.pi - .70) * i / n) * 1.72, math.sin(.35 + (math.pi - .70) * i / n) * 1.72, 0)) for i in range(n + 1)]
    for p, q in zip(arc, arc[1:]):
        m.sheet("silverfoil", [p + Z * 3.85, q + Z * 3.85, q + Z * 5.35, p + Z * 5.35], .02)
    m.pipe("alloy", [p + Z * 5.35 for p in arc], .02, 8)
    for i in (0, 7, 13, 19, 26):
        m.pipe("alloy", [arc[i] * .985 + Z * 3.9, arc[i] * .985 + Z * 5.3], .02, 8)
    # Cameras and spectrometers at the focus, each with a white cone that cools it.
    m.prism("blackfoil", ngon(1.30, 8), -4.75, -3.7, .04, local=turn(math.pi / 2, "X"))
    ring_of(m, "alloy", -3.72, 1.10, .03)
    for a, r in ((.6, .34), (2.5, .34), (4.71, .40)):
        p = V((math.cos(a), math.sin(a), 0))
        m.lathe("white", [(.10, 0), (.12, .10), (r, .46), (r, .49), (.10, .14), (0, .14)], 40, p * 1.16 + Z * -4.25, p)
        m.box("alloy", p * .62 + Z * -4.85, (.20, .20, .14), .02)
    radiator(m, (0, 1.24, -4.25), (.40, .36), Y, 8)
    m.lathe("darkgrey", [(.62, 0), (.66, .04), (.66, .30), (.60, .36), (0, .36)], 48, (0, 0, -4.95), -Z)
    m.lathe("alloy", [(.30, .36), (.30, .46), (0, .48)], 32, (0, 0, -4.95), -Z)
    return m


def hull(m, start, axis, parts, white="white"):
    """Pressure cabins one after another along an axis: (length, radius) with cones between them and rings of handrails."""
    axis, at = V(axis).normalized(), 0.
    side = axis.cross(Y).normalized()
    profile = [(0, 0)]
    for length, r in parts:
        profile += [(r * .985, at + .015), (r, at + .06), (r, at + length - .06), (r * .985, at + length - .015)]
        at += length
    profile.append((0, at))
    m.lathe(white, profile, 72, start, axis)
    at = 0.
    for length, r in parts:
        n = max(1, round(length / 1.6))
        for k in range(n + 1):
            m.ring("alloy", V(start) + axis * (at + .08 + (length - .16) * k / n), r + .006, .014, axis, 40, 4)
        if length > 1.8:
            for t in (.6, 1.25, 1.9, 2.5, 3.8, 5.1):                                          # handrails along the hull
                d = side * math.cos(t) + Y * math.sin(t)
                for k in range(int(length / 1.5)):
                    p = V(start) + axis * (at + .35 + k * 1.5) + d * (r + .01)
                    m.pipe("yellow" if k % 2 else "alloy", [p, p + d * .09, p + d * .09 + axis * .8, p + axis * .8], .016, 5)
            for t in (.95, 2.2):                                                               # white plates of the radiator with seams
                d = side * math.cos(t) + Y * math.sin(t)
                for k in range(int(length / 1.3)):
                    with m.at(frame(V(start) + axis * (at + .75 + k * 1.3) + d * (r + .02), axis, d)):
                        m.box("cream", (0, 0, 0), (.58, .018, .46), .006)
                        for i in range(5):
                            m.box("grey", (-.46 + .23 * i, .021, 0), (.004, .002, .43), 0)
        at += length
    return V(start) + axis * at


def port(m, at, axis, r=.62):
    m.lathe("steel", [(r * .7, 0), (r, .02), (r, .22), (r * .90, .28), (r * .80, .28), (r * .78, .06), (0, .06)], 48, at, axis)
    m.ring("alloy", V(at) + V(axis).normalized() * .28, r * .86, .02, axis, 48)
    for k in range(3):
        a = V(axis).normalized()
        u = a.cross(Y if abs(a.y) < .9 else X).normalized()
        d = u * math.cos(TAU * k / 3) + a.cross(u) * math.sin(TAU * k / 3)
        m.box("alloy", V(at) + d * r * .66 + a * .33, (.07, .07, .07), .015)


def soft_wing(m, root, along, normal, length, width, cols, arm=1.2):
    """A flexible array pulled out by a lattice mast between two bars."""
    with m.at(frame(root, along, normal)):
        m.tube("alloy", (0, 0, 0), (arm, 0, 0), .16, n=24)
        m.lathe("steel", [(.26, 0), (.28, .05), (.28, .45), (.22, .5)], 32, (.1, 0, 0), X)
        m.box("alloy", (arm, 0, 0), (.12, .10, width / 2 + .05), .02)
        m.box("alloy", (arm + length, 0, 0), (.07, .06, width / 2 + .05), .015)
        for s in (-1, 1):
            with m.at(move(arm + length / 2, .02, s * (width / 4 + .05))):
                m.solar(length / 2 - .10, width / 4 - .08, cols, 4, back="amber", frame="copper", gap=.028, thick=.004)
        mast(m, (arm, -.12, 0), (arm + length, -.12, 0), .13, "alloy", tip=False, bays=int(length / 1.1))


def tiangong():
    """The T of three modules with two ships: Tianhe along the flight, Wentian and Mengtian to the sides."""
    m = Craft("tiangong")
    hub = 6.6
    m.ball("white", (0, 0, hub), 1.40, 64)
    m.ring("alloy", (0, 0, hub), 1.405, .02, Y, 72)
    end = hull(m, (0, 0, hub - 1.15), -Z, [(.55, 1.25), (4.6, 1.40), (.7, 1.75), (6.4, 2.10), (.9, 1.55)])
    for d in (Z, X, -X, -Y):
        port(m, V((0, 0, hub)) + d * 1.30, d, .66)
    m.lathe("alloy", [(.60, 0), (.60, .12), (.50, .16), (0, .16)], 40, (0, 1.36, hub), Y)      # hatch for walks
    m.ring("yellow", (0, 1.54, hub), .66, .018, Y, 48)
    port(m, end, -Z, .66)
    for s in (-1, 1):
        soft_wing(m, (s * 1.38, .1, 2.35), (s, 0, 0), (0, 1, 0), 10.6, 3.9, 30)
        far = hull(m, (s * 1.62, 0, hub), (s, 0, 0), [(.45, 1.10), (8.3, 2.10), (.7, 1.75), (4.4, 1.40 if s > 0 else 2.05), (.6, 1.6), (2.0, 1.40)])
        x = abs(far.x)
        m.box("alloy", (s * (x + .25), 0, hub), (.30, .55, .55), .04)
        for q in (-1, 1):
            soft_wing(m, (s * (x + .25), 0, hub + q * .5), (0, 0, q), (0, 1, 0), 25.4, 4.6, 48, 1.6)
        for q in (-1, 1):                                                                      # payload racks outside
            for k in range(3):
                p = (s * (4.0 + 2.1 * k), 2.10, hub + q * .75)
                m.box("grey", p, (.42, .10, .30), .015)
                m.box("gold" if (k + q) % 2 else "blackfoil", V(p) + Y * .22, (.26, .15, .20), .02)
    m.pipe("alloy", [(-.7, 1.9, -4.6), (-.7, 2.9, -4.6)], .06, 12)
    m.dish("white", (-.7, 2.9, -4.6), (0, 1, .2), .62, .16, 8, feed=.32)
    # The big arm: two booms between joints, resting along Tianhe.
    path = [V((1.2, 1.55, 5.0)), V((1.35, 3.3, 4.2)), V((1.25, 3.1, -.6)), V((1.1, 2.35, -2.4))]
    for p, q in zip(path, path[1:]):
        m.tube("white", p, q, .15, n=28)
        m.ring("alloy", p.lerp(q, .5), .155, .012, q - p, 32)
    for p in path:
        for d in (X, Y):
            m.tube("grey", p - d * .24, p + d * .24, .19, n=28)
    m.tube("alloy", path[0], (1.0, 1.0, 5.0), .20, n=28)
    # Shenzhou in front: orbital cabin, the return bell, the engine section with its wings.
    ship(m, (0, 0, hub + 1.62), Z, [(.35, .70), (2.3, 1.12), (.25, .75), (2.1, 1.25), (2.8, 1.38)], 5.6, "darkgrey")
    ship(m, end - Z * .3, -Z, [(.35, .75), (6.6, 1.68), (.5, 1.5), (2.7, 1.40)], 6.0, "white")  # Tianzhou behind
    return m


def ship(m, at, axis, parts, reach, middle):
    axis, z = V(axis), 0.
    for i, (length, r) in enumerate(parts):
        big = i == len(parts) - 2
        low = parts[i - 1][1] if i else r * .8
        m.lathe(middle if big and middle != "white" else "white",
                [(0, 0), (low * .9, .0), (r * (.62 if big and middle != "white" else .97), .10), (r, length * (.85 if big else .2)), (r, length - .02), (0, length)], 64, V(at) + axis * z, axis)
        m.ring("alloy", V(at) + axis * (z + length - .03), r, .018, axis, 64)
        z += length
    tail = V(at) + axis * z
    for s in (-1, 1):
        wing(m, tail - axis * (parts[-1][0] * .5) + X * s * parts[-1][1], (s, 0, 0), (0, 1, 0), (reach / 3 - .1,) * 3, 1.9, (8, 8), .06, .35, "darkgrey")
        for q in (-1, 1):
            thruster(m, tail + V((s * .8, q * .8, 0)) - axis * .1, (0, q, 0), .06)
    for a in range(4):
        d = V((math.cos(TAU * (a + .5) / 4), math.sin(TAU * (a + .5) / 4), 0)) * .55
        m.nozzle(tail + d, .06, .22, .42, "titanium", axis, 20, 1)
    m.lathe("steel", [(1.0, 0), (1.05, .05), (.95, .08), (0, .08)], 48, tail, axis)


def vanguard_1():
    """A polished ball of 16 cm with six rods of 30 cm and six solar cells."""
    m = Craft("vanguard-1")
    r = .0825
    m.ball("alloy", (0, 0, 0), r, 96)
    m.ring("steel", (0, 0, 0), r * 1.0005, .0007, V((1, 1, 1)), 96, 6)
    ways = [X, -X, Y, -Y, Z, -Z]
    for d in ways:
        m.lathe("steel", [(.0095, r - .002), (.0095, r + .006), (.0075, r + .009), (.0055, r + .022), (.004, r + .026), (0, r + .026)], 32, (0, 0, 0), d)
        m.tube("alloy", d * (r + .02), d * .455, .0040, .0032, 16)
        m.ball("alloy", d * .455, .0034, 14)
        m.ring("darkgrey", d * (r + .008), .0085, .0010, d, 32)
    for k in range(6):                                                                        # cells between the rods, in their frames
        s = 1 if k % 2 else -1
        d = V((math.cos(TAU * k / 6), 0, math.sin(TAU * k / 6))) * .816 + Y * .577 * s
        with m.at(frame(d.normalized() * (r - .0012), d.cross(Y), d)):
            m.box("steel", (0, .0015, 0), (.0255, .0030, .0255), .0012)
            m.box("white", (0, .0044, 0), (.0225, .0006, .0225), .0004)
            for i in range(3):
                for j in range(6):
                    m.box("cells", (-.0145 + i * .0145, .0054, -.0178 + j * .0071), (.0066, .0004, .0031), 0)
            for a in (-1, 1):
                for b in (-1, 1):
                    m.lathe("alloy", [(.0016, 0), (.0016, .001), (0, .0014)], 12, (a * .0238, .0044, b * .0238))
    return m


def danuri():
    """Korea's orbiter. Cameras look down (-Y), the dish stands on a boom, two wings follow the Sun."""
    m = Craft("danuri")
    body(m, (.78, .90, .72), skin="blackfoil", cell=.08, seed=21)
    for s in (-1, 1):
        wing(m, (s * .80, .25, 0), (s, 0, 0), (0, 1, 0), (1.05, 1.05), 1.52, (8, 10), .05, .26, "darkgrey")
    m.box("alloy", (0, -.93, 0), (.76, .02, .70), .008)
    camera(m, (-.40, -.95, .28), -Y, .42, .13, "gold")                                       # LUTI
    camera(m, (-.12, -.95, .28), -Y, .42, .13, "gold")
    camera(m, (.36, -.95, .22), -Y, .62, .16, "silverfoil")                                  # ShadowCam with its radiator
    radiator(m, (.62, -1.18, .22), (.14, .20), X, 7)
    for s in (-1, 1):
        camera(m, (-.45 + s * .13, -.95, -.32), (s * .7, -.75, 0), .24, .07, "white")         # two eyes of PolCam at 45 degrees
    m.box("white", (.30, -1.05, -.34), (.17, .10, .14), .02)                                 # gamma rays
    m.pipe("alloy", [(0, .30, -.72), (0, .55, -1.02), (0, .80, -1.10)], .035, 12, bend=.12)
    m.box("steel", (0, .82, -1.10), (.09, .09, .09), .02)
    m.dish("white", (0, .90, -1.16), (0, .35, -1), .42, .11, 8, feed=.22)
    mast(m, (.5, .92, .4), (.95, 1.95, .75), .028, "white")                                   # magnetometers on their boom
    for t in (.55, .82):
        m.box("gold", V((.5, .92, .4)).lerp(V((.95, 1.95, .75)), t), (.05, .05, .05), .012)
    radiator(m, (0, .05, .77), (.52, .46), Z, 11)
    m.ring("alloy", (0, .94, 0), .47, .028, Y, 64)
    m.bolts("steel", (0, .965, 0), Y, .47, 24, .008)
    m.nozzle((0, .95, 0), .03, .10, .22, "titanium", Y)
    for s in (-1, 1):
        m.lathe("white", [(.05, 0), (.05, .09), (.03, .13), (0, .14)], 20, (s * .6, .93, -.5), Y)
        camera(m, (s * .50, .60, .72), (s * .4, .5, 1), .20, .055, "white")
    corners(m, (.78, .9, .72), .025, .72)
    return m


def chandrayaan_2():
    """The orbiter: a golden cuboid with one wing, a dish on two joints and the radar plate below."""
    m = Craft("chandrayaan-2")
    body(m, (.82, 1.10, .85), skin="gold", cell=.085, seed=33)
    wing(m, (.86, .15, 0), (1, 0, 0), (0, 1, 0), (1.62, 1.62), 2.15, (11, 14), .06, .60, "darkgrey")
    m.box("alloy", (0, -1.13, 0), (.80, .02, .83), .008)
    m.quilt("silverfoil", (.56, .035, .50), (.22, -1.24, -.28), cell=.09, crumple=.005, seed=6)  # DFSAR antenna
    for i in range(4):
        for j in range(4):
            m.box("copper", (-.16 + i * .25, -1.283, -.64 + j * .24), (.10, .004, .095), .002)
    camera(m, (-.45, -1.14, .42), -Y, .72, .20, "blackfoil")                                 # OHRC
    camera(m, (.05, -1.14, .50), -Y, .34, .10, "white")                                      # TMC-2, three looks
    for s in (-1, 1):
        camera(m, (.05, -1.14, .50), (0, -.9, s * .42), .32, .08, "white")
    m.box("white", (.52, -1.24, .52), (.18, .12, .16), .02)                                  # IIRS and its cooler
    m.box("alloy", (.52, -1.24, .72), (.12, .08, .03), .008)
    m.box("grey", (-.60, -1.22, -.42), (.12, .10, .24), .015)                                # CLASS: four windows
    for k in range(4):
        m.box("black", (-.60, -1.325, -.58 + k * .11), (.07, .004, .035), .002)
    m.pipe("alloy", [(-.84, .55, .1), (-1.15, .75, .1)], .045, 12)
    m.box("steel", (-1.18, .78, .1), (.10, .10, .10), .02)
    m.dish("white", (-1.28, .84, .1), (-1, .35, 0), .55, .14, 10, feed=.28)
    m.lathe("alloy", [(.60, 0), (.60, .20), (.64, .22), (.64, .26), (.55, .26), (.55, 0)], 64, (0, 1.10, 0))  # ring that held the lander
    m.bolts("steel", (0, 1.36, 0), Y, .60, 32, .010)
    for k in range(4):
        a = TAU * (k + .5) / 4
        m.box("steel", polar(.66, a, 1.28), (.05, .07, .05), .01)
    radiator(m, (0, .1, .90), (.60, .72), Z, 0)
    radiator(m, (0, .1, -.90), (.60, .72), -Z, 0)
    for z in (-1, 1):
        for i in range(4):
            for j in range(5):
                m.box("grey", (-.45 + i * .30, -.46 + j * .28, z * .926), (.13, .12, .001), 0)
    m.nozzle((0, 1.12, 0), .04, .15, .24, "titanium", Y)
    for s in (-1, 1):
        camera(m, (s * .62, .9, .84), (s * .5, .4, .8), .24, .07, "white")
        m.lathe("white", [(.05, 0), (.05, .10), (.03, .14), (0, .15)], 20, (.7, s * .85, -.86), -Z)
    corners(m, (.82, 1.1, .85), .028, .85)
    return m


def artemis():
    """One of the two THEMIS probes at the Moon: a spinning box, its axis along Y; the four long wires are shown short."""
    m = Craft("artemis")
    h, w = .255, .42
    outline = [(-w, -.24), (-.24, -w), (.24, -w), (w, -.24), (w, .24), (.24, w), (-.24, w), (-w, .24)]
    m.prism("darkgrey", outline, -h, h, .012)
    m.blanket("blackfoil", [(x * .97, z * .97) for x, z in outline], h - .02, h + .015, cell=.05, puff=.004, crumple=.006, seed=2)
    for k in range(4):
        a = TAU * k / 4
        with m.at(turn(a, "Y") @ move(0, 0, w + .012) @ turn(math.pi / 2, "X")):
            m.solar(.235, h - .012, 7, 9, gap=.005, thick=.006)
        with m.at(turn(a + TAU / 8, "Y") @ move(0, 0, .472)):
            m.box("silverfoil", (0, 0, 0), (.115, h - .03, .006), .003)
            m.lathe("alloy", [(.045, 0), (.045, .035), (.030, .045), (0, .045)], 28, (0, 0, .005), Z)
    for s in (-1, 1):
        for q in (-1, 1):
            with m.at(move(q * .23, s * (h + .024), 0) @ (turn(math.pi, "X") if s < 0 else turn(0, "X"))):
                m.solar(.145, .30, 4, 9, gap=.005, thick=.006)
        m.tube("white", (0, s * h, 0), (0, s * (h + .34), 0), .035, n=20)                       # sleeves of the axial booms
        m.pipe("alloy", [(0, s * (h + .3), 0), (0, s * 2.9, 0)], .006, 8)
        m.tube("darkgrey", (0, s * 2.9, 0), (0, s * 3.45, 0), .012, n=14)
    for k in range(4):                                                                         # wires with preamplifiers and spheres
        a = TAU * k / 4 + TAU / 8
        d = polar(1, a)
        end = 2.6
        m.pipe("alloy", [d * .47, d * end], .0025, 6)
        m.tube("steel", d * (end - .35), d * (end - .24), .018, n=16)
        m.ball("alloy", d * end, .04, 28)
    for d, reach, size in ((V((.92, 0, .38)), 2.0, .045), (V((-.92, 0, -.38)), 1.05, .06)):      # magnetometers
        root = V((d.x * .43, h - .05, d.z * .43))
        tip = V((d.x * (.43 + reach), h - .05, d.z * (.43 + reach)))
        m.tube("dark", root, tip, .013, n=14)
        for t in (.02, .5):
            m.box("steel", root.lerp(tip, t), (.028, .028, .028), .006)
        m.box("gold", tip, (size,) * 3, .010)
    for k, a in enumerate((.35, .85, 2.0, 3.5, 5.2)):                                            # particle detectors
        p = polar(.43, a, -.06)
        m.box("gold" if k % 2 else "white", p, (.05, .07, .05), .01)
        m.box("black", p + V((p.x, 0, p.z)).normalized() * .05, (.022, .045, .022), .004)
    m.lathe("white", [(.028, 0), (.028, .22), (.018, .26), (0, .27)], 24, (.11, h + .02, .33))   # antenna mast
    m.ring("alloy", (0, -h - .03, 0), .19, .012, Y, 48)
    for s in (-1, 1):
        thruster(m, (s * .30, 0, .45), (0, 0, 1), .016)
        thruster(m, (s * .05, -h - .02, .36), (0, -1, 0), .016)
    return m


CRAFT = {"chandra": chandra, "xmm_newton": xmm_newton, "tiangong": tiangong, "vanguard_1": vanguard_1, "danuri": danuri,
         "chandrayaan_2": chandrayaan_2, "artemis": artemis}
