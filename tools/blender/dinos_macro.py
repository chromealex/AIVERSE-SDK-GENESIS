"""Triceratops for a lens at a metre: the same animal as in dinos.py with feet worked out, for the shot in which it steps down before the camera.

    python3 tools/blender/dinos_macro.py OUT [--size 4096] [--faces 34000]
    node tools/world/herd.mjs --apart --large examples/world/bygone OUT/triceratops-macro.glb

The forefoot has five digits: hooves on the inner three, the outer two are small and bare (Fujiwara 2009). Prints of large polygonal
scales are known from the trunk; the size of the scales on the foot, the folds and the colour are our drawing.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import argparse
import sys
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree

sys.path.insert(0, str(Path(__file__).resolve().parent))
from beasts import fbm, make, step  # noqa: E402
from beast_kinds import _mix  # noqa: E402
from dinos import KINDS, TRI_FORE, TRI_HIND, TRI_HT, tri, tri_frill, tri_sheets  # noqa: E402,F401
from dinos_kit import C, both, folds, one, scales, toes  # noqa: E402

FORE = ((-52, .80), (-22, 1.0), (8, .98), (38, .74), (66, .56))
FORE_LONG, FORE_R, HIND_LONG, HIND_R = .27, .080, .36, .092


def where(v):
    """1 on the feet up to the wrist, 0 above."""
    y = np.abs(v[:, 1])
    return step(.95, .80, v[:, 2]) * step(.38, .44, y) * step(2.3, 2.2, v[:, 0])


def cells(v, gap, seed):
    """Polygons about `gap` across: depth of the groove 0..1 at a point (1 in the groove), and a number 0..1 of the polygon."""
    rng = np.random.default_rng(seed)
    q = np.floor(v / gap + rng.uniform(0, 1, 3)).astype(np.int64)
    order = rng.permutation(len(v))
    _, first = np.unique(q[order] @ np.array([1, 100003, 10000600009]), return_index=True)
    seeds = v[order[first]]
    d, i = cKDTree(seeds).query(v, k=2, workers=-1)
    # neighbours of the grid that came too close to each other are one polygon
    return 1 - step(.0, .30, (d[:, 1] - d[:, 0]) / gap), rng.uniform(0, 1, len(seeds))[i[:, 0]], np.clip(d[:, 0] / gap, 0, 1)


def relief(v, n, c, r, share):
    z = v[:, 2]
    warp = fbm(v * 6, 301, 3)[:, None] * .020
    w = v + warp
    big, tone, far = cells(w, .030, 311)
    small, tone2, far2 = cells(w, .0125, 313)
    fine = step(-.10, .22, fbm(v * 5, 307, 3) + .5 * step(.40, .60, z) - .25 * step(.30, .16, z))      # fine scales in the bend of the wrist, large on the shin and over the toes
    groove = big * (1 - fine) + small * fine
    dome = (1 - far ** 2 * 1.6) * .0017 * (1 - fine) + (1 - far2 ** 2 * 1.6) * .0007 * fine
    # Skin gathers in rings over the foot and between the toes.
    ring = np.abs(fbm(np.c_[v[:, 0] * 3.5, v[:, 1] * 3.5, z * 26] + fbm(v * 7, 317, 2)[:, None] * .5, 319, 2))
    ring = step(.16, 0., ring) * step(.12, .22, z) * step(.75, .55, z)
    lift = share * (dome - groove * (.0019 * (1 - fine) + .0010 * fine) - .0055 * ring + .0006 * fbm(v * 90, 323, 2))
    lift = lift - .6 * share * folds(v, n, 81, .016, 1.2)                                               # the folds of the whole animal are too rough for a lens
    t = tone * (1 - fine) + tone2 * fine
    c = c * (1 + share * (.55 * (t - .5)))[:, None]
    c = c * (1 + share * .28 * fbm(v * 9, 341, 3))[:, None] * (1 - .30 * share)[:, None]
    dust = C(.33, .25, .175)
    c = _mix(c, dust * .8, share * np.clip(groove * .42 + ring * .30, 0, .6))
    mud = step(.17, .02, z + .05 * fbm(v * 11, 331, 3)) * (.55 + .45 * step(-.3, .3, fbm(v * 34, 337, 3)))
    c = _mix(c, C(.150, .105, .068), share * mud * .80)
    return lift, np.clip(c, .004, .9), r + share * (.10 * mud + .05 * groove - .06 * (1 - groove) * (1 - mud))


def hoof(at, a, long, wide, high, low, seed):
    """A blunt hoof: a wall that slopes out to the ground, domed over, worn and chipped along the edge."""
    nu, nv = (9, 22) if low else (90, 260)
    h, p = np.meshgrid(np.linspace(0, 1, nu), np.arange(nv) / nv * 2 * np.pi, indexing="ij")
    g = np.maximum(1 - np.clip((h - .12) / .88, 0, 1) ** 2.3, 0) ** .62 * (1 - .10 * h)
    x, y = np.cos(p), np.sin(p)
    square = (np.abs(x) ** 2.6 + np.abs(y) ** 2.6) ** (-1 / 2.6)
    raw = np.stack([x * 6, y * 6, h * 1.5], -1).reshape(-1, 3) + seed
    rib = 0 if low else fbm(np.c_[raw[:, 0] * 5, raw[:, 1] * 5, raw[:, 2] * .8], 401, 3).reshape(nu, nv) * .011
    ring = 0 if low else .008 * np.sin(h * 44 + 1.6 * fbm(raw * .5, 403, 2).reshape(nu, nv)) * step(.98, .6, h)
    chip = 0 if low else .05 * step(.16, 0., h) * step(.05, .45, fbm(raw * [1.6, 1.6, .4], 407, 3).reshape(nu, nv))
    R = g * square * (1 + rib + ring - chip)
    d, s = C(np.cos(a), np.sin(a), 0), C(-np.sin(a), np.cos(a), 0)
    v = (C(*at, 0) + (x * R * long)[..., None] * d + (y * R * wide)[..., None] * s + (h * high)[..., None] * C(0, 0, 1) + (.30 * long * h * -1)[..., None] * d).reshape(-1, 3)
    i = np.arange(nu * nv).reshape(nu, nv)
    q = np.roll(i, -1, 1)
    f = np.concatenate([np.stack([i[:-1], q[:-1], q[1:]], -1).reshape(-1, 3), np.stack([i[:-1], q[1:], i[1:]], -1).reshape(-1, 3), np.stack([np.full(nv - 2, i[0, 0]), i[0, 2:], i[0, 1:-1]], -1)])
    c = _mix(C(.060, .044, .030), C(.160, .118, .078), step(-.5, .6, fbm(np.c_[raw[:, 0] * 4, raw[:, 1] * 4, raw[:, 2] * .7], 409, 3)))
    k = h.ravel()
    c = _mix(c, C(.30, .235, .165), step(.20, .02, k + .08 * fbm(raw * 3, 411, 2)) * .55)                # worn and dusty at the edge
    c = _mix(c, C(.155, .108, .070), step(.0, .5, fbm(raw * 2.2, 413, 3) - .4 * k) * .55)               # dry mud
    return v, f, c, np.full(len(v), .57)


def sheets(low):
    out = [q for q in tri_sheets(low) if q[0][:, 2].max() > .6]                                           # all but the claws of dinos.py
    for k, (at, bone, digits, long, r) in enumerate(((TRI_FORE, "hoof", FORE[:3], FORE_LONG, FORE_R), (TRI_HIND, "toe", TRI_HT, HIND_LONG, HIND_R))):
        for i, (a, s) in enumerate(digits):
            a, q = np.radians(a), r * (.8 + .2 * s)
            p = (at[0] + np.cos(a) * long * s * .84, at[1] + np.sin(a) * long * s * .84)
            v, f, c, rough = hoof(p, a, q * 1.35, q * 1.12, q * 1.34, low, 7.3 * i + 40 * k)
            out += both(v, f, c, rough, one(v, bone))
    return out


def parts():
    keep = [p for p in tri() if not p.name.startswith(("finger", "toe"))]
    return keep + toes("finger", TRI_FORE, "hoof", FORE, FORE_LONG, FORE_R, .035) + toes("toe", TRI_HIND, "toe", TRI_HT, HIND_LONG, HIND_R, .045)


KIND = {**KINDS["triceratops"], "parts": parts, "sheets": sheets, "bump": scales(44, 90, .0022), "cell": .016, "macro": {"where": where, "rounds": 2, "scale": 4.6, "relief": relief}}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("--size", type=int, default=4096)
    ap.add_argument("--faces", type=int, default=34000)
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    make("triceratops-macro", KIND, a.out, a.size, a.faces)


if __name__ == "__main__":
    main()
