"""Carved and cast figures: grown once as solids, kept in figures.npz at three details, set by `figure` of gothic.py and by the monuments.

    python figures.py [name ...]        needs scikit-image; horse: python figures.py horse HORSE.glb (the project's own horse, tools/blender/beasts.py)

A figure is one unit high, looks along x, y to its left, z up. Each is a sum of round bodies melted together; folds are waves cut into the cloth.
"""
import json
import math
import os
import struct
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__)); FILE = os.path.join(HERE, 'figures.npz'); COUNTS = (4000, 800, 220)


def kept():
    if not hasattr(kept, 'all'):
        z = np.load(FILE); kept.all = {k: z[k] for k in z.files}
    return kept.all


class Clay:
    """Distances in a box of points; `add` melts a body on, `cut` takes one away."""

    def __init__(self, lo, hi, step):
        self.lo, self.step = np.asarray(lo, float), step; n = np.ceil((np.asarray(hi) - self.lo) / step).astype(int) + 1
        self.x, self.y, self.z = (self.lo[k] + step * np.arange(n[k]).reshape([-1 if i == k else 1 for i in range(3)]) for k in range(3)); self.d = np.full(n, 9.)

    def add(self, d, k=.02):
        h = np.clip(.5 + .5 * (self.d - d) / k, 0, 1); self.d = self.d * (1 - h) + d * h - k * h * (1 - h); return self

    def cut(self, d, k=.006):
        h = np.clip(.5 - .5 * (self.d + d) / k, 0, 1); self.d = self.d * (1 - h) - d * h + k * h * (1 - h); return self

    def ball(self, c, r):
        c, r = np.asarray(c, float), np.broadcast_to(np.asarray(r, float), 3); u, v, w = (self.x - c[0]) / r[0], (self.y - c[1]) / r[1], (self.z - c[2]) / r[2]; k = np.sqrt(u * u + v * v + w * w); return (k - 1) * r.min()

    def limb(self, a, b, ra, rb, flat=1.):
        """A round bar from a to b; flat < 1: thinner from front to back."""
        a, b = np.asarray(a, float), np.asarray(b, float); d = b - a; l = d @ d + 1e-12; u, v, w = (self.x - a[0]) / flat, self.y - a[1], self.z - a[2]; t = np.clip((u * d[0] + v * d[1] + w * d[2]) / l, 0, 1)
        return (np.sqrt((u - t * d[0]) ** 2 + (v - t * d[1]) ** 2 + (w - t * d[2]) ** 2) - (ra + (rb - ra) * t)) * min(1, flat)

    def path(self, pts, r, k=.012, flat=1.):
        r = np.broadcast_to(np.asarray(r, float), len(pts))
        for i in range(len(pts) - 1):
            self.add(self.limb(pts[i], pts[i + 1], r[i], r[i + 1], flat), k)
        return self

    def robe(self, rows, folds=(), at=(0., 0.)):
        """Cloth round an upright line: rows of (height, half depth, half width[, x of the middle]); folds: (count, depth at the hem, depth at the top, phase, sway)."""
        q = np.array([(*r, 0.)[:4] for r in rows]); z = self.z; f = lambda i: np.interp(z, q[:, 0], q[:, i]); a, b, c = f(1), f(2), f(3); x, y = self.x - at[0] - c, self.y - at[1]
        t = np.arctan2(y / b, x / a); s = (z - q[0, 0]) / (q[-1, 0] - q[0, 0]); w = 0.
        for n, hem, top, ph, sway in folds:
            g = np.cos(n * t + ph + sway * s * 3 + .5 * np.sin(2 * t + ph)); w = w + (np.abs(g) ** .8 * np.sign(g)) * (hem + (top - hem) * np.clip(s, 0, 1))
        r = np.sqrt((x / a) ** 2 + (y / b) ** 2); d = (r - 1) * np.minimum(a, b) * .85 - w; return np.maximum(d, np.maximum(q[0, 0] - z, z - q[-1, 0]))

    def head(self, c, r=.062, beard=0., hair=.0, tilt=0.):
        """c: middle of the skull, r: half its height."""
        x, y, z = c; e = tilt; m = r / .13
        self.add(self.ball((x, y, z + r * .15), (r * .86, r * .70, r * .86)), .01 * m); self.add(self.ball((x + r * .22, y + e, z - r * .42), (r * .58, r * .50, r * .62)), .02)      # skull, jaw
        self.add(self.limb((x + r * .80, y + e, z + r * .18), (x + r * 1.02, y + e, z - r * .20), r * .09, r * .15), .012 * m); self.add(self.limb((x + r * .70, y - r * .42, z + r * .28), (x + r * .70, y + r * .42, z + r * .28), r * .13, r * .13), .02)      # nose, brows
        for s in (-1, 1):
            self.cut(self.ball((x + r * .93, y + s * r * .28 + e, z + r * .06), r * .17), .012 * m); self.add(self.ball((x + r * .72, y + s * r * .28 + e, z + r * .05), r * .15), .003 * m); self.add(self.ball((x + r * .60, y + s * r * .36 + e, z - r * .24), r * .22), .02 * m)
        self.cut(self.limb((x + r * .90, y - r * .17 + e, z - r * .47), (x + r * .90, y + r * .17 + e, z - r * .47), r * .035, r * .035), .01 * m)
        if hair:
            for s in (-1, 1):
                self.path([(x + r * .25, y + s * r * .62, z + r * .55), (x - r * .05, y + s * r * .82, z - r * .1), (x - r * .1, y + s * r * .85, z - r * hair)], (r * .28, r * .34, r * .24), .015 * m)
            self.path([(x - r * .45, y, z + r * .4), (x - r * .55, y, z - r * hair)], (r * .6, r * .45), .02 * m)
        if beard:
            b = self.limb((x + r * .42, y + e, z - r * .62), (x + r * .62, y + e, z - r * (.7 + beard)), r * .5, r * .16) + r * .035 * np.cos((self.y - y) * 120 / (r / .06) + 9 * np.sin(self.z * 60)); self.add(b, .012 * m)
        return self

    def crown(self, c, r, h, n=8):
        x, y, z = self.x - c[0], self.y - c[1], self.z - c[2]; a = np.arctan2(y, x); q = np.hypot(x, y); top = h * (.55 + .45 * np.maximum(0, np.cos(n * a)) ** 1.5); d = np.maximum(np.abs(q - r * (1 + .25 * z / h)) - r * .11, np.maximum(-z, z - top)); return self.add(d, .004)

    def hand(self, p, r=.016):
        return self.add(self.ball(p, (r * 1.1, r * .8, r * 1.2)), .008)

    def mesh(self):
        from skimage.measure import marching_cubes
        v, f, n, _ = marching_cubes(np.pad(self.d, 1, constant_values=1.), 0., spacing=(self.step,) * 3); return v + self.lo - self.step, f[:, ::-1]


def standing(seed=0, crown=False, beard=.9, hold='book', cloak=True, veil=False):
    """A robed figure of a portal."""
    r = np.random.default_rng(seed); s = .0036; c = Clay((-.17, -.2, -.01), (.2, .2, 1.03), s); ph = r.uniform(0, 6, 6); n = int(r.integers(9, 13)); sway = r.uniform(-.8, .8); hip = .008 * r.choice((-1, 1))
    c.d = c.robe([(0, .098, .118), (.04, .092, .112), (.30, .074, .098, .004), (.50, .070, .092, .004), (.62, .062, .086), (.70, .068, .100, -.004), (.765, .058, .104, -.008), (.80, .040, .070, -.008), (.83, .028, .034, 0)], [(n, .0105, .0015, ph[0], sway), (5, .006, .003, ph[1], -sway), (17, .003, .0008, ph[2], sway * 2)])
    if cloak:      # an open mantle over the shoulders and one end drawn across the lap
        m = c.robe([(.05, .108, .134, -.012), (.30, .092, .120, -.012), (.55, .084, .114, -.012), (.72, .076, .116, -.012), (.775, .062, .110, -.01), (.805, .046, .075, -.01)], [(7, .011, .003, ph[3], sway), (15, .004, .001, ph[4], sway)]); a = np.arctan2(c.y, c.x + .012); edge = np.maximum(m, (.75 + .12 * np.sin(c.z * 14 + ph[5])) * .1 - np.abs(a) * .1); c.add(edge, .006)
        q = r.choice((-1, 1)); lap = [(.07, q * .10, .60), (.095, q * .03, .50), (.095, -q * .05, .43), (.06, -q * .11, .40)]; c.path(lap, (.022, .030, .030, .018), .014)
        for k in (-1, 1):
            c.path([(p[0] + .012, p[1], p[2] + k * .022) for p in lap], (.006, .009, .009, .006), .008)
    z = .905; c.add(c.limb((-.004, 0, .80), (.002, 0, z - .02), .032, .029), .014)
    c.head((.004, 0, z), .060, 0 if veil else beard, .75 if not veil else 0)
    # arms: shoulder, elbow, hand
    def arm(k, e, h, loose=.03):
        c.path([(-.006, k * .098, .755), e, h], (.036, .034, .024), .016); d = np.asarray(h) - np.asarray(e); c.path([np.asarray(e) + d * .45, np.asarray(e) + d * .55 - (0, 0, loose), np.asarray(e) + d * .3 - (0, 0, .11)], (.03, .026, .012), .014); c.hand(np.asarray(h) + d * .12, .019)
    if hold == 'book':
        arm(-1, (.004, -.125, .62), (.10, -.045, .66)); arm(1, (.01, .125, .60), (.10, .055, .575)); q = np.maximum(np.maximum(np.abs(c.x - .112 + (c.z - .62) * .15) - .013, np.abs(c.y - .03) - .036), np.abs(c.z - .625) - .052); c.add(q, .004)
    elif hold == 'sceptre':
        arm(-1, (.0, -.13, .61), (.095, -.115, .63)); arm(1, (.01, .125, .61), (.09, .05, .66)); c.path([(.112, -.118, .50), (.112, -.118, .84)], (.008, .008), .003); c.add(c.ball((.112, -.118, .855), (.017, .017, .024)), .004)
    elif hold == 'pray':
        arm(-1, (.01, -.118, .62), (.105, -.012, .69)); arm(1, (.01, .118, .62), (.105, .012, .69)); c.add(c.limb((.118, 0, .70), (.128, 0, .755), .016, .008), .006)
    elif hold == 'child':
        arm(-1, (.004, -.125, .62), (.10, -.03, .60)); arm(1, (.01, .125, .63), (.10, .10, .62)); c.path([(.075, .085, .64), (.080, .085, .74)], (.036, .030), .012); c.head((.088, .085, .79), .034, 0, .0); c.path([(.09, .05, .73), (.13, .02, .72)], (.012, .01), .006); c.path([(.09, .09, .63), (.125, .06, .56)], (.022, .012), .008)
    if veil:
        v = c.robe([(.70, .062, .100, -.016), (.80, .054, .076, -.014), (.88, .062, .066, -.010), (.95, .060, .056, -.008), (.985, .032, .032, -.004)], [(9, .006, .001, ph[2], .5)]); a = np.arctan2(c.y, c.x + .01); c.add(np.maximum(v, .085 - np.abs(a) * .1), .006)
    if crown:
        c.crown((-.002, 0, .945), .050, .055)
    for k in (-1, 1):
        c.add(c.limb((.06, k * .045, .012), (.125, k * .055, .010), .024, .016), .01)
    c.d = np.maximum(c.d, -c.z); return c.mesh()


def rider():
    """Charlemagne in the saddle: the unit is a metre here, zero at the seat; the horse walks along x."""
    s = .014; c = Clay((-.75, -.62, -1.0), (.75, .75, 1.5), s)
    c.d = c.robe([(-.12, .25, .27), (.05, .22, .24), (.30, .16, .20), (.55, .17, .235), (.68, .14, .25), (.76, .09, .15), (.82, .065, .075)], [(9, .012, .004, .5, .6), (17, .006, .002, 1.5, .3)])
    for k in (-1, 1):      # thighs under the coat, shins, feet
        c.path([(.02, k * .14, .0), (.34, k * .33, -.14), (.26, k * .37, -.58), (.22, k * .37, -.66)], (.13, .098, .062, .05), .05); c.path([(.17, k * .37, -.72), (.40, k * .40, -.76)], (.05, .035), .03)
        c.add(c.robe([(-.34, .17, .10, .28), (-.05, .15, .10, .16), (.08, .1, .08, .04)], [(7, .012, .002, 1., 1.)], (0, k * .33)), .03)
    a = np.arctan2(c.y, c.x + .03); m = c.robe([(-.62, .50, .43, -.30), (-.25, .40, .40, -.20), (.10, .28, .33, -.10), (.45, .20, .30, -.04), (.70, .15, .27, -.02), (.79, .10, .17, -.01)], [(8, .035, .008, .4, .7), (19, .012, .003, 2., .4)]); hollow = c.robe([(-.70, .46, .39, -.30), (-.25, .36, .36, -.20), (.10, .24, .29, -.10), (.45, .16, .26, -.04), (.70, .11, .23, -.02)], [(8, .035, .008, .4, .7)]); c.add(np.maximum(np.maximum(m, -hollow), (1.35 - np.abs(a)) * .25), .02)
    c.add(c.limb((0, 0, .76), (.02, 0, .92), .075, .065), .04); c.head((.03, 0, 1.06), .145, 1.25, 1.0); c.crown((.012, 0, 1.15), .118, .13)
    c.path([(-.01, -.24, .66), (.14, -.42, .46), (.40, -.40, .56)], (.085, .075, .05), .04); c.hand((.45, -.40, .59), .045); c.path([(.46, -.40, .06), (.44, -.40, 1.32)], (.017, .017), .006); c.add(c.ball((.44, -.40, 1.36), (.035, .035, .055)), .01)      # sceptre
    c.path([(-.01, .24, .66), (.08, .36, .40), (.36, .16, .28)], (.085, .072, .048), .04); c.hand((.41, .14, .28), .045)
    c.path([(-.05, .30, .02), (-.42, .47, -.50)], (.022, .018), .01); c.path([(-.02, .20, .06), (-.02, .42, .02)], (.014, .014), .006)      # the sword Joyeuse
    return c.mesh()


def leude(k):
    """Roland and Oliver on foot beside the horse, a metre a unit, k: which side of him the horse is."""
    s = .013; c = Clay((-.42, -.55, -.01), (.6, .55, 2.05), s)
    c.d = c.robe([(.62, .20, .24), (.85, .165, .20), (1.02, .135, .175), (1.25, .15, .215), (1.44, .125, .235), (1.52, .08, .13), (1.58, .06, .07)], [(11, .016, .003, k, .5), (23, .006, .001, 2, .3)])
    for q, f in ((-1, .16), (1, -.12)):
        c.path([(0, q * .10, .85), (.05 + f * .6, q * .13, .50), (f, q * .14, .09)], (.10, .07, .045), .03); c.path([(f - .03, q * .14, .045), (f + .17, q * .17, .035)], (.045, .032), .03)
    a = np.arctan2(c.y, c.x + .02); m = c.robe([(.22, .26, .32, -.12), (.70, .22, .28, -.07), (1.20, .17, .26, -.02), (1.46, .13, .25, -.01), (1.54, .08, .13)], [(8, .026, .005, 1. + k, .6), (17, .01, .002, 0, .4)]); c.add(np.maximum(m, (1.5 - np.abs(a)) * .15), .012)
    c.add(c.limb((0, 0, 1.5), (.02, 0, 1.68), .06, .055), .03); c.head((.03, 0, 1.80), .125, .8, .9)
    c.add(np.maximum(c.ball((.0, 0, 1.85), (.135, .115, .15)), 1.86 - c.z), .006); c.path([(.0, 0, 1.98), (-.02, 0, 2.03)], (.02, .008), .01)      # helmet
    c.path([(0, k * .235, 1.42), (.06, k * .36, 1.18), (.32, k * .40, 1.30)], (.075, .062, .042), .03); c.hand((.36, k * .41, 1.33), .04)
    c.path([(0, -k * .235, 1.42), (.02, -k * .33, 1.12), (.26, -k * .30, 1.02)], (.075, .062, .042), .03); c.hand((.30, -k * .30, 1.02), .04)
    c.path([(.31, -k * .30, 1.10), (.31, -k * .30, .12)], (.022, .014), .006); c.path([(.31, -k * .30 - .09, 1.0), (.31, -k * .30 + .09, 1.0)], (.015, .015), .006); c.d = np.maximum(c.d, -c.z); return c.mesh()


KINDS = dict(prince=lambda: standing(11, False, 1.0, 'sceptre'), princess=lambda: standing(12, False, .0, 'pray', True, True), king0=lambda: standing(1, True, 1., 'sceptre'), king1=lambda: standing(2, True, .8, 'book'), king2=lambda: standing(3, True, 1.2, 'sceptre'), saint0=lambda: standing(4, False, 1.1, 'book'), saint1=lambda: standing(5, False, .9, 'pray'), saint2=lambda: standing(6, False, .0, 'book'),
             angel=lambda: standing(8, False, 0, 'pray', cloak=False), virgin=lambda: standing(9, True, 0, 'child', veil=True), rider=rider, leude0=lambda: leude(1), leude1=lambda: leude(-1))
MORE = dict(prince=(7000, 1800, 400), princess=(7000, 1800, 400), rider=(9000, 2600, 700), leude0=(5000, 1500, 400), leude1=(5000, 1500, 400), horse=(16000, 4500, 1200), virgin=(6000, 1500, 400))


def horse(path):
    """The rest pose of the project's own horse with its mane and tail, x forward."""
    b = open(path, 'rb').read(); l = struct.unpack('<I', b[12:16])[0]; j = json.loads(b[20:20 + l]); q = b[28 + l:]; P, F, k = [], [], 0
    def get(i):
        a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; t = {5126: '<f4', 5123: '<u2', 5125: '<u4', 5121: 'u1', 5122: '<i2', 5120: 'i1'}[a['componentType']]; n = dict(SCALAR=1, VEC2=2, VEC3=3, VEC4=4)[a['type']]; o = v.get('byteOffset', 0) + a.get('byteOffset', 0); w = np.dtype(t).itemsize * n; s = v.get('byteStride', w)
        return np.stack([np.frombuffer(q, t, n, o + s * i) for i in range(a['count'])]) if s != w else np.frombuffer(q, t, n * a['count'], o).reshape(-1, n)
    for p in j['meshes'][0]['primitives'][:1]:
        v = np.asarray(get(p['attributes']['POSITION']), float); P.append(np.stack([v[:, 2], v[:, 0], v[:, 1]], 1)); F.append(get(p['indices']).reshape(-1, 3).astype(int) + k); k += len(v)
    return np.concatenate(P), np.concatenate(F)


def thinned(v, f, target):
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True); me = bpy.data.meshes.new('q'); me.from_pydata(v.tolist(), [], f.tolist()); o = bpy.data.objects.new('q', me); bpy.context.collection.objects.link(o); w = o.modifiers.new('w', 'WELD'); w.merge_threshold = 1e-5
    if len(f) > 20000 or target > 0:
        d = o.modifiers.new('d', 'DECIMATE'); d.ratio = min(1, target / len(f)); d.use_collapse_triangulate = True
    e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); p = np.empty(len(e.vertices) * 3); e.vertices.foreach_get('co', p); e.calc_loop_triangles(); t = np.empty(len(e.loop_triangles) * 3, int); e.loop_triangles.foreach_get('vertices', t); p, t = p.reshape(-1, 3), t.reshape(-1, 3)
    c = np.cross(p[t[:, 1]] - p[t[:, 0]], p[t[:, 2]] - p[t[:, 0]]); n = np.zeros_like(p)
    for i in range(3):
        np.add.at(n, t[:, i], c)
    return p.astype('<f4'), (n / np.maximum(np.linalg.norm(n, axis=1), 1e-12)[:, None]).astype('<f4'), t.astype('<u2')


if __name__ == '__main__':
    a = sys.argv[1:]; have = dict(np.load(FILE)) if os.path.exists(FILE) else {}
    todo = {'horse': lambda: horse(a[1])} if a[:1] == ['horse'] else {k: KINDS[k] for k in (a or KINDS)}
    for name, make in todo.items():
        v, f = make(); s = np.einsum('ij,ij->i', v[f[:, 0]], np.cross(v[f[:, 1]], v[f[:, 2]])).sum(); f = f if s > 0 else f[:, ::-1]
        for k, t in enumerate(MORE.get(name, COUNTS)):
            p, n, q = thinned(v, f, t); have[f'{name}{"abc"[k]}p'], have[f'{name}{"abc"[k]}n'], have[f'{name}{"abc"[k]}f'] = p, n, q
        print(name, len(f), v.min(0).round(2), v.max(0).round(2), flush=True)
    np.savez_compressed(FILE, **have); print(os.path.getsize(FILE) >> 10, 'KB')
