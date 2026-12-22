#!/usr/bin/env python3
"""What the peoples of genesis_wild build, the stones of the land and the corals, modelled in Blender.

    python tools/blender/surfaces.py SURFACES          first: the materials and their relief
    python tools/blender/kit.py SURFACES OUT.glb [thing ...]

Every thing is built at full detail: walls carry the relief of their own masonry, logs are crooked and
barked, boards are bevelled, boulders are split and weathered, eaves end in straw. Blender's decimation
brings it to a budget for the game (three levels), Cycles bakes the occlusion into vertex colours.
One GLB holds all: mesh "<thing>.<variant>.<level>", a primitive per material; a material names its
surface (surfaces.py), "+paint" marks what a people paints or dyes. No images inside: the scene uses the
maps of surfaces.py; "surface*gain" is how much brighter than its base colour (glTF stops at 1). Metres, y up, +z the front, the ground at y = 0; sizes are those of Craft.h.
"""
import json, math, struct, sys
from pathlib import Path

import bpy, bmesh
import numpy as np

import surfaces as S
from surfaces import fbm, noise, smooth

RELIEF = {}
STRAW, STONE, WOOD, CLAY, ICE = (.95, .90, .80), (1, .97, .92), (.95, .88, .80), (1, .86, .74), (1.9, 2.1, 2.3)
PLANK, SOOT, DARK = (.85, .78, .70), (.05, .045, .04), (.03, .027, .025)
TAU = 2*math.pi
LEVELS = (1, .28, .07)


def unit(v):
    return v/np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)


def relief(surface, u, v):
    """The surface's own height (metres per metre of tile), sampled in texture space."""
    h = RELIEF[surface]
    n = h.shape[0]
    x, y = np.mod(u, 1)*n, np.mod(v, 1)*n
    i, j = x.astype(int) % n, y.astype(int) % n
    a, b = x-np.floor(x), y-np.floor(y)
    return ((h[j, i]*(1-a)+h[j, (i+1) % n]*a)*(1-b)+(h[(j+1) % n, i]*(1-a)+h[(j+1) % n, (i+1) % n]*a)*b)/S.TILE


def wobble(p, freq, seed):
    """Smooth noise in space, -1..1."""
    q = p*freq
    o = np.random.default_rng(seed).uniform(0, 99, 9)
    return (np.sin(q[..., 0]*1.7+o[0]+1.3*np.sin(q[..., 1]*1.3+o[1]))+np.sin(q[..., 1]*1.9+o[2]+1.2*np.sin(q[..., 2]*1.1+o[3]))
            + np.sin(q[..., 2]*1.6+o[4]+1.4*np.sin(q[..., 0]*1.2+o[5]))+.5*np.sin(q[..., 0]*3.7+o[6])*np.sin(q[..., 1]*3.1+o[7])*np.sin(q[..., 2]*3.4+o[8]))/3.5


def normals(v, f, group=None):
    """Area-weighted, across vertices that share a place (and a group)."""
    key = np.round(v*2000).astype(np.int64)
    if group is not None:
        key = np.c_[key, group]
    _, at = np.unique(key, axis=0, return_inverse=True)
    at = at.ravel()
    face = np.cross(v[f[:, 1]]-v[f[:, 0]], v[f[:, 2]]-v[f[:, 0]])
    total = np.zeros((at.max()+1, 3))
    for k in range(3):
        np.add.at(total, at[f[:, k]], face)
    return unit(total)[at]


class Piece:
    def __init__(s, surface, tint, v, f, uv=None, two=False, paint=False, tile=1.6, grain=None, shade=None, dense=True, weight=1.):
        s.surface, s.tint, s.v, s.f, s.uv, s.two, s.paint = surface, tuple(tint), np.asarray(v, float), np.asarray(f, int), uv, two, paint
        s.tile, s.grain, s.dense, s.weight = tile, grain, dense, weight
        s.shade = np.ones(len(s.v)) if shade is None else np.asarray(shade, float)


class Thing:
    def __init__(s, seed):
        s.rng = np.random.default_rng(seed)
        s.pieces = []

    def add(s, *a, **k):
        s.pieces.append(Piece(*a, **k)); return s.pieces[-1]

    def sheet(s, surface, tint, f, nu, nv, tiles, away, amount=1., tile=1.6, shade=None, bake=True, **k):
        """The unit square through f, raised by the surface's relief; faces away from the point `away`."""
        u, v = np.meshgrid(np.linspace(0, 1, nu+1), np.linspace(0, 1, nv+1))
        p = f(u, v)
        d = np.stack(np.broadcast_arrays(*p), -1).astype(float)
        i = (np.arange(nv)[:, None]*(nu+1)+np.arange(nu)).ravel()
        quads = np.stack([i, i+1, i+nu+2, i+nu+1], 1)
        pts = d.reshape(-1, 3)
        faces = np.concatenate([quads[:, [0, 1, 2]], quads[:, [0, 2, 3]]])
        c = len(faces)//4
        n = np.cross(pts[faces[:, 1]]-pts[faces[:, 0]], pts[faces[:, 2]]-pts[faces[:, 0]])
        if np.sum(n*(pts[faces].mean(1)-np.asarray(away, float))) < 0:
            faces = faces[:, ::-1]
        uv = np.stack([u*tiles[0], v*tiles[1]], -1).reshape(-1, 2)
        if amount:
            pts = pts+normals(pts, faces)*(relief(surface, uv[:, 0], uv[:, 1])*tile*amount)[:, None]
        sh = None if shade is None else np.broadcast_to(shade(u, v), u.shape).ravel()
        return s.add(surface, tint, pts, faces, uv, shade=sh, tile=tile, **k)

    def log(s, a, b, r0, r1, sides=14, tint=WOOD, rough=1., cap=True, weight=1.):
        a, b = np.asarray(a, float), np.asarray(b, float)
        d = b-a; length = max(np.linalg.norm(d), 1e-3); w = d/length
        side = unit(np.cross(w, (0, 1, 0) if abs(w[1]) < .9 else (1, 0, 0))); up = np.cross(w, side)
        bow = s.rng.normal(0, .010*length, 2); ph = s.rng.uniform(0, TAU, 4)
        knots = [(s.rng.uniform(0, TAU), s.rng.uniform(.1, .9)) for _ in range(int(length*1.2)+1)]
        rings = max(3, int(length/.09))
        def f(u, v):
            t = np.clip(v*1.0, 0, 1); an = u*TAU
            r = r0*(1-t)+r1*t
            r = r*(1+.07*np.sin(2*an+ph[0]+t*3)+.05*np.sin(3*an+ph[1]-t*5)+.04*np.sin(t*length*7+ph[2]))
            for ka, kt in knots:
                r = r+r0*.30*np.exp(-((np.angle(np.exp(1j*(an-ka)))/.45)**2+((t-kt)*length/(r0*1.1))**2))*rough
            c = np.sin(t*math.pi)
            p = a[None, None]+w*(length*t)[..., None]+side*(np.cos(an)*r+c*bow[0])[..., None]+up*(np.sin(an)*r+c*bow[1])[..., None]
            return p[..., 0], p[..., 1], p[..., 2]
        around = max(1, round(TAU*r0/.55))
        s.sheet("timber", tint, f, sides, rings, (around, length/1.2), a+w*length*.5+0, amount=.35*rough, tile=min(1.2, r0*7), weight=weight)
        if cap:
            for end, at, r in ((1., b, r1), (0., a, r0)):
                def g(u, v, end=end, at=at, r=r):
                    x, y, z = f(u, np.full_like(u, end)); c = at
                    return x*(1-v)+c[0]*v, y*(1-v)+c[1]*v, z*(1-v)+c[2]*v
                s.sheet("planks", tint, g, sides, 2, (.5, .1), a+w*length*.5, amount=0, dense=False)

    def board(s, c, size, tint=PLANK, bevel=.008, warp=.006, paint=False, surface="planks", grain=None):
        """A sawn board: bevelled, a little warped. The grain runs along its longest side."""
        bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1)
        size = np.asarray(size, float)
        for w in bm.verts: w.co = [w.co[k]*size[k] for k in range(3)]
        long = int(np.argmax(size)) if grain is None else grain
        cuts = [e for e in bm.edges if abs(abs((e.verts[1].co-e.verts[0].co).normalized()[long])-1) < 1e-3]
        bmesh.ops.subdivide_edges(bm, edges=cuts, cuts=max(1, int(size[long]/.35)), use_grid_fill=True)
        bmesh.ops.bevel(bm, geom=[e for e in bm.edges if len(e.link_faces) == 2 and e.calc_face_angle() > .5], offset=min(bevel, size.min()*.3), segments=2, affect="EDGES", profile=.6)
        bmesh.ops.triangulate(bm, faces=bm.faces[:])
        bm.verts.index_update()
        v = np.array([w.co[:] for w in bm.verts]); f = np.array([[w.index for w in t.verts] for t in bm.faces]); bm.free()
        v = v+np.stack([wobble(v+np.asarray(c), 2.3, s.rng.integers(1 << 30)) for _ in range(3)], -1)*warp
        return s.add(surface, tint, v+np.asarray(c, float), f, tile=1.2, grain=long, dense=False, paint=paint)

    def boulder(s, c, size, tint=STONE, square=.35, rough=.05, detail=5, turn=None, tile=1.5, planes=(4, 9), surface="rock", weight=1.):
        """A stone broken out of its bed and weathered: planes split off a rounded block, then relief."""
        bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=detail, radius=1)
        bm.verts.index_update()
        n = np.array([w.co[:] for w in bm.verts]); f = np.array([[w.index for w in t.verts] for t in bm.faces]); bm.free()
        p = n/np.abs(n).max(1, keepdims=True)**square
        for _ in range(s.rng.integers(*planes)):
            d = unit(s.rng.normal(size=3)); over = np.maximum(p@d-s.rng.uniform(.68, .95)*np.max(p@d), 0)
            p = p-np.outer(over*s.rng.uniform(.8, .97), d)
        size = np.asarray(size, float)
        seed = int(s.rng.integers(1 << 30))
        q = p*size*.5
        low = 1/max(size.max(), .2)
        ridge = 1-np.abs(wobble(p*size, 4*low, seed+2))
        q = q*(1+rough*1.6*wobble(p*size, 2.6*low, seed)[:, None]+rough*.9*wobble(p*size, 7*low, seed+1)[:, None]-rough*1.3*(smooth(.86, 1, ridge))[:, None])
        a = s.rng.uniform(0, TAU) if turn is None else turn
        q = np.stack([q[:, 0]*math.cos(a)+q[:, 2]*math.sin(a), q[:, 1], -q[:, 0]*math.sin(a)+q[:, 2]*math.cos(a)], 1)
        m = normals(q, f)
        w = np.abs(m)**4; w /= w.sum(1, keepdims=True); t = q/tile
        h = relief(surface, t[:, 2], t[:, 1])*w[:, 0]+relief(surface, t[:, 0], t[:, 2])*w[:, 1]+relief(surface, t[:, 0], t[:, 1])*w[:, 2]
        q = q+m*(h*min(tile, size.max())*.7)[:, None]
        return s.add(surface, tint, q+np.asarray(c, float), f, tile=tile, weight=weight)

    def straws(s, count, at, tint=STRAW, length=.3, width=.012, droop=.5):
        """Loose straws: at(k) -> root, direction. Thin crossed blades, seen from both sides."""
        v, f, uv, sh = [], [], [], []
        for k in range(count):
            o, d = at(k); o, d = np.asarray(o, float), unit(np.asarray(d, float))
            ln, w = length*s.rng.uniform(.5, 1.3), width*s.rng.uniform(.6, 1.4)
            side = unit(np.cross(d, s.rng.normal(size=3)))*w
            mid, end = o+d*ln*.5+[0, -droop*ln*.10, 0], o+d*ln+[0, -droop*ln*.38, 0]
            b = len(v); v += [o-side, o+side, mid-side*.9, mid+side*.9, end]
            f += [[b, b+1, b+3], [b, b+3, b+2], [b+2, b+3, b+4]]
            x = s.rng.random(); uv += [[x, 0], [x+.012, 0], [x, ln*.35], [x+.012, ln*.35], [x+.006, ln*.7]]
            sh += [s.rng.uniform(.6, 1.05)]*5
        return s.add("thatch", tint, v, f, np.array(uv), two=True, shade=sh, dense=False)

    # ---- parts of buildings
    def cone_roof(s, y, radius, height, tint=STRAW, skirts=4, oval=1.):
        r = s.rng; sag, lean = r.uniform(.04, .12), r.normal(0, .05, 2)
        ph = r.uniform(0, TAU, 4)
        def profile(up, a):
            q = radius*(1-up)*(1+.13*np.sin(up*math.pi))
            return q*(1+.025*np.sin(2*a+ph[0])+.02*np.sin(3*a+ph[1]+up*4)+.012*np.sin(7*a+ph[2]))
        def place(up, a, lift):
            q = profile(up, a)+lift
            return np.cos(a)*q+lean[0]*up*height, y+height*up+lift*.5-sag*radius*(1-up)**2*(.6+.4*np.sin(3*a+ph[3])), np.sin(a)*q*oval+lean[1]*up*height
        for k in range(skirts):
            v0, v1 = k/skirts, 1. if k == skirts-1 else (k+1.22)/skirts
            rag = r.uniform(0, 1, 400)
            def f(u, v, k=k, v0=v0, v1=v1, rag=rag):
                a = u*TAU; ragged = np.interp(u*400, np.arange(401), np.r_[rag, rag[:1]])
                up = v0+(v1-v0)*v-.10/skirts*ragged*(1-smooth(0, .12, v))
                return place(up, a, .10*(1-v)*(1-.35*k/skirts)+.012)
            around = max(1, round(TAU*radius*(1-v0*.7)/1.5))
            s.sheet("thatch", tint, f, 180, 16, (around, -math.hypot(radius, height)/1.5/skirts*1.22), (0, y+height*.25, 0), amount=1.1, tile=1.5, two=False,
                    shade=lambda u, v: .72+.28*smooth(0, .3, v), weight=1.3)
            def eave(_, v0=v0, k=k):
                a = r.uniform(0, TAU); up = v0+r.uniform(-.01, .05)/1
                x, yy, z = place(up, a, .10*(1-.35*k/skirts)+r.uniform(-.05, .03))
                slope = unit(np.array([math.cos(a)*radius, -height, math.sin(a)*radius])+r.normal(0, .25, 3))
                return (x, yy, z), slope
            s.straws(int((420 if k == 0 else 170)*radius/2.9), eave, tint, .24, .010)
        s.sheet("thatch", tint, lambda u, v: place(v*.55, u*TAU, -.10), 40, 3, (8, .6), (0, y+height*3, 0), amount=.5, shade=lambda u, v: .42-.25*v, weight=.4)
        for k in range(5):                       # the poles tied at the top
            a = k*TAU/5+r.uniform(-.3, .3); top = np.array(place(1., 0., 0.))
            s.log(top+[math.cos(a)*.10, -.16, math.sin(a)*.10], top+[-math.cos(a)*.17, .26+.14*r.random(), -math.sin(a)*.17], .03, .02, 8)
        s.sheet("cloth", (.45, .36, .24), lambda u, v: (lean[0]*height+np.cos(u*TAU)*(.10+.018*np.cos(v*3*TAU)), y+height*.985+.10*v, lean[1]*height+np.sin(u*TAU)*(.10+.018*np.cos(v*3*TAU))), 14, 10, (4, .4), (0, y+height, 0), amount=0, dense=False)

    def ring_wall(s, surface, tint, radius, height, door, profile=None, tile=2., lumps=.04, inner=True, lintel=None):
        r = s.rng; ph = r.uniform(0, TAU, 5)
        around = max(1, round(radius*(TAU-2*door)/tile))
        def wall(r0, push):
            def f(u, v):
                gap = door if lintel is None else door*(1-smooth(lintel, lintel+.03, v))      # closed above the door
                a = math.pi/2+gap+u*(TAU-2*gap)
                q = r0*(1 if profile is None else profile(v))+push*(np.sin(2*a+ph[0])+.7*np.sin(5*a+ph[1]+v*3)+.5*np.sin(v*5+a*3+ph[2]))
                return np.cos(a)*q, v*height-.25*(1-v), np.sin(a)*q
            return f
        s.sheet(surface, tint, wall(radius, lumps), 330, max(40, int(height*28)), (around, -(height+.25)/tile), (0, height*.4, 0), amount=1.25, tile=tile, weight=1.6,
                shade=lambda u, v: .72+.28*smooth(0, .22, v))
        if inner:
            s.sheet(surface, tint, wall(radius-.3, lumps), 40, 5, (around, -height/tile), (0, height*.4, radius*30), amount=.4, shade=lambda u, v: .2, weight=.5)
            for e in (0., 1.):
                o, i = wall(radius+.02, lumps), wall(radius-.31, lumps)
                def jamb(u, v, e=e):
                    A, B = o(np.full_like(u, e), v), i(np.full_like(u, e), v)
                    return tuple(p*(1-u)+q*u for p, q in zip(A, B))
                mid = np.array([float(np.ravel(q)[0]) for q in o(np.array([e]), np.array([.5]))]); step = np.array([float(np.ravel(q)[0]) for q in o(np.array([.03 if e < .5 else .97]), np.array([.5]))])
                s.sheet(surface, tint, jamb, 8, 30, (.33/tile, -height/tile), step, amount=.8, tile=tile, weight=.6)
        return wall(radius, lumps)

    def doorway(s, radius, door, height):
        x, z = math.sin(door)*radius, math.cos(door)*radius+.05; r = s.rng
        for side in (-1, 1): s.log((side*x, -.2, z), (side*(x-.02), height, z-.02), .08, .07)
        s.log((-x-.24, height+.03, z), (x+.22, height+.05, z), .085, .075)
        # A hide drawn half across, hung from thongs, in folds.
        s.sheet("cloth", (.42, .29, .19), lambda u, v: (-x+.03+u*x*1.15, height*(1-v*.95)+.02*np.sin(u*9), z-.08+.06*np.sin(u*15+v*2)*(.35+v)+.02*np.sin(v*7)), 40, 30, (.9, 1.6), (0, height*.5, -10), amount=0, two=True, weight=.8)
        s.sheet("earth", DARK, lambda u, v: ((u*2-1)*radius*.62, .05+v*height, radius*.1+0*u), 2, 2, (1, 1), (0, 0, -10), amount=0, dense=False)
        s.boulder((0, -.02, z+.28), (1.0, .24, .5), square=.5, turn=0., detail=4, tile=1.2)    # the doorstep

    def footing(s, radius, door, count, size=.3, tint=STONE):
        for k in range(count):
            a = math.pi/2+door+.12+(k+s.rng.uniform(-.3, .3))/count*(TAU-2*door-.24); q = radius+s.rng.uniform(0, .12); z = size*s.rng.uniform(.6, 1.3)
            s.boulder((math.cos(a)*q, z*.16, math.sin(a)*q), (z*1.2, z*.8, z), tint, detail=4, tile=1.2, weight=.35)

    def pot(s, x, y, z, r, h, tint=CLAY):
        lip = s.rng.uniform(.55, .75)
        def body(u, v):
            t = np.minimum(v/.9, 1); q = r*(.55+.62*np.sin(t*math.pi*.80)**1.1); q = np.where(v > .9, r*lip+(v-.9)*r*2.2, q*(1-smooth(.75, 1, t))+r*lip*smooth(.75, 1, t))
            q = q*(1+.012*np.sin(v*70)); a = u*TAU
            return x+np.cos(a)*q, y+v*h, z+np.sin(a)*q
        s.sheet("daub", tint, body, 28, 30, (1, .4), (x, y+h*.5, z), amount=.1, two=True)
        s.sheet("earth", SOOT, lambda u, v: (x+np.cos(u*TAU)*r*lip*v, y+h*.88+0*u, z+np.sin(u*TAU)*r*lip*v), 14, 1, (1, 1), (x, y, z), amount=0, dense=False)

    def basket(s, x, y, z, r, h, tint=STRAW):
        def f(u, v):
            a = u*TAU; q = r*(.78+.24*v)+.008*np.sin(a*14+np.pi*np.floor(v*9))*1.+.012*(v > .92)
            return x+np.cos(a)*q, y+v*h, z+np.sin(a)*q
        s.sheet("thatch", np.array(tint)*.85, f, 84, 18, (2, .3), (x, y+h*.5, z), amount=0, two=True, weight=.5)

    # ---- export
    def bake(s, ground=True):
        """Cycles occlusion of the finished thing, per vertex."""
        parts, bases, n = [], [], 0
        for p in s.pieces: bases.append(n); n += len(p.v)
        v = np.concatenate([p.v for p in s.pieces]); f = np.concatenate([p.f+b for p, b in zip(s.pieces, bases)])
        bpy.ops.wm.read_factory_settings(use_empty=True)
        scene = bpy.context.scene; scene.render.engine = "CYCLES"; scene.cycles.samples = 48; scene.cycles.device = "CPU"
        scene.world = bpy.data.worlds.new("w"); scene.world.light_settings.distance = 1.2
        ob = mesh_object(v, f)
        if ground:
            g = mesh_object(np.array([[-20, 0, -20], [20, 0, -20], [20, 0, 20], [-20, 0, 20.]]), np.array([[0, 2, 1], [0, 3, 2]]))
        layer = ob.data.color_attributes.new("ao", "FLOAT_COLOR", "POINT"); ob.data.color_attributes.active_color = layer
        for o in scene.objects: o.select_set(o == ob)
        bpy.context.view_layer.objects.active = ob
        bpy.ops.object.bake(type="AO", target="VERTEX_COLORS")
        out = np.empty(len(v)*4, np.float32); ob.data.color_attributes["ao"].data.foreach_get("color", out)
        ao = out.reshape(-1, 4)[:, 0]
        # Vertices inside other things are black and bleed into their neighbours: lift the floor.
        for p, b in zip(s.pieces, bases): p.ao = .30+.70*np.clip(ao[b:b+len(p.v)], 0, 1)**.8

    def level(s, budget):
        """Pieces decimated to about `budget` triangles in all."""
        fixed = sum(len(p.f) for p in s.pieces if not p.dense)
        dense = [p for p in s.pieces if p.dense]
        share = sum(len(p.f)**.5*size_of(p)**.7*p.weight for p in dense) or 1
        keep = max(budget-min(fixed, budget*.45), budget*.4)
        out = []
        for p in s.pieces:
            want = int(keep*len(p.f)**.5*size_of(p)**.7*p.weight/share) if p.dense else int(len(p.f)*min(1, budget*.45/max(fixed, 1)))
            if p.two and not p.dense:             # straws: fewer, wider
                n = len(p.v)//5; k = max(1, n*want//max(len(p.f), 1)); pick = np.linspace(0, n-1, min(k, n)).astype(int)
                v = p.v.reshape(n, 5, 3)[pick].copy(); w = min(2.2, (n/len(pick))**.5); mid = v[:, [0, 0, 2, 2, 4]]*.5+v[:, [1, 1, 3, 3, 4]]*.5
                v = mid+(v-mid)*w
                f = (np.array([[0, 1, 3], [0, 3, 2], [2, 3, 4]])[None]+np.arange(len(pick))[:, None, None]*5).reshape(-1, 3)
                q = Piece(p.surface, p.tint, v.reshape(-1, 3), f, p.uv.reshape(n, 5, 2)[pick].reshape(-1, 2), p.two, p.paint, shade=p.shade.reshape(n, 5)[pick].ravel()*.5+.0+.5*p.ao.reshape(n, 5)[pick].ravel())
                q.colour = p.shade.reshape(n, 5)[pick].ravel()*p.ao.reshape(n, 5)[pick].ravel()
                q.n = straw_normals(q.v); out.append(q); continue
            out.append(reduced(p, max(want, 8)))
        return out


def straw_normals(v):
    c = v.reshape(-1, 5, 3)
    d = unit(c[:, 0]*[1, 0, 1]); d = d+[0, .8, 0]
    return np.repeat(unit(d), 5, 0)


def size_of(p):
    return max(float(np.linalg.norm(p.v.max(0)-p.v.min(0))), .05)


def mesh_object(v, f):
    m = bpy.data.meshes.new("m")
    m.vertices.add(len(v)); m.vertices.foreach_set("co", np.stack([v[:, 0], -v[:, 2], v[:, 1]], 1).astype(np.float32).ravel())
    m.loops.add(f.size); m.loops.foreach_set("vertex_index", f.astype(np.int32).ravel())
    m.polygons.add(len(f)); m.polygons.foreach_set("loop_start", np.arange(0, f.size, 3, dtype=np.int32))
    m.update(calc_edges=True)
    m.polygons.foreach_set("use_smooth", np.ones(len(f), bool))
    ob = bpy.data.objects.new("o", m); bpy.context.scene.collection.objects.link(ob)
    return ob


def reduced(p, want):
    """The piece at `want` triangles; texture, shade and occlusion ride along as vertex attributes."""
    shade = p.shade*p.ao
    v, f, uv = p.v, p.f, p.uv
    if want < len(f):
        ob = mesh_object(v, f); m = ob.data
        a = m.attributes.new("extra", "FLOAT_VECTOR", "POINT")
        a.data.foreach_set("vector", np.c_[uv if uv is not None else np.zeros((len(v), 2)), shade].astype(np.float32).ravel())
        d = ob.modifiers.new("d", "DECIMATE"); d.ratio = want/len(f); d.use_collapse_triangulate = True
        e = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
        e.calc_loop_triangles()
        co = np.empty(len(e.vertices)*3, np.float32); e.vertices.foreach_get("co", co); co = co.reshape(-1, 3)
        f = np.empty(len(e.loop_triangles)*3, np.int32); e.loop_triangles.foreach_get("vertices", f); f = f.reshape(-1, 3)
        x = np.empty(len(co)*3, np.float32); e.attributes["extra"].data.foreach_get("vector", x); x = x.reshape(-1, 3)
        v = np.stack([co[:, 0], co[:, 2], -co[:, 1]], 1).astype(float)
        uv = x[:, :2] if uv is not None else None; shade = x[:, 2]
        bpy.data.objects.remove(ob); bpy.data.meshes.remove(m)
    n = normals(v, f)
    if uv is None:                               # from the sides, the grain along one axis
        face = np.cross(v[f[:, 1]]-v[f[:, 0]], v[f[:, 2]]-v[f[:, 0]]); axis = np.abs(face).argmax(1)
        key = f*3+axis[:, None]; used, at = np.unique(key, return_inverse=True)
        f = at.reshape(-1, 3); vert, ax = used//3, used % 3
        v, n, shade = v[vert], n[vert], shade[vert]
        planes = {0: (2, 1), 1: (0, 2), 2: (0, 1)}
        uv = np.empty((len(v), 2))
        for k, (a, b) in planes.items():
            if p.grain is not None and p.grain == a: a, b = b, a
            sel = ax == k; uv[sel] = np.stack([v[sel, a], -v[sel, b]], 1)/p.tile
    q = Piece(p.surface, p.tint, v, f, np.asarray(uv), p.two, p.paint); q.n, q.colour = n, shade
    return q


class Glb:
    def __init__(s):
        s.bin, s.views, s.access, s.meshes, s.nodes, s.materials, s.index = bytearray(), [], [], [], [], [], {}

    def put(s, data, kind, comp, target, bounds=False, norm=False):
        while len(s.bin) % 4: s.bin.append(0)
        s.views.append(dict(buffer=0, byteOffset=len(s.bin), byteLength=data.nbytes, target=target)); s.bin += data.tobytes()
        a = dict(bufferView=len(s.views)-1, componentType=comp, count=len(data) if data.ndim > 1 else data.size, type=kind)
        if bounds: a.update(min=[float(x) for x in data.min(0)], max=[float(x) for x in data.max(0)])
        if norm: a["normalized"] = True
        s.access.append(a); return len(s.access)-1

    def material(s, p):
        key = (p.surface, tuple(round(float(c), 4) for c in p.tint), p.two, p.paint)
        if key not in s.index:
            s.index[key] = len(s.materials); top = max(1., *key[1])
            s.materials.append(dict(name=f"{p.surface}*{top:g}"+("+paint" if p.paint else ""), doubleSided=bool(p.two),
                                    pbrMetallicRoughness=dict(baseColorFactor=[c/top for c in key[1]]+[1], metallicFactor=0, roughnessFactor=.9)))
        return s.index[key]

    def mesh(s, name, pieces):
        groups = {}
        for p in pieces: groups.setdefault(s.material(p), []).append(p)
        prims = []
        for m, ps in sorted(groups.items()):
            base = np.cumsum([0]+[len(p.v) for p in ps])
            v, n = np.concatenate([p.v for p in ps]).astype(np.float32), np.concatenate([p.n for p in ps]).astype(np.float32)
            uv = np.concatenate([p.uv for p in ps]).astype(np.float32); f = np.concatenate([p.f+b for p, b in zip(ps, base)])
            c = (np.clip(np.concatenate([p.colour for p in ps]), 0, 1)*255+.5).astype(np.uint8); c = np.c_[c, c, c, np.full_like(c, 255)]
            f = f.astype(np.uint16 if len(v) < 65536 else np.uint32).ravel()
            prims.append(dict(attributes=dict(POSITION=s.put(v, "VEC3", 5126, 34962, True), NORMAL=s.put(n, "VEC3", 5126, 34962), TEXCOORD_0=s.put(uv, "VEC2", 5126, 34962),
                                              COLOR_0=s.put(c, "VEC4", 5121, 34962, norm=True)), indices=s.put(f, "SCALAR", 5123 if f.dtype == np.uint16 else 5125, 34963), material=m))
        s.meshes.append(dict(name=name, primitives=prims)); s.nodes.append(dict(name=name, mesh=len(s.meshes)-1))

    def write(s, path):
        while len(s.bin) % 4: s.bin.append(0)
        j = json.dumps(dict(asset=dict(version="2.0", generator="GENESIS tools/blender/kit.py"), scene=0, scenes=[dict(nodes=list(range(len(s.nodes))))], nodes=s.nodes, meshes=s.meshes,
                            materials=s.materials, accessors=s.access, bufferViews=s.views, buffers=[dict(byteLength=len(s.bin))]), separators=(",", ":")).encode()
        j += b" "*(-len(j) % 4)
        Path(path).write_bytes(struct.pack("<4sII", b"glTF", 2, 28+len(j)+len(s.bin))+struct.pack("<I4s", len(j), b"JSON")+j+struct.pack("<I4s", len(s.bin), b"BIN\0")+bytes(s.bin))


def build(name, variant):
    from things import THINGS
    make, _, budget = THINGS[name]
    t = Thing(sum(map(ord, name))*31+variant); make(t, variant); t.bake()
    return [t.level(int(budget*k)) for k in LEVELS]


if __name__ == "__main__":
    sys.modules["kit"] = sys.modules["__main__"]
    from things import THINGS                    # what there is to build
    source, out, names = Path(sys.argv[1]), sys.argv[2], sys.argv[3:] or list(THINGS)
    for p in source.glob("*_height.npy"):
        h = np.load(p).astype(float); RELIEF[p.name[:-11]] = h-h.mean()
    glb = Glb()
    for name in names:
        for variant in range(THINGS[name][1]):
            for level, pieces in enumerate(build(name, variant)):
                glb.mesh(f"{name}.{variant}.{level}", pieces)
                print(f"{name}.{variant}.{level}: {sum(len(p.f) for p in pieces)} triangles", flush=True)
    glb.write(out)
