"""People of the streets for examples/world/People.h: bodies of the open MakeHuman base mesh (its assets are CC0 1.0), clothes and hair made here.

    python3 tools/street/people.py MAKEHUMAN_DATA PARTS [--only 3] [--preview DIR]
    python3 tools/street/people.py MAKEHUMAN_DATA PARTS --joints            only the joints, into PARTS/skeletonN.txt
    gait PARTS/skeletonN.txt PARTS/walkN.txt walk.bvh...                    for every person, see gait.cpp and GAITS
    python3 tools/street/people.py --assemble PARTS OUT.bin

A garment is a surface around the body: metres to the skin, less at a cuff and more where cloth hangs, folds where a joint bends, cut at its
hems. It is found by marching cubes, thinned by Blender and takes its bones from the skin under it. Nothing of light is baked.
How they walk is captured from people (CMU Graphics Lab Motion Capture Database) and taken to these bodies by the engine's MotionWeave.
The file (deflated): 'GPP2', people, bones, rows; for a person its height, sex, metres and seconds of two steps of its first and its second walk,
four details of (corners, indices), then its joints (bones x 3 floats); then the poses of every person, a row of them: the pelvis in 1/8 mm and a
turn of every bone against its parent (x y z of a quaternion with w over 0, 1/32767), all int16. Rows: 32 of each walk, then 16 of every one of
POSES, 8 seconds of standing. Then corners and indices.
A corner is 20 bytes: x y z in mm; the slot of its colour; bone; the normal as an octahedron; colour (square root) and roughness; second bone, its share (0..255), 0, 0.
"""
import argparse
import json
import math
import pickle
import struct
import zlib
from pathlib import Path

import numpy as np
from scipy.ndimage import gaussian_filter, label
from scipy.spatial import cKDTree

from pack import octahedron, smooth, thin

SKIN, HAIR, TOP, BOTTOM, SHOE, INNER, BAG, EYE = range(8)
BONES = ['pelvis', 'spine', 'chest', 'neck', 'head', 'clavicle.L', 'clavicle.R', 'upperarm.L', 'upperarm.R', 'forearm.L', 'forearm.R', 'hand.L', 'hand.R', 'thigh.L', 'thigh.R', 'shin.L', 'shin.R', 'foot.L', 'foot.R', 'toe.L', 'toe.R']
PARENT = [-1, 0, 1, 2, 3, 2, 2, 5, 6, 7, 8, 9, 10, 0, 0, 13, 14, 15, 16, 17, 18]
AT = ['root', 'spine04', 'spine02', 'neck01', 'head', 'clavicle', 'clavicle', 'upperarm01', 'upperarm01', 'lowerarm01', 'lowerarm01', 'wrist', 'wrist', 'upperleg01', 'upperleg01', 'lowerleg01', 'lowerleg01', 'foot', 'foot', 'toe2-1', 'toe2-1']
KIND = np.dtype([('at', '<i2', 3), ('slot', 'u1'), ('bone', 'u1'), ('n', '<i2', 2), ('color', 'u1', 4), ('more', 'u1', 4)])
WALK, IDLE = 32, 16
POSES = ('stand', 'wait', 'phone', 'sit')

# sex, race, share of old age, weight (-1..1), muscle, height (-1..1), clothes
PEOPLE = [
    dict(sex='male', race='caucasian', old=.12, weight=0., tall=.25, top='jacket', bottom='trousers', hair='short'),
    dict(sex='female', race='caucasian', old=.05, weight=-.3, tall=.1, top='coat', bottom='slim', hair='long'),
    dict(sex='male', race='caucasian', old=.62, weight=.45, tall=0., top='coat', bottom='trousers', hair='bald', cap=True),
    dict(sex='female', race='caucasian', old=.55, weight=.4, tall=-.2, top='jacket', bottom='skirt', hair='bun', bag=True),
    dict(sex='male', race='african', old=.05, weight=-.1, tall=.3, top='shirt', bottom='trousers', hair='crop'),
    dict(sex='female', race='african', old=.08, weight=.2, tall=0., top='shirt', bottom='skirt', hair='bun', bag=True),
    dict(sex='male', race='asian', old=.10, weight=-.1, tall=0., top='jacket', bottom='slim', hair='short', pack=True),
    dict(sex='female', race='asian', old=.08, weight=-.25, tall=0., top='coat', bottom='slim', hair='long'),
    dict(sex='male', race='caucasian', old=.03, weight=-.2, tall=.4, top='hoodie', bottom='slim', hair='short', pack=True),
    dict(sex='female', race='caucasian', old=.1, weight=.05, tall=0., top='hoodie', bottom='slim', hair='tail'),
    dict(sex='male', race='asian', old=.5, weight=.3, tall=-.2, top='shirt', bottom='trousers', hair='short', cap=True),
    dict(sex='male', race='african', old=.4, weight=.4, tall=.1, top='jacket', bottom='trousers', hair='crop'),
]

SINK = 14                    # degrees the shoulders come down with the arms
# Two walks for everybody, trials of the CMU database: easy ones at 1.1 to 1.4 m/s, slower for the old and the heavy.
GAITS = [('35_03', '16_58'), ('32_02', '16_15'), ('12_01', '16_16'), ('16_16', '32_02'), ('02_01', '16_47'), ('136_21', '35_03'), ('16_15', '136_21'), ('35_05', '32_02'), ('38_01', '35_03'), ('16_47', '35_05'), ('12_01', '16_15'), ('02_01', '35_05')]


class Base:
    """The mesh of MakeHuman, its targets, bones and weights; metres, x ahead, y left, z up."""
    def __init__(self, data):
        self.dir = Path(data)
        v, self.faces, self.groups, group = [], {}, {}, None
        for line in open(self.dir / '3dobjs/base.obj'):
            if line.startswith('v '):
                v.append([float(k) for k in line.split()[1:4]])
            elif line.startswith('g '):
                group = line.split()[1]
            elif line.startswith('f '):
                self.faces.setdefault(group, []).append([int(k.split('/')[0]) - 1 for k in line.split()[1:]])
        self.v = np.array(v)
        rig = json.load(open(self.dir / 'rigs/default.mhskel'))
        self.joints, self.bones = rig['joints'], rig['bones']
        w = json.load(open(self.dir / 'rigs/default_weights.mhw'))['weights']
        self.w, self.fingers = np.zeros((len(v), len(BONES))), {}
        for name, pairs in w.items():
            if name.startswith('finger'):
                self.fingers[name] = np.array(pairs)
            p = np.array(pairs)
            if len(p):
                np.add.at(self.w, (p[:, 0].astype(int), self.group(name)), p[:, 1])

    @staticmethod
    def group(name):
        side = {'.L': 0, '.R': 1}.get(name[-2:], 0)
        stem = name[:-2] if name[-2:] in ('.L', '.R') else name
        for begins, bone in ((('upperleg',), 13), (('lowerleg',), 15), (('foot',), 17), (('toe',), 19), (('upperarm',), 7), (('lowerarm',), 9), (('wrist', 'finger', 'metacarpal'), 11), (('clavicle', 'shoulder'), 5)):
            if stem.startswith(begins):
                return bone + side
        return {'root': 0, 'pelvis': 0, 'spine05': 0, 'spine04': 1, 'spine03': 1, 'spine02': 2, 'spine01': 2, 'breast': 2, 'neck01': 3, 'neck02': 3, 'neck03': 3}.get(stem, 4)

    def target(self, name):
        i, d = [], []
        for line in open(self.dir / 'targets' / (name + '.target')):
            q = line.split()
            if len(q) == 4 and q[0] != '#':
                i.append(int(q[0]))
                d.append([float(k) for k in q[1:]])
        return np.array(i, int), np.array(d).reshape(-1, 3)

    def shape(self, q):
        v = self.v.copy()

        def add(name, share):
            if share > 1e-3:
                i, d = self.target(name)
                v[i] += d * share
        w = q['weight']
        for age, a in (('young', 1 - q['old']), ('old', q['old'])):
            add(f'macrodetails/{q["race"]}-{q["sex"]}-{age}', a)
            for name, b in (('averageweight', 1 - abs(w)), ('maxweight' if w > 0 else 'minweight', abs(w))):
                add(f'macrodetails/universal-{q["sex"]}-{age}-averagemuscle-{name}', a * b)
                add(f'macrodetails/height/{q["sex"]}-{age}-averagemuscle-{name}-{"max" if q["tall"] > 0 else "min"}height', a * b * abs(q['tall']) * .55)
        v = v[:, [2, 0, 1]] * .1
        sole = v[np.unique(np.concatenate([np.array(f).ravel() for g, f in self.faces.items() if g == 'body']))][:, 2].min()
        v[:, 2] -= sole
        return self.relax(v)

    def relax(self, v):
        """The base has its fingers spread: a hand that hangs has them together and a little bent."""
        for side in ('.L', '.R'):
            head = lambda n: self.joint(v0, n, side)  # noqa: E731
            v0 = v.copy()
            wrist, mid = head('wrist'), head('finger3-1')
            palm = np.cross(head('finger2-1') - head('finger5-1'), mid - wrist)
            palm /= np.linalg.norm(palm)
            if palm[2] > 0:
                palm = -palm
            ahead = (mid - wrist) / np.linalg.norm(mid - wrist)
            for k in range(1, 6):
                at = [head(f'finger{k}-{j}') for j in (1, 2, 3)]
                d = at[2] - at[0]
                d /= np.linalg.norm(d)
                axis = np.cross(d, palm)
                # to the middle finger, in the plane of the palm
                close = turn(palm, math.degrees(math.asin(np.clip(np.cross(d, ahead) @ palm, -1, 1))) * (.75 if k > 1 else .35))
                R, T = np.eye(3), np.zeros(3)
                for j in range(3):
                    r = turn(axis, ((14, 26, 20), (10, 14, 12))[k == 1][j] + 3 * k)
                    r = r @ close if not j else r
                    p = R @ at[j] + T
                    R2 = R @ r
                    T = p - R2 @ at[j]
                    R = R2
                    q = self.fingers[f'finger{k}-{j + 1}{side}']
                    i = q[:, 0].astype(int)
                    v[i] += (v0[i] @ R.T + T - v0[i]) * q[:, 1:2]
        return v

    def joint(self, v, bone, side):
        b = self.bones.get(bone) or self.bones[bone + side]
        return v[self.joints[b['head']]].mean(0)

    def skeleton(self, v):
        return np.array([self.joint(v, AT[k], ('.L', '.R')[(k + 1) % 2]) for k in range(len(BONES))])


def tris(faces):
    f = np.array(faces)
    return np.vstack([f[:, [0, 1, 2]], f[:, [0, 2, 3]]])


class Field:
    """Metres to the skin on a grid around a person."""
    def __init__(self, v, f, w, lo, hi, step):
        self.lo, self.step = np.array(lo), step
        self.n = np.ceil((np.array(hi) - lo) / step).astype(int)
        p = v[f]
        n = np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0])
        big = np.linalg.norm(n, axis=1)
        n /= np.maximum(big, 1e-12)[:, None]
        # points over every face, closer than the grid
        share = [(1 / 3, 1 / 3, 1 / 3), (.7, .15, .15), (.15, .7, .15), (.15, .15, .7)]
        pts = np.concatenate([np.einsum('k,ikj->ij', s, p) for s in share] + [v[f[:, 0]]])
        nor = np.concatenate([n] * 5)
        self.tree, self.nor, self.pts = cKDTree(pts), nor, pts
        self.wp = np.concatenate([np.einsum('k,ikj->ij', s, w[f]) for s in share] + [w[f[:, 0]]])
        g = np.stack(np.meshgrid(*[self.lo[k] + np.arange(self.n[k]) * step for k in range(3)], indexing='ij'), -1)
        self.g = g
        q = g.reshape(-1, 3)
        d, i = self.tree.query(q, k=3, workers=2)
        s = np.einsum('ikj,ikj->ik', q[:, None] - pts[i], nor[i])
        self.d = (np.where(s.sum(1) > 0, 1, -1) * d[:, 0]).reshape(self.n)
        self.bone = self.wp[i[:, 0]].reshape(*self.n, -1)
        r = np.random.default_rng(1)
        self.noise = [self.waves(r, s) for s in ((.045, .045, .012), (.018, .018, .055))]

    def waves(self, r, size):
        a = gaussian_filter(r.normal(size=self.n), [s / self.step for s in size])
        return a / a.std()

    def bones(self, v, k=6):
        d, i = self.tree.query(v, k=k)
        a = 1 / (d + .012) ** 2
        w = np.einsum('ik,ikj->ij', a, self.wp[i])
        return w / w.sum(1, keepdims=True)

    def cut(self, f, count):
        from skimage.measure import marching_cubes
        f = np.pad(f, 1, constant_values=.05)
        v, t, _, _ = marching_cubes(f, 0.)
        v = (v - 1) * self.step + self.lo
        p = v[t]
        n = np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0])
        # outside is where f grows
        i = np.clip(((p.mean(1) + n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12) * self.step - self.lo) / self.step + 1).round().astype(int), 0, np.array(f.shape) - 1)
        if np.mean(f[tuple(i.T)]) < 0:
            t = t[:, ::-1]
        return [thin(v, t, c) if len(t) > c else (v, t) for c in count]


def melt(a, b, k):
    h = np.clip(.5 + .5 * (b - a) / k, 0, 1)
    return b + (a - b) * h - k * h * (1 - h)


def ramp(x, a, b):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


COUNT = {'top': (2600, 800, 240, 80), 'bottom': (1900, 600, 170, 60), 'shoes': (900, 280, 80, 26), 'hair': (1300, 400, 120, 36), 'skin': (4200, 1100, 260, 70), 'bag': (420, 160, 60, 24)}


def person(base, q):
    v = base.shape(q)
    J = base.skeleton(v)
    f = tris(base.faces['body'])
    w = base.w / np.maximum(base.w.sum(1, keepdims=True), 1e-9)
    tall = v[np.unique(f)][:, 2].max()
    used = v[np.unique(f)]
    F = Field(v, f, w, used.min(0) - .07, used.max(0) + .07, .0095)
    g, d, B = F.g, F.d, F.bone
    X, Y, Z = g[..., 0], g[..., 1], g[..., 2]
    side = np.where(Y > 0, 0, 1)

    def on(a, b):                             # how far along a bone, 0 at a, 1 at b, for both sides
        o = np.zeros(d.shape)
        for s in (0, 1):
            p, r = J[a + s], J[b + s] - J[a + s]
            o = np.where(side == s, ((g - p) @ r) / (r @ r), o)
        return o
    fore, upper, shin, thigh = on(9, 11), on(7, 9), on(15, 17), on(13, 15)
    arm = B[..., 7:13].sum(-1)
    leg = B[..., 13:21].sum(-1)
    hand = B[..., 11:13].sum(-1)
    head = B[..., 4] + B[..., 3]
    hip, waist, neck = J[13][2], J[1][2] + .02, J[3]
    n1, n2 = F.noise
    parts = []

    def put(name, field, slot, tone=(1, 1, 1), rough=.85, paint=None, bone=None):
        for k, (a, t) in enumerate(F.cut(field, COUNT[name])):
            parts.append((k, a, t, slot, tone, rough, paint, bone))
    def hang(name, hi, lo, wide, slot, flare):
        """Cloth that hangs from the hips around both legs: rings, wider to the hem, with folds that open downwards."""
        c = J[0]
        near = (Z > lo - .02) & (Z < hip + .02) & (d < 0) & (arm < .5)
        ax0, ax1, ay = X[near].min() - wide, X[near].max() + wide, np.abs(Y[near]).max() + wide
        near = (np.abs(Z - hi) < .02) & (d < 0) & (arm < .5)
        bx0, bx1, by = X[near].min() - wide, X[near].max() + wide, np.abs(Y[near]).max() + wide
        for k, (n, m) in enumerate(((48, 10), (28, 6), (14, 4), (8, 3))):
            th = np.linspace(0, 2 * np.pi, n, endpoint=False)
            rows = []
            for t in np.linspace(0, 1, m):
                z = hi + (lo - hi) * t
                down = float(ramp(np.array(hi - z), 0, max(hi - hip, .01)))      # from the waist to the hips
                x0, x1, half = (bx0 + (ax0 - bx0) * down, bx1 + (ax1 - bx1) * down, by + (ay - by) * down)
                grow = (1 + flare * max(t - .2, 0)) + .045 * t * np.sin(th * 7 + 1.3 * np.sin(th * 2)) * (k < 2)
                x, y = (np.sign(f) * np.abs(f) ** .78 for f in (np.cos(th), np.sin(th)))      # the thighs fill the corners of the oval
                rows.append(np.stack([(x0 + x1) / 2 + (x1 - x0) / 2 * x * grow, half * y * grow, np.full(n, z)], 1))
            from pack import grid
            a, t = grid(np.array(rows))

            def bones(a):
                t = np.clip((hi - a[:, 2]) / (hi - lo), 0, 1)
                return np.stack([np.zeros(len(a), int), np.where(a[:, 1] > 0, 13, 14)], 1), .93 * ramp(t, .05, .75) * ramp(np.abs(a[:, 1]), .0, .075)
            parts.append((k, a, t, slot, (1, 1, 1), .85, None, bones))
    # ---- trousers or skirt, then what is worn above
    female = q['sex'] == 'female'
    if q['bottom'] == 'skirt':
        hang('bottom', waist + .02 if q['top'] == 'shirt' else hip - .015, J[15][2] - .10, .026, BOTTOM, .22)
    else:
        slim = q['bottom'] == 'slim'
        off = np.where(thigh < 1, .010 + (.0 if slim else .012) * ramp(thigh, .1, .9), (.010 if slim else .022) + (.0 if slim else .012) * ramp(shin, .2, 1.))
        fold = .0035 * n1 * (.35 + ramp(shin, .55, .95) + np.exp(-((thigh - 1.) / .16) ** 2)) + .002 * n2
        e = d - off - fold
        e = np.where(arm > .45, np.maximum(e, .03), e)
        put('bottom', np.maximum(np.maximum(e, Z - waist - .045), np.maximum((shin - .965) * .4, -Z + .035)) if q['top'] != 'coat' else np.maximum(np.maximum(e, Z - J[15][2] - .19), np.maximum((shin - .965) * .4, -Z + .035)), BOTTOM)      # nothing under a coat that a step could push through it
    top = q['top']
    long = dict(jacket=hip - .05, hoodie=hip - .03, shirt=hip - .04, coat=hip - .06)[top]
    if top == 'shirt' and q['bottom'] == 'skirt':
        long = waist - .015                    # tucked in
    thick = dict(jacket=.024, hoodie=.022, shirt=.013, coat=.027)[top]
    sleeve = .42 if top == 'shirt' and q['race'] == 'african' else 2.
    off = thick + .006 * ramp(waist - Z, -.1, .25) * (arm < .5)
    fold = .0042 * n1 * np.where(arm > .5, .5 + np.exp(-((upper - 1) / .2) ** 2) + ramp(fore, .5, .9), .45 + .5 * np.exp(-((Z - waist) / .07) ** 2)) + .0026 * n2
    e = d - off - fold
    # below the hips the cloth goes over both legs
    fill = gaussian_filter((e < 0).astype(np.float32) * (arm < .5), [3, 8, 2])
    e = np.where((Z < hip + .06) & (arm < .5), np.minimum(e, (.40 - fill) * .06), e)
    if top == 'coat':
        hang('top', hip + .03, J[15][2] + (.10 if female else .02), thick + .010, TOP, .14)
    collar = neck[2] + (.055 if top != 'shirt' else .028)
    lean = (X - neck[0]) * .55                # a collar is lower in front
    e = np.maximum(e, Z - collar + lean)
    if top in ('coat', 'jacket'):             # the open front: a wedge with what is under it
        depth = np.clip((Z - (neck[2] - .20)) / .24, 0, 1)
        wedge = depth * .055 - np.abs(Y)
        front = X - neck[0] > .01
        e = np.where(front, np.maximum(e, np.minimum(wedge, .024)), e)
        inner = np.maximum(np.maximum(d - .009, Z - neck[2] - .035 + lean), np.maximum(neck[2] - .30 - Z, np.abs(Y) - .10))
        put('bag', np.maximum(inner, .0 - X + neck[0] - .02), INNER)
    if top in ('hoodie',):                    # the hood lies on the back
        c = np.array([neck[0] - .085, 0, neck[2] + .015])
        hood = (np.sqrt(((X - c[0]) / .075) ** 2 + (Y / .125) ** 2 + ((Z - c[2]) / .075) ** 2) - 1) * .075
        e = melt(e, hood, .025)
    e = np.maximum(e, np.where(arm > .45, (fore - (.99 if sleeve > 1 else 9.)) * .25, -1.))
    if sleeve < 1:
        e = np.maximum(e, np.where(arm > .45, (upper - sleeve - .1) * .28, -1.))
    e = np.where(hand > .75, .03, e)
    e = np.where((head > .6) & (Z > collar + .03), .03, e)
    seams = lambda a, n: 1 - .35 * ((np.abs(a[:, 1]) < .006) & (n[:, 0] > .3) & (top != 'hoodie') & (top != 'shirt'))  # noqa: E731
    put('top', np.maximum(e, long - Z), TOP, paint=lambda a, n: seams(a, n)[:, None] * np.ones(3))
    # ---- shoes: the toes grown together, a sole under them
    foot = B[..., 17:21].sum(-1) > .3
    low = np.where((shin > .80) | foot, d, .05)
    grown = (.5 - gaussian_filter((low < .006).astype(np.float32), 1.1)) * .022
    grown = np.maximum(grown, Z - (.105 if q['bottom'] != 'skirt' else .07))
    flat = np.where(Z < .05, grown, .05).min(2)[..., None]
    sole = np.maximum(np.broadcast_to(flat - .004, d.shape), np.abs(Z - .004) - .016)
    put('shoes', np.minimum(grown, sole), SHOE, rough=.45, paint=lambda a, n: np.where(a[:, 2:] < .019, np.array([[.35, .34, .33]]), 1.))
    # ---- hair
    top_ = J[4]
    skull = v[np.unique(tris(base.faces['body']))]
    skull = skull[skull[:, 2] > top_[2]]
    cx, cz, up = (skull[:, 0].min() + skull[:, 0].max()) / 2 - .01, top_[2] + .55 * (tall - top_[2]), tall
    rx = (X - cx) / .10
    rz = (Z - cz) / (tall - cz)
    line = rz - .58 + .42 * ramp(np.abs(Y), .046, .066) * ramp(-rx, -.62, -.40) + np.where(rx > 0, .10 * np.abs(Y / .075) ** 3 * -1, 0) + np.where(rx < .25, 1.3 * (.25 - rx), 0)      # over the brow, down behind the ears
    region = np.clip(line, -.4, .4) * .03
    style = q['hair']
    thickH = dict(short=.016, crop=.007, long=.017, bun=.013, tail=.012, bald=.0)[style]
    strand = .0022 * F.waves(np.random.default_rng(5), (.004, .004, .03)) if style != 'crop' else .0008 * n2
    if style != 'bald':
        h = np.maximum(d - thickH * (.55 + .45 * ramp(Z, cz - .05, up)) - strand, -region)
        if style == 'long':
            c = np.array([cx - .035, 0])
            t = np.clip((cz + .05 - Z) / .34, 0, 1)
            m = (np.hypot((X - c[0] + .035 * t) / (.085 - .035 * t), Y / (.098 - .012 * t)) - 1) * .07 - strand * 1.6
            m = np.where(Z > cz - .02, np.maximum(m, d - .026), m)
            m = np.maximum(np.maximum(m, (cz + .05 - .30) - Z), Z - cz - .06)
            face_ = np.where((X > cx + .03), .02, -1.)
            h = np.minimum(h, np.maximum(np.maximum(m, face_), -(d - .004)))
        if style in ('bun', 'tail'):
            c = np.array([cx - .115, 0, cz + (.055 if style == 'bun' else .03)])
            b = (np.sqrt(((X - c[0]) / .042) ** 2 + (Y / .045) ** 2 + ((Z - c[2]) / .04) ** 2) - 1) * .04
            if style == 'tail':
                t = np.clip((c[2] - Z) / .24, 0, 1)
                b = np.maximum(np.hypot(X - c[0] - .01 + .025 * np.sin(t * 2.4), Y * .8) - .026 * (1 - .7 * t) - strand, np.maximum(c[2] - .24 - Z, Z - c[2] - .02))
            h = np.minimum(h, b)
        h = np.where((Z < cz - .32) | (np.abs(Y) > np.where(Z > cz - .03, .098, .16)) | (np.abs(X - cx) > .24), .05, h)
        bits, n = label(h < 0)                  # specks by the ears are not hair
        size = np.bincount(bits.ravel(), minlength=n + 1)
        h = np.where((h < 0) & (size[bits] < .06 * size[1:].max()), .004, h)
        put('hair', h, HAIR, rough=.42, bone=4 if style != 'long' else None)
    if q.get('cap'):
        brow = cz + .36 * (tall - cz)
        rim = np.maximum(d - .017 - .004 * ramp(Z, brow, tall), brow - .012 * ramp(-rx, .2, .9) - Z)
        slope = np.abs(Z - brow - .012 + np.maximum(X - cx - .06, 0) * .32 + Y ** 2 * 2.2) - .0065      # bent over the eyes
        peak = np.maximum(np.maximum(np.hypot((X - cx - .085) / .105, Y / .078) * .09 - .09, slope), np.maximum(cx + .05 - X, -(d - .003)))
        put('hair', np.minimum(rim, peak), BAG, rough=.8, bone=4)
    # ---- things carried
    if q.get('pack'):
        c = np.array([J[2][0] - .20, 0, J[2][2] + .02])
        b = np.abs(g - c) - np.array([.055, .13, .20])
        b = np.linalg.norm(np.maximum(b, 0), axis=-1) + np.minimum(b.max(-1), 0) - .035
        strap = np.maximum(np.abs(np.abs(Y) - .105) - .018, np.maximum(np.abs(d - thick - .006) - .007, np.maximum(J[2][2] + .05 - Z, Z - J[3][2] - .05)))
        put('bag', np.where(arm < .8, np.minimum(b, strap), .05), BAG, rough=.6, bone=2)
    if q.get('bag'):
        c = np.array([J[0][0] + .02, -(np.abs(J[13][1]) + .17), hip - .03])
        b = np.abs(g - c) - np.array([.095, .02, .07])
        b = np.linalg.norm(np.maximum(b, 0), axis=-1) + np.minimum(b.max(-1), 0) - .015
        put('bag', b, BAG, rough=.45, bone=0)
    # ---- skin that is seen: the mesh itself
    bare = (w[:, 4] + w[:, 3] > .5) | (w[:, 11] + w[:, 12] > .35)
    if sleeve < 1:
        bare |= (w[:, 7:11].sum(1) > .5)
    if q['bottom'] == 'skirt':
        bare |= (w[:, 13:21].sum(1) > .5) & (v[:, 2] < J[15][2] - .03)
    near = bare[f].any(1) & (v[f][..., 2].max(1) < tall + 1)
    s = f[near]
    ids, back = np.unique(s, return_inverse=True)
    sv, sf = v[ids], back.reshape(-1, 3)
    eyeL = v[np.unique(base.faces['helper-l-eye'])]
    eyes = [eyeL.mean(0), eyeL.mean(0) * [1, -1, 1]]
    size = (eyeL[:, 2].max() - eyeL[:, 2].min()) / 2
    lip = v[base.joints['oris01____head']].mean(0) if 'oris01____head' in base.joints else None

    def face_paint(a, n):
        c = np.ones((len(a), 3))
        for e_ in eyes:
            r2 = np.hypot((a[:, 1] - e_[1]) / 1.0, (a[:, 2] - e_[2] - size * 1.75 - .10 * np.abs(a[:, 1] - e_[1])) * 3.4)
            ahead = a[:, 0] > e_[0]
            brow = np.clip(1.25 - r2 / (size * 1.5), 0, 1) * ahead
            c *= 1 - .80 * brow[:, None]
            lid = np.clip(1 - np.linalg.norm(a - e_, axis=1) / (size * 1.55), 0, 1)[:, None] * 1.6
            c *= 1 - np.clip(lid, 0, .4) * np.array([.55, .7, .7])
        if lip is not None:
            m = np.clip(1.35 - np.sqrt(((a[:, 1]) / .025) ** 2 + ((a[:, 2] - lip[2]) / .0115) ** 2), 0, 1) * (a[:, 0] > lip[0] - .022)
            c *= 1 - m[:, None] * np.array([.18, .52, .48])
        cheek = np.clip(1 - np.sqrt(((np.abs(a[:, 1]) - .04) / .022) ** 2 + ((a[:, 2] - eyes[0][2] + .035) / .02) ** 2), 0, 1) * (a[:, 0] > eyes[0][0] - .03)
        c *= 1 - cheek[:, None] * np.array([0., .12, .12])
        if style in ('bald', 'crop', 'short'):    # the shade of cut hair on the scalp
            z = ((a[:, 2] - cz) / (tall - cz) - .56 + np.where(a[:, 0] < cx + .02, 1.2 * (.2 - (a[:, 0] - cx) / .10), 0))
            c *= 1 - .35 * np.clip(z * 6, 0, 1)[:, None] * (a[:, 2] > neck[2] + .05)[:, None]
        return c
    for k, c in enumerate(COUNT['skin']):
        a, t = thin(sv, sf, c)
        parts.append((k, a, t, SKIN, (1, 1, 1), .50, face_paint, None))
    for k in range(2):
        for e_ in eyes:                       # white, iris, pupil by the angle to the look
            n = (14, 8)[k]
            th, ph = np.linspace(0, 1.45, 8 if not k else 5), np.linspace(0, 2 * np.pi, n, endpoint=False)
            rows = np.array([[[math.cos(q1), math.sin(q1) * math.cos(q2), math.sin(q1) * math.sin(q2)] for q2 in ph] for q1 in th]) * size * .985 + e_ - [size * .02, 0, 0]
            m = len(ph)
            t = np.array([[i * m + j, (i + 1) * m + j, (i + 1) * m + (j + 1) % m] for i in range(len(th) - 1) for j in range(m)] + [[i * m + j, (i + 1) * m + (j + 1) % m, i * m + (j + 1) % m] for i in range(len(th) - 1) for j in range(m)])
            mid = e_

            def look(a, n, mid=mid):
                u = np.degrees(np.arctan2(np.hypot(a[:, 1] - mid[1], a[:, 2] - mid[2]), a[:, 0] - mid[0] + size * .02))
                return np.where((u < 11)[:, None], [[.008, .008, .009]], np.where((u < 29)[:, None], [[.09, .06, .035]], [[.62, .58, .55]]))
            parts.append((k, rows.reshape(-1, 3), t[:, [0, 2, 1]] if np.dot(np.cross(rows[1, 0] - rows[2, 0], rows[2, 1] - rows[2, 0]), rows[2, 0] - e_) < 0 else t, EYE, (1, 1, 1), .08, look, 4))
    out = []
    for k in range(4):
        all_ = []
        for d_, a, t, slot, tone, rough, paint, bone in parts:
            if d_ != k or not len(t):
                continue
            p, n = smooth(a, t, 60 if slot not in (SKIN, HAIR) else 80)
            c = np.zeros((len(t), 3), KIND)
            flatp, flatn = p.reshape(-1, 3), n.reshape(-1, 3)
            c['at'] = np.round(p * 1000)
            c['slot'] = slot
            c['n'] = octahedron(n)
            col = np.ones((len(flatp), 3)) * tone
            if paint:
                col = col * paint(flatp, flatn)
            c['color'][..., :3] = np.round(np.sqrt(np.clip(col, 0, 1)) * 255).reshape(-1, 3, 3)
            c['color'][..., 3] = round(rough * 255)
            if callable(bone):
                o, share = bone(flatp)
            elif bone is None:
                b = F.bones(flatp)
                o = np.argsort(-b, 1)[:, :2]
                s = np.take_along_axis(b, o, 1)
                share = s[:, 1] / np.maximum(s.sum(1), 1e-9)
            else:
                o, share = np.full((len(flatp), 2), bone), np.zeros(len(flatp))
            c['bone'] = o[:, 0].reshape(-1, 3)
            c['more'][..., 0] = o[:, 1].reshape(-1, 3)
            c['more'][..., 1] = np.round(share * 255).reshape(-1, 3)
            all_.append(c)
        out.append(np.concatenate(all_))
    return dict(tall=float(tall), sex=int(female), details=out)


# ---- how they move: the angles of hip, knee and ankle over a step as gait laboratories print them, drawn by hand from the usual curves

def turn(axis, degrees):
    a = math.radians(degrees)
    x, y, z = np.asarray(axis, float) / np.linalg.norm(axis)
    c, s = math.cos(a), math.sin(a)
    return np.array([[c + x * x * (1 - c), x * y * (1 - c) - z * s, x * z * (1 - c) + y * s], [y * x * (1 - c) + z * s, c + y * y * (1 - c), y * z * (1 - c) - x * s], [z * x * (1 - c) - y * s, z * y * (1 - c) + x * s, c + z * z * (1 - c)]])


def bent(J, local):
    """Matrices (bones, 3, 4) that take the resting body to a pose; local: turns of the bones in the axes of the body."""
    R, T = [], []
    for k, p in enumerate(PARENT):
        r = local.get(k, np.eye(3))
        if p < 0:
            R.append(r)
            T.append(J[k].copy())
        else:
            R.append(R[p] @ r)
            T.append(T[p] + R[p] @ (J[k] - J[p]))
    return np.array([np.c_[R[k], T[k] - R[k] @ J[k]] for k in range(len(J))])


def turned(q):
    x, y, z, w = np.asarray(q, float) / np.linalg.norm(q)
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def quaternion(R):
    from scipy.spatial.transform import Rotation
    q = Rotation.from_matrix(R).as_quat()
    return q if q[3] >= 0 else -q


def skinned(M, v):
    """Corners of a detail in a pose."""
    p, k = np.c_[v['at'] / 1000., np.ones(len(v))], v['more'][:, 1:2, None] / 255.
    return np.einsum('ijk,ik->ij', M[v['bone']] * (1 - k) + M[v['more'][:, 0]] * k, p)


def captured(path, names):
    """Walks as gait.cpp writes them: metres and seconds of two steps, turns (32, bones, 4), places of the pelvis (32, 3)."""
    all_, lines = {}, open(path).read().split('\n')
    for i, l in enumerate(lines):
        if l.startswith('clip '):
            _, name, n, seconds, stride = l.split()
            a = np.array([[float(k) for k in x.split()] for x in lines[i + 1:i + 1 + int(n)]])
            all_[name] = float(stride), float(seconds), a[:, :-3].reshape(len(a), len(BONES), 4), a[:, -3:]
    return [all_[n] for n in names]


def joint_at(J, M, k):
    return M[k] @ np.r_[J[k], 1]


def stepped(J, R, at, s, goal):
    """Bends hip and knee so that an ankle comes to `goal`; the foot keeps its turn."""
    M = bent(J, dict(enumerate(R)))
    M[:, :, 3] += at - J[0]
    hip, knee, ankle = (joint_at(J, M, k + s) for k in (13, 15, 17))
    a, b = np.linalg.norm(knee - hip), np.linalg.norm(ankle - knee)
    way = goal - hip
    c = min(np.linalg.norm(way), (a + b) * .9995)
    way /= np.linalg.norm(way)
    ahead = knee - hip - way * ((knee - hip) @ way)
    ahead = ahead / np.linalg.norm(ahead) if np.linalg.norm(ahead) > 1e-4 else M[13 + s][:, 0]
    x = (a * a + c * c - b * b) / (2 * c)
    bend = hip + way * x + ahead * math.sqrt(max(a * a - x * x, 0))

    def between(u, w):
        u, w = u / np.linalg.norm(u), w / np.linalg.norm(w)
        n = np.cross(u, w)
        q = np.r_[n, 1 + u @ w]
        return turned(q)
    thigh = between(knee - hip, bend - hip) @ M[13 + s][:, :3]
    shin = between(ankle - knee, hip + way * c - bend) @ M[15 + s][:, :3]
    R[13 + s], R[15 + s], R[17 + s] = M[0][:, :3].T @ thigh, thigh.T @ shin, shin.T @ M[17 + s][:, :3]


def lowered(R):
    """The shoulders sink as the arms come down from the pose the body was made in; the arms keep their turns."""
    for s, e in ((0, 1), (1, -1)):
        d = turn((1, 0, 0), -e * SINK)
        R[5 + s], R[7 + s] = d @ R[5 + s], (d @ R[5 + s]).T @ R[5 + s] @ R[7 + s]
    return R


def moves(J, detail, female, walks):
    """Rows of poses: places of the pelvis and turns of the bones."""
    J = np.array(J)
    v = detail[(detail['slot'] == SHOE) & np.isin(detail['bone'], (17, 18, 19, 20))]
    v = v[np.unique(v['at'], axis=0, return_index=True)[1]]
    side = np.isin(v['bone'], (17, 19)).astype(int) ^ 1
    toe = np.isin(v['bone'], (19, 20)) | (np.isin(v['more'][:, 0], (19, 20)) & (v['more'][:, 1] > 100))

    def pose(R, root):
        M = bent(J, dict(enumerate(R)))
        M[:, :, 3] += root - J[0]
        return M
    rows = []
    for stride, seconds, q, at in walks:
        R = [[turned(b) for b in r] for r in q]
        def sole(k, s, part=slice(None)):
            i = side == s
            i = i & part if isinstance(part, np.ndarray) else i
            return skinned(pose(R[k], at[k]), v[i])[:, 2].min()
        # a constant height: the sole of the foot that carries is on the ground
        heel = np.array([min(sole(k, s, ~toe) for s in (0, 1)) for k in range(WALK)])
        at = at - [0, 0, np.median(heel)]
        lift = np.maximum(-(heel - np.median(heel)), 0)
        at[:, 2] += sum(np.roll(lift, k) * c for k, c in ((-1, .25), (0, .5), (1, .25)))
        ankles = np.array([[joint_at(J, pose(R[k], at[k]), 17 + s) for s in (0, 1)] for k in range(WALK)])
        # the knee of the leg that carries is nearly straight: the pelvis rises over it
        rise = np.zeros(WALK)
        for k in range(WALK):
            M, room = pose(R[k], at[k]), []
            for s in (0, 1):
                hip, knee = joint_at(J, M, 13 + s), joint_at(J, M, 15 + s)
                a, b, d = np.linalg.norm(knee - hip), np.linalg.norm(ankles[k, s] - knee), hip - ankles[k, s]
                if sole(k, s) < .012:
                    most = a * a + b * b + 2 * a * b * math.cos(math.radians(9))
                    room.append(math.sqrt(max(most - d[0] ** 2 - d[1] ** 2, 0)) - d[2])
            rise[k] = np.clip(min(room, default=.03), 0, .03)
        rise = np.min([np.roll(rise, k) for k in (-1, 0, 1)], 0)
        rise = sum(np.roll(rise, k) * c for k, c in ((-2, .1), (-1, .2), (0, .4), (1, .2), (2, .1)))
        at[:, 2] += rise
        for k in range(WALK):
            for s in (0, 1):
                stepped(J, R[k], at[k], s, ankles[k, s])
        for s in (0, 1):
            ankle = ankles[:, s]
            speed = (np.roll(ankle[:, 0], -1) - np.roll(ankle[:, 0], 1) + 2 * stride / WALK) / (2 * seconds / WALK)
            swing = ramp(speed, .7, 2.2)
            low = np.array([sole(k, s) for k in range(WALK)])
            need = np.maximum(.022 * swing - low, 0) * (swing > 0)
            need = np.maximum(need, sum(np.roll(need, k) * c for k, c in ((-1, .25), (0, .5), (1, .25))))
            for k in range(WALK):
                if need[k] > 1e-4:
                    stepped(J, R[k], at[k], s, ankle[k] + [0, 0, need[k]])
                for _ in range(24):         # toes bend where the shoe would go into the ground
                    if sole(k, s, toe) > -.003:
                        break
                    R[k][19 + s] = R[k][19 + s] @ turn((0, 1, 0), -2)
        for k in range(WALK):
            rows.append((at[k], lowered(R[k])))
    flex = lambda a: turn((0, 1, 0), -a)  # noqa: E731    a limb that hangs swings ahead
    rest = {}
    for s, e in ((0, 1), (1, -1)):            # the arms come down to the sides
        a = J[9 + s] - J[7 + s]
        out = math.degrees(math.atan2(abs(a[1]), -a[2]))
        fore = J[11 + s] - J[9 + s]
        out2 = math.degrees(math.atan2(abs(fore[1]), -fore[2]))
        rest[s] = turn((1, 0, 0), e * -(out - (9 if female else 11))), turn((1, 0, 0), e * -(out2 - out + 2)), flex(-math.degrees(math.atan2(a[0], -a[2])))

    def arms(local, s, swing, elbow, inward=0., across=0.):
        a, b, straight = rest[s]
        e = 1 if s == 0 else -1
        local[7 + s] = turn((1, 0, 0), -e * inward) @ flex(swing) @ straight @ a
        # the forearm bends in the plane it already lies in: ahead, seen from the upper arm turned down
        up = straight @ a
        d = up @ b @ (J[11 + s] - J[9 + s])
        local[9 + s] = up.T @ turn((0, 0, 1), -e * across) @ flex(elbow - math.degrees(math.atan2(d[0], -d[2]))) @ up @ b
    for name in POSES:
        ground = None
        for k in range(IDLE):                 # who stands breathes, looks about and shifts a little
            t = 2 * math.pi * k / IDLE
            breath, look, sway = math.sin(2 * t), math.sin(t) + .45 * math.sin(2 * t + 1.1) + .3 * math.sin(3 * t + 2.3), math.sin(t + .7)
            L = {}
            arms(L, 0, 2 + sway, 12 + breath)
            arms(L, 1, -1 - sway, 14 + breath)
            nod, face = 0., 0.
            if name == 'stand':
                L[0] = turn((1, 0, 0), 4)
                L[1] = turn((1, 0, 0), -4)
                L[14] = L[0].T @ turn((1, 0, 0), 5)
                L[13] = L[0].T @ turn((1, 0, 0), -7) @ flex(9)
                L[15] = flex(-14)
                L[17] = flex(5)
                face = 8 + 16 * look
            if name == 'wait':
                arms(L, 0, 4 + .6 * breath, 58, 0, 52)
                arms(L, 1, 4 + .6 * breath, 63, 0, 52)
                L[13], L[14] = turn((1, 0, 0), 5), turn((1, 0, 0), -5)
                face = -12 + 18 * look
            if name == 'phone':
                arms(L, 1, 22 + .5 * breath, 92, 0, 34)
                L[13], L[14] = turn((1, 0, 0), 4), turn((1, 0, 0), -4)
                L[3] = turn((0, 1, 0), 10)
                nod, face = 18 + 1.5 * sway, 3 * look
            if name == 'sit':
                L[0] = turn((0, 1, 0), -6)
                for s, e in ((0, 1), (1, -1)):
                    L[13 + s] = L[0].T @ turn((1, 0, 0), e * 5) @ flex(86)
                    L[15 + s] = flex(-84 - 6 * s)
                    arms(L, s, 26 + .5 * breath, 44, 0, 14)
                L[1] = turn((0, 1, 0), 8)
                face = 14 * look
            L[2] = turn((1, 0, 0), .9 * sway) @ turn((0, 1, 0), -.7 * breath) @ turn((0, 0, 1), .15 * face)
            L[4] = turn((0, 0, 1), .85 * face) @ turn((0, 1, 0), nod + .7 * breath)
            R = [L.get(b, np.eye(3)) for b in range(len(BONES))]
            if ground is None:
                ground = skinned(pose(R, J[0]), v)[:, 2].min()
            rows.append((J[0] - [0, 0, ground], lowered(R)))
    return rows, [(w[0], w[1]) for w in walks]


def packed(a):
    a = a.reshape(-1)
    u, back = np.unique(a, return_inverse=True)
    if len(u) > 65535:
        raise SystemExit(f'{len(u)} corners do not fit')
    first = np.full(len(u), len(back))
    np.minimum.at(first, back, np.arange(len(back)))
    order = np.argsort(first)
    rank = np.empty(len(u), int)
    rank[order] = np.arange(len(u))
    return u[order].tobytes(), rank[back].astype('<u2').tobytes(), len(u), len(back)


def assemble(parts, out):
    head = body = moves_ = b''
    n = len(PEOPLE)
    for i in range(n):
        q = pickle.load(open(f'{parts}/person{i}.part', 'rb'))
        J = np.loadtxt(f'{parts}/skeleton{i}.txt', usecols=(2, 3, 4))
        rows, walks = moves(J, q['details'][1].reshape(-1), q['sex'], captured(f'{parts}/walk{i}.txt', GAITS[i]))
        head += struct.pack('<fI4f', q['tall'], q['sex'], *walks[0], *walks[1])
        for d in q['details']:
            a, b, c, k = packed(d)
            head += struct.pack('<2I', c, k)
            body += a + b + b'\0' * (-len(b) % 4)
        head += J.astype('<f4').tobytes()
        moves_ += b''.join(np.round(np.r_[at * 8000, np.concatenate([quaternion(r)[:3] for r in R]) * 32767]).astype('<i2').tobytes() for at, R in rows)
    raw = b'GPP2' + struct.pack('<3I', n, len(BONES), 2 * WALK + IDLE * len(POSES)) + head + moves_ + b'\0' * (-len(moves_) % 4) + body
    Path(out).write_bytes(zlib.compress(raw, 9))
    print(n, 'people', len(raw) // 1024, 'KB,', Path(out).stat().st_size // 1024, 'KB deflated')


def preview(q, J, path):
    import bpy
    from mathutils import Vector
    s = bpy.context.scene
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    s.render.engine, s.cycles.samples, s.cycles.use_denoising = 'CYCLES', 20, False
    s.render.resolution_x, s.render.resolution_y = 1500, 720
    s.view_settings.view_transform = 'AgX'
    w = bpy.data.worlds.new('w')
    s.world = w
    w.use_nodes = True
    w.node_tree.nodes['Background'].inputs[0].default_value = (.55, .65, .8, 1)
    bpy.ops.object.light_add(type='SUN', rotation=(.7, .5, 0))
    bpy.context.object.data.energy = 3
    bpy.ops.mesh.primitive_plane_add(size=300)
    tones = {SKIN: (.50, .29, .20), HAIR: (.05, .03, .018), TOP: (.05, .08, .14), BOTTOM: (.06, .06, .065), SHOE: (.03, .022, .018), INNER: (.6, .6, .58), BAG: (.16, .07, .03), EYE: (1, 1, 1)}
    from pack import normals_of
    rows = moves(J, q['details'][1].reshape(-1), q['sex'], [])[0]          # of POSES only: the walks come later
    for j, (row, detail, spin) in enumerate(((0, 0, .5), (0, 0, 2.6), (16, 0, .5), (32, 0, .2), (16, 1, .5), (32, 2, .5), (48, 0, .8))):
        a = q['details'][detail].reshape(-1)
        at, R = rows[row]
        M = bent(J, dict(enumerate(R)))
        M[:, :, 3] += at - J[0]
        p = np.c_[a['at'] / 1000., np.ones(len(a))]
        k = a['more'][:, 1:2] / 255.
        m = M[a['bone']] * (1 - k[..., None]) + M[a['more'][:, 0]] * k[..., None]
        p, n = np.einsum('ijk,ik->ij', m, p), np.einsum('ijk,ik->ij', m[..., :3], normals_of(a['n']))
        me = bpy.data.meshes.new('p')
        me.from_pydata(p.tolist(), [], np.arange(len(p)).reshape(-1, 3).tolist())
        c = me.color_attributes.new('c', 'FLOAT_COLOR', 'CORNER')
        col = (a['color'] / 255.) ** [2, 2, 2, 1]
        col[:, :3] *= np.array([tones[t] for t in range(8)])[a['slot']]
        c.data.foreach_set('color', col.astype(np.float32).ravel())
        me.normals_split_custom_set(n.tolist())
        o = bpy.data.objects.new('p', me)
        o.location, o.rotation_euler = (0, (j - 3) * .95, 0), (0, 0, spin)
        bpy.context.collection.objects.link(o)
        mat = bpy.data.materials.new('m')
        mat.use_nodes = True
        t = mat.node_tree
        vc = t.nodes.new('ShaderNodeVertexColor')
        vc.layer_name = 'c'
        t.links.new(vc.outputs[0], t.nodes['Principled BSDF'].inputs['Base Color'])
        t.links.new(vc.outputs[1], t.nodes['Principled BSDF'].inputs['Roughness'])
        me.materials.append(mat)
    cam = bpy.data.objects.new('c', bpy.data.cameras.new('c'))
    cam.data.lens = 60
    bpy.context.collection.objects.link(cam)
    s.camera = cam
    cam.location = (11.5, 0, 1.9)
    cam.rotation_mode = 'QUATERNION'
    cam.rotation_quaternion = (Vector((0, 0, .92)) - cam.location).to_track_quat('-Z', 'Y')
    s.render.filepath = path
    s.render.image_settings.file_format = 'JPEG'
    bpy.ops.render.render(write_still=True)


def main():
    a = argparse.ArgumentParser()
    a.add_argument('data')
    a.add_argument('out')
    a.add_argument('--only')
    a.add_argument('--preview')
    a.add_argument('--assemble', action='store_true')
    a.add_argument('--joints', action='store_true')
    q = a.parse_args()
    if q.assemble:
        return assemble(q.data, q.out)
    base = Base(q.data)
    for i, p in enumerate(PEOPLE):
        if q.only and str(i) not in q.only.split(','):
            continue
        J = base.skeleton(base.shape(p))
        open(f'{q.out}/skeleton{i}.txt', 'w').write(''.join('%s %d %.5f %.5f %.5f\n' % (n, k, *j) for n, k, j in zip(BONES, PARENT, J)))
        if q.joints:
            continue
        r = person(base, p)
        pickle.dump(r, open(f'{q.out}/person{i}.part', 'wb'))
        print(i, round(r['tall'], 2), 'm', [len(d) for d in r['details']], flush=True)
        if q.preview:
            preview(r, J, f'{q.preview}/person{i}.jpg')


if __name__ == '__main__':
    main()
