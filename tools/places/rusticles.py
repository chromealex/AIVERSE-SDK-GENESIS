#!/usr/bin/env python3
"""Shapes of rusticles for tools/places/wrecks.py: ropes of rust grown together, round, beaded and porous.

Every shape is a field of distances to many beads, melted into one another, with pits and warts, turned into a mesh and thinned out
thrice: met face to face, near and far. Needs numpy, scikit-image and fast-simplification; writes examples/world/wreck/rusticles.bin, from which
the viewer draws every rusticle of every wreck. The order of the shapes is that of GROWN in wrecks.py.

  clump    a bunch that hangs from a rail or an edge, about a metre long before it is scaled
  apron    a curtain that has run down a plate, a metre wide, flat at the back (z = 0)
  cord     one thick rope
  crust    a knob that grows on a bar or a casting
  lump     what has fallen: flakes and clods, half in the mud
  stream   a ragged ridge of crust that has run two metres down a plate, flat at the back
  spike    a needle of young lime with smaller ones up its side, a metre tall (Lost City, tools/places/lost_city.py)
  knob     a drop of old lime that hangs over what is below it, flat at the back; crest: a row of fingers; slab: a broken fibrous piece, a metre long
  lily     a feather star with its ten arms spread; fan: a small gorgonian, a bush of polyps
"""
import sys
from pathlib import Path

import numpy as np

OUT = Path(__file__).resolve().parents[2] / "examples/world/wreck/rusticles.bin"


def noise(p, wave, seed):
    """Smooth value noise between -1 and 1."""
    q = p / wave
    i = np.floor(q).astype(np.int64)
    f = q - i
    f = f * f * (3 - 2 * f)
    out = 0
    for c in range(8):
        o = np.array([c & 1, c >> 1 & 1, c >> 2 & 1])
        h = (i + o) @ np.array([73856093, 19349663, 83492791]) + seed * 2654435
        h = (h ^ (h >> 13)) * 1274126177 & 0x7fffffff
        h = ((h ^ (h >> 16)) & 0xffff) / 32767.5 - 1
        out = out + h * np.prod(np.where(o, f, 1 - f), -1)
    return out


def beads(r, kind):
    """Centres and radii of the beads."""
    C, R = [], []

    def rope(at, long, thick, lean=.10, out=None):
        n = max(3, int(long / (thick * .85)))
        k = np.linspace(0, 1, n)
        way = np.cumsum(r.normal(0, lean, (n, 2)), 0) * thick
        c = np.stack([at[0] + way[:, 0], at[1] - k * long, at[2] + way[:, 1]], 1)
        if out is not None:
            c[:, 2] = np.maximum(c[:, 2] * 0 + at[2] + np.abs(way[:, 1]) * .5, 0)
        s = thick * (1.0 - .30 * k ** 2) * r.uniform(.72, 1.22, n)
        s[-1] *= .75
        C.append(c), R.append(s)

    if kind == "clump":
        for _ in range(r.integers(7, 12)):
            a, d = r.uniform(0, 6.28), .20 * np.sqrt(r.random())
            rope((np.cos(a) * d, r.uniform(-.05, .02), np.sin(a) * d), r.uniform(.2, 1.) * (1.15 - 3 * d), r.uniform(.036, .075))
        for _ in range(14):
            i = r.integers(len(C))
            j = r.integers(len(C[i]))
            C.append(C[i][j:j + 1] + r.normal(0, .06, 3)), R.append(np.array([r.uniform(.03, .06)]))
    elif kind == "apron":
        for x in np.sort(r.uniform(-.5, .5, 30)):
            long = r.uniform(.12, 1.) ** 1.2 * (1.1 - 1.5 * abs(x))
            rope((x, r.uniform(-.22, .05), r.uniform(-.015, .025)), max(long, .10), r.uniform(.022, .058), .15, 1)
            k = np.linspace(0, 1, len(C[-1]))
            C[-1][:, 2] -= .035 * np.clip(1 - k * 4, 0, 1)                                 # the root lies in the plate
        for _ in range(26):
            y = r.uniform(-.55, .03)
            C.append(np.array([[r.uniform(-.45, .45) * (1 + .6 * y), y, -.02]])), R.append(np.array([r.uniform(.035, .075)]))
    elif kind == "cord":
        rope((0, 0, 0), 1., .085, .16)
        rope((.05, 0, .03), r.uniform(.3, .7), .06, .16)
    elif kind == "stream":                                            # a wandering ridge that breaks off, melts together again and sends branches out
        long, wide = 2. * r.uniform(.8, 1.), r.uniform(.045, .085)
        line = np.cumsum(r.normal(0, .011, 101))
        line -= np.linspace(line[0], line[-1] * .4, 101)
        thick = np.interp(np.linspace(0, 1, 101), np.linspace(0, 1, 14), r.uniform(.15, 1.5, 14)) * np.interp(np.linspace(0, 1, 101), [0, .04, .6, 1], [.6, 1, .85, .25])
        for _ in range(520):                                          # knobs of every size, thrown and not laid in rows: thick places, thin places, gaps
            k = r.random()
            w = float(np.interp(k, np.linspace(0, 1, 101), thick))
            if r.random() > .25 + w:
                continue
            big = r.uniform(.010, .021) if r.random() < .72 else r.uniform(.026, .050)
            C.append(np.array([[float(np.interp(k, np.linspace(0, 1, 101), line)) + r.normal(0, wide * (.35 + .55 * w)), -k * long, r.uniform(-.012, .022) + .4 * big]])), R.append(np.array([big]))
        for _ in range(7):
            a = r.uniform(-1.3, 0)
            rope((r.uniform(-.17, .17), a, .012), r.uniform(.3, 1.) * (2 + a) * .6, r.uniform(.013, .030), .14, 1)
    elif kind == "lily":
        for i in range(10):
            a, k = (i + r.uniform(-.3, .3)) / 10 * 6.283, np.linspace(0, 1, 34)
            turn = k * r.uniform(1.4, 2.4)
            out = np.cumsum(np.cos(turn)) / 34 * .62
            fore = np.cumsum(np.sin(turn)) / 34 * .62
            C.append(np.stack([np.cos(a) * out, np.sin(a) * out, fore], 1)), R.append(.024 * (1 - .65 * k))
        C.append(np.zeros((1, 3))), R.append(np.array([.05]))
    elif kind == "fan":
        C.append(np.stack([0 * np.linspace(0, .5, 20), np.linspace(0, .5, 20), 0 * np.linspace(0, .5, 20)], 1)), R.append(np.full(20, .02))
        for _ in range(46):
            y, a, long = r.uniform(.12, 1.), r.uniform(0, 6.283), r.uniform(.12, .30)
            k = np.linspace(0, 1, 9)
            long *= np.sin(min(1, y + .1) * 3.) * .8 + .35
            C.append(np.stack([np.cos(a) * long * k, y * .75 + .18 * k ** 1.5, np.sin(a) * long * k * .6], 1)), R.append(np.where(np.arange(9) % 2, .021, .012))
    elif kind == "spike":
        def needle(x, y, z, tall, wide, lean):
            n = max(6, int(tall / wide * 1.3))
            k = np.linspace(0, 1, n)
            way = np.cumsum(r.normal(0, .10, (n, 2)), 0) * wide
            C.append(np.stack([x + lean[0] * k + way[:, 0], y + tall * k, z + lean[1] * k + way[:, 1]], 1)), R.append(wide * (1 - .90 * k ** 1.15) * r.uniform(.8, 1.2, n))
        needle(0, -.06, 0, 1.04, r.uniform(.085, .13), r.normal(0, .07, 2))
        for _ in range(r.integers(7, 13)):
            a, y = r.uniform(0, 6.283), r.uniform(-.06, .55)
            d, tall = .11 * (1.1 - y) * r.uniform(.7, 1.3), r.uniform(.16, .5) * (1.05 - y)
            needle(np.cos(a) * d, y, np.sin(a) * d, tall, tall * r.uniform(.10, .17) + .012, (np.cos(a) * .10 * tall, np.sin(a) * .10 * tall))
    elif kind == "knob":
        for _ in range(26):
            a, d = r.uniform(0, 6.283), np.sqrt(r.random())
            y = np.sin(a) * d * .5
            C.append(np.array([[np.cos(a) * d * .36 * (1.1 - y), y - .1, .16 * (1 - d * d) * (1 - 1.2 * y)]])), R.append(np.array([r.uniform(.07, .19) * (1.15 - .5 * d)]))
        for _ in range(9):                                            # it drips on its lower edge
            x = r.uniform(-.34, .34)
            C.append(np.array([[x, -.55 + x * x * 1.4 + r.uniform(-.06, .06), r.uniform(.02, .16)]])), R.append(np.array([r.uniform(.03, .075)]))
    elif kind == "crest":
        for x in np.sort(r.uniform(-.5, .5, 17)):
            tall, z = r.uniform(.15, .75) * (1.15 - 1.3 * abs(x)), r.normal(0, .05)
            n = 9
            k = np.linspace(0, 1, n)
            wide = r.uniform(.030, .055)
            C.append(np.stack([x + np.cumsum(r.normal(0, .010, n)) + x * .2 * k, -.08 + (tall + .08) * k, z + np.cumsum(r.normal(0, .010, n))], 1)), R.append(wide * (1.25 - k) * r.uniform(.8, 1.2, n))
        C.append(np.stack([np.linspace(-.5, .5, 14), np.full(14, -.05), np.zeros(14)], 1)), R.append(r.uniform(.05, .09, 14))
    elif kind == "slab":
        bend = r.normal(0, .10)
        for _ in range(11):
            a, d = r.uniform(0, 6.283), np.sqrt(r.random()) * .11
            x0, x1 = r.uniform(-.5, -.15), r.uniform(.15, .5)
            n = 16
            k = np.linspace(x0, x1, n)
            C.append(np.stack([k, np.cos(a) * d * .7 + np.cumsum(r.normal(0, .006, n)), np.sin(a) * d * 1.5 + bend * k * k * 4 + np.cumsum(r.normal(0, .006, n))], 1)), R.append(r.uniform(.035, .065) * r.uniform(.75, 1.25, n))
    elif kind == "lump":
        for _ in range(7):
            C.append(r.normal(0, .42, (1, 3)) * [1, .25, 1]), R.append(np.array([r.uniform(.3, .55)]))
    else:
        for _ in range(9):
            C.append(r.normal(0, .13, (1, 3)) * [1, .8, 1]), R.append(np.array([r.uniform(.13, .24)]))
    return np.concatenate(C), np.concatenate(R)


def shape(kind, seed, cells=84, fine=1.):
    from skimage.measure import marching_cubes
    r = np.random.default_rng(seed)
    c, s = beads(r, kind)
    low, high = (c - s[:, None]).min(0) - .05, (c + s[:, None]).max(0) + .05
    step = (high - low).max() / cells
    n = np.ceil((high - low) / step).astype(int) + 1
    g = low + np.stack(np.meshgrid(*[np.arange(k) for k in n], indexing="ij"), -1) * step
    f = np.zeros(g.shape[:3])
    melt = {"clump": .016, "apron": .011, "cord": .016, "crust": .05, "lump": .06, "stream": .009, "lily": .006, "fan": .005, "spike": .012, "knob": .018, "crest": .012, "slab": .012}[kind]
    for i in range(0, len(c), 8):                                     # smooth union by a sum of exponents
        d = np.linalg.norm(g[..., None, :] - c[i:i + 8], axis=-1) - s[i:i + 8]
        f += np.exp(-np.clip(d / melt, -60, 60)).sum(-1)
    d = -melt * np.log(np.maximum(f, 1e-30))
    size = {"clump": 1., "apron": .7, "cord": 1., "crust": 2.2, "lump": 2.2, "stream": .62, "lily": .12, "fan": .12, "spike": .8, "knob": 1.1, "crest": .6, "slab": .7}[kind]
    d += fine * size * (.016 * noise(g, .085 * size, seed) + .010 * noise(g, .036 * size, seed + 1))
    d += fine * size * .020 * np.clip(noise(g, .06 * size, seed + 2) - .45, 0, 1) * 2                         # pores
    if kind in FLAT:                                               # it lies on a plate
        d = np.maximum(d, -(g[..., 2] + .012))
    v, t, _, _ = marching_cubes(d, 0.)
    return low + v * step, t[:, ::-1]


def thin(v, t, count):
    import fast_simplification
    if count >= len(t):
        return v, t
    return fast_simplification.simplify(v.astype(np.float32), t.astype(np.int32), target_reduction=1 - count / len(t), agg=4)


def normals(v, t):
    n = np.zeros_like(v)
    f = np.cross(v[t[:, 1]] - v[t[:, 0]], v[t[:, 2]] - v[t[:, 0]])
    for i in range(3):
        np.add.at(n, t[:, i], f)
    return n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)


FLAT = ("apron", "stream", "knob")
KINDS = (("clump", 8, 1100, 130, 26), ("apron", 8, 1700, 240, 44), ("cord", 5, 380, 52, 14), ("crust", 5, 420, 60, 16), ("lump", 4, 220, 40, 10), ("stream", 7, 2600, 420, 70), ("lily", 2, 1500, 300, 60), ("fan", 2, 1700, 300, 50),
         ("spike", 5, 1300, 200, 36), ("knob", 5, 700, 110, 22), ("crest", 4, 1300, 200, 40), ("slab", 4, 760, 110, 24))
CELLS = {"apron": 110, "stream": 230, "lily": 110, "fan": 110, "spike": 120, "crest": 90, "slab": 90}


def main():
    """With the names of shapes: only these are made anew and put after those the file has, which must be all that come before them."""
    vertices, indices, table, first = [], [], [], 0
    if sys.argv[1:]:
        b = OUT.read_bytes()
        keep = sum(k[1] for k in KINDS if k[0] not in sys.argv[1:])
        n, points, many = np.frombuffer(b, "<u4", 3, 4)
        table = np.frombuffer(b, "<u4", 6 * int(n), 16)[:6 * keep].tolist()
        last = max(table[0::2][i] + table[1::2][i] for i in range(3 * keep))
        old = np.frombuffer(b, "<u4", int(many), 16 + 24 * int(n) + 16 * int(points))[:last]
        first = int(old.max()) + 1
        vertices.append(np.frombuffer(b, np.dtype([("at", "<f4", 3), ("normal", "u1", 4)]), first, 16 + 24 * int(n)))
        indices.append(old.copy())
    for kind, count, *levels in KINDS:
        if sys.argv[1:] and kind not in sys.argv[1:]:
            continue
        for i in range(count):
            v, t = shape(kind, i + 11 * len(kind), CELLS.get(kind, 72))
            if ((v[t[:, 0]] * np.cross(v[t[:, 1]], v[t[:, 2]])).sum()) < 0:
                t = t[:, ::-1]
            if kind in FLAT:                                          # the back is never seen
                t = t[~(v[t][:, :, 2] < -.008).all(1)]
            for want, cells in zip(levels, (0, 40, 20)):
                a, b = thin(v, t, want)
                if cells:                                             # farther off: a smoother shape of the same beads
                    c, e = shape(kind, i + 11 * len(kind), cells * (6 if kind == "stream" else 4 if kind in ("lily", "fan") else 3 if kind == "apron" else 2) // 2, .25)
                    if ((c[e[:, 0]] * np.cross(c[e[:, 1]], c[e[:, 2]])).sum()) < 0:
                        e = e[:, ::-1]
                    if kind in FLAT:
                        e = e[~(c[e][:, :, 2] < -.008).all(1)]
                    a, b = thin(c, e, want)
                a = np.float64(a)
                row = np.zeros(len(a), np.dtype([("at", "<f4", 3), ("normal", "u1", 4)]))
                row["at"] = a
                row["normal"][:, :3] = np.round(normals(a, b) * 127 + 128)
                table += [sum(len(x) for x in indices), b.size]
                vertices.append(row), indices.append(np.uint32(b).reshape(-1) + first)
                first += len(a)
            print(kind, i, len(t), len(b), flush=True)
    n = len(table) // 6                                              # shapes; then for each of the three levels: first index, how many; vertices of 16 bytes; indices of 4
    blob = np.array([0x54535552, n, first, sum(len(x) for x in indices)] + table, "<u4").tobytes() + np.concatenate(vertices).tobytes() + np.concatenate(indices).astype("<u4").tobytes()
    OUT.write_bytes(blob)
    print(len(blob) // 1000, "KB")


if __name__ == "__main__":
    sys.exit(main())
