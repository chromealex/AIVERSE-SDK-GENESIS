#!/usr/bin/env python3
"""Verenitsa, the city that hangs in the clouds of Eola (docs/eola.md): seven lifting hulls in an arc, terraces hung under each, bridges between.

    python3 tools/eola/city.py shot OUT_FOLDER VIEW [WIDTH HEIGHT SAMPLES]     # needs bpy; OUT_FOLDER/env.hdr from sky.cpp if it is there
    python3 tools/eola/city.py plan                                            # numbers: volumes, lift, weight each hull may carry

Metres; +X east along the arc, +Y north, +Z up; zero is the level where the air has 1.3 bar. All shapes come from numbers, nothing is loaded.
"""
import math
import random
import sys

# x, y, z of the middle of a hull, its radius and half its height, how many terraces hang under it.
HULLS = [(-1130, 250, -46, 95, 44, 2), (-830, 118, -22, 130, 58, 3), (-452, 30, 4, 170, 74, 3), (0, 0, 30, 210, 92, 4),
         (452, 30, 8, 170, 74, 3), (830, 118, -26, 130, 58, 3), (1130, 250, -40, 95, 44, 2)]
GORES = 28
VIEWS = {   # eye, what it looks at, field of view across in degrees
    "arrival": ((-1230, -900, 30), (60, 90, -50), 62),
    "terrace": ((-349, -72, -66.1), (0, -20, -46), 74),
    "below": ((-420, -760, -520), (120, 40, -40), 62),
}


def deck(h, k):
    """Terrace k of hull h: z of its floor, outer and inner radius. They step in downwards, so each has open sky over its rim."""
    x, y, z, r, half, n = h
    return z - half * .62 - 26 - k * 21, r * (.86 - .17 * k), r * (.86 - .17 * k) - r * .30


def plan():
    total = 0
    for h in HULLS:
        volume = 4 / 3 * math.pi * h[3] ** 2 * h[4] * .93
        lift = volume * 1.57 * (1 - 4 / 28.9)        # helium in air of 1.3 bar and 15 C
        total += lift
        print(f"radius {h[3]} m, volume {volume/1e6:.1f} mln m3, lifts {lift/1e6:.1f} thousand t, terraces {sum(math.pi*(deck(h,k)[1]**2-deck(h,k)[2]**2) for k in range(h[5]))/1e4:.1f} ha")
    print(f"together {total/1e6:.0f} thousand t")


def build():
    import bpy
    from mathutils import Matrix, Vector
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    luck = random.Random(7)

    def stuff(name, colour, rough=.6, metal=0., bump=0., scale=1., vary=.0, emit=0., vary_scale=.08):
        m = bpy.data.materials.new(name)
        m.use_nodes = True
        t, b = m.node_tree, m.node_tree.nodes["Principled BSDF"]
        b.inputs["Base Color"].default_value = (*colour, 1)
        b.inputs["Roughness"].default_value = rough
        b.inputs["Metallic"].default_value = metal
        if emit:
            b.inputs["Emission Color"].default_value = (*colour, 1)
            b.inputs["Emission Strength"].default_value = emit
        if vary or bump:
            at = t.nodes.new("ShaderNodeNewGeometry")
            n = t.nodes.new("ShaderNodeTexNoise")
            n.inputs["Scale"].default_value = vary_scale
            n.inputs["Detail"].default_value = 9
            t.links.new(at.outputs["Position"], n.inputs["Vector"])
            if vary:
                ramp = t.nodes.new("ShaderNodeValToRGB")
                ramp.color_ramp.elements[0].position, ramp.color_ramp.elements[1].position = .36, .66
                ramp.color_ramp.elements[0].color = (*[c * (1 - vary) for c in colour], 1)
                ramp.color_ramp.elements[1].color = (*[min(1, c * (1 + vary)) for c in colour], 1)
                t.links.new(n.outputs["Fac"], ramp.inputs["Fac"])
                t.links.new(ramp.outputs["Color"], b.inputs["Base Color"])
            if bump:
                f = t.nodes.new("ShaderNodeTexNoise")
                f.inputs["Scale"].default_value = scale
                f.inputs["Detail"].default_value = 6
                t.links.new(at.outputs["Position"], f.inputs["Vector"])
                u = t.nodes.new("ShaderNodeBump")
                u.inputs["Strength"].default_value = bump
                u.inputs["Distance"].default_value = .3
                t.links.new(f.outputs["Fac"], u.inputs["Height"])
                t.links.new(u.outputs["Normal"], b.inputs["Normal"])
        return m

    skin = [stuff("skin a", (.15, .29, .25), .5, .35, .25, .6, .42, vary_scale=.03), stuff("skin b", (.21, .36, .30), .55, .3, .25, .6, .38, vary_scale=.03),
            stuff("skin c", (.33, .17, .08), .45, .6, .25, .6, .4, vary_scale=.04)]
    rib = stuff("rib", (.10, .075, .05), .5, .5)
    wood = stuff("deck wood", (.20, .115, .06), .7, 0, .3, 2.5, .35, vary_scale=.4)
    stone = stuff("wall", (.44, .33, .23), .85, 0, .3, 1.5, .25, vary_scale=.12)
    dark = stuff("wall dark", (.13, .15, .17), .8, 0, .3, 1.5, .25, vary_scale=.12)
    roof = stuff("roof", (.11, .22, .21), .5, .4, .2, 1.2, .35, vary_scale=.15)
    leaf = stuff("green", (.045, .10, .025), .9, 0, 1., .9, .6, vary_scale=.3)
    lamp = stuff("lamp", (1., .56, .20), .5, emit=5)
    glass = stuff("glass", (.03, .045, .05), .08, .2)
    sail = stuff("sail", (.50, .30, .12), .9, 0, .2, .5, .25, vary_scale=.03)

    parts = {}

    def mesh(m, verts, faces):
        v, f = parts.setdefault(m.name, (m, [], []))[1:]
        k = len(v)
        v.extend(verts)
        f.extend(tuple(i + k for i in q) for q in faces)

    def box(m, at, size, turn=0.):
        c, s = math.cos(turn), math.sin(turn)
        a, b, h = size[0] / 2, size[1] / 2, size[2]
        v = [(at[0] + x * c - y * s, at[1] + x * s + y * c, at[2] + z) for z in (0, h) for x, y in ((-a, -b), (a, -b), (a, b), (-a, b))]
        mesh(m, v, [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)])

    def rod(m, a, b, r, n=6):
        a, b = Vector(a), Vector(b)
        q = (b - a).to_track_quat("Z", "Y").to_matrix()
        ring = [q @ Vector((r * math.cos(i * 2 * math.pi / n), r * math.sin(i * 2 * math.pi / n), 0)) for i in range(n)]
        mesh(m, [tuple(a + p) for p in ring] + [tuple(b + p) for p in ring], [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)])

    def lathe(m, at, line, n=96, share=(0, 1)):
        whole = share == (0, 1)
        steps = n if whole else n + 1
        v = [(at[0] + r * math.cos(t), at[1] + r * math.sin(t), at[2] + z) for i in range(steps) for t in [2 * math.pi * (share[0] + (share[1] - share[0]) * i / n)] for r, z in line]
        k = len(line)
        mesh(m, v, [(i * k + j, ((i + 1) % steps) * k + j, ((i + 1) % steps) * k + j + 1, i * k + j + 1) for i in range(n) for j in range(k - 1)])

    def ball(m, at, r, squash=.8):
        a, b = 9, 6
        v = []
        for j in range(b + 1):
            for i in range(a):
                p, t = math.pi * j / b, 2 * math.pi * i / a
                q = r * (.75 + .5 * luck.random())
                v.append((at[0] + q * math.sin(p) * math.cos(t), at[1] + q * math.sin(p) * math.sin(t), at[2] + q * squash * math.cos(p)))
        mesh(m, v, [(j * a + i, (j + 1) * a + i, (j + 1) * a + (i + 1) % a, j * a + (i + 1) % a) for j in range(b) for i in range(a)])

    def crown(at, r, leaves=520):
        """A tree's crown: boughs, and leaves in clumps at their ends."""
        clumps = [Vector((luck.gauss(0, .5), luck.gauss(0, .5), luck.gauss(.1, .38))) * r for _ in range(11)]
        for q in clumps:
            rod(wood, (at[0], at[1], at[2] - r * .8), tuple(Vector(at) + q), .035, 4)
        for i in range(leaves):
            p = Vector(at) + clumps[i % 11] + Vector([luck.gauss(0, .2) * r for _ in range(3)])
            a, b = Vector([luck.gauss(0, 1) for _ in range(3)]).normalized() * .15, Vector([luck.gauss(0, 1) for _ in range(3)]).normalized() * .08
            mesh(leaf, [tuple(p - a), tuple(p + b), tuple(p + a), tuple(p - b)], [(0, 1, 2, 3)])

    for number, h in enumerate(HULLS):
        x, y, z, r, half, n = h

        def shape(t, u):
            """Hull: t round it 0..1, u from the lower pole 0 to the upper 1. The cloth swells between the ribs."""
            p = math.pi * u
            swell = 1 + .030 * abs(math.sin(math.pi * t * GORES)) ** .7 * math.sin(p)
            flat = half * (.80 if u < .5 else 1.08)
            return (x + r * math.sin(p) ** .82 * swell * math.cos(2 * math.pi * t), y + r * math.sin(p) ** .82 * swell * math.sin(2 * math.pi * t), z - flat * math.cos(p) * (1 + .02 * (swell - 1) / .03))

        for g in range(GORES):
            m = skin[2] if g % 7 == number % 7 else skin[(g * 5 + number) % 3 == 0]
            side, up = 8, 40
            v = [shape((g + i / side) / GORES, j / up) for j in range(up + 1) for i in range(side + 1)]
            mesh(m, v, [(j * (side + 1) + i, j * (side + 1) + i + 1, (j + 1) * (side + 1) + i + 1, (j + 1) * (side + 1) + i) for j in range(up) for i in range(side)])
            for j in range(2, up - 2):
                rod(rib, shape(g / GORES, j / up), shape(g / GORES, (j + 1) / up), .9, 5)
        for u in (.30, .5, .68):    # hoops
            q = [shape(i / (GORES * 4), u) for i in range(GORES * 4)]
            for i in range(len(q)):
                rod(rib, q[i], q[(i + 1) % len(q)], .8 if u != .5 else 1.8, 5)
        q = shape(0, 1)
        lathe(roof, (x, y, q[2] - 1), [(r * .12, 0), (r * .12, 5), (r * .09, 9), (0, 13)], 32)
        rod(rib, (x, y, q[2] + 10), (x, y, q[2] + 10 + r * .22), .7)

        for k in range(n):
            top, wide, inner = deck(h, k)
            lathe(wood, (x, y, top), [(inner, 0), (wide, 0)], 120)
            lathe(rib, (x, y, top), [(wide, 0), (wide + .8, .2), (wide + .8, -2.6), (wide - 5, -5.5), (inner + 3, -5.5), (inner, 0)], 120)
            for i in range(120):      # rail and its lamps
                t, w = 2 * math.pi * i / 120, 2 * math.pi * (i + 1) / 120
                a, b = [(x + wide * math.cos(s), y + wide * math.sin(s)) for s in (t, w)]
                rod(rib, (*a, top), (*a, top + 1.2), .07, 4)
                rod(wood, (*a, top + 1.2), (*b, top + 1.2), .09, 4)
                rod(rib, (*a, top + .65), (*b, top + .65), .03, 4)
                if i % 5 == 0:
                    rod(rib, (*a, top), (*a, top + 4.2), .10, 5)
                    ball(lamp, (*a, top + 4.4), .38, 1)
            for i in range(56):       # beams under the floor, a pipe and lamps between them
                t = 2 * math.pi * i / 56
                c, q = math.cos(t), math.sin(t)
                mid = (wide + inner) / 2
                box(rib, (x + mid * c, y + mid * q, top - 7), (wide - inner - 6, .7, 1.6), t)
                w = t + 2 * math.pi / 56
                for e in (.3, .62):
                    g = inner + (wide - inner) * e
                    rod(roof if e < .5 else rib, (x + g * c, y + g * q, top - 7.6), (x + g * math.cos(w), y + g * math.sin(w), top - 7.6), .45)
                if i % 4 == 0:
                    ball(lamp, (x + mid * c, y + mid * q, top - 7.8), .4, 1)
            for i in range(28):       # what it hangs on: to the hoop of the hull, or to the terrace above
                t = 2 * math.pi * (i + .5) / 28
                up = shape((i + .5) / 28, .5 if k == 0 else 0)
                if k:
                    z2, r2, _ = deck(h, k - 1)
                    up = (x + (r2 - 6) * math.cos(t), y + (r2 - 6) * math.sin(t), z2 - 5)
                low = (x + (wide - 1.2) * math.cos(t), y + (wide - 1.2) * math.sin(t), top)
                rod(rib, low, up, .35, 5)
            # Houses stand with their backs to the middle; a street runs round between them and the rail.
            turn, back = 0., inner + 2
            while turn < 2 * math.pi - .02:
                w = luck.uniform(9, 17)
                step = w / (back + 8)
                t = turn + step / 2
                turn += step + (luck.random() < .22) * luck.uniform(5, 10) / back
                deep = luck.uniform(9, min(15, max(10, (wide - inner) * .42)))
                floors = luck.choice((1, 2, 2, 3) if k else (2, 3, 3, 4))
                tall = floors * 3.6 + .6
                c, s = math.cos(t), math.sin(t)
                mid = back + deep / 2 + 2
                box(stone if luck.random() < .68 else dark, (x + mid * c, y + mid * s, top), (deep, w * .93, tall), t)
                kind = luck.random()
                if kind < .55:         # a roof like an upturned boat
                    line = [(-1, 0), (-.94, .35), (-.7, .72), (-.35, .94), (0, 1), (.35, .94), (.7, .72), (.94, .35), (1, 0)]
                    v = [(x + (mid + a * (deep / 2 + .8)) * c - o * w * .49 * s, y + (mid + a * (deep / 2 + .8)) * s + o * w * .49 * c, top + tall + b * 3.4) for o in (-1, 1) for a, b in line]
                    mesh(roof, v, [(i, i + 1, i + 10, i + 9) for i in range(8)] + [tuple(range(9)), tuple(range(17, 8, -1))])
                else:                  # a garden
                    for _ in range(6):
                        a, o = luck.uniform(-.38, .38) * deep, luck.uniform(-.4, .4) * w
                        ball(leaf, (x + (mid + a) * c - o * s, y + (mid + a) * s + o * c, top + tall + .7), luck.uniform(1, 2.1))
                front = mid + deep / 2 + .06
                for e in range(floors):
                    m = max(2, int(w / 3.2))
                    for i in range(m):
                        o = (i + .5) / m * w * .86 - w * .43
                        box(lamp if luck.random() < .16 else glass, (x + front * c - o * s, y + front * s + o * c, top + e * 3.6 + (1 if e else .1)), (.16, 1.3, 1.9 if e else 2.6), t)
                        box(rib, (x + front * c - o * s, y + front * s + o * c, top + e * 3.6 + (2.95 if e else 2.75)), (.7, 1.7, .16), t)
            for i in range(int(wide * .55)):     # trees along the rail
                t, q = luck.uniform(0, 2 * math.pi), wide - luck.uniform(3, 5)
                if luck.random() < .5:
                    at = (x + q * math.cos(t), y + q * math.sin(t))
                    tall = luck.uniform(2.5, 5)
                    box(stone, (*at, top), (2.4, 2.4, .8), t)
                    rod(wood, (*at, top), (*at, top + tall), .14, 5)
                    crown((*at, top + tall + .6), luck.uniform(1.3, 2.2))
        # A slanted keel of cloth under the lowest terrace turns the string into the wind.
        low, wide, _ = deck(h, n - 1)
        a, b, c = (x - wide * .9, y, low - 6), (x + wide * .9, y, low - 6), (x + wide * .35, y, low - 6 - r * .52)
        mesh(sail, [a, b, c, (x - wide * .1, y, low - 6 - r * .3)], [(0, 1, 2, 3)])
        rod(rib, a, c, .8)
        rod(rib, b, c, .8)

    for a, b in zip(HULLS, HULLS[1:]):           # bridges hang between the first terraces
        way = Vector((b[0] - a[0], b[1] - a[1], 0)).normalized()
        za, ra, _ = deck(a, 0)
        zb, rb, _ = deck(b, 0)
        p, q = Vector((a[0], a[1], za)) + way * ra, Vector((b[0], b[1], zb)) - way * rb
        side, long = Vector((-way.y, way.x, 0)), (q - p).length
        parts_n = max(8, int(long / 4))
        at = lambda t, up=0.: p.lerp(q, t) + Vector((0, 0, -4 * t * (1 - t) * long * .05 + up))
        for i in range(parts_n):
            t, w = i / parts_n, (i + 1) / parts_n
            v = [tuple(at(t) + side * 3), tuple(at(t) - side * 3), tuple(at(w) - side * 3), tuple(at(w) + side * 3)]
            mesh(wood, v, [(0, 1, 2, 3)])
            for s in (-3, 3):
                high = lambda u: 1.3 + 15 * (2 * u - 1) ** 2
                rod(rib, at(t, high(t)) + side * s, at(w, high(w)) + side * s, .22, 5)
                rod(rib, at(t) + side * s, at(t, high(t)) + side * s, .06, 4)
                rod(wood, at(t, 1.15) + side * s, at(w, 1.15) + side * s, .07, 4)
                if i % 4 == 0:
                    ball(lamp, tuple(at(t, 2.6) + side * s), .3, 1)

    # Moorings: a fan of long tongues from the first terrace of the hulls at the ends; airboats lie beside them.
    for h, way in ((HULLS[0], math.pi), (HULLS[-1], 0.)):
        top, wide, _ = deck(h, 0)
        for i in range(5):
            t = way + (i - 2) * .36
            c, s = math.cos(t), math.sin(t)
            long = 74 - 9 * abs(i - 2)
            box(wood, (h[0] + (wide + long / 2) * c, h[1] + (wide + long / 2) * s, top - .5), (long, 7, .5), t)
            for e in range(8):
                for o in (-3.3, 3.3):
                    a = wide + long * (e + .5) / 8
                    rod(rib, (h[0] + a * c - o * s, h[1] + a * s + o * c, top), (h[0] + a * c - o * s, h[1] + a * s + o * c, top + 1.6), .12, 5)
            rod(rib, (h[0] + (wide + long) * c, h[1] + (wide + long) * s, top - .5), (h[0] + wide * c, h[1] + wide * s, top - 26), .5)
            ball(lamp, (h[0] + (wide + long) * c, h[1] + (wide + long) * s, top + 2), .5, 1)

    def boat(at, turn, long):
        """An airboat: a slim bag with a rib on its back, an open keel under it, a tail like that of a ray."""
        c, s = math.cos(turn), math.sin(turn)
        put = lambda a, o, u: (at[0] + a * c - o * s, at[1] + a * s + o * c, at[2] + u)
        line = [(math.sin(math.pi * i / 20) ** .7 * long * .13, (i / 20 - .5) * long) for i in range(21)]
        n = 20
        v = [put(a, q * math.cos(2 * math.pi * j / n), q * .85 * math.sin(2 * math.pi * j / n)) for q, a in line for j in range(n)]
        mesh(sail, v, [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(20) for j in range(n)])
        for i in range(-3, 4):
            rod(rib, put(i * long * .07, 0, -long * .2), put(i * long * .07, 0, -long * .1), .12)
        v = [put(a * long, o * long * .035 * (1 - abs(a) * 2.2), -long * (.2 if u else .245)) for a in (-.27, -.1, .1, .27) for o in (-1, 1) for u in (0, 1)]
        mesh(wood, v, [f for i in range(3) for f in ((i * 4, i * 4 + 4, i * 4 + 5, i * 4 + 1), (i * 4 + 2, i * 4 + 3, i * 4 + 7, i * 4 + 6), (i * 4, i * 4 + 2, i * 4 + 6, i * 4 + 4), (i * 4 + 1, i * 4 + 5, i * 4 + 7, i * 4 + 3))] + [(0, 1, 3, 2), (12, 14, 15, 13)])
        for o in (-1, 1):
            mesh(sail, [put(-long * .36, 0, 0), put(-long * .62, o * long * .22, long * .05), put(-long * .54, 0, 0)], [(0, 1, 2)])
        ball(lamp, put(long * .29, 0, -long * .2), .35, 1)

    for at, turn, long in (((-1330, -40, -70), .5, 46), ((-760, -420, -60), .25, 38), ((-1390, 330, -96), 3.0, 40), ((-120, -520, -130), -.2, 30), ((360, -330, -40), 2.7, 34), ((1390, 260, -90), .1, 44), ((700, -700, 60), 2.9, 42), ((-240, -330, 150), .4, 26), ((250, -150, -92), .6, 24)):
        boat(at, turn, long)

    for name, (m, v, f) in parts.items():
        d = bpy.data.meshes.new(name)
        d.from_pydata([tuple(p) for p in v], [], f)
        d.materials.append(m)
        d.validate()
        if name.startswith("skin") or name in ("sail", "green"):
            d.polygons.foreach_set("use_smooth", [True] * len(d.polygons))
        o = bpy.data.objects.new(name, d)
        scene.collection.objects.link(o)
    print("triangles", sum(len(p.vertices) - 2 for o in scene.objects for p in o.data.polygons))
    return bpy, scene, Matrix, Vector


def shot(folder, view, width=1600, height=900, samples=96):
    import os
    bpy, scene, _, Vector = build()
    eye, to, wide = VIEWS[view]
    c = bpy.data.cameras.new("eye")
    c.sensor_fit, c.angle, c.clip_start, c.clip_end = "HORIZONTAL", math.radians(wide), .1, 30000
    o = bpy.data.objects.new("eye", c)
    o.location = eye
    o.rotation_euler = (Vector(to) - Vector(eye)).to_track_quat("-Z", "Y").to_euler()
    scene.collection.objects.link(o)
    scene.camera = o
    # The sun of sky.cpp: 11 degrees up, from the south-east.
    sun = bpy.data.lights.new("sun", "SUN")
    sun.energy, sun.color, sun.angle = 5.2, (1., .74, .48), math.radians(.6)
    s = bpy.data.objects.new("sun", sun)
    s.rotation_euler = Vector((math.cos(math.radians(11)) * math.cos(math.radians(305)), math.cos(math.radians(11)) * math.sin(math.radians(305)), math.sin(math.radians(11)))).to_track_quat("Z", "Y").to_euler()
    scene.collection.objects.link(s)
    world = bpy.data.worlds.new("sky")
    scene.world = world
    world.use_nodes = True
    t = world.node_tree
    if os.path.exists(folder + "/env.hdr"):
        n = t.nodes.new("ShaderNodeTexEnvironment")
        n.image = bpy.data.images.load(os.path.abspath(folder + "/env.hdr"))
        t.links.new(n.outputs["Color"], t.nodes["Background"].inputs["Color"])
    r = scene.render
    r.engine, r.resolution_x, r.resolution_y, r.film_transparent = "CYCLES", width, height, True
    scene.cycles.device, scene.cycles.samples, scene.cycles.use_denoising, scene.cycles.max_bounces = "CPU", samples, True, 5
    scene.view_layers[0].use_pass_z = True
    r.image_settings.media_type = "MULTI_LAYER_IMAGE" if hasattr(r.image_settings, "media_type") else r.image_settings.media_type
    r.image_settings.file_format, r.image_settings.color_depth = "OPEN_EXR_MULTILAYER", "32"
    r.filepath = os.path.abspath(f"{folder}/{view}.exr")
    bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    if sys.argv[1:2] == ["plan"]:
        plan()
    elif sys.argv[1:2] == ["shot"]:
        shot(sys.argv[2], sys.argv[3], *map(int, sys.argv[4:7]))
    else:
        sys.exit(__doc__)
