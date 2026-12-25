"""Craft that had cards but no models: at work round Mars, watching the Sun, and those that only went past (docs/craft.md).

Metres. Round a planet +Y looks away from it and +Z along the flight; for craft of the Sun +Y looks at the Sun. Overall sizes come from
the pages of the agencies named in the cards, small fittings are placed by photographs and drawings. Where even the form is a
guess, modelNote of the card says so.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import math

from far import V, X, Y, Z, body, camera, corners, frame, mast, ngon, radiator, thruster, wing
from kit import TAU, Craft, aim, move, polar, turn


def star_eye(m, at, axis, size=.09):
    camera(m, at, axis, size * 3.2, size, "white")


def mro():
    """13.6 m across the wings, a 3 m dish above, the largest camera ever sent to another planet below."""
    m = Craft("mro")
    body(m, (.88, 1.05, .82), skin="amber", cell=.11, seed=41)
    m.box("alloy", (0, -1.08, 0), (1.05, .03, .98), .01)                                      # nadir deck
    m.quilt("amber", (.62, .30, .58), (0, 1.32, 0), cell=.09, crumple=.012, seed=42)
    for s in (-1, 1):                                                                         # wings lean back, 5.35 x 2.53 m each
        m.tube("steel", (s * .85, .10, -.1), (s * 1.18, .10, -.1), .10, n=24)
        with m.at(frame((s * 1.12, .10, -.1), (s, 0, 0), (0, math.cos(.62), -math.sin(.62)))):
            m.box("alloy", (.12, -.02, 0), (.10, .05, .30), .015)
            for z in (-.55, .55):
                m.pipe("alloy", [(.10, -.04, z * .4), (.33, -.04, z)], .028, 8)
            with m.at(move(.33 + 2.675, 0, 0)):
                m.solar(2.675, 1.265, 32, 15, back="darkgrey", gap=.012, thick=.022)
                for k in range(5):
                    m.box("grey", (-2.2 + 1.1 * k, -.055, 0), (.022, .014, 1.20), .004)
            for z in (-1, 1):
                m.lathe("white", [(.05, 0), (.05, .02), (0, .03)], 16, (5.60, .012, z * 1.05), Y)
    # The dish on two joints over the body.
    m.tube("white", (0, 1.55, -.05), (0, 2.12, -.15), .16, .12, n=28)
    m.box("steel", (0, 2.18, -.16), (.20, .16, .17), .03)
    m.tube("alloy", (-.30, 2.20, -.16), (.30, 2.20, -.16), .10, n=24)
    look = V((0, .80, -.60)).normalized()
    foot = V((0, 2.30, -.23))
    m.lathe("grey", [(.34, .02), (.26, .16), (.20, .30), (0, .30)][::-1], 40, foot, look)
    m.dish("white", foot + look * .12, look, 1.5, .42, ribs=0, n=96, back="grey")
    rim = foot + look * .54
    m.ring("alloy", rim, 1.50, .022, look, 96)
    for k in range(8):
        a = TAU * k / 8
        u = look.cross(X).normalized()
        d = X * math.cos(a) + u * math.sin(a)
        m.pipe("darkgrey", [foot + look * .10 + d * .30, foot + look * .27 + d * .9, rim + d * 1.46], .022, 7)
    for k in range(3):                                                                        # second mirror on its three legs
        a = TAU * k / 3 + .5
        d = X * math.cos(a) + look.cross(X).normalized() * math.sin(a)
        m.pipe("white", [foot + look * .30 + d * .92, foot + look * 1.35 + d * .12], .020, 8)
    m.lathe("white", [(0, 0), (.17, .03), (.20, .10), (.12, .22), (0, .24)], 40, foot + look * 1.32, look)
    m.lathe("white", [(.12, .16), (.10, .55), (.13, .60), (.09, .60), (0, .50)], 36, foot, look)
    # HiRISE: a 1.4 m tube with half a metre of mirror.
    m.lathe("silverfoil", [(0, 0), (.36, 0), (.38, .04), (.38, .55), (.36, .60), (.36, 1.28), (.34, 1.30), (.32, 1.30), (.31, .30), (0, .28)], 64, (.12, -1.10, .30), -Y)
    for t in (.10, .58, 1.26):
        m.ring("alloy", (.12, -1.10 - t, .30), .378, .016, Y, 64)
    for k in range(3):
        a = TAU * k / 3
        m.pipe("darkgrey", [(.12, -2.30, .30), V((.12 + math.cos(a) * .33, -2.36, .30 + math.sin(a) * .33))], .010, 6)
    m.lathe("black", [(0, 0), (.09, 0), (.09, .06), (0, .07)], 28, (.12, -2.27, .30), -Y)
    m.lathe("glass", [(0, .29), (.30, .295)][::-1], 48, (.12, -1.10, .30), -Y)
    radiator(m, (.56, -1.45, .30), (.26, .22), X, 9)
    camera(m, (-.52, -1.10, .52), -Y, .48, .11, "blackfoil")                                   # CTX
    m.box("white", (-.58, -1.24, -.02), (.10, .10, .10), .02)                                 # MARCI
    m.lathe("glass", [(.05, 0), (.03, .03), (0, .04)], 24, (-.58, -1.34, -.02), -Y)
    m.tube("steel", (-.45, -1.10, -.55), (-.45, -1.26, -.55), .20, n=36)                       # CRISM on its turntable
    m.quilt("gold", (.20, .20, .22), (-.45, -1.48, -.55), cell=.06, crumple=.008, seed=43)
    camera(m, (-.45, -1.55, -.52), -Y, .34, .09, "black")
    radiator(m, (-.45, -1.48, -.80), (.16, .16), -Z, 6)
    for s in (-1, 1):                                                                         # MCS in its yoke
        m.box("alloy", (.72 + s * .15, -1.24, -.62), (.015, .16, .05), .006)
    m.box("white", (.72, -1.30, -.62), (.12, .10, .14), .02)
    for z in (-.68, -.56):
        m.lathe("black", [(.035, 0), (.035, .03), (0, .02)], 18, (.72, -1.40, z), -Y)
    m.lathe("white", [(.10, 0), (.10, .03), (.045, .06), (.045, .44), (0, .46)], 28, (.30, -1.10, -.72), -Y)   # relay antenna for the rovers
    for k in range(9):
        m.ring("copper", (.30, -1.18 - k * .036, -.72), .052, .005, Y, 24, 5)
    # Radar SHARAD: ten metres of tube across the flight.
    m.box("white", (0, -.86, -.98), (.42, .10, .13), .02)
    m.tube("cream", (-5.0, -.86, -1.00), (5.0, -.86, -1.00), .022, n=12)
    for k in range(-6, 7):
        m.ring("steel", (k * .78, -.86, -1.0), .025, .004, X, 14, 5)
    # Tail with the engines for the arrival.
    m.lathe("alloy", [(.60, 0), (.62, .02), (.62, .10), (.56, .12), (0, .12)], 64, (0, -.05, -.84), -Z)
    for k in range(6):
        p = V((math.cos(TAU * k / 6) * .44, math.sin(TAU * k / 6) * .44 - .05, -.98))
        m.nozzle(p, .025, .10, .22, "titanium", -Z, 28, 2)
    for k in range(6):
        p = V((math.cos(TAU * (k + .5) / 6) * .22, math.sin(TAU * (k + .5) / 6) * .22 - .05, -.98))
        m.nozzle(p, .010, .04, .09, "steel", -Z, 18, 1)
    for s in (-1, 1):
        star_eye(m, (s * .58, .95, -.80), (s * .5, .6, -.7), .07)
        radiator(m, (s * .50, .20, .85), (.30, .60), Z, 12)
    corners(m, (.88, 1.05, .82), .028, .8)
    return m


def mars_express():
    """A bus of 1.5 x 1.8 x 1.4 m, wings of four panels, and the radar's two booms of 20 m."""
    m = Craft("mars_express")
    body(m, (.75, .90, .70), skin="gold", cell=.085, seed=51)
    m.box("alloy", (0, -.93, 0), (.73, .018, .68), .008)
    for s in (-1, 1):
        wing(m, (s * .76, .05, 0), (s, 0, 0), (0, .80, .60), (1.12,) * 4, 1.28, (8, 10), .05, .52, "darkgrey")
        m.lathe("steel", [(.09, 0), (.09, .08), (.05, .10), (0, .10)], 28, (s * .74, .05, 0), (s, 0, 0))
    # Dish 1.6 m on the front face, fixed to the body.
    m.lathe("alloy", [(.22, 0), (.18, .10), (.14, .14), (0, .14)], 36, (0, .10, .70), Z)
    m.dish("white", (0, .10, .80), Z, .80, .20, n=80, back="grey", feed=.46)
    m.ring("alloy", (0, .10, 1.0), .80, .014, Z, 80)
    for k in range(6):
        a = TAU * k / 6
        m.pipe("darkgrey", [(math.cos(a) * .40, .10 + math.sin(a) * .40, .70), (math.cos(a) * .52, .10 + math.sin(a) * .52, .88)], .014, 6)
    # Instruments look down.
    camera(m, (-.34, -.94, .30), -Y, .42, .15, "blackfoil")                                    # HRSC, a stereo camera
    m.box("blackfoil", (-.34, -1.02, -.02), (.17, .09, .12), .02)
    camera(m, (.10, -.94, .34), -Y, .34, .10, "white")                                         # OMEGA
    camera(m, (.32, -.94, .34), -Y, .30, .08, "white")
    radiator(m, (.44, -1.12, .10), (.16, .18), X, 6)
    m.quilt("silverfoil", (.22, .16, .18), (.38, -1.10, -.34), cell=.06, crumple=.008, seed=52)  # PFS and its mirror
    m.lathe("black", [(.08, 0), (.08, .05), (.06, .01), (0, .01)], 28, (.38, -1.26, -.34), -Y)
    for k, (x, z) in enumerate(((-.10, -.44), (-.32, -.46))):                                  # SPICAM
        camera(m, (x, -.94, z), (0, -1, -.1), .26, .055, "gold" if k else "blackfoil")
    m.tube("steel", (.0, -.94, -.12), (.0, -1.06, -.12), .10, n=28)                            # ASPERA scanner
    m.box("white", (0, -1.12, -.12), (.10, .06, .10), .015)
    # MARSIS: a dipole of 40 m and a monopole of 7 m, folded fibre-glass tubes.
    for s in (-1, 1):
        m.box("white", (s * .55, -.78, -.76), (.16, .10, .07), .015)
        m.tube("cream", (s * .62, -.78, -.80), (s * 20.4, -.78, -.80), .019, n=10)
        for k in range(1, 13):
            m.ring("grey", (s * (.62 + k * 1.52), -.78, -.80), .021, .004, X, 12, 5)
    m.tube("cream", (0, -.90, -.80), (0, -7.9, -.80), .012, n=10)
    # Engine above, eight small ones at the corners.
    m.lathe("steel", [(.47, 0), (.47, .06), (.44, .07), (.42, .07), (.42, 0)], 64, (0, .90, 0), Y)
    m.bolts("steel", (0, .975, 0), Y, .445, 28, .007)
    m.nozzle((0, .92, 0), .05, .20, .36, "titanium", Y)
    for x in (-.60, .60):
        for z in (-.55, .55):
            m.nozzle((x, .92, z), .010, .035, .07, "steel", Y, 18, 1)
            m.nozzle((x * 1.1, .92, z), .010, .035, .07, "steel", Y, 18, 1)
    radiator(m, (0, .05, -.72), (.50, .42), -Z, 10)
    for s in (-1, 1):
        star_eye(m, (s * .30, .55, -.72), (s * .5, .3, -1), .06)
        m.lathe("white", [(.05, 0), (.05, .07), (.03, .11), (0, .12)], 20, (s * .62, .92 if s > 0 else -.95, .15), (0, s, 0))
    m.pipe("alloy", [(-.55, .92, .45), (-.62, 1.30, .55)], .012, 8)
    m.lathe("white", [(.05, 0), (.07, .04), (.07, .06), (0, .07)], 24, (-.62, 1.30, .55), Y)
    return m


def tgo():
    """A bus of 3.2 x 2 x 2 m lying along the flight, 17.5 m from tip to tip."""
    m = Craft("tgo")
    body(m, (1.0, 1.0, 1.55), skin="gold", cell=.13, seed=61)
    m.box("alloy", (0, -1.03, 0), (.98, .02, 1.50), .008)
    for s in (-1, 1):                                                                         # yoke and three panels
        m.lathe("steel", [(.13, 0), (.13, .12), (.07, .15), (0, .15)], 32, (s * 1.0, .10, -.2), (s, 0, 0))
        wing(m, (s * 1.05, .10, -.2), (s, 0, 0), (0, .85, .53), (2.20,) * 3, 2.35, (15, 16), .06, .95, "darkgrey")
    # Dish of 2.2 m on two joints.
    m.pipe("alloy", [(0, .98, .55), (0, 1.35, .60), (0, 1.62, .80)], .07, 16, bend=.15)
    m.box("steel", (0, 1.64, .82), (.14, .14, .14), .025)
    look = V((0, .72, .70)).normalized()
    foot = V((0, 1.70, .90))
    m.dish("white", foot, look, 1.10, .28, ribs=0, n=88, back="grey", feed=.66)
    m.ring("alloy", foot + look * .28, 1.10, .016, look, 88)
    for k in range(8):
        a = TAU * k / 8
        d = X * math.cos(a) + look.cross(X).normalized() * math.sin(a)
        m.pipe("darkgrey", [foot - look * .03 + d * .15, foot + look * .05 + d * .6, foot + look * .26 + d * 1.06], .016, 6)
    # In front the ring that held Schiaparelli, behind the engine.
    m.lathe("alloy", [(.62, 0), (.66, .03), (.66, .22), (.70, .24), (.70, .30), (.60, .30), (.60, 0)], 80, (0, 0, 1.55), Z)
    m.bolts("steel", (0, 0, 1.86), Z, .65, 36, .010)
    m.lathe("silverfoil", [(0, .02), (.60, .02)][::-1], 64, (0, 0, 1.56), Z)
    for k in range(3):
        a = TAU * k / 3 + .3
        m.box("steel", (math.cos(a) * .66, math.sin(a) * .66, 1.88), (.05, .05, .05), .012)
    m.lathe("silverfoil", [(.50, 0), (.46, .10), (.22, .16), (0, .16)], 56, (0, 0, -1.56), -Z)
    m.nozzle((0, 0, -1.72), .055, .24, .46, "titanium", -Z, 48)
    for x in (-.82, .82):
        for y in (-.82, .82):
            for d in (0, .12):
                m.nozzle((x, y - math.copysign(d, y), -1.58), .010, .04, .08, "steel", -Z, 18, 1)
    # Instruments below.
    m.tube("steel", (-.45, -1.04, .85), (-.45, -1.16, .85), .24, n=40)                         # CaSSIS turns under the craft
    with m.at(move(-.45, -1.34, .85) @ turn(.35, "Y")):
        m.box("grey", (0, 0, 0), (.20, .16, .28), .02)
        m.lathe("blackfoil", [(.10, 0), (.12, .02), (.12, .40), (.10, .42), (.09, .42), (.09, .1), (0, .1)], 40, (0, -.02, .12), (0, -1, .18))
        radiator(m, (-.22, 0, 0), (.13, .20), -X, 5)
    m.quilt("silverfoil", (.32, .16, .24), (.45, -1.21, .90), cell=.07, crumple=.008, seed=62)   # NOMAD
    for k in range(3):
        m.lathe("black", [(.04, 0), (.04, .04), (.03, .01), (0, .01)], 20, (.28 + k * .16, -1.38, .92), -Y)
    m.quilt("blackfoil", (.30, .17, .30), (.45, -1.22, .10), cell=.07, crumple=.008, seed=63)    # ACS
    for x, z in ((.30, .22), (.46, .22), (.60, .0)):
        camera(m, (x, -1.36, z), -Y, .14, .045, "white")
    m.box("white", (-.45, -1.20, .02), (.25, .15, .20), .02)                                   # FREND, a collar round the neutron counters
    m.lathe("darkgrey", [(.17, 0), (.17, .20), (.13, .22), (.13, .04), (0, .04)], 40, (-.45, -1.34, .02), -Y)
    m.lathe("white", [(.09, 0), (.09, .03), (.05, .06), (.05, .50), (0, .52)], 28, (0, -1.04, -.85), -Y)       # relay antenna for the rovers
    for k in range(10):
        m.ring("copper", (0, -1.13 - k * .04, -.85), .056, .005, Y, 24, 5)
    for s in (-1, 1):
        radiator(m, (s * 1.02, -.30, .85), (.48, .42), (s, 0, 0), 10)
        radiator(m, (s * 1.02, .20, -1.05), (.36, .40), (s, 0, 0), 8)
        star_eye(m, (s * .62, .98, -1.05), (s * .4, 1, -.3), .075)
        m.lathe("white", [(.05, 0), (.05, .08), (.03, .12), (0, .13)], 20, (s * .8, 1.01, 1.3), Y)
    return m


def hope():
    """A six-sided bus 2.37 m wide; three wings and the dish look the same way."""
    m = Craft("hope")
    m.blanket("gold", ngon(1.10, 6), -1.0, .78, cell=.11, puff=.012, crumple=.013, seed=71)
    m.prism("alloy", ngon(1.17, 6), -1.05, -.99, .01)
    m.prism("alloy", ngon(1.17, 6), .78, .84, .01)
    for k in range(6):
        p = V(polar(1., TAU * k / 6))
        corner = V(polar(1.12, TAU * (k + .5) / 6))
        m.tube("alloy", V((corner.x, -.98, corner.z)), V((corner.x, .78, corner.z)), .020, n=10)
        if k in (3, 5):
            radiator(m, p * .975 + Y * .05, (.42, .60), p, 12)
    for k in range(3):                                                                        # wings from the upper deck, 7.9 m from tip to tip
        d = V(polar(1., TAU * k / 3))
        wing(m, V((d.x * 1.00, .82, d.z * 1.00)), (d.x, 0, d.z), (0, 1, 0), (1.27, 1.27), 1.22, (9, 9), .05, .36, "darkgrey")
        m.box("steel", V((d.x * .98, .86, d.z * .98)), (.07, .06, .07), .015)
    m.lathe("silverfoil", [(.50, 0), (.46, .16), (.20, .26), (0, .26)], 48, (0, .84, 0), Y)
    m.dish("white", (0, 1.10, 0), Y, .92, .24, n=88, back="grey", feed=.52)
    m.ring("alloy", (0, 1.34, 0), .92, .014, Y, 88)
    for k in range(6):
        d = V(polar(1., TAU * k / 6))
        m.pipe("darkgrey", [V((d.x * .42, .90, d.z * .42)), V((d.x * .62, 1.19, d.z * .62))], .014, 6)
    # Three instruments on one side: camera, infrared and ultraviolet spectrometers.
    with m.at(turn(TAU / 6, "Y")):
        m.box("alloy", (0, -.12, 1.00), (.54, .60, .02), .008)
        m.quilt("blackfoil", (.16, .14, .14), (-.30, .20, 1.16), cell=.05, crumple=.006, seed=72)   # EXI
        for s in (-1, 1):
            camera(m, (-.30 + s * .075, .20, 1.29), Z, .16, .045, "white")
        m.quilt("silverfoil", (.18, .20, .16), (.26, .16, 1.18), cell=.055, crumple=.006, seed=73)  # EMIRS and its mirror
        m.lathe("black", [(.09, 0), (.09, .06), (.07, .01), (0, .01)], 32, (.26, .18, 1.34), Z)
        m.box("grey", (0, -.42, 1.18), (.38, .16, .16), .02)                                        # EMUS
        m.box("black", (.10, -.40, 1.345), (.15, .07, .006), .003)
        camera(m, (-.22, -.42, 1.34), Z, .12, .06, "grey")
        for s in (-1, 1):
            star_eye(m, (s * .62, .55, .82), (s * .7, .6, .6), .065)
    m.lathe("steel", [(.48, 0), (.48, .07), (.44, .08), (.44, 0)], 64, (0, -1.05, 0), -Y)
    for k in range(6):
        m.nozzle(polar(.72, TAU * (k + .5) / 6, -1.07), .022, .085, .19, "titanium", -Y, 26, 2)
    for k in range(4):
        d = V(polar(1.06, TAU * k / 4 + .3))
        thruster(m, V((d.x, -.90, d.z)), V((d.x, -.6, d.z)).normalized(), .028)
        thruster(m, V((d.x, .66, d.z)), V((d.x, .5, d.z)).normalized(), .028)
    m.lathe("white", [(.045, 0), (.045, .07), (.03, .10), (0, .11)], 20, (.75, .84, -.30), Y)
    return m


def nozomi():
    """Eight sides 1.6 m across, 0.58 m high; wings to 6.2 m, a mesh dish above, masts for fields and particles."""
    m = Craft("nozomi")
    m.blanket("gold", ngon(.86, 8), -.29, .29, cell=.075, puff=.010, crumple=.011, seed=81)
    for y in (-.31, .30):
        m.prism("alloy", ngon(.88, 8), y, y + .02, .006)
    for s in (-1, 1):
        wing(m, (s * .82, .12, 0), (s, 0, 0), (0, 1, 0), (.94, .94), 1.05, (8, 9), .04, .30, "grey")
    m.lathe("alloy", [(.20, 0), (.16, .12), (0, .12)], 32, (0, .32, 0), Y)
    m.dish("copper", (0, .44, 0), Y, .80, .22, ribs=16, n=72, feed=.46)
    m.nozzle((0, -.31, 0), .045, .17, .32, "titanium")
    mast(m, (-.3, -.1, -.80), (-.3, -.1, -5.8), .10, "alloy", bays=22)                          # magnetometer
    m.pipe("alloy", [(.35, .1, .80), (.55, .1, 1.85)], .018, 8)
    m.box("white", (.56, .1, 1.90), (.08, .06, .08), .012)
    for k in range(4):                                                                         # wire antennas, cut short: the real ones ran 25 m each
        d = V(polar(1., TAU * (k + .5) / 4))
        m.tube("steel", d * .80, d * 1.02, .045, n=20)
        m.tube("steel", d * 1.02, d * 5.0, .004, n=6)
        m.ball("alloy", d * 5.0, .03, 16)
    camera(m, (.32, -.10, .74), (.35, -.3, 1), .22, .06, "blackfoil")
    for k in range(8):
        d = V(polar(.80, TAU * (k + .5) / 8))
        if k % 2:
            radiator(m, V((d.x * 1.0, 0, d.z * 1.0)), (.22, .20), V((d.x, 0, d.z)).normalized(), 5)
        else:
            thruster(m, V((d.x * 1.02, -.18, d.z * 1.02)), V((d.x, 0, d.z)).normalized(), .022)
    return m


def marco():
    """A case of 36.6 x 24.3 x 11.8 cm: two wings and a flat antenna instead of a dish."""
    m = Craft("marco")
    m.box("blackfoil", (0, 0, 0), (.122, .183, .059), .004)
    for s in (-1, 1):
        for y in (-.182, .182):
            m.box("alloy", (s * .121, y * .5, .0585), (.003, .092, .003), .001)
        m.pipe("alloy", [(s * .122, .10, 0), (s * .150, .10, 0)], .006, 8)
        with m.at(frame((s * .150, .10, 0), (s, 0, 0), (0, 1, 0)) @ move(.153, 0, 0)):
            m.solar(.150, .100, 6, 3, back="gold", gap=.004, thick=.002)
    # The reflecting plate on its hinges and the feed that lights it.
    with m.at(move(0, -.175, .075) @ turn(.42, "X")):
        for k in (-1, 0, 1):
            m.box("white", (k * .204, 0, .175), (.100, .0015, .168), .001)
            for i in range(9):
                for j in range(15):
                    m.box("copper", (k * .204 - .088 + i * .022, .002, .018 + j * .0225), (.0075, .0006, .0078), 0)
    m.box("gold", (0, .02, .062), (.085, .055, .003), .001)
    for k in range(4):
        m.box("copper", (-.06 + k * .04, .02, .0655), (.014, .040, .0006), 0)
    m.pipe("yellow", [(-.10, -.183, -.02), (-.10, -.30, -.02), (.10, -.30, -.02), (.10, -.183, -.02)], .003, 8, bend=.04)   # loop antenna
    m.lathe("glass", [(.012, 0), (.008, .004), (0, .005)], 20, (.07, .12, .059), Z)
    m.lathe("black", [(.018, 0), (.018, .012), (.014, .004), (0, .004)], 24, (-.07, .13, .059), Z)
    for k in range(4):
        m.nozzle((-.06 + .04 * k, .184, -.03), .0015, .005, .008, "steel", Y, 14, 1)
    return m


# ----- the Sun's observatories: +Y looks at the Sun ------------------------------------------------------------------------------

def imap():
    """A drum 2.44 m across that turns four times a minute, panels to the Sun, ten instruments round the sides."""
    m = Craft("imap")
    h = .42
    for y in (-h, h - .03):
        m.prism("alloy", ngon(1.22, 12), y, y + .03, .006)
    m.lathe("grey", [(.46, -h), (.46, h)], 56)
    for k in range(6):                                                                        # six open bays
        a = TAU * k / 6
        d = V(polar(1., a))
        with m.at(turn(a, "Y")):
            m.box("alloy", (0, 0, .82), (.012, h - .03, .36), .003)
    for s in (-1, 1):                                                                         # two mirrored fields of cells on the upper deck
        rim = [V(polar(1.16, s * (.16 + (math.pi - .32) * i / 9), h + .02)) for i in range(10)]
        core = [V(polar(.36, s * (.45 + (math.pi - .90) * i / 9), h + .02)) for i in range(10)]
        for i in range(9):
            m.sheet("darkgrey", [core[i], core[i + 1], rim[i + 1], rim[i]][::s], .010)
            for t in range(6):
                q = [core[i].lerp(rim[i], (t + .05) / 6), core[i + 1].lerp(rim[i + 1], (t + .05) / 6), core[i + 1].lerp(rim[i + 1], (t + .94) / 6), core[i].lerp(rim[i], (t + .94) / 6)]
                mid = sum(q, V()) / 4
                m.sheet("cells", [mid + (p - mid) * .95 + Y * .009 for p in q][::s], .003)
    m.lathe("white", [(.09, 0), (.09, .16), (.05, .24), (0, .25)], 28, (0, h, 0), Y)               # low gain antenna
    for x in (-.24, .24):
        camera(m, (x, h - .02, 0), Y, .16, .05, "gold")
    skins = ("gold", "blackfoil", "silverfoil", "gold", "blackfoil", "silverfoil")
    for k in range(6):
        with m.at(turn(TAU * (k + .5) / 6, "Y")):
            if k in (0, 3):                                                                    # Ultra: wide slits
                m.quilt(skins[k], (.34, .30, .24), (0, 0, .88), cell=.075, crumple=.009, seed=90 + k)
                m.box("black", (0, 0, 1.125), (.27, .13, .006), .003)
                for i in range(9):
                    m.box("copper", (-.24 + i * .06, 0, 1.135), (.004, .13, .012), .001)
            elif k in (1, 4):                                                                  # Hi: a round collimator
                m.quilt(skins[k], (.30, .28, .20), (0, 0, .84), cell=.075, crumple=.009, seed=90 + k)
                m.lathe("grey", [(.25, 0), (.25, .14), (.21, .16), (.20, .05), (0, .05)], 48, (0, .02, 1.02), Z)
                m.lathe("black", [(0, .06), (.20, .06)][::-1], 40, (0, .02, 1.02), Z)
            elif k == 2:                                                                       # Lo on its pivot
                for s in (-1, 1):
                    m.box("alloy", (s * .36, 0, .92), (.02, .26, .12), .008)
                m.tube("steel", (-.36, 0, .95), (.36, 0, .95), .035, n=18)
                m.lathe("silverfoil", [(.25, 0), (.28, .04), (.28, .20), (.24, .26), (.20, .26), (.18, .10), (0, .10)], 48, (0, 0, .88), (0, -.25, 1))
            else:                                                                             # IDEX: a target for dust
                m.quilt(skins[k], (.32, .26, .16), (0, 0, .80), cell=.075, crumple=.009, seed=90 + k)
                m.lathe("gold", [(.30, 0), (.30, .22), (.28, .23), (.27, .22), (.27, .04), (0, .04)], 56, (0, 0, .95), Z)
    mast(m, (.35, -.05, -1.08), (.85, -.05, -3.45), .014, "white")
    for t in (.70, 1.):
        m.box("gold", V((.35, -.05, -1.08)).lerp(V((.85, -.05, -3.45)), t), (.045, .045, .045), .012)
    m.lathe("alloy", [(.46, 0), (.40, .18), (.47, .22), (.47, .26), (.38, .26), (.36, .1), (0, .1)], 56, (0, -h, 0), -Y)
    m.lathe("copper", [(.05, 0), (.12, .26), (.11, .26), (.04, .02), (0, .02)], 36, (0, -h - .1, 0), -Y)     # medium gain horn
    for s in (-1, 1):
        star_eye(m, (s * .72, -h, .2), (s * .2, -1, 0), .06)
        thruster(m, (s * 1.16, .25, .35), (s, 0, 0), .024)
        thruster(m, (s * 1.16, -.25, .35), (s, 0, 0), .024)
    return m


def aditya():
    """ISRO's small bus with the coronagraph lying on its deck, two wings and a boom of 6 m."""
    m = Craft("aditya_l1")
    body(m, (.45, .31, .45), skin="gold", cell=.065, seed=101)
    m.box("alloy", (0, 0, -.48), (.50, .36, .02), .008)
    for s in (-1, 1):
        wing(m, (s * .47, .12, 0), (s, 0, 0), (0, 1, 0), (1.20, 1.20), .81, (10, 7), .04, .30, "darkgrey")
    # VELC: a long box whose door opens to the Sun.
    m.quilt("gold", (.35, .82, .27), (0, .30, .74), cell=.075, crumple=.010, seed=102)
    m.box("alloy", (0, 1.14, .74), (.33, .02, .25), .008)
    m.lathe("blackfoil", [(.17, 0), (.17, .16), (.15, .17), (.13, .16), (.13, .02), (0, .02)], 44, (.05, 1.15, .74), Y)
    with m.at(move(.05, 1.30, .56) @ turn(-1.9, "X")):
        m.lathe("alloy", [(0, 0), (.18, 0), (.18, .012), (0, .014)], 40, (0, 0, .18), Y)
    radiator(m, (0, .30, 1.03), (.28, .60), Z, 14)
    camera(m, (-.33, .32, -.20), Y, .62, .11, "white")                                         # SUIT
    m.box("white", (.30, .40, -.18), (.09, .10, .11), .015)                                    # X-ray spectrometers
    for z in (-.23, -.13):
        m.lathe("steel", [(.025, 0), (.025, .03), (.018, .005), (0, .005)], 18, (.30, .50, z), Y)
    m.quilt("silverfoil", (.10, .09, .10), (-.05, .40, -.30), cell=.045, crumple=.005, seed=103)  # ASPEX
    m.lathe("alloy", [(.12, 0), (.12, .07), (.07, .11), (0, .11)], 32, (-.05, .49, -.30), Y)
    m.lathe("copper", [(.08, 0), (.08, .10), (.05, .14), (0, .14)], 28, (.12, .31, -.02), Y)       # PAPA
    mast(m, (.40, -.10, -.50), (1.1, -.25, -6.4), .055, "cream", bays=26)                       # magnetometer boom
    for t in (.5, 1.):
        m.box("white", V((.40, -.10, -.50)).lerp(V((1.1, -.25, -6.4)), t), (.07, .06, .07), .012)
    m.dish("white", (0, -.36, .10), -Y, .32, .08, n=56, feed=.20)
    m.nozzle((-.30, -.32, -.30), .025, .09, .18, "titanium")
    for x in (-.40, .40):
        for z in (-.40, .40):
            m.nozzle((x, -.32, z), .007, .025, .05, "steel", (0, -1, 0), 16, 1)
    star_eye(m, (.44, -.10, .20), (1, -.4, .2), .055)
    star_eye(m, (-.44, -.10, .20), (-1, -.4, .2), .055)
    return m


def gaia():
    """The 10 m shade of twelve petals; cells on its sunny side, both telescopes in the tent behind it."""
    m = Craft("gaia")
    n, r0, r1 = 12, 1.55, 5.1
    for k in range(n):
        a, b = TAU * (k - .5) / n, TAU * (k + .5) / n
        p = [V(polar(r0, a)), V(polar(r0, b)), V(polar(r1 / math.cos(math.pi / n) * .985, b)), V(polar(r1 / math.cos(math.pi / n) * .985, a))]
        mid = sum(p, V()) / 4
        q = [mid + (c - mid) * .985 for c in p]
        m.sheet("silverfoil", [c + Y * .03 for c in q], .006)
        m.sheet("amber", [c - Y * .06 for c in q][::-1], .006)
        for c, d in ((q[0], q[3]), (q[1], q[2]), (q[3], q[2])):
            m.pipe("darkgrey", [c - Y * .015, d - Y * .015], .022, 7)
        d = V(polar(1., TAU * k / n))
        m.pipe("alloy", [d * r0 - Y * .02, d * r1 * .99 - Y * .02], .018, 7)
        if k % 2 == 0:                                                                        # six panels
            with m.at(frame(d * 1.72 + Y * .055, d, (0, 1, 0)) @ move(1.05, 0, 0)):
                m.solar(1.02, .47, 12, 6, back="grey", gap=.010, thick=.010)
    m.lathe("alloy", [(1.58, 0), (1.58, .06), (1.50, .08), (0, .08)], 72, (0, 0, 0), Y)            # service module under the Sun
    m.prism("silverfoil", ngon(1.48, 12), .08, .42, .03, top=ngon(1.30, 12))
    for k in range(4):
        with m.at(turn(TAU * (k + .5) / 4, "Y")):
            m.box("white", (0, .435, .85), (.28, .008, .20), .004)
    m.lathe("steel", [(.60, 0), (.60, .10), (.55, .11), (.55, 0)], 64, (0, .42, 0), Y)
    m.lathe("white", [(.42, 0), (.44, .03), (.38, .10), (0, .16)], 48, (0, .44, 0), Y)               # phased-array antenna
    for k in range(4):
        m.nozzle(polar(1.05, TAU * k / 4, .43), .008, .035, .07, "steel", Y, 18, 1)
    m.blanket("blackfoil", ngon(1.55, 12), -2.35, -.12, top=ngon(1.62, 12), cell=.16, puff=.014, crumple=.014, seed=111)
    m.prism("silverfoil", ngon(1.56, 12), -2.40, -2.34, .02)
    for s in (0, 1):                                                                          # two lines of sight 106.5 degrees apart
        a = s * math.radians(106.5)
        with m.at(turn(a, "Y") @ move(0, -1.35, 1.50)):
            m.box("grey", (0, 0, 0), (.80, .34, .07), .02)
            m.box("black", (0, 0, .066), (.73, .27, .008), .004)
            for i in (-1, 1):
                m.box("silverfoil", (0, i * .34, .16), (.80, .012, .14), .004)
    with m.at(turn(math.radians(233), "Y")):
        radiator(m, (0, -1.3, 1.56), (.55, .75), Z, 16)                                       # cools the largest camera in space
    return m


def solar_1():
    """The box of NOAA's sentinel: wings, a coronagraph and wind instruments towards the Sun, a boom behind."""
    m = Craft("solar_1")
    body(m, (.55, .50, .55), skin="silverfoil", cell=.075, seed=121)
    m.box("alloy", (0, .52, 0), (.60, .02, .60), .008)
    for s in (-1, 1):
        wing(m, (s * .58, .25, 0), (s, 0, 0), (0, 1, 0), (1.05, 1.05), 1.10, (9, 9), .04, .28, "darkgrey")
    camera(m, (-.25, .54, .22), Y, .78, .15, "blackfoil")                                      # CCOR-2
    m.box("white", (-.25, .62, -.02), (.16, .08, .10), .012)
    m.quilt("gold", (.13, .10, .12), (.28, .64, .26), cell=.05, crumple=.006, seed=122)          # solar wind
    m.lathe("alloy", [(.09, 0), (.09, .06), (.05, .09), (0, .09)], 32, (.28, .74, .26), Y)
    m.box("grey", (.28, .62, -.22), (.10, .09, .16), .012)                                     # fast ions
    for z in (-.29, -.15):
        camera(m, (.28, .70, z), (.5, 1, 0), .12, .035, "white")
    mast(m, (0, -.20, -.56), (0, -.35, -4.2), .018, "white")
    for t in (.68, 1.):
        m.box("gold", V((0, -.20, -.56)).lerp(V((0, -.35, -4.2)), t), (.05, .05, .05), .012)
    m.dish("white", (0, -.60, 0), -Y, .38, .09, n=60, feed=.22)
    m.tube("steel", (0, -.50, 0), (0, -.60, 0), .07, n=20)
    for s in (-1, 1):
        star_eye(m, (s * .40, -.40, .50), (s * .4, -.5, 1), .055)
        radiator(m, (s * .57, -.12, 0), (.40, .28), (s, 0, 0), 8)
    corners(m, (.55, .50, .55), .022, -.4)
    return m


# ----- small ones ----------------------------------------------------------------------------------------------------------------

def shinen():
    """UNITEC-1: a cube of 35 cm built by universities, cells on its sides."""
    m = Craft("shinen")
    r = .175
    m.box("alloy", (0, 0, 0), (r - .006, r - .006, r - .006), .004)
    for d, t in ((X, None), (-X, None), (Z, None), (-Z, None), (Y, None)):
        with m.at(move(d * (r - .003)) @ aim(d)):
            m.solar(r - .022, r - .022, 5, 5, back="black", gap=.005, thick=.002)
    for sx in (-1, 1):
        for sz in (-1, 1):
            m.box("alloy", (sx * (r - .006), 0, sz * (r - .006)), (.008, r, .008), .002)
    m.lathe("alloy", [(.12, 0), (.12, .015), (.11, .016), (.11, 0)], 48, (0, -r + .004, 0), -Y)
    m.box("white", (.06, r + .006, .06), (.035, .006, .035), .002)
    m.lathe("glass", [(.016, 0), (.012, .006), (0, .009)], 24, (-.07, -r + .004, .13), -Y)
    return m


def minerva():
    """The hopper that missed Itokawa: sixteen sides, 12 cm across, 10 cm high."""
    m = Craft("minerva")
    m.prism("darkgrey", ngon(.058, 16), .008, .100, .001)
    for y in (.006, .098):
        m.prism("alloy", ngon(.060, 16), y, y + .003, .0006)
    for k in range(16):
        a = TAU * k / 16
        with m.at(turn(a, "Y") @ move(0, .054, .0573) @ turn(math.pi / 2, "X")):
            m.solar(.0095, .040, 1, 4, back="black", gap=.0016, thick=.0006)
    for y, s in ((.101, 1), (.006, -1)):
        for k in range(16):
            p = V(polar(.056, TAU * k / 16, y))
            m.tube("steel", p, p + Y * s * .0075, .0009, n=8)
        for k in range(3):
            with m.at(move(V(polar(.026, TAU * k / 3, y + s * .0004))) @ (turn(0, "X") if s > 0 else turn(math.pi, "X"))):
                m.solar(.014, .014, 2, 2, back="black", gap=.0014, thick=.0006)
    for k in (0, 1, 8):
        a = TAU * k / 16
        m.lathe("glass", [(.004, 0), (.003, .002), (0, .003)], 16, polar(.0585, a, .060), polar(1., a))
    return m


CRAFT = {
    "mro": mro, "mars_express": mars_express, "tgo": tgo, "hope": hope, "nozomi": nozomi, "marco": marco,
    "imap": imap, "aditya_l1": aditya, "gaia": gaia, "solar_1": solar_1, "shinen": shinen, "minerva": minerva,
}
