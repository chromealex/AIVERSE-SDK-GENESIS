"""Helpers of the animals of the past (dinos.py, dinos_early.py): feet, claws, horns, scaly skin, eyes."""
# GPU-TWIN: exempt — offline asset authoring only.
import numpy as np

from beasts import Tube, fbm, field, mirrored, spline, step, tube_mesh, unit
from beast_kinds import _mix

C = lambda *x: np.array(x, float)
HEAD = "head"
FORE, HIND = ["scapula", "humerus", "radius", "cannon", "hoof"], ["femur", "tibia", "metatarsus", "toe"]
ARM = ["arm1", "arm2", "hand"]
QUAD, BIPED = (("chest", FORE), ("pelvis", HIND)), (("chest", ARM), ("pelvis", HIND))


# ---- helpers ------------------------------------------------------------------------------------------

def toes(name, at, bone, angles, length, r, k=.03, z=None):
    """Digits that fan out from the ball of the foot and lie on the ground; at: (x, y, z of the joint)."""
    out = []
    x, y, h = at
    for i, (a, s) in enumerate(angles):
        a = np.radians(a)
        d = C(np.cos(a), np.sin(a), 0)
        L, q = length * s, r * (.8 + .2 * s)
        p = lambda t, up: [x + d[0] * L * t, y + d[1] * L * t, up]
        out.append(Tube(f"{name}{i}", [[*p(-.05, h * .8), q * 1.05, q * 1.1], [*p(.30, q * 1.35), q * .98, q], [*p(.55, q * .95), q * .80, q * .90], [*p(.78, q * .85), q * .78, q * .86], [*p(.97, q * .60), q * .52, q * .6]], bone, k, step=r * .5))
    return out


def claws(at, bone, angles, length, r, claw, flat=.6):
    """Claws or hooves of the same digits, as parts of the finished mesh: (nodes, bone)."""
    x, y, _ = at
    out = []
    for a, s in angles:
        a = np.radians(a)
        d, L, q = C(np.cos(a), np.sin(a)), length * s, r * (.8 + .2 * s)
        p = lambda t, up, w: [x + d[0] * (L * .90 + claw * t), y + d[1] * (L * .90 + claw * t), up, w]
        out.append(([p(0, q * .62, q * .50), p(.35, q * .66, q * .46), p(.7, q * .50, q * .28), p(1., q * .12, q * .05)], bone))
    return out


def horn(nodes, low, sides=36, fine=.012):
    return tube_mesh(nodes, 9 if low else sides, .10 if low else fine)


def both(v, f, c, rough, tie):
    out = []
    for side, (a, b) in (("L", (v, f)), ("R", mirrored(v, f))):
        out.append((a, b, c, rough, {(k + side if k in FORE + HIND + ARM else k): s for k, s in tie.items()}))
    return out


def one(v, bone):
    return {bone: np.ones(len(v))}


def off(v, line, close=False):
    """Distance of points (either side) to a line of points, and how far along it."""
    s, t = spline(np.asarray(line, float), .02)
    from scipy.spatial import cKDTree
    q = v.copy()
    q[:, 1] = np.abs(q[:, 1])
    d, i = cKDTree(s[:, :3]).query(q)
    return d, t[i] / t[-1]


def studs(v, seed, gap, r, height, where=None):
    """Large scales among the small ones: low cones about `gap` apart. Returns relief and share 0..1."""
    from scipy.spatial import cKDTree
    rng = np.random.default_rng(seed)
    order = rng.permutation(len(v))[:60000]
    tree = cKDTree(v[order])
    free, seeds = np.ones(len(order), bool), []
    for i in range(len(order)):
        if free[i]:
            seeds.append(i)
            free[tree.query_ball_point(v[order[i]], gap * rng.uniform(.75, 1.3))] = False
    seeds = v[order[seeds]]
    size = r * rng.uniform(.6, 1.2, len(seeds))
    d, i = cKDTree(seeds).query(v)
    s = step(1., .35, d / size[i])
    if where is not None:
        s = s * where
    return height * s, s


def hide(back, flank, belly, seed, top, low, marks=None, dust=C(.30, .235, .17), grime=.45):
    """Scaly skin: dark above, pale below, uneven; marks(v, n, up) -> (share, colour) draws the pattern. top, low: heights of back and belly."""
    def paint(v, n):
        up = np.clip((v[:, 2] - low) / (top - low), 0, 1)
        big, mid, fine = fbm(v * 1.3, seed), fbm(v * 5, seed + 3), fbm(v * 26, seed + 7, 3)
        lit = np.clip(.55 * up + .45 * (n[:, 2] * .5 + .5) + .10 * big, 0, 1)
        c = _mix(_mix(belly, flank, step(.26, .48, lit)), back, step(.58, .86, lit))
        if marks:
            share, colour = marks(v, n, lit)
            c = _mix(c, colour, np.clip(share, 0, 1))
        c = c * (1 + .16 * mid + .20 * fine + .08 * big)[:, None]
        c = _mix(c, dust, grime * step(.45, 0., v[:, 2] / max(low, .3) + .25 * mid) + .10 * np.clip(n[:, 2], 0, 1) * step(.1, .7, mid))
        return np.clip(c, .004, .9)
    return paint


def folds(v, n, seed, depth, size=1.):
    """Loose skin: creases across the limbs and down the flanks."""
    warp = fbm(v * 2.2 / size, seed, 3)
    a = np.abs(fbm(v * [3.0, 3.0, 9.] / size + warp[:, None], seed + 1, 3))
    b = np.abs(fbm(v * [8.5, 8.5, 2.2] / size + 1.4 * warp[:, None], seed + 2, 3))
    cut = lambda q: -step(.11, 0., q)
    return depth * (.6 * cut(a) + .7 * cut(b)) + depth * .7 * fbm(v * 4 / size, seed + 5, 2)


def seat(parts, eye, r, out=.30):
    """Where an eye of radius r sits in the skin at this place of the side view: the ball stands out by a share of itself."""
    y = np.linspace(eye[1] * .4, eye[1] * 1.8, 400)
    f = field(parts, np.c_[np.full(400, eye[0]), y, np.full(400, eye[2])])
    inside = np.flatnonzero(f < 0)
    return (eye[0], float(y[inside[-1]] - r * (1 - out) if len(inside) else eye[1]), eye[2])


def lids(v, eye, r):
    """Swollen lids round the eye."""
    d = np.linalg.norm(np.c_[v[:, 0] - eye[0], (np.abs(v[:, 1]) - eye[1]) * .6, (v[:, 2] - eye[2]) * 1.25], axis=1)
    return r * (.42 * np.exp(-((d - 1.45 * r) / (.30 * r)) ** 2) + .16 * np.exp(-((d - 2.3 * r) / (.30 * r)) ** 2) - .22 * np.exp(-((d - 1.9 * r) / (.16 * r)) ** 2))


def scales(big, small, depth):
    """Pores of the bake: polygonal scales of two sizes (numbers of them in a metre), each a little lighter or darker. Horn and claw, whose
    roughness is below .6, stay smooth."""
    def nodes(T, bsdf):
        new, link = T.nodes.new, T.links.new
        at, col = new("ShaderNodeNewGeometry").outputs["Position"], bsdf.inputs["Roughness"].links[0].from_socket
        soft = new("ShaderNodeMapRange"); soft.inputs[1].default_value, soft.inputs[2].default_value = .58, .66
        link(col, soft.inputs[0])
        where = new("ShaderNodeTexNoise"); where.inputs["Scale"].default_value = 1.7; link(at, where.inputs["Vector"])
        pick = new("ShaderNodeMapRange"); pick.inputs[1].default_value, pick.inputs[2].default_value = .38, .62; link(where.outputs[0], pick.inputs[0])

        def cells(scale):
            warp = new("ShaderNodeTexNoise"); warp.inputs["Scale"].default_value = scale * .5; link(at, warp.inputs["Vector"])
            add = new("ShaderNodeMixRGB"); add.inputs[0].default_value = .35 / scale; link(at, add.inputs[1]); link(warp.outputs[1], add.inputs[2])
            edge, cell = new("ShaderNodeTexVoronoi"), new("ShaderNodeTexVoronoi")
            edge.feature = "DISTANCE_TO_EDGE"
            for t in (edge, cell):
                t.inputs["Scale"].default_value = scale; t.inputs["Randomness"].default_value = .82; link(add.outputs[0], t.inputs["Vector"])
            ramp = new("ShaderNodeMapRange"); ramp.interpolation_type = "SMOOTHSTEP"; ramp.inputs[2].default_value = .22; link(edge.outputs["Distance"], ramp.inputs[0])
            return ramp.outputs[0], cell.outputs["Color"]

        def mix(a, b, t):
            m = new("ShaderNodeMixRGB"); link(t, m.inputs[0]); link(a, m.inputs[1]); link(b, m.inputs[2])
            return m.outputs[0]
        (h1, c1), (h2, c2) = cells(big), cells(small)
        height, tone = mix(h2, h1, pick.outputs[0]), new("ShaderNodeSeparateColor")
        link(mix(c2, c1, pick.outputs[0]), tone.inputs[0])
        gain = new("ShaderNodeMath"); gain.operation = "MULTIPLY_ADD"; gain.inputs[1].default_value, gain.inputs[2].default_value = .26, .80; link(tone.outputs[0], gain.inputs[0])
        seam = new("ShaderNodeMapRange"); seam.inputs[3].default_value = .70; link(height, seam.inputs[0])
        both_ = new("ShaderNodeMath"); both_.operation = "MULTIPLY"; link(gain.outputs[0], both_.inputs[0]); link(seam.outputs[0], both_.inputs[1])
        plain = new("ShaderNodeMath"); plain.operation = "MULTIPLY_ADD"; link(both_.outputs[0], plain.inputs[0]); link(soft.outputs[0], plain.inputs[1])
        rest = new("ShaderNodeMath"); rest.operation = "SUBTRACT"; rest.inputs[0].default_value = 1; link(soft.outputs[0], rest.inputs[1]); link(rest.outputs[0], plain.inputs[2])
        for name in ("Emission Color", "Base Color"):
            if bsdf.inputs[name].is_linked:
                m = new("ShaderNodeVectorMath"); m.operation = "SCALE"; link(bsdf.inputs[name].links[0].from_socket, m.inputs[0]); link(plain.outputs[0], m.inputs["Scale"]); link(m.outputs[0], bsdf.inputs[name])
        b = new("ShaderNodeBump"); b.inputs["Distance"].default_value = depth
        link(soft.outputs[0], b.inputs["Strength"]); link(height, b.inputs["Height"]); link(b.outputs[0], bsdf.inputs["Normal"])
    return nodes


def pupils(eye, r, slit=.45):
    """The dark of the eye, a cap over the ball (a mesh with colours, so it goes with the hair); slit: its width against its height."""
    def hairs(rng):
        out = []
        for k in (1, -1):
            a, q = np.meshgrid(np.arange(14) / 14 * 2 * np.pi, np.array([0, .5, 1.]), indexing="ij")
            x, z = .62 * r * slit * q * np.cos(a), .62 * r * q * np.sin(a)
            p = np.stack([x, np.sqrt(np.maximum(r * r - x * x - z * z, 0)) + .012 * r, z], -1).reshape(-1, 3)
            n = unit(p) * [1, k, 1]
            i = np.arange(42).reshape(14, 3)
            j = np.roll(i, -1, 0)
            f = np.concatenate([np.stack([i[:, :-1], j[:, :-1], j[:, 1:]], -1).reshape(-1, 3), np.stack([i[:, :-1], j[:, 1:], i[:, 1:]], -1).reshape(-1, 3)])
            out.append((np.array(eye) * [1, k, 1] + p * [1, k, 1], n, np.full((42, 3), .006), f, {HEAD: 1.}))
        return out
    return hairs


def eye_skin(v, c, eye, r, ring=C(.05, .042, .035), wide=2.2):
    d = np.linalg.norm((np.c_[v[:, 0], np.abs(v[:, 1]), v[:, 2]] - np.asarray(eye)) * [.85, .8, 1.15], axis=1)
    return _mix(c, ring, step(r * wide, r * 1.15, d) * .85), d


def tail_sway(yaw=(3, 4, 5, 6), pitch=.6):
    return {f"tail{i + 1}": (pitch, y, 2, -.8 * i) for i, y in enumerate(yaw)}


def claw_sheets(low, sets, colour=C(.045, .036, .029), tip=C(.12, .098, .075)):
    out = []
    for nodes, bone in sets:
        v, f, t = horn(nodes, low, 22, .008)
        out += both(v, f, _mix(colour, tip, step(.5, 1., t)) * (1 + .2 * fbm(v * 40, 3, 2))[:, None], np.full(len(v), .42), one(v, bone))
    return out


def horn_look(v, t, root=C(.12, .092, .066), tip=C(.050, .040, .032)):
    c = _mix(_mix(root, C(.33, .265, .185), step(.05, .25, t)), tip, step(.55, .95, t))
    return c * (1 + .22 * fbm(v * [9, 45, 9], 4, 3))[:, None], .55 - .15 * step(.2, .8, t)
