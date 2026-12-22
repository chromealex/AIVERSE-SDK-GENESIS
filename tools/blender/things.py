"""The things kit.py builds: huts, workshops, towers, fences, stones, corals. THINGS: maker, variants, triangles."""
import math

import numpy as np

from kit import CLAY, DARK, ICE, PLANK, SOOT, STONE, STRAW, TAU, WOOD, normals, unit, wobble
from surfaces import smooth


def ring(k, n, r, y=0., off=0.):
    a = k*TAU/n+off
    return np.array([math.cos(a)*r, y, math.sin(a)*r])


# ---- huts: 5 m across, the door toward +z
def stone_hut(t, i):
    t.ring_wall("masonry", STONE, 2.3, 1.95, .24, tile=1.9)
    t.footing(2.32, .24, 13)
    t.doorway(2.3, .24, 1.68)
    t.cone_roof(1.72, 2.95, 1.9+.12*i)


def daub_hut(t, i):
    t.ring_wall("daub", CLAY, 2.25, 1.85, .25, lambda v: 1.05-.07*v, tile=2.4, lumps=.05)
    t.footing(2.36, .25, 16, .22)
    for k in range(12):                          # posts that show through the clay
        a = math.pi/2+.36+k*(TAU-.72)/11
        t.log((math.cos(a)*2.30, -.1, math.sin(a)*2.30), (math.cos(a)*2.22, 1.9, math.sin(a)*2.22), .055, .05, 8, weight=.5)
    t.doorway(2.25, .25, 1.63)
    t.cone_roof(1.62, 2.9, 1.8+.15*i)


def dome(t, snow):
    surface, tint = ("masonry", ICE) if snow else ("daub", CLAY)
    t.ring_wall(surface, tint, 2.5, 2.6, .26, lambda v: np.sqrt(np.maximum(1-v*v*.985, 0)), tile=3.1 if snow else 2.4, lumps=.015 if snow else .05, lintel=.46)
    arch = lambda r, h, z0, z1: (lambda u, v: (np.cos(math.pi*u)*r, np.sin(math.pi*u)*h-.05, z0+v*(z1-z0)))
    t.sheet(surface, tint, arch(.84, 1.46, 1.9, 3.0), 60, 40, (1.5, .6), (0, .2, 2.4))
    t.sheet(surface, tint, arch(.68, 1.3, 1.5, 3.0), 30, 8, (1.5, .6), (0, 10, 2.4), amount=.4, shade=lambda u, v: .35)
    t.sheet(surface, tint, lambda u, v: (np.cos(math.pi*u)*(.86-.18*v), np.sin(math.pi*u)*(1.47-.17*v)-.05, 3.+.03*np.sin(v*math.pi)), 40, 5, (1.5, .1), (0, .5, 0), amount=.3)
    t.sheet("earth", DARK, lambda u, v: ((u*2-1)*.8, v*1.45, 1.7+0*u), 2, 2, (1, 1), (0, 0, -10), amount=0, dense=False)
    if not snow:
        t.footing(2.5, .4, 15, .22)
        t.sheet("daub", CLAY, lambda u, v: (np.cos(u*TAU)*(.34-.05*v), 2.45+.35*v, np.sin(u*TAU)*(.34-.05*v)), 30, 8, (1, .2), (0, 2.6, 0), two=True, amount=.4)


def branch_hut(t, i):
    R, H, r = 2.3, 3.1, t.rng
    for k in range(5):
        open_ = .27*(1-.2*k) if k < 3 else 0.; rag = r.random(300)
        def f(u, v, k=k, open_=open_, rag=rag):
            a = math.pi/2+open_+u*(TAU-2*open_)
            up = (k+v*1.25)/5-.02*np.interp(u*300, np.arange(300), rag)*(1-smooth(0, .15, v))
            q = R*(1-up)*(1+.12*np.sin(up*math.pi))+(1-v)*.09+.05*np.sin(a*5+k*2)
            return np.cos(a)*q, np.maximum(up, -.02)*H, np.sin(a)*q
        t.sheet("thatch", STRAW, f, 150, 14, (7-k, -.55), (0, H*.3, 0), tile=1.5, shade=lambda u, v: .7+.3*smooth(0, .3, v))
        def edge(_, k=k, open_=open_):
            a = math.pi/2+open_+r.random()*(TAU-2*open_); q = R*(1-k/5)*(1+.12*math.sin(k/5*math.pi))+.08
            return (math.cos(a)*q, max(k/5*H+.04, .1), math.sin(a)*q), np.array([math.cos(a)*R, -H, math.sin(a)*R])+r.normal(0, .5, 3)
        t.straws(170, edge)
    for k in range(24):
        a = (k+.4*r.random())/24*TAU
        if abs(math.remainder(a-math.pi/2, TAU)) < .24: continue
        top, lean = 1.02+.12*r.random(), r.uniform(-.15, .15)
        t.log((math.cos(a)*(R+.14), -.1, math.sin(a)*(R+.14)), (-math.cos(a+lean)*R*(top-1)*1.2, H*top, -math.sin(a+lean)*R*(top-1)*1.2), .055, .03, 8)
    for side in (-1, 1): t.log((side*.62, -.1, 2.3), (side*.1, 1.75, 1.05), .06, .05, 8)
    t.sheet("earth", DARK, lambda u, v: ((u*2-1)*(1-v)*1.3, v*1.5, 1.25+0*u), 2, 2, (1, 1), (0, 0, -10), amount=0, dense=False)


def windbreak(t, i):
    r = t.rng
    line = lambda x, y: .25*np.cos(x)-.2*y
    for k in range(10):
        x = -2.05+k*.455
        t.log((x, -.25, line(x, 0)), (x+r.uniform(-.05, .05), 1.75+.3*r.random(), line(x, 1.85)), .042, .03, 8)
    for k in range(17):                          # wattle woven between the stakes
        y = .08+k*.098; n = 26; pts = []
        for q in range(n+1):
            x = -2.15+4.3*q/n; pts.append((x, y+.012*math.sin(q*1.7+k), line(x, y)+.055*math.cos(math.pi*(x+2.05)/.455+k*math.pi)))
        pts = np.array(pts)
        def f(u, v, pts=pts):
            at = v*n; c = np.stack([np.interp(at, np.arange(n+1), pts[:, m]) for m in range(3)], -1); w = .034+.008*np.sin(k)
            return c[..., 0], c[..., 1]+np.sin(u*TAU)*w, c[..., 2]+np.cos(u*TAU)*w*.7
        t.sheet("timber", WOOD, f, 7, n*3, (1, 3), (0, y, -.0), amount=0, weight=.8)


# ---- work
def workshop(t, i):
    X, Z, H, r = 2.7, 1.8, 2.3, t.rng
    for k in range(6):
        x, z = ((k % 3)-1)*X, Z if k < 3 else -Z
        t.log((x, -.3, z), (x, H, z), .10, .085)
        for s in (-1, 1):
            if abs(x+s*.6) < X+.1: t.log((x, H-.55, z), (x+s*.55, H-.03, z), .045, .04, 8, weight=.5)
    for z in (Z, -Z): t.log((-X-.45, H, z), (X+.45, H, z), .085, .08)
    t.log((-X-.45, H+1.12, 0), (X+.45, H+1.12, 0), .085, .08)
    for x in (-X, X): t.log((x, H-.05, 0), (x, H+1.1, 0), .07, .06)
    for z in (Z, -Z): t.log((-X, H-.02, z), (-X, H-.02, z*.0), .07, .07, weight=.6); t.log((X, H-.02, z), (X, H-.02, 0), .07, .07, weight=.6)
    for k in range(9):
        for z in (Z, -Z):
            x = -X-.25+k*(2*X+.5)/8; t.log((x, H-.2, z*1.27), (x, H+1.16, 0), .045, .038, 8, weight=.7)
    for side in (1., -1.):
        for k in range(3):
            rag = r.random(200)
            def f(u, v, k=k, side=side, rag=rag):
                up = (k+v*(1 if k == 2 else 1.2))/3-.035*np.interp(u*200, np.arange(200), rag)*(1-smooth(0, .12, v)); x = (u*2-1)*(X+.6)
                return x, H+.10+1.22*up+(1-v)*.10-.09*(1-up)*(.5+.5*np.sin(x*1.3+side)), side*(Z*1.38)*(1-up)+side*.03
            t.sheet("thatch", STRAW, f, 130, 16, (4, -.62), (0, H-1, 0), tile=1.5, shade=lambda u, v: .72+.28*smooth(0, .3, v))
            t.straws(150, lambda _, k=k, side=side: ((r.uniform(-X-.6, X+.6), H+.20+1.22*k/3-.04, side*Z*1.38*(1-k/3)+side*.03), (r.normal(0, .15), -.55, side*.9)), length=.22, width=.010)
    t.sheet("thatch", STRAW, lambda u, v: ((u*2-1)*(X+.62), H+1.42+.10*np.sin(v*math.pi)+.02*np.sin(u*40), .26*(v*2-1)), 80, 10, (4, .3), (0, H, 0), shade=lambda u, v: .95)
    # the bench, its pots, a work stone, firewood
    for z in (-.33, 0., .33): t.board((-.6, .82, .1+z), (2.7, .07, .315))
    for x in (-1.7, .5):
        for z in (-.25, .45): t.log((x, -.05, z), (x+.04, .79, z), .055, .05, 9)
    for k in range(4): t.pot(-1.6+.5*k, .86, .1+r.uniform(-.1, .1), .14+.05*r.random(), .32+.16*r.random())
    t.boulder((1.65, .22, .2), (.95, .65, .75), square=.5)
    for k in range(11):
        x, up = 1.75+.17*(k % 6)+(.085 if k > 5 else 0), .16 if k > 5 else 0
        t.log((x, .08+up, -1.55), (x+r.uniform(-.03, .03), .09+up, -.4), .085, .08, 10, weight=.6)
    t.basket(-2.1, 0, -.9, .26, .34); t.basket(-1.5, 0, -1.1, .22, .28)


def kiln(t, i):
    t.ring_wall("daub", CLAY, 1.2, 1.7, .3, lambda v: np.sqrt(np.maximum(1-v*v*.93, 0)), tile=2., lintel=.42)
    t.sheet("daub", CLAY, lambda u, v: (np.cos(u*TAU)*(.38-.07*v+.03*np.sin(v*9)), 1.5+v*.6, np.sin(u*TAU)*(.38-.07*v+.03*np.sin(v*9))), 30, 14, (1, .4), (0, 1.8, 0), two=True, amount=.5, shade=lambda u, v: 1-.6*v)
    for k in range(13): t.boulder(ring(k, 14.6, 1.27, .1, math.pi/2+.5), (.42, .34, .36), detail=4, tile=1.2, weight=.5)
    t.sheet("daub", tuple(c*.5 for c in CLAY), lambda u, v: (np.cos(math.pi*u)*(.42+.09*np.cos(v*TAU)), .02+np.sin(math.pi*u)*(.86+.09*np.cos(v*TAU)), 1.12+.09*np.sin(v*TAU)), 26, 10, (1, .4), (0, .4, 0), amount=.3)
    t.sheet("earth", DARK, lambda u, v: ((u*2-1)*.7, v*1.1, .2+0*u), 2, 2, (1, 1), (0, 0, -10), amount=0, dense=False)
    for k in range(8): t.log((1.35+.1*(k % 4), .06+.11*(k//4), -.5), (1.4+.1*(k % 4), .07+.11*(k//4), .35), .055, .05, 9, weight=.5)
    t.pot(-1.5, 0, .7, .2, .42); t.pot(-1.75, 0, .25, .15, .3)


def forge(t, i):
    def wall(a, b, h):
        a, b = np.array(a, float), np.array(b, float); d = b-a; ln = np.linalg.norm(d); n = unit(np.array([-d[2], 0, d[0]]))
        for side in (1, -1):
            t.sheet("masonry", STONE, lambda u, v, side=side: tuple(a[k]+d[k]*u+n[k]*side*.21+(v*(h+.2)-.2 if k == 1 else 0) for k in range(3)), 110, 60, (max(1, round(ln/1.9)), -(h+.2)/1.9), a+d*.5+[0, h*.5, 0], tile=1.9, amount=1.1)
        for e in (0., 1.): t.sheet("masonry", STONE, lambda u, v, e=e: tuple(a[k]+d[k]*e+n[k]*(u-.5)*.44+(v*(h+.2)-.2 if k == 1 else 0) for k in range(3)), 12, 50, (.22, -(h+.2)/1.9), a+d*.5+[0, h*.5, 0], tile=1.9, amount=.9)
        for k in range(int(ln/.42)): t.boulder(a+d*((k+.5)/int(ln/.42))+[0, h+.02, 0], (.48, .2, .5), square=.55, turn=math.atan2(-d[2], d[0]), detail=4, tile=1.2, weight=.4)
    wall((-2.3, 0, -1.8), (2.3, 0, -1.8), 2.1); wall((-2.3, 0, -1.6), (-2.3, 0, 1.6), 2.1); wall((2.3, 0, -1.6), (2.3, 0, 1.6), 2.1)
    def flue(u, v):
        a = u*4; side = np.minimum(a.astype(int), 3); f = a-side; w = .55*(1-.26*v); y = -.2+3.95*v
        cx, cz = np.array([-1, 1, 1, -1])[side], np.array([1, 1, -1, -1])[side]; ex, ez = np.array([1, 1, -1, -1])[side], np.array([1, -1, -1, 1])[side]
        return 1.2+w*(cx*(1-f)+ex*f), y, -1.1+w*(cz*(1-f)+ez*f)
    t.sheet("masonry", STONE, flue, 128, 110, (2, -3.95/1.9), (1.2, 1.7, -1.1), tile=1.9, amount=1.1)
    for k in range(6): t.boulder(ring(k, 6, .36)+[1.2, 3.75, -1.1], (.4, .16, .34), detail=4, tile=1.2, weight=.4)
    for k in range(9): t.boulder(ring(k, 9, .5)*[1.2, 1, .9]+[-.3, .3, .2], (.46, .72, .42), square=.5, detail=4, tile=1.2, weight=.6)
    t.sheet("earth", SOOT, lambda u, v: (-.3+np.cos(u*TAU)*.55*(1-v), .60+.08*v, .2+np.sin(u*TAU)*.45*(1-v)), 16, 3, (1, 1), (0, -5, 0), amount=.5)
    for x in (-2.3, 0., 2.3): t.log((x, -.25, 1.75), (x, 2.4 if x == 0 else 2.12, 1.75), .1, .085)
    t.log((-2.8, 3.0, 0), (2.8, 3.02, 0), .09, .085)
    for side in (1, -1):
        for k in range(16):
            x = -2.62+k*.35; lift = .02*(k % 2)
            c = np.array([x, 2.60+lift, side*1.13]); b = t.board((0, 0, 0), (.355, .035, 2.45), tint=PLANK, grain=2)
            a = side*.40; y, z = b.v[:, 1].copy(), b.v[:, 2].copy(); b.v[:, 1] = y*math.cos(a)-z*math.sin(a); b.v[:, 2] = y*math.sin(a)+z*math.cos(a); b.v += c
    t.log((.9, 0, 1.1), (.9, .55, 1.1), .24, .22); t.boulder((.9, .66, 1.1), (.5, .24, .3), tint=(.35, .35, .37), square=.6, turn=0., detail=4, weight=.6)


def stall(t, i):
    r = t.rng
    for k in range(4): t.board((0, .82, -.375+.25*k), (2.15, .05, .242))
    for k in range(3): t.board((0, .25+.21*k, .47), (2.05, .19, .035))
    for x in (-1., 1.):
        t.log((x, -.25, .55), (x, 1.76, .55), .05, .042, 10); t.log((x, -.25, -.55), (x, 2.10, -.55), .05, .042, 10); t.log((x, 1.76, .6), (x, 2.08, -.6), .035, .032, 8)
    for z, y in ((.55, 1.76), (-.55, 2.08)): t.log((-1.2, y, z), (1.2, y, z), .034, .03, 8)
    for k in range(6):
        def f(u, v, k=k):
            x = -1.2+(k+u)*.4; s = np.minimum(v, .86)/.86; hang = np.maximum(v-.86, 0)*1.7
            return x, 2.33-.42*s-hang-.09*np.sin(s*math.pi)*(1-.5*x*x/1.44)+.012*np.sin(x*22+v*4), .775-(1-s)*1.6+.035*np.sin(x*11)*(hang > 0)+.02*np.sin(x*15)*hang*8
        t.sheet("cloth", (1, 1, 1) if k % 2 else (.95, .89, .76), f, 12, 36, (.5, 2), (0, 1, 0), amount=0, two=True, paint=bool(k % 2))
    goods = [(.85, .40, .10), (.55, .10, .07), (.33, .42, .12), (.80, .66, .40)]
    for k in range(4):
        x, z = -.78+.52*k, .05+r.uniform(-.07, .07); t.basket(x, .85, z, .21, .17)
        for q in range(13):
            a, d = q*2.4, .045*math.sqrt(q); t.boulder((x+math.cos(a)*d, 1.03+.05*(1-q/13), z+math.sin(a)*d), (.10, .095, .10), tint=goods[k], square=0., rough=.015, detail=2, planes=(0, 1), surface="daub", tile=.5, weight=.25)
    t.basket(-.7, 0, .0, .26, .36); t.pot(.5, 0, 0, .2, .45); t.pot(.85, 0, -.1, .15, .34)


def watchtower(t, i):
    H, r = 5.8, t.rng
    leg = lambda k, y: np.array([(1 if k % 2 else -1)*(1.65-.32*y/H), y, (1 if k//2 else -1)*(1.65-.32*y/H)])
    for k in range(4): t.log(leg(k, -.4), leg(k, H+1.55), .15, .10, 14, weight=1.3); t.boulder(leg(k, 0)+[0, .02, 0], (.6, .3, .6), detail=4, weight=.4)
    order = (0, 1, 3, 2, 0)
    for e in range(4):
        for f in range(3):
            y0 = .4+f*1.75; y1 = y0+1.65
            t.log(leg(order[e], y0), leg(order[e+1], y1), .06, .05, 8); t.log(leg(order[e], y1), leg(order[e+1], y1), .07, .06, 8)
        for y in (H+.55, H+1.): t.log(leg(order[e], y), leg(order[e+1], y), .05, .045, 8)
    for k in range(12): t.board((-1.62+k*.294, H+r.uniform(-.006, .006), 0), (.285, .06, 3.5), grain=2)
    for x in (-1.2, 0, 1.2): t.log((x, H-.12, -1.75), (x, H-.12, 1.75), .08, .075, 9)
    for x in (-.28, .28): t.log((x, -.15, 2.2), (x, H+.35, 1.55), .05, .045, 8)
    for k in range(15): y = .25+k*.38; z = 2.2-.65*(y+.1)/(H+.4); t.log((-.34, y, z), (.34, y+r.uniform(-.02, .02), z), .028, .026, 7, weight=.6)
    t.cone_roof(H+1.42, 2.35, 1.5)


def granary(t, i):
    for k in range(6):
        c = ring(k, 6, .85); t.boulder(c+[0, .16, 0], (.34, .72, .34), square=.5, detail=4); t.boulder(c+[0, .47, 0], (.5, .1, .5), square=.4, detail=4, weight=.5)
    for x in (-.6, .6): t.log((x, .55, -1.1), (x, .55, 1.1), .06, .06, 9)
    for k in range(7): t.board((-.93+k*.31, .63, 0), (.30, .05, 2.15), grain=2)
    t.sheet("daub", tuple(c*1.05 for c in CLAY), lambda u, v: (np.cos(u*TAU)*(1.02+.14*np.sin(v*2.8)+.015*np.sin(u*30+v*6)), .64+v*1.55, np.sin(u*TAU)*(1.02+.14*np.sin(v*2.8)+.015*np.sin(u*30+v*6))), 150, 60, (3, -.75), (0, 1.3, 0), tile=2.2)
    for y in (.95, 1.5, 1.95): t.sheet("timber", WOOD, lambda u, v, y=y: (np.cos(u*TAU)*(1.165+.024*np.cos(v*TAU)), y+.024*np.sin(v*TAU), np.sin(u*TAU)*(1.165+.024*np.cos(v*TAU))), 48, 7, (6, .1), (0, y, 0), amount=0)
    t.board((0, 1.35, 1.17), (.5, .6, .05), grain=1); t.log((-.32, 1.2, 1.21), (.32, 1.2, 1.21), .025, .025, 7)
    t.cone_roof(2.02, 1.5, 1.05, skirts=3)


def hearth(t, lit):
    r = t.rng
    for k in range(14): t.boulder(ring(k, 14, .70, .08), (.32+.1*r.random(), .26+.12*r.random(), .27), tint=(.8, .78, .75), detail=4, tile=1.2)
    t.sheet("earth", (.13, .125, .12), lambda u, v: (np.cos(u*TAU)*.68*(1-v), .05+.08*v, np.sin(u*TAU)*.68*(1-v)), 40, 12, (1, 1), (0, -5, 0))
    for k in range(8): t.log(ring(k, 8, .56, .10), ring(k, 8, -.08, .40+.06*r.random()), .065, .045, 11, tint=(.13, .10, .08) if lit else tuple(c*.7 for c in WOOD))
    for k in range(9): a = r.uniform(0, TAU); t.boulder((math.cos(a)*.3*r.random(), .12, math.sin(a)*.3*r.random()), (.11, .08, .09), tint=(.06, .055, .05), detail=3, tile=.8, weight=.3)


# ---- marks and barriers
def totem(t, i):
    H = 4.
    def body(u, v):
        a = u*TAU; y = v*H; f = y-np.floor(np.minimum(y, H-1e-6)); front, side = np.maximum(np.sin(a), 0), np.cos(a)
        r = .25*(1-.06*np.cos(f*TAU))-.055*smooth(.06, 0, np.minimum(f, 1-f))
        r = r+.13*front**14*smooth(.30, .44, f)*smooth(.64, .52, f)+.045*front*smooth(.6, .68, f)*smooth(.84, .74, f)+.03*front**2*smooth(.12, .2, f)*smooth(.36, .28, f)
        for e in (-.42, .42):
            d = np.hypot(side-e, (f-.56)*2.2); r = r-.045*front*smooth(.17, .10, d)+.035*front*smooth(.10, .04, d)
        r = r-.05*front*smooth(.55, .40, np.abs(side))*smooth(.045, .02, np.abs(f-.22))
        for e in (-1, 1): r = r+.05*smooth(.25, .05, np.abs(side-e))*smooth(.5, .56, f)*smooth(.8, .72, f)     # ears
        return np.cos(a)*r, y-.25*(1-v), np.sin(a)*r
    t.sheet("timber", WOOD, body, 110, 330, (2, 3.4), (0, H*.5, 0), amount=.3)
    for k in range(4):
        def band(u, v, k=k):
            x, y, z = body(u, (k+.885+v*.085)/H); return x*1.03, y, z*1.03
        t.sheet("timber", (1, 1, 1) if k % 2 == 0 else (1.1, 1.05, .95), band, 60, 6, (2, .2), (0, k+.9, 0), amount=.15, paint=k % 2 == 0)
    for side in (-1, 1):
        for k in range(5):                       # feathers of the wings
            b = t.board((0, 0, 0), (1.12-.10*k, .13, .03), tint=(1, 1, 1), paint=True, grain=0); a = side*(.30-.10*k)
            x, y = b.v[:, 0]+side*(.56-.05*k), b.v[:, 1].copy(); b.v[:, 0] = x*math.cos(a)-y*math.sin(a)+side*.14; b.v[:, 1] = x*math.sin(a)+y*math.cos(a)+H*.93-.10*k; b.v[:, 2] += -.02*k-.05
    t.sheet("timber", (1, 1, 1), lambda u, v: (np.cos(u*TAU)*np.cos((v-.5)*math.pi)*.24, H+.12+.2*np.sin((v-.5)*math.pi), np.sin(u*TAU)*np.cos((v-.5)*math.pi)*.24), 30, 16, (1, .4), (0, H+.12, 0), amount=.3, paint=True)


def palisade(t, i):
    r = t.rng
    for k in range(9):
        x, h, q = -1+(k+.5)*2/9, .93+.12*r.random(), .108+.016*r.random(); lean = r.uniform(-.015, .015); z = r.uniform(-.02, .02)
        t.log((x, -.35, z), (x+lean, h-.13, 0), q, q*.95, 12, cap=False); t.log((x+lean, h-.135, 0), (x+lean, h+.05, 0), q*.95, .012, 12, tint=PLANK, rough=.2, cap=False, weight=.6)
    for y in (.3, .72): t.log((-1.03, y, -.12), (1.03, y, -.12), .035, .033, 7, weight=.5)


def fence(t, i):
    for x in (-1, 0): t.log((x, -.35, 0), (x+t.rng.uniform(-.03, .03), 1.05, 0), .07, .06, 10)
    for y in (.38, .8): t.log((-1.08, y, .075), (1.08, y+.03, .075), .045, .038, 9)
    t.log((-1.02, .1, -.06), (.02, .9, -.06), .035, .03, 8)


def wall(t, i):
    """2.2 m of a ring wall along z, 1 m high (the scene scales it), .9 thick."""
    r = t.rng
    for s in (-1, 1):
        t.sheet("masonry", STONE, lambda u, v, s=s: (s*(.47-.07*v+.02*np.sin(u*9+s)), v*1.2-.2, (u*2-1)*1.17), 120, 64, (1, -.55), (0, .4, 0), tile=2.2, amount=1.2)
        t.sheet("masonry", STONE, lambda u, v, s=s: ((u*2-1)*(.47-.07*v), v*1.2-.2, 0*u+s*1.17), 40, 64, (.42, -.55), (0, .4, 0), tile=2.2, amount=1.1)
    for k in range(5): t.boulder((r.uniform(-.04, .04), 1.03, -.94+.47*k), (.86, .22+.08*r.random(), .50), square=.55, turn=r.normal(0, .06), detail=5)
    for k in range(5): t.boulder((r.choice((-1, 1))*r.uniform(.5, .62), .03, r.uniform(-1, 1)), (.3, .2, .26), detail=3, weight=.3)


def menhir(t, i):
    t.boulder((0, .42, 0), (.60, 1.3, 1.10), square=.42, rough=.045, detail=6, turn=0., tile=1.9, planes=(6, 10))


def lintel(t, i):
    t.boulder((0, .2, 0), (1.06, .46, .78), square=.62, rough=.03, detail=6, turn=0., tile=1.9)


def cart(t, i):
    for k in range(4): t.board((-.39+.26*k, .62, 0), (.25, .045, 1.62), grain=2)
    for x in (-.52, .52):
        for y in (.73, .91): t.board((x, y, 0), (.035, .165, 1.62), grain=2)
        for z in (-.7, 0, .7): t.board((x*1.05, .8, z), (.045, .46, .06), grain=1)
    for z in (-.79, .79):
        for y in (.73, .91): t.board((0, y, z), (1.05, .165, .035), grain=0)
    for x in (-.42, .42): t.log((x, .58, -.7), (x*.8, .85, 2.1), .038, .03, 9)
    t.log((-.76, .48, 0), (.76, .48, 0), .05, .05, 10)
    for x in (-.66, .66):
        t.sheet("timber", WOOD, lambda u, v: (x+.035*np.clip(1.6*np.sin(v*TAU), -1, 1), .48+np.sin(u*TAU)*(.45+.045*np.clip(1.6*np.cos(v*TAU), -1, 1)), np.cos(u*TAU)*(.45+.045*np.clip(1.6*np.cos(v*TAU), -1, 1))), 64, 16, (6, .3), (x, .48, .45), amount=.15)
        t.log((x-.09, .48, 0), (x+.09, .48, 0), .085, .08, 14)
        for k in range(8): a = k*TAU/8; t.log((x, .48, 0), (x, .48+math.sin(a)*.43, math.cos(a)*.43), .03, .022, 8, cap=False)


def bundle(t, i):
    def f(u, v):
        a, b = u*TAU, (v-.5)*math.pi; c = np.cos(b)**.45
        x, y, z = np.cos(a)*c, np.sign(np.sin(b))*np.abs(np.sin(b))**.8, np.sin(a)*c
        k = .5*(1+.05*np.sin(a*4+y*5)+.04*np.sin(a*9-y*7)-.07*np.exp(-(x*8)**2)-.07*np.exp(-(z*8)**2)-.06*np.exp(-((y-.1)*9)**2)); q = np.maximum(np.abs(x), np.abs(z))+1e-6; k = k*(np.hypot(x, z)/q)**.6
        return x*k, .5+y*.5*(1-.05*np.sin(a*4)**2), z*k
    t.sheet("cloth", (1, 1, 1), f, 90, 60, (3, 2), (0, .5, 0), amount=.4, tile=.6)
    rope = (.55, .43, .28)
    for turn in (0, 1): t.sheet("thatch", rope, lambda u, v: (np.sin(u*TAU)*(.53+.026*np.cos(v*TAU)) if not turn else .026*np.sin(v*TAU), .5+np.cos(u*TAU)*(.53+.026*np.cos(v*TAU)), .026*np.sin(v*TAU) if not turn else np.sin(u*TAU)*(.53+.026*np.cos(v*TAU))), 50, 7, (6, .1), (0, .5, 0), amount=0)


# ---- stones of the land: 1 m, half buried
def boulder(t, i):
    kinds = [((1.25, .95, 1.0), .25), ((1.0, 1.15, .85), .45), ((1.45, .62, 1.05), .5), ((1.0, .75, .9), .1)]
    size, square = kinds[i % 4]
    t.boulder((0, size[1]*.24, 0), size, square=square, rough=.07, detail=6, tile=1.6, planes=(5, 12))


def cobbles(t, i):
    r = t.rng
    for k in range(22):
        q = .05+.20*r.random()**3; a, d = r.uniform(0, TAU), .75*math.sqrt(r.random())
        t.boulder((math.cos(a)*d, q*.22, math.sin(a)*d), (q*1.25, q*.8, q), square=r.uniform(0, .4), rough=.06, detail=3, tile=.8, planes=(1, 5))


# ---- corals, 1 m
def coral_branching(t, i):
    r = t.rng
    def grow(at, d, length, rad, depth):
        side = unit(np.cross(d, (0, 1, 0) if abs(d[1]) < .9 else (1, 0, 0))); up = np.cross(d, side); bow = length*.16*r.uniform(-.5, .5); end = rad*(.8 if depth else .62); ph = r.uniform(0, TAU, 3)
        def f(u, v):
            a = u*TAU; along = np.minimum(v/.86, 1); tip = np.maximum(v-.86, 0)/.14*math.pi/2; q = (rad+(end-rad)*along)*np.cos(tip)*(1+.09*np.sin(3*a+ph[0]+v*9)+.07*np.sin(5*a-v*17+ph[1])); h = length*along+np.sin(tip)*end
            p = [at[k]+d[k]*h+side[k]*(np.cos(a)*q+bow*np.sin(along*math.pi))+up[k]*np.sin(a)*q for k in range(3)]; return tuple(p)
        t.sheet("coral", (1.6, 1.55, 1.5), f, 14, max(10, int(length/.022)), (max(1, round(rad*TAU/.22)), length/.24), at+d*length*.5, amount=1.3, tile=.24, shade=lambda u, v: (1-.13*depth)*(.85+.15*v))
        if not depth: return
        forks = 5 if depth == 4 else 2+int(r.random()*1.7)
        for k in range(forks):
            a, o = (k+.7*r.random())/forks*TAU, (.95 if depth == 4 else .5)+.3*r.random(); e = unit(d*math.cos(o)+(side*math.cos(a)+up*math.sin(a))*math.sin(o)+np.array([0, .3, 0]))
            grow(at+d*length*(.6 if depth == 4 else .95), e, length*(2.6 if depth == 4 else .8)*(.75+.5*r.random()), rad*(.66 if depth == 4 else .78), depth-1)
    grow(np.array([0, -.05, 0.]), np.array([0, 1, 0.]), .13, .062, 4)


def coral_brain(t, i):
    def f(u, v):
        a, b = u*TAU, (v*.62-.12)*math.pi; n = np.stack([np.cos(a)*np.cos(b), np.sin(b), np.sin(a)*np.cos(b)], -1)
        w = wobble(n, 2.4, 5+i)*3.2+wobble(n, 5., 9+i)*1.1; groove = np.abs(np.sin(w*5.2+wobble(n, 9, 3+i)*.6))
        r = .62*(1+.10*wobble(n, 1.5, 11+i))+.034*np.minimum(groove, .8)
        return n[..., 0]*r, n[..., 1]*r*1.35, n[..., 2]*r
    t.sheet("coral", (1.6, 1.55, 1.5), f, 300, 150, (6, 3), (0, .2, 0), amount=.35, tile=.4, shade=lambda u, v: .55+.45*smooth(.1, .5, v))


THINGS = dict(stoneHut=(stone_hut, 3, 15000), daubHut=(daub_hut, 3, 15000), clayDome=(lambda t, i: dome(t, False), 1, 9000), snowDome=(lambda t, i: dome(t, True), 1, 9000),
              branchHut=(branch_hut, 2, 13000), windbreak=(windbreak, 1, 7000), workshop=(workshop, 1, 17000), kiln=(kiln, 1, 8000), forge=(forge, 1, 14000), stall=(stall, 1, 11000),
              watchtower=(watchtower, 1, 16000), granary=(granary, 1, 9000), hearth=(lambda t, i: hearth(t, True), 1, 5000), coldHearth=(lambda t, i: hearth(t, False), 1, 5000),
              totem=(totem, 1, 9000), palisade=(palisade, 2, 2600), fence=(fence, 1, 1200), wall=(wall, 2, 2600), menhir=(menhir, 3, 2600), lintel=(lintel, 1, 1600), cart=(cart, 1, 6000), bundle=(bundle, 1, 1800),
              boulder=(boulder, 6, 2200), cobbles=(cobbles, 2, 2000), coralBranching=(coral_branching, 2, 26000), coralBrain=(coral_brain, 1, 9000))
