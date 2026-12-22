#!/usr/bin/env python3
"""The surfaces of the scene kit, modelled in Blender and photographed from above as tiling maps.

Every surface is real geometry: a wall is laid stone by stone, thatch is thousands of straws, a road is
cobbles in earth, cloth is woven thread. An orthographic camera takes its colour, normal and occlusion
off with Cycles. Whatever crosses an edge of the tile is repeated on the other side, so the maps repeat.

    pip install bpy numpy pillow          (Blender 5.x as a Python module)
    python tools/blender/surfaces.py OUT_DIR [name ...]

Writes OUT_DIR/<name>_colour.jpg, <name>_normal.jpg (+x right, +y down the image) and <name>_orm.jpg
(occlusion, roughness, 0); <name>_height.npy (Blender units) is for kit.py, not for the scene. Deterministic for one Blender version.
"""
import math, sys, tempfile
from pathlib import Path

import bpy
import numpy as np
from PIL import Image

SIZE = 768           # pixels of a map
TILE = 2.0           # Blender units of a tile; what it means in metres is the scene's business


def lattice(shape, seed):
    return np.random.default_rng(seed).random(shape)


def noise(x, y, fx, fy, seed):
    """Smooth value noise over the tile, fx by fy cells, periodic; x and y in 0..1."""
    g = lattice((fy, fx), seed)
    u, v = x*fx, y*fy
    i, j = np.floor(u).astype(int), np.floor(v).astype(int)
    a, b = u-i, v-j
    a, b = a*a*a*(a*(a*6-15)+10), b*b*b*(b*(b*6-15)+10)
    at = lambda p, q: g[np.mod(q, fy), np.mod(p, fx)]
    return (at(i, j)*(1-a)+at(i+1, j)*a)*(1-b)+(at(i, j+1)*(1-a)+at(i+1, j+1)*a)*b


def fbm(x, y, fx, fy, seed, octaves=5, gain=.52):
    total, weight, amount = 0, 0, 1
    for o in range(octaves):
        total = total+amount*noise(x, y, fx << o, fy << o, seed*131+o)
        weight += amount
        amount *= gain
    return total/weight


def cracks(x, y, n, seed, width, whole=.5):
    """0 in the cracks between n by n plates, 1 elsewhere; a share of the cracks has closed again."""
    wx = x*n+.55*(fbm(x, y, n, n, seed, 5)-.5)*2; wy = y*n+.55*(fbm(x, y, n, n, seed+1, 5)-.5)*2
    px, py = lattice((n, n), seed+2), lattice((n, n), seed+3)
    first, second = np.full_like(wx, 9.), np.full_like(wx, 9.)
    i, j = np.floor(wx).astype(int), np.floor(wy).astype(int)
    for dj in range(-2, 3):
        for di in range(-2, 3):
            a, b = np.mod(j+dj, n), np.mod(i+di, n)
            d = np.hypot(i+di+px[a, b]-wx, j+dj+py[a, b]-wy)
            second = np.minimum(second, np.maximum(d, first)); first = np.minimum(first, d)
    open_ = smooth(whole-.08, whole+.12, fbm(x, y, n, n, seed+4, 3))
    return 1-(1-smooth(0, width*n, second-first))*open_


def smooth(a, b, v):
    t = np.clip((v-a)/(b-a), 0, 1)
    return t*t*(3-2*t)


class Soup:
    """Triangles with a colour per vertex, collected in numpy and handed to Blender once."""
    def __init__(self):
        self.v, self.f, self.c, self.n = [], [], [], 0

    def add(self, verts, faces, colour):
        verts = np.asarray(verts, float)
        colour = np.broadcast_to(np.asarray(colour, float), (len(verts), 3))
        # Repeat what crosses the edge of the tile.
        lo, hi = verts[:, :2].min(0), verts[:, :2].max(0)
        for dx in (-TILE, 0, TILE):
            for dy in (-TILE, 0, TILE):
                if hi[0]+dx < -.1 or lo[0]+dx > TILE+.1 or hi[1]+dy < -.1 or lo[1]+dy > TILE+.1:
                    continue
                self.v.append(verts+[dx, dy, 0]); self.f.append(np.asarray(faces)+self.n); self.c.append(colour)
                self.n += len(verts)

    def grid(self, height, colour, cells=600, border=.12):
        """The ground of the tile: height(x, y) and colour(x, y, h) of arrays in tile units 0..1."""
        span = np.linspace(-border, 1+border, cells+1)
        x, y = np.meshgrid(span, span)
        h = height(x, y)
        i = np.arange(cells*(cells+1)).reshape(cells, cells+1)[:, :-1].ravel()
        quads = np.stack([i, i+1, i+cells+2, i+cells+1], 1)
        self.v.append(np.stack([x*TILE, y*TILE, h], -1).reshape(-1, 3))
        self.f.append(np.concatenate([quads[:, [0, 1, 2]], quads[:, [0, 2, 3]]])+self.n)
        self.c.append(np.stack(np.broadcast_arrays(*colour(x, y, h)), -1).reshape(-1, 3))
        self.n += x.size

    def build(self, smooth_shading=True):
        v, f, c = np.concatenate(self.v), np.concatenate(self.f), np.concatenate(self.c)
        mesh = bpy.data.meshes.new("tile")
        mesh.vertices.add(len(v)); mesh.vertices.foreach_set("co", v.astype(np.float32).ravel())
        mesh.loops.add(f.size); mesh.loops.foreach_set("vertex_index", f.astype(np.int32).ravel())
        mesh.polygons.add(len(f)); mesh.polygons.foreach_set("loop_start", np.arange(0, f.size, 3, dtype=np.int32))
        mesh.update(calc_edges=True)
        mesh.polygons.foreach_set("use_smooth", np.full(len(f), smooth_shading))
        layer = mesh.color_attributes.new("colour", "FLOAT_COLOR", "POINT")
        layer.data.foreach_set("color", np.concatenate([np.clip(c, 0, 1), np.ones((len(c), 1))], 1).astype(np.float32).ravel())
        ob = bpy.data.objects.new("tile", mesh)
        bpy.context.scene.collection.objects.link(ob)
        return ob


SPHERE = None


def stone(rng, centre, size, colour, flat=.5, rough=.09, turn=None, square=.55):
    """A weathered stone: a box worn round, a few planes split off it, pitted."""
    global SPHERE
    if SPHERE is None:
        import bmesh
        bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=4, radius=1)
        bm.verts.ensure_lookup_table()
        SPHERE = (np.array([w.co[:] for w in bm.verts]), np.array([[w.index for w in t.verts] for t in bm.faces]))
        bm.free()
    n, faces = SPHERE
    p = np.sign(n)*np.abs(n)**flat
    p /= np.maximum(np.abs(p).max(1, keepdims=True), 1e-6)**square
    for _ in range(rng.integers(3, 7)):          # planes split off
        d = rng.normal(size=3); d /= np.linalg.norm(d)
        reach = rng.uniform(.78, 1.05)*np.abs(d).sum()**.6
        over = np.maximum(p@d-reach, 0)
        p = p-np.outer(over*.92, d)
    q = n*rng.uniform(2, 4)+rng.uniform(0, 50, 3)
    bumps = np.zeros(len(n))
    for o, amount in ((1, 1.), (2.3, .55), (5.1, .3), (11., .17)):
        bumps += amount*(np.sin(q[:, 0]*o*1.7+np.sin(q[:, 1]*o*2.1))*np.sin(q[:, 1]*o*1.3+np.sin(q[:, 2]*o*1.9))*np.cos(q[:, 2]*o*1.5+q[:, 0]*o*.7))
    p = p*(1+rough*bumps[:, None])
    p = p*np.asarray(size)*.5
    a = rng.uniform(-.12, .12) if turn is None else turn
    ca, sa = math.cos(a), math.sin(a)
    p = np.stack([p[:, 0]*ca-p[:, 1]*sa, p[:, 0]*sa+p[:, 1]*ca, p[:, 2]], 1)
    tone = 1+.16*bumps[:, None]
    return p+np.asarray(centre), faces, np.clip(np.asarray(colour)*tone, 0, 1)


def rock_colour(rng, base=(.33, .31, .275), spread=.13):
    t = 1+rng.uniform(-spread, spread)*2.2
    warm = rng.uniform(-1, 1)*.05
    return np.array([base[0]*t*(1+warm), base[1]*t, base[2]*t*(1-warm*1.3)])


# ---- the surfaces: each fills a Soup and returns its roughness
def masonry(s, rng):
    rows = 7
    edges = np.cumsum(np.r_[0, rng.uniform(.8, 1.25, rows)]); edges *= TILE/edges[-1]
    s.grid(lambda x, y: -.13+.05*fbm(x, y, 8, 8, 1)+.03*fbm(x, y, 40, 40, 2, 3),
           lambda x, y, h: [c*(.62+.6*fbm(x, y, 12, 12, 3)) for c in (.33, .275, .205)])
    for r in range(rows):
        y0, y1 = edges[r], edges[r+1]
        x, end = rng.uniform(0, .3), None
        end = x+TILE
        while x < end-.02:
            w = min(rng.uniform(.8, 2.1)*(y1-y0), end-x)
            if end-x-w < .16: w = end-x
            h = (y1-y0)
            if w < .42*h or rng.random() > .14:
                s.add(*stone(rng, (x+w/2, y0+h/2+rng.uniform(-.008, .008), -.03+rng.uniform(-.018, .018)), (w*1.04, h*1.03, .26), rock_colour(rng), .42, .035))
            else:                                # two thin ones instead of one
                for k in (0, 1):
                    s.add(*stone(rng, (x+w/2, y0+h*(.26+.48*k), -.03), (w*1.03, h*.52, .24), rock_colour(rng), .42, .04))
            x += w
    return .9


def cobble(s, rng):
    s.grid(lambda x, y: -.08+.05*fbm(x, y, 7, 7, 11)+.03*fbm(x, y, 50, 50, 12, 3),
           lambda x, y, h: [c*(.55+.7*fbm(x, y, 14, 14, 13)) for c in (.30, .235, .165)])
    points = []
    for tries in range(9000):
        p = rng.uniform(0, TILE, 2); r = rng.uniform(.10, .19)*(1 if tries < 1800 else .6 if tries < 5000 else .33)
        if all(np.hypot(*((p-q+TILE/2) % TILE-TILE/2)) > (r+t)*.93 for q, t in points):
            points.append((p, r))
    for p, r in points:
        s.add(*stone(rng, (p[0], p[1], -.05), (2*r*rng.uniform(.95, 1.15), 2*r*rng.uniform(.9, 1.1), .20), rock_colour(rng, (.40, .375, .33)), .85, .05, rng.uniform(0, 6.3), .22))
    return .85


def straw_lines(s, rng, count, length, width, lay, colour, z):
    """count straws as bent three-sided strips; lay(k) -> x, y, angle, lift."""
    seg = 5
    t = np.linspace(0, 1, seg+1)
    ring = np.array([[-1, 0], [0, 1.1], [1, 0]])
    faces = []
    for j in range(seg):
        for e in range(2):
            a, b, c, d = j*3+e, j*3+e+1, (j+1)*3+e, (j+1)*3+e+1
            faces += [[a, b, d], [a, d, c]]
    faces = np.array(faces)
    for k in range(count):
        x, y, a, lift = lay(k)
        ln, w = length*rng.uniform(.6, 1.2), width*rng.uniform(.6, 1.35)
        bend = rng.uniform(-1, 1)*.09*ln
        d, n = np.array([math.cos(a), math.sin(a)]), np.array([-math.sin(a), math.cos(a)])
        mid = np.array([x, y])+np.outer((t-.5)*ln, d)+np.outer(bend*4*t*(1-t), n)
        h = z(k, t)+lift
        verts = np.concatenate([np.stack([mid[:, 0]+n[0]*w*o, mid[:, 1]+n[1]*w*o, h+w*up], 1) for o, up in ring])
        verts = verts.reshape(3, seg+1, 3).transpose(1, 0, 2).reshape(-1, 3)
        c = colour(k)*(.78+.35*np.repeat(rng.random(seg+1)*.35+.65, 3))[:, None]
        s.add(verts, faces, c)


def thatch(s, rng):
    s.grid(lambda x, y: -.16+0*x, lambda x, y, h: [c+0*x for c in (.10, .075, .045)], 40)
    courses = 4
    def lay(k):
        return rng.uniform(0, TILE), (k % courses+rng.uniform(-.1, .62))*TILE/courses, math.pi/2+rng.normal(0, .075), rng.uniform(0, .05)
    def z(k, t):                                 # the cut ends (toward -y, down the roof) stand proud
        return -.10+.075*(1-t)
    def colour(k):
        old = rng.random()
        c = np.array([.55, .41, .215])*(1-old*.55)+np.array([.36, .31, .24])*old*.55
        return c*rng.uniform(.6, 1.2)
    straw_lines(s, rng, 9500, TILE/courses*1.45, .0085, lay, colour, z)
    return .95


def straw_litter(s, rng):
    earth(s, rng)
    straw_lines(s, rng, 700, .3, .006, lambda k: (rng.uniform(0, TILE), rng.uniform(0, TILE), rng.uniform(0, 6.3), .03),
                lambda k: np.array([.55, .44, .26])*rng.uniform(.6, 1.15), lambda k, t: .02+0*t)
    return .95


def timber(s, rng):
    def height(x, y):
        warp = (fbm(x, y, 3, 2, 21)-.5)*.10
        ridge = 1-np.abs(2*fbm(x+warp, y, 22, 2, 22, 4)-1)
        fine = fbm(x+warp, y, 90, 5, 23, 3)
        return .13*ridge**3*-1+.05*fine+.05*fbm(x, y, 5, 5, 24)
    def colour(x, y, h):
        g = smooth(-.10, .05, h); grey = fbm(x, y, 5, 3, 25); lichen = smooth(.62, .72, fbm(x, y, 9, 9, 26))*.35
        base = [.20+.24*g, .145+.185*g, .10+.13*g]; old = [.23+.19*g, .21+.18*g, .18+.155*g]
        return [(b*(1-grey*.7)+o*grey*.7)*(1-lichen)+l*lichen for b, o, l in zip(base, old, (.36, .38, .27))]
    s.grid(height, colour, 800)
    return .92


def planks(s, rng):
    n = 6
    tones, shifts = rng.uniform(.72, 1.15, n), rng.uniform(0, 1, n)
    knots = [(rng.uniform(.12, .88), rng.uniform(0, 1), rng.integers(0, n)) for _ in range(9)]
    def parts(x, y):
        u = np.mod(x, 1)*n; k = np.minimum(u.astype(int), n-1); inside = u-k
        yy = y+shifts[k]
        bend = np.zeros_like(x); dark = np.zeros_like(x)
        for a, b, which in knots:
            dy = (np.mod(yy-b+.5, 1)-.5)*TILE; dx = (inside-a)*TILE/n
            d = np.hypot(dx*1.5, dy*.75)
            on = (k == which)
            bend = bend+on*np.sign(dx)*.02*np.exp(-(d/.09)**2); dark = np.maximum(dark, on*smooth(.045, .02, d))
        xx = x+bend
        grain = fbm(xx, yy, 70, 2, 31, 3)*.6+fbm(xx, yy, 180, 4, 32, 2)*.4
        gap = smooth(0, .045, np.minimum(inside, 1-inside))
        return k, grain, gap, dark
    def height(x, y):
        k, grain, gap, dark = parts(x, y)
        return -.10*(1-gap)+.022*grain+.012*tones[k]-.012*dark
    def colour(x, y, h):
        k, grain, gap, dark = parts(x, y)
        t = tones[k]*(.55+.85*(grain-.12))*(.3+.7*gap)*(1-.55*dark)
        grey = fbm(x, y, 4, 4, 33)
        return [t*(a*(1-grey*.45)+b*grey*.45) for a, b in ((.47, .42), (.345, .385), (.225, .335))]
    s.grid(height, colour, 800)
    return .8


def daub(s, rng):
    def height(x, y):
        crack = cracks(x, y, 6, 41, .005, .60)
        return .08*fbm(x, y, 4, 4, 42, 3)+.028*fbm(x, y, 28, 28, 43, 4)-.03*(1-crack)
    def colour(x, y, h):
        crack = cracks(x, y, 6, 41, .004, .60)
        t = (.74+.5*(fbm(x, y, 6, 6, 44)-.5)+.35*(fbm(x, y, 50, 50, 45, 3)-.5))*(.6+.4*crack)
        return [c*t for c in (.62, .47, .33)]
    s.grid(height, colour, 800)
    straw_lines(s, rng, 420, .11, .0045, lambda k: (rng.uniform(0, TILE), rng.uniform(0, TILE), rng.uniform(0, 6.3), .052),
                lambda k: np.array([.62, .50, .31])*rng.uniform(.75, 1.1), lambda k, t: -.004+.004*np.sin(t*3.1))
    return .95


def cloth(s, rng):
    threads, seg = 56, 56*4
    t = np.linspace(-.06, 1.06, seg+1); step = TILE/threads
    faces = []
    for j in range(seg):
        for e in range(2):
            a, b, c, d = j*3+e, j*3+e+1, (j+1)*3+e, (j+1)*3+e+1
            faces += [[a, b, d], [a, d, c]]
    faces = np.array(faces)
    slack = lambda x, y: .02*fbm(np.mod(x, 1), np.mod(y, 1), 5, 5, 51, 2)
    for along in (0, 1):
        for k in range(threads):
            tone, w = rng.uniform(.82, 1.05), step*rng.uniform(.40, .52)
            wave = np.cos(np.pi*(t*threads+k+along))*step*.24
            at = (k+.5)*step+.12*step*np.sin(t*threads*.6+k)
            rows = []
            for o, up in ((-1, 0), (0, .55), (1, 0)):
                p, q = t*TILE, at+w*o
                x, y = (p, q) if along else (q, p)
                rows.append(np.stack([x, y, wave+up*w+slack(x/TILE, y/TILE)], 1))
            v = np.stack(rows, 1).reshape(-1, 3)
            s.v.append(v); s.f.append(faces+s.n); s.n += len(v)
            s.c.append(np.broadcast_to(np.array([.80, .77, .70])*tone, v.shape)*(.9+.12*np.repeat(rng.random(seg+1), 3))[:, None])
    return .95


def earth(s, rng):
    def height(x, y):
        return .07*fbm(x, y, 3, 3, 61, 3)+.05*fbm(x, y, 14, 14, 62, 5)+.03*np.maximum(fbm(x, y, 34, 34, 64, 3)-.5, 0)*2
    s.grid(height, lambda x, y, h: [c*(.58+.75*fbm(x, y, 9, 9, 63))*(.75+.5*fbm(x, y, 70, 70, 65, 2)) for c in (.47, .355, .245)], 800)
    for _ in range(620):
        p = rng.uniform(0, TILE, 2); r = .012+.045*rng.random()**4
        z = float(height(np.array([p[0]/TILE]), np.array([p[1]/TILE]))[0])
        s.add(*stone(rng, (p[0], p[1], z+r*.15), (2*r, 2*r*rng.uniform(.7, 1), 1.3*r), rock_colour(rng, (.44, .40, .34)), .95, .07, rng.uniform(0, 6.3), .08))
    return .96


def rock(s, rng):
    def height(x, y):
        wx, wy = x+.05*(fbm(x, y, 4, 4, 71)-.5), y+.05*(fbm(x, y, 4, 4, 72)-.5)
        beds = 1-np.abs(2*fbm(wx, wy, 3, 7, 73, 4)-1)
        crack = cracks(x, y, 4, 74, .012, .47)
        return .16*fbm(wx, wy, 4, 4, 75, 6, .55)+.05*beds-.05*(1-crack)+.02*fbm(x, y, 60, 60, 76, 3)
    def colour(x, y, h):
        crack = cracks(x, y, 4, 74, .010, .47)
        t = (.75+.9*(fbm(x, y, 7, 7, 77)-.5)+.5*(fbm(x, y, 90, 90, 78, 2)-.5))*(.55+.45*crack)
        rust = smooth(.55, .72, fbm(x, y, 5, 5, 79))*.4; lichen = smooth(.60, .67, fbm(x, y, 11, 11, 80, 4))*.6
        out = [(a*(1-rust)+b*rust)*t for a, b in ((.43, .46), (.41, .34), (.375, .23))]
        return [c*(1-lichen)+l*lichen*(.8+.4*fbm(x, y, 60, 60, 81, 2)) for c, l in zip(out, (.45, .47, .34))]
    s.grid(height, colour, 800)
    return .88


def coral(s, rng):
    """Cups of polyps: a raised rim, ribs inside, a dark mouth."""
    n = 16; px, py, tone = (lattice((n, n), 90+k) for k in range(3))
    def near(x, y):
        u, v = x*n, y*n; i, j = np.floor(u).astype(int), np.floor(v).astype(int)
        best, ang, mine = np.full_like(u, 9.), np.zeros_like(u), np.zeros_like(u)
        for dj in (-1, 0, 1):
            for di in (-1, 0, 1):
                a, b = np.mod(j+dj, n), np.mod(i+di, n); dx, dy = i+di+.2+.6*px[a, b]-u, j+dj+.2+.6*py[a, b]-v
                d = np.hypot(dx, dy); on = d < best
                best, ang, mine = np.where(on, d, best), np.where(on, np.arctan2(dy, dx), ang), np.where(on, tone[a, b], mine)
        return best, ang, mine
    def height(x, y):
        d, a, _ = near(x, y)
        return .075*smooth(.62, .34, d)-.095*smooth(.30, .08, d)+.012*np.cos(a*12)*smooth(.08, .2, d)*smooth(.5, .3, d)+.02*fbm(x, y, 30, 30, 95, 3)
    def colour(x, y, h):
        d, a, m = near(x, y)
        t = .42+.34*smooth(.62, .34, d)-.40*smooth(.28, .08, d)+.12*(m-.5)+.2*(fbm(x, y, 6, 6, 96)-.5)+.05*np.cos(a*12)*smooth(.08, .2, d)
        return [t, t*.97, t*.93]
    s.grid(height, colour, 800)
    return .85


# ---- the covers of animals: neutral, the plan paints them; the free ends of hair, feather and scale point down the image
def cells(x, y, n, seed, jitter=.8):
    """Distance to the nearest and second nearest of n by n points, in cells, and that point's own number 0..1."""
    u, v = x*n, y*n; i, j = np.floor(u).astype(int), np.floor(v).astype(int); px, py, own = (lattice((n, n), seed+k) for k in range(3))
    first, second, mine = np.full_like(u, 9.), np.full_like(u, 9.), np.zeros_like(u)
    for dj in range(-2, 3):
        for di in range(-2, 3):
            a, b = np.mod(j+dj, n), np.mod(i+di, n)
            d = np.hypot(i+di+.5+jitter*(px[a, b]-.5)-u, j+dj+.5+jitter*(py[a, b]-.5)-v)
            mine = np.where(d < first, own[a, b], mine); second = np.minimum(second, np.maximum(d, first)); first = np.minimum(first, d)
    return first, second, mine


def hairs(s, rng, count, length, width, wild, curl, depth):
    """Tapering hairs that lie down the tile in locks: neighbours lean and lift together."""
    seg = 7; t = np.linspace(0, 1, seg+1); cross = np.array([[-1, 0], [0, 1.2], [1, 0]]); faces = []
    for j in range(seg):
        for e in range(2):
            a, b, c, d = j*3+e, j*3+e+1, (j+1)*3+e, (j+1)*3+e+1; faces += [[a, b, d], [a, d, c]]
    faces = np.array(faces); x, y = rng.uniform(0, TILE, (2, count)); u, v = x/TILE, y/TILE
    lean = (fbm(u, v, 5, 4, 101, 3)-.5)*wild*2.2+(fbm(u, v, 17, 11, 102, 2)-.5)*wild*1.6+rng.normal(0, wild*.12, count)
    lift = fbm(u, v, 13, 7, 103, 3); lx = (noise(u, v, 22, 9, 104)-.5)*.10
    for k in range(count):
        ln, w = length*rng.uniform(.6, 1.2), width*rng.uniform(.6, 1.3); a = -math.pi/2+lean[k]; bend = rng.normal(0, curl)+lx[k]*4
        ang = a+bend*t; step = ln/seg; px = np.r_[0, np.cumsum(np.cos(ang[:-1])*step)]; py = np.r_[0, np.cumsum(np.sin(ang[:-1])*step)]
        z = -depth+depth*1.15*lift[k]*np.sin(np.minimum(t*1.25, 1)*math.pi/2)+rng.uniform(0, .02)-.02*t**3
        ww = w*np.where(t < .55, 1, np.maximum(1-((t-.55)/.45)**2, .03)); n = np.stack([-np.sin(ang), np.cos(ang)], 1)
        v3 = np.stack([np.stack([x[k]+px+n[:, 0]*ww*o, y[k]+py+n[:, 1]*ww*o, z+ww*up], 1) for o, up in cross], 1).reshape(-1, 3)
        tone = rng.uniform(.62, 1.0)*(.35+.65*smooth(-.05, .45, t))*(.75+.35*lift[k]); s.add(v3, faces, np.repeat(tone, 3)[:, None]*[1, 1, 1])


def fur(s, rng):
    s.grid(lambda x, y: -.20+0*x, lambda x, y, h: [.10+0*x]*3, 20)
    hairs(s, rng, 11000, .62, .0085, .34, .10, .16)
    return .8


def down(s, rng):
    s.grid(lambda x, y: -.16+0*x, lambda x, y, h: [.22+0*x]*3, 20)
    hairs(s, rng, 9000, .30, .007, 1.5, .9, .13)
    return .95


def feathers(s, rng):
    s.grid(lambda x, y: -.2+0*x, lambda x, y, h: [.12+0*x]*3, 20)
    n, gx, gy = 7, 16, 34; step = TILE/n
    a, t = np.meshgrid(np.linspace(-1, 1, gx+1), np.linspace(0, 1, gy+1)); i = np.arange((gx+1)*gy).reshape(gy, gx+1)[:, :-1].ravel()
    faces = np.concatenate([np.stack([i, i+1, i+gx+2], 1), np.stack([i, i+gx+2, i+gx+1], 1)])
    for row in range(n):
        for col in range(n):
            cx, cy = (col+.5*(row % 2)+.25)*step+rng.normal(0, .008), (row+1.25)*step+rng.normal(0, .01); turn = rng.normal(0, .07); tone = rng.uniform(.82, 1.02)
            half = step*.64*np.sqrt(np.maximum(1-(np.maximum(t-.58, 0)/.42)**2.4, 0))*(.55+.45*smooth(0, .35, t)); split = rng.uniform(.5, .95, 2)
            barb = np.sin((t*34+np.abs(a)*7)*TAU2); notch = sum(np.exp(-((t-c+np.abs(a)*.12)/.012)**2)*np.exp(-((a-sg*.9)/.35)**2) for c, sg in zip(split, (-1, 1)))
            px = a*half; py = -t*step*2.05; z = -.17+.16*t+.05*(1-a*a)-.03*smooth(.8, 1, t)+.0035*barb+.016*np.exp(-(a*half/.012)**2)*(1-t*.6)-.02*notch
            v3 = np.stack([cx+px*math.cos(turn)-py*math.sin(turn), cy+px*math.sin(turn)+py*math.cos(turn), z], -1).reshape(-1, 3)
            c = tone*(.42+.50*smooth(.15, .7, t))*(1+.10*barb)*(1-.35*notch)*(1-.18*np.exp(-(a*half/.012)**2)); s.add(v3, faces, np.repeat(c.reshape(-1, 1), 3, 1))
    return .7


def scales(s, rng):
    s.grid(lambda x, y: -.2+0*x, lambda x, y, h: [.10+0*x]*3, 20)
    n, g = 10, 18; step = TILE/n; r, q = np.meshgrid(np.linspace(0, 1, g+1), np.linspace(0, TAU2, 41)); i = np.arange((g+1)*40).reshape(40, g+1)[:, :-1].ravel()
    faces = np.concatenate([np.stack([i, i+1, i+g+2], 1), np.stack([i, i+g+2, i+g+1], 1)])
    for row in range(n):
        for col in range(n):
            cx, cy = (col+.5*(row % 2)+.25)*step+rng.normal(0, .004), (row+.8)*step+rng.normal(0, .004); tone = rng.uniform(.80, 1.02)
            px = np.cos(q)*r*step*.56; py = np.sin(q)*r*step*.74; along = -py/(step*.74)
            z = -.085+.055*along+.040*(1-r**2.6)+.0022*np.sin(r*26)*smooth(.2, .5, r)+.010*np.exp(-(px/.012)**2)*(1-r)
            c = tone*(.55+.35*smooth(-.6, .5, along))*(1+.05*np.sin(r*26))*(1-.25*smooth(.90, 1, r)); s.add(np.stack([cx+px, cy+py, z], -1).reshape(-1, 3), faces, np.repeat(c.reshape(-1, 1), 3, 1))
    return .55


def skin(s, rng):
    def parts(x, y):
        wx, wy = x+.05*(fbm(x, y, 5, 5, 111, 3)-.5), y+.05*(fbm(x, y, 5, 5, 112, 3)-.5)
        a, b, own = cells(wx, wy, 9, 113); c, d, small = cells(wx, wy, 34, 117)
        return smooth(0, .26, b-a), smooth(0, .34, d-c), own, small, fbm(x, y, 4, 9, 121, 4)
    def height(x, y):
        pad, grain, own, small, fold = parts(x, y); return .045*pad+.022*grain*(.4+.6*pad)+.07*fold+.008*own+.006*fbm(x, y, 90, 90, 122, 2)
    def colour(x, y, h):
        pad, grain, own, small, fold = parts(x, y); t = (.40+.28*pad+.17*grain)*(.9+.12*own+.08*small)*(.8+.4*fold); return [t, t, t]
    s.grid(height, colour, 800); return .75


def chitin(s, rng):
    def height(x, y):
        a, b, own = cells(x, y, 9, 131, .7); return .06*smooth(0, .22, b-a)+.015*(1-a)+.02*fbm(x, y, 6, 6, 134, 3)-.012*smooth(.2, .08, cells(x, y, 26, 135, 1.)[0])
    def colour(x, y, h):
        a, b, own = cells(x, y, 9, 131, .7); t = (.42+.42*smooth(0, .22, b-a))*(.9+.16*own)*(1-.14*smooth(.2, .08, cells(x, y, 26, 135, 1.)[0])); return [t, t, t]
    s.grid(height, colour, 800); return .35


def plates(s, rng):
    """Osteoderms: uneven bony shields with a keel and pits, skin between them."""
    def parts(x, y):
        a, b, own = cells(x+.03*(fbm(x, y, 6, 6, 141, 3)-.5), y+.03*(fbm(x, y, 6, 6, 142, 3)-.5), 7, 143, .62); pit = cells(x, y, 34, 147)[0]
        return smooth(.05, .22, b-a), a, own, smooth(.30, .10, pit)
    def height(x, y):
        on, a, own, pit = parts(x, y); return on*(.05+.075*smooth(.7, 0, a)**1.5-.012*pit)+.03*fbm(x, y, 24, 24, 148, 4)
    def colour(x, y, h):
        on, a, own, pit = parts(x, y); t = (.30+.42*on+.14*smooth(.5, 0, a)*on)*(.88+.18*own)*(1-.22*pit*on)*(.75+.5*fbm(x, y, 20, 20, 149, 4)); return [t, t, t]
    s.grid(height, colour, 800); return .8


def shell(s, rng):
    ring = lambda x, y: y*9+.6*np.sin(x*TAU2)*.35+1.2*(fbm(x, y, 3, 3, 151, 3)-.5)
    saw = lambda r: (r-np.floor(r))
    def height(x, y):
        r = ring(x, y); return .06*saw(r)**.7*smooth(1, .93, saw(r))+.012*np.sin(r*5*TAU2)+.03*fbm(x, y, 8, 30, 152, 3)
    def colour(x, y, h):
        r = ring(x, y); t = (.50+.30*saw(r))*(.92+.07*np.sin(r*5*TAU2))*(.75+.5*fbm(x, y, 5, 14, 153, 4)); return [t, t, t]
    s.grid(height, colour, 800); return .4


TAU2 = 2*math.pi
COVERS = dict(fur=fur, down=down, feathers=feathers, scales=scales, skin=skin, chitin=chitin, plates=plates, shell=shell)

SURFACES = dict(masonry=masonry, rock=rock, thatch=thatch, timber=timber, planks=planks, daub=daub, cloth=cloth, earth=earth, cobble=cobble, coral=coral)
ALL = SURFACES | {"cover-"+k: f for k, f in COVERS.items()}


GRAIN = dict(masonry=.42, cobble=.42, earth=.2, rock=.25, daub=.15)


# ---- the photograph
def emit(kind):
    """A material that shows one thing as light: colour, normal or occlusion."""
    m = bpy.data.materials.new(kind); m.use_nodes = True
    t = m.node_tree; t.nodes.clear()
    out, e = t.nodes.new("ShaderNodeOutputMaterial"), t.nodes.new("ShaderNodeEmission")
    t.links.new(e.outputs[0], out.inputs[0])
    if kind == "height":                         # z of -.2..+.2 as 0..1
        g = t.nodes.new("ShaderNodeNewGeometry"); xyz = t.nodes.new("ShaderNodeSeparateXYZ"); z = t.nodes.new("ShaderNodeMath")
        z.operation = "MULTIPLY_ADD"; z.inputs[1].default_value = 2.5; z.inputs[2].default_value = .5
        t.links.new(g.outputs["Position"], xyz.inputs[0]); t.links.new(xyz.outputs[2], z.inputs[0]); t.links.new(z.outputs[0], e.inputs[0])
    elif kind == "colour":
        a = t.nodes.new("ShaderNodeAttribute"); a.attribute_name = "colour"
        t.links.new(a.outputs["Color"], e.inputs[0])
    elif kind == "normal":
        g = t.nodes.new("ShaderNodeNewGeometry"); half = t.nodes.new("ShaderNodeVectorMath"); half.operation = "MULTIPLY_ADD"
        half.inputs[1].default_value = (.5, -.5, .5); half.inputs[2].default_value = (.5, .5, .5)
        t.links.new(g.outputs["Normal"], half.inputs[0]); t.links.new(half.outputs[0], e.inputs[0])
    else:
        o = t.nodes.new("ShaderNodeAmbientOcclusion"); o.samples = 8; o.inputs["Distance"].default_value = .22
        t.links.new(o.outputs["AO"], e.inputs[0])
    return m


def photograph(ob, kind, samples):
    scene = bpy.context.scene
    ob.data.materials.clear(); ob.data.materials.append(emit(kind))
    scene.cycles.samples = samples
    with tempfile.TemporaryDirectory() as d:
        scene.render.filepath = d+"/shot.png"
        bpy.ops.render.render(write_still=True)
        return np.asarray(Image.open(d+"/shot.png").convert("RGB")).astype(np.float32)/255


def studio():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"; scene.cycles.device = "CPU"
    scene.cycles.use_denoising = False; scene.cycles.max_bounces = 0
    scene.render.resolution_x = scene.render.resolution_y = SIZE
    scene.view_settings.view_transform = "Raw"
    scene.render.image_settings.file_format = "PNG"; scene.render.image_settings.color_depth = "8"
    cam = bpy.data.cameras.new("cam"); cam.type = "ORTHO"; cam.ortho_scale = TILE; cam.clip_end = 20
    ob = bpy.data.objects.new("cam", cam); ob.location = (TILE/2, TILE/2, 5)
    scene.collection.objects.link(ob); scene.camera = ob


def make(name, out):
    studio()
    s = Soup(); rough = ALL[name](s, np.random.default_rng(sum(map(ord, name))))
    ob = s.build()
    colour, normal, ao = photograph(ob, "colour", 12), photograph(ob, "normal", 12), photograph(ob, "ao", 10)[..., 0]
    np.save(out/f"{name}_height.npy", ((photograph(ob, "height", 4)[..., 0]-.5)/2.5).astype(np.float32))
    if name in GRAIN:                            # grit finer than the geometry
        amount = GRAIN[name]
        span = (np.arange(SIZE)+.5)/SIZE; x, y = np.meshgrid(span, span)
        grit = fbm(x, y, 48, 48, 90, 4, .75)-.5
        colour = colour*np.clip(1+amount*2.6*grit+amount*(fbm(x, y, 13, 13, 91, 4)-.5), .3, 1.9)[..., None]
        dx, dy = (np.roll(grit, -1, 1)-np.roll(grit, 1, 1)), (np.roll(grit, -1, 0)-np.roll(grit, 1, 0))
        n = normal*2-1; n[..., 0] -= dx*amount*7; n[..., 1] -= dy*amount*7
        normal = n/np.linalg.norm(n, axis=-1, keepdims=True)*.5+.5
    if name.startswith("cover-"):                # grey of one brightness: the animal's own colour multiplies it
        colour = np.repeat(np.clip(colour.mean(-1, keepdims=True)/colour.mean()*.72, 0, 1), 3, -1)
    display = np.where(colour <= .0031308, colour*12.92, 1.055*np.maximum(colour, 1e-6)**(1/2.4)-.055)
    display = display*(.55+.45*ao[..., None]) if not name.startswith("cover-") else display*(.75+.25*ao[..., None])
    grey = colour.mean(-1)
    orm = np.stack([ao, np.clip(rough+.12*(.5-grey), 0, 1), np.zeros_like(ao)], -1)
    for suffix, image, quality in (("colour", display, 88), ("normal", normal, 92), ("orm", orm, 85)):
        Image.fromarray((np.clip(image, 0, 1)*255+.5).astype(np.uint8)).save(out/f"{name}_{suffix}.jpg", quality=quality, subsampling=0 if suffix == "normal" else 2)
    print(f"{name}: {s.n} vertices", flush=True)


if __name__ == "__main__":
    out = Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
    for name in sys.argv[2:] or ALL:
        make(name, out)
