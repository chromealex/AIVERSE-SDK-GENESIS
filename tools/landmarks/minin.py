"""Minin and Pozharsky (Martos, 1818) before Saint Basil's: a block of red granite with bronze reliefs, two figures of green bronze. The figures are modelled here as one smooth body
grown out of limbs, folds and hair; metres, x to the right of who looks at the front, y away from the viewer."""
import math

import numpy as np

from kit import Frame, grow, rect, ring, srgb, wall

STONE, BRONZE, DEEP, GOLD = srgb('#7f4d3a'), srgb('#4f6b5c'), srgb('#37483f'), srgb('#a98a4a')
TOP = 3.95


def limb(p, a, b, ra, rb):
    a, b = np.asarray(a, float), np.asarray(b, float); d = b - a; t = np.clip(((p - a) @ d) / (d @ d), 0, 1); return np.linalg.norm(p - a - t[..., None] * d, axis=-1) - (ra + (rb - ra) * t)


def egg(p, c, r):
    r = np.asarray(r, float); q = (p - np.asarray(c)) / r; return (np.linalg.norm(q, axis=-1) - 1) * r.min()


def melt(a, b, k):
    h = np.clip(.5 + .5 * (b - a) / k, 0, 1); return b * (1 - h) + a * h - k * h * (1 - h)


def body(parts, k):
    d = parts[0]
    for q in parts[1:]:
        d = melt(d, q, k)
    return d


def figures(p):
    """How far a point is from the bronze, metres."""
    x, y, z = p[..., 0], p[..., 1], p[..., 2]; fold = (.030 * np.abs(np.sin(x * 13 + np.sin(z * 2.1 + y * 3) * 1.6 + y * 9)) + .012 * np.sin(x * 37 + z * 9 + y * 25) - .02) * np.clip((3.1 - z) * 1.5, 0, 1); drape = .030 * np.abs(np.sin(z * 11 + x * 7 + np.sin(x * 6 + y * 5) * 1.3)) + .010 * np.sin(z * 31 - x * 23 + y * 11) - .02; L = lambda *a: limb(p, *a)
    # Minin stands on the left: right arm thrown up, left hand on the sword.
    m = body([L((-.95, .05, 1.85), (-.90, .02, 2.95), .37, .43), egg(p, (-.90, .02, 3.02), (.56, .34, .34))], .16) - drape * .9
    skirt = body([L((-.95, .05, 2.0), (-1.04, .04, 1.18), .37, .42), L((-.75, 0, 1.9), (-.66, -.08, 1.16), .30, .34)], .12) - fold * 1.7; skirt = np.maximum(skirt, 1.0 + .05 * np.sin(x * 9) - z); m = melt(m, skirt, .06)
    legs = body([L((-1.18, .1, 1.35), (-1.32, .22, .65), .20, .15), L((-1.32, .22, .65), (-1.38, .32, .14), .145, .095), L((-1.38, .28, .09), (-1.45, -.12, .07), .105, .085)], .06)
    legs = np.minimum(legs, body([L((-.72, 0, 1.35), (-.55, -.32, .72), .20, .15), L((-.55, -.32, .72), (-.50, -.26, .14), .145, .095), L((-.50, -.24, .09), (-.46, -.62, .07), .105, .085)], .06)); m = melt(m, legs, .05)
    arm = body([L((-1.32, .02, 3.12), (-1.70, -.05, 3.62), .20, .15), L((-1.70, -.05, 3.62), (-1.72, -.12, 4.28), .145, .085), egg(p, (-1.73, -.13, 4.42), (.10, .055, .13))] + [L((-1.73 + .05 * j, -.13, 4.48), (-1.735 + .085 * j, -.14, 4.72 - .03 * abs(j)), .026, .02) for j in (-1.6, -.5, .5, 1.5)] + [L((-1.66, -.13, 4.40), (-1.56, -.15, 4.52), .03, .022)], .035); m = melt(m, arm, .07)
    m = melt(m, body([L((-.46, .0, 3.08), (-.16, -.16, 2.62), .19, .145), L((-.16, -.16, 2.62), (.22, -.34, 2.48), .135, .08), egg(p, (.29, -.36, 2.47), (.10, .09, .09))], .04), .07)
    head = body([L((-.86, .0, 3.25), (-.80, -.05, 3.48), .125, .12), egg(p, (-.77, -.09, 3.68), (.165, .195, .225)), egg(p, (-.74, -.20, 3.54), (.11, .10, .14))], .06); head = melt(head, L((-.72, -.27, 3.70), (-.71, -.30, 3.64), .035, .04), .03); curls = .02 * np.sin(x * 52) * np.sin(z * 45 + y * 40); hair = np.minimum(egg(p, (-.81, -.01, 3.76), (.215, .235, .20)), egg(p, (-.73, -.20, 3.47), (.115, .11, .17))) + curls; m = melt(m, melt(head, hair, .03), .05)
    belt = np.maximum(np.abs(z - 2.02) - .045, egg(p, (-.95, .05, 2.02), (.47, .47, .9))); m = np.minimum(m, belt)
    # Pozharsky sits on the right, his face up to Minin, the shield under his left hand.
    q = body([L((.72, .12, 1.45), (.62, .08, 2.35), .36, .38), egg(p, (.62, .06, 2.42), (.50, .32, .30))], .16) - drape * 1.1
    q = melt(q, body([L((.62, -.05, 1.35), (.12, -.55, 1.30), .27, .21), L((.12, -.55, 1.30), (.02, -.52, .30), .18, .11), L((.02, -.50, .10), (-.10, -.88, .08), .11, .085)], .07), .1)
    q = melt(q, body([L((.92, -.05, 1.35), (.86, -.68, 1.12), .27, .20), L((.86, -.68, 1.12), (1.02, -.62, .28), .18, .11), L((1.02, -.60, .10), (1.05, -.98, .08), .11, .085)], .07), .1)
    cloak = body([L((.98, .30, 2.3), (1.05, .42, 1.2), .22, .36), L((1.05, .42, 1.2), (1.2, .45, .35), .36, .42), L((.35, -.35, 1.18), (.75, -.45, .85), .24, .30), L((.75, -.45, .95), (.62, -.60, .45), .24, .13)], .12) - fold * 2.2; q = melt(q, cloak, .05)
    q = melt(q, body([L((.22, .02, 2.52), (.02, -.28, 2.15), .175, .13), L((.02, -.28, 2.15), (.24, -.42, 2.32), .125, .08), egg(p, (.28, -.43, 2.36), (.09, .09, .09))], .04), .07); q = melt(q, body([L((1.02, .02, 2.48), (1.32, -.12, 2.02), .175, .13), L((1.32, -.12, 2.02), (1.42, -.45, 1.72), .12, .08), egg(p, (1.44, -.50, 1.68), (.09, .11, .07))], .04), .07)
    head = body([L((.60, .02, 2.62), (.55, -.03, 2.85), .12, .115), egg(p, (.50, -.07, 3.03), (.165, .19, .215)), egg(p, (.42, -.17, 2.88), (.12, .11, .17))], .06); hair = np.minimum(egg(p, (.57, .02, 3.09), (.215, .225, .205)), egg(p, (.41, -.18, 2.82), (.12, .115, .18))) + curls; q = melt(q, melt(head, hair, .03), .05)
    seat = np.maximum(np.maximum(np.abs(x - .75) - .62, np.abs(y - .28) - .52), np.abs(z - .55) - .55) - .02; d = np.minimum(np.minimum(m, q), seat)
    # The sword between them, point down; the round shield with a face.
    d = np.minimum(d, body([L((.29, -.40, 2.62), (.30, -.42, 2.38), .045, .045), L((.14, -.42, 2.34), (.45, -.40, 2.34), .03, .03)], .02)); blade = limb(p * (1, 1.9, 1), (.30, -.42 * 1.9, 2.34), (.34, -.50 * 1.9, 1.05), .052, .03); d = np.minimum(d, blade)
    c = np.array([1.50, -.62, .78]); n = np.array([.42, -.88, .22]); n /= np.linalg.norm(n); u = p - c; h = u @ n; r = np.linalg.norm(u - h[..., None] * n, axis=-1); dish = np.maximum(r - .70, np.abs(h + .22 * r * r) - .035 - .018 * (np.abs(r - .60) < .035) - .012 * (np.abs(r - .42) < .02)); face = egg(p, c + n * .03, (.20, .20, .24)) + .02 * np.cos(np.arctan2(u[..., 2], u[..., 0]) * 12) * (r > .13); return np.minimum(d, np.minimum(dish, face))


def surface(low, high, step):
    """Where the distance is nought: one point in every cell the surface passes through, joined across the edges it cuts."""
    n = [int(math.ceil((b - a) / step)) + 1 for a, b in zip(low, high)]; g = np.stack(np.meshgrid(*(a + step * np.arange(k) for a, k in zip(low, n)), indexing='ij'), -1); v = np.empty(n, np.float32)
    for i in range(0, n[0], 24):
        v[i:i + 24] = figures(g[i:i + 24])
    s = v < 0; m = [k - 1 for k in n]; total = np.zeros(m + [3]); count = np.zeros(m)
    for ax in range(3):
        for i in (0, 1):
            for j in (0, 1):
                o = [0, 0, 0]; o[(ax + 1) % 3], o[(ax + 2) % 3] = i, j; a = tuple(slice(o[k], o[k] + m[k]) for k in range(3)); e = list(a); e[ax] = slice(1, 1 + m[ax]); e = tuple(e); cut = s[a] != s[e]; t = np.where(cut, v[a] / np.where(cut, v[a] - v[e], 1), 0); q = np.zeros(m + [3]); q[...] = o; q[..., ax] += t; total += q * cut[..., None]; count += cut
    has = count > 0; ident = np.full(m, -1); ident[has] = np.arange(has.sum()); at = np.argwhere(has) + total[has] / count[has][:, None]; P = np.asarray(low) + at * step; faces = []
    for ax in range(3):
        b, c = (ax + 1) % 3, (ax + 2) % 3; sl = [slice(1, m[k]) for k in range(3)]; sl[ax] = slice(0, m[ax]); a0 = tuple(sl); sh = list(sl); sh[ax] = slice(1, m[ax] + 1); cut = s[a0] != s[tuple(sh)]; w = np.argwhere(cut); w += [q.start for q in sl]
        eb, ec = np.eye(3, dtype=int)[b], np.eye(3, dtype=int)[c]; q = np.stack([ident[tuple((w - i * eb - j * ec).T)] for i, j in ((0, 0), (1, 0), (1, 1), (0, 1))], 1); inside = s[tuple(w.T)]; q = np.where(inside[:, None], q, q[:, ::-1]); faces += [q[:, (0, 1, 2)], q[:, (0, 2, 3)]]
    e = step * .5; N = np.stack([figures(P + e * np.eye(3)[k]) - figures(P - e * np.eye(3)[k]) for k in range(3)], -1); N /= np.maximum(np.linalg.norm(N, axis=1), 1e-9)[:, None]; F = np.concatenate(faces); X = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]])
    return P, N, F if (X * N[F[:, 0]]).sum() > 0 else F[:, ::-1]


def relief(B, f, w, h, seed):
    """A cast plate with a crowd in low relief."""
    B.box(f, -w / 2, w / 2, 0, h, 0, .05, 'copper', DEEP); r = np.random.default_rng(seed); n = int(w / .27)
    for a, b, c, d in ((-w / 2, w / 2, 0, .07), (-w / 2, w / 2, h - .07, h), (-w / 2, -w / 2 + .07, 0, h), (w / 2 - .07, w / 2, 0, h)):
        B.box(f, a, b, c, d, 0, .09, 'copper', BRONZE)
    if B.fine(.1):
        for k in range(n):
            x = -w / 2 + .2 + (k + r.uniform(-.2, .2)) * (w - .4) / max(n - 1, 1); t = r.uniform(.62, .86) * h; lean = r.uniform(-.12, .12); p = lambda u, v, z=.05: f(u, v, z); B.tube([p(x, .1), p(x + lean * .4, t * .55, .07), p(x + lean, t - .1, .07)], [.075, .095, .06], 7, 'copper', BRONZE); g = f(x + lean, t, .085); B.lathe(tuple(g[:2]), [(.0, -.06), (.05, -.035), (.055, .01), (.04, .05), (0, .065)], 8, 'copper', BRONZE, z=g[2])
            for s in (-1, 1):
                B.tube([p(x + lean + s * .05, t - .14, .08), p(x + lean + s * r.uniform(.10, .2), t - r.uniform(.15, .34), .1)], .024, 5, 'copper', BRONZE)


def build(B):
    B.foot = 1.5; a, b = 2.15, 1.45
    box = lambda g: [(-a - g, -b - g), (a + g, -b - g), (a + g, b + g), (-a - g, b + g)]
    for g, z0, z1 in ((1.1, 0, .18), (.75, .18, .38)):
        B.prism(box(g), z0, z1, 'concrete', srgb('#75706b'), gloss=1.2)
    B.moulding(box(0), [(.42, .38), (.42, .72), (.30, .80), (.16, .92), (.06, 1.02), (0, 1.06), (-.06, 3.25), (.02, 3.3), (.05, 3.42), (.2, 3.55), (.24, 3.78), (.14, 3.84), (.1, 3.86)], 'concrete', STONE, 1.6); B.face(Frame((0, 0, 3.86), (1, 0, 0), (0, 1, 0)), [tuple(q) for q in grow(box(0), .1)], (), 0, 'concrete', STONE); B.prism(box(-.12), 3.86, TOP, 'copper', DEEP)
    for i, (p, q) in enumerate(((box(0)[0], box(0)[1]), (box(0)[2], box(0)[3]))):
        f, l = wall(p, q); g = f.move(0, 1.28, -.03).lean(.027); relief(B, g, 2.9, 1.15, 5 + i)
        if B.fine(.05) and i == 0:      # two lines of letters, told only as strokes: ГРАЖДАНИНУ МИНИНУ И КНЯЗЮ ПОЖАРСКОМУ / БЛАГОДАРНАЯ РОССИЯ ЛЕТА 1818
            for y, words in ((1.72, (10, 6, 1, 5, 10)), (1.46, (11, 6, 4, 4))):
                m = sum(words) + len(words) - 1; s = 3.5 / 38; x = -m * s / 2; r = np.random.default_rng(int(y * 100))
                for w in words:
                    for _ in range(w):
                        k = r.integers(0, 4); B.beam(g(x, y, .0), g(x, y + .15, .0), .016, .02, 'gold', GOLD, up=g.z); B.beam(g(x + s * .62, y, .0), g(x + s * .62, y + .15, .0), .016, .02, 'gold', GOLD, up=g.z) if k else None; B.beam(g(x, y + (.0, .075, .15, .075)[k], .0), g(x + s * .62, y + (.0, .075, .15, .15)[k], .0), .016, .02, 'gold', GOLD, up=g.z); x += s
                    x += s
    step = (.034, .06, .11, .2, .3)[B.detail]; P, N, F = surface((-2.1, -1.35, -.06), (2.4, 1.0, 4.95), step); P = P * (1.0, 1.0, 1.0) + (-.05, .1, TOP); k = np.clip(.5 + N[:, 2] * .5, 0, 1)[:, None]; C = np.asarray(DEEP) * (1 - k) + np.asarray(BRONZE) * 1.15 * k; n = np.abs(N).argmax(1); U = np.where((n == 0)[:, None], P[:, (1, 2)], np.where((n == 1)[:, None], P[:, (0, 2)], P[:, (0, 1)])); q = F.ravel(); B.add(P[q], N[q], U[q] if B.detail < 2 else U[q] * 0, np.arange(len(q)).reshape(-1, 3), 'copper', C[q])
    if B.fine(.05):      # a low fence of posts and chains
        from necropolis import chain
        chain(B, [(-4.6, -4.2), (4.6, -4.2), (4.6, 4.2), (-4.6, 4.2), (-4.6, -4.2)], 2.3, .7)
