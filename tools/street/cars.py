"""Cars nobody sells, for the streets of the towns: python cars.py OUT_DIR [--only hatch] [--preview FILE.jpg]

A car is a shell (carbody.py), pictures of the shell, and the things on it. Pictures of 1024 x 1024, two of a car one over the other in cars_<n>.webp:
look: colour as square roots, alpha 1 where the paint of the single car shows; form: how the surface tilts along the chart (two channels, .5 none, 1 at most .7),
roughness (below .7) or a lamp (above), alpha 0 where there is glass. Charts: flank x z, above x |y|, front and rear |y| z.
"""
import argparse
import math
import pickle
import sys
from pathlib import Path

import numpy as np
from scipy.ndimage import distance_transform_edt, map_coordinates

sys.path.insert(0, str(Path(__file__).resolve().parent))
from carbody import Shell, along, cut, outline, rounded  # noqa: E402
from pack import *  # noqa: E402,F403
from pack import Mesh, box, grid, lathe, smooth, facets, thin, tube  # noqa: E402

SIDE_PX, LOW = 1024, .16         # texels of a picture; metres over the road where the charts of the sides begin


def rect(y0, y1, z0, z1, r=.02):
    return [(y0, z0, r), (y1, z0, r), (y1, z1, r), (y0, z1, r)]


CARS = {}
CARS['hatch'] = dict(
    low=[(-1.98, .40, .05), (-1.82, .23, .06), (1.80, .19, .06), (2.03, .24, .05), (2.10, .48, .14), (2.05, .69, .12), (1.70, .855, .35), (1.00, .99, .35), (-1.45, 1.03, .3), (-1.93, 1.0, .06), (-2.02, .72, .14)],
    plan=[(2.11, 0, 0), (2.08, .42, .25), (1.90, .79, .24), (1.35, .89, .4), (-1.35, .89, .4), (-1.86, .82, .22), (-2.01, .60, .18), (-2.03, 0, 0)],
    cabin=[(1.16, .92, 0), (.32, 1.40, .42), (-.42, 1.485, .6), (-1.52, 1.425, .2), (-1.95, .98, .05), (-1.93, .85, 0), (1.12, .85, 0)],
    cabinHalf=.80, belt=.98, axles=(1.28, -1.29), wheel=(.318, .20), arch=.360, crease=((-1.95, .83), (1.5, .72), .013),
    doors=(.93, -.16, -1.18), pillarC=((-1.30, .98), (-1.56, 1.42)), rearDoor=True, hood=1.02,
    lamp=[(.44, .60, .05), (.62, .585, .05), (.98, .66, .05), (.98, .76, .04), (.70, .725, .1), (.46, .665, .05)], lampBack=1.55,
    tail=[(.50, .74, .04), (.98, .72, .04), (.98, .93, .04), (.62, .90, .05), (.50, .84, .04)], tailBack=-1.60,
    grille=[rect(-.36, .36, .585, .635, .02), [(-.62, .23, .04), (.62, .23, .04), (.50, .42, .05), (-.50, .42, .05)]], fog=(.70, .33, .045),
    window=(1.0, 1.36), plate=(.44, .56), lid=.62, rim='five')
CARS['mini'] = dict(
    low=[(-1.70, .40, .05), (-1.56, .23, .06), (1.52, .20, .06), (1.74, .25, .05), (1.80, .52, .14), (1.75, .74, .12), (1.45, .90, .25), (.92, 1.02, .3), (-1.25, 1.03, .3), (-1.68, 1.0, .06), (-1.74, .72, .14)],
    plan=[(1.81, 0, 0), (1.78, .40, .25), (1.62, .74, .24), (1.15, .82, .35), (-1.15, .82, .35), (-1.58, .77, .2), (-1.73, .55, .16), (-1.75, 0, 0)],
    cabin=[(1.08, .93, 0), (.36, 1.44, .35), (-.40, 1.525, .5), (-1.42, 1.47, .18), (-1.70, .98, .05), (-1.68, .85, 0), (1.05, .85, 0)],
    cabinHalf=.745, belt=1.0, axles=(1.12, -1.12), wheel=(.295, .18), arch=.335, crease=((-1.7, .86), (1.3, .78), .010), lean=16,
    doors=(.82, -.28, -1.02), pillarC=((-1.12, .98), (-1.34, 1.44)), rearDoor=True, hood=.98,
    lamp=[(.40, .62, .10), (.60, .58, .10), (.90, .66, .10), (.90, .84, .10), (.64, .84, .12), (.42, .76, .10)], lampBack=1.32,
    tail=[(.52, .70, .06), (.90, .70, .05), (.90, 1.0, .05), (.60, .98, .08)], tailBack=-1.50,
    grille=[[(-.50, .24, .06), (.50, .24, .06), (.42, .46, .08), (-.42, .46, .08)]], fog=(.62, .33, .04),
    window=(1.02, 1.40), plate=(.52, .52), lid=.60, rim='steel')
CARS['saloon'] = dict(
    low=[(-2.32, .42, .05), (-2.18, .24, .06), (2.02, .18, .06), (2.28, .23, .05), (2.36, .46, .14), (2.31, .66, .12), (1.92, .825, .4), (1.10, .965, .4), (-1.55, 1.03, .4), (-2.24, 1.055, .06), (-2.36, .80, .16)],
    plan=[(2.37, 0, 0), (2.33, .44, .25), (2.14, .80, .25), (1.50, .915, .5), (-1.50, .915, .5), (-2.14, .84, .28), (-2.33, .62, .18), (-2.36, 0, 0)],
    cabin=[(1.28, .90, 0), (.36, 1.365, .5), (-.30, 1.445, .7), (-1.02, 1.38, .5), (-1.98, 1.03, .1), (-1.95, .85, 0), (1.25, .85, 0)],
    cabinHalf=.82, belt=.96, axles=(1.43, -1.40), wheel=(.335, .22), arch=.378, crease=((-2.2, .86), (1.7, .72), .014), lean=21,
    doors=(1.04, -.10, -1.14), pillarC=((-1.36, .96), (-1.02, 1.40)), rearDoor=True, hood=1.14,
    lamp=[(.46, .575, .04), (.70, .56, .04), (1.0, .63, .04), (1.0, .72, .03), (.74, .69, .08), (.47, .645, .04)], lampBack=1.72,
    tail=[(.44, .80, .03), (1.0, .76, .04), (1.0, .95, .04), (.70, .955, .04), (.44, .91, .03)], tailBack=-1.92,
    grille=[[(-.40, .43, .04), (.40, .43, .04), (.44, .655, .04), (-.44, .655, .04)], [(-.60, .21, .03), (.60, .21, .03), (.50, .35, .04), (-.50, .35, .04)]], fog=(.72, .30, .035), chrome=True,
    window=(1.05, 1.34), plate=(.42, .70), lid=.66, boot=-1.90, rim='ten')
CARS['old'] = dict(         # a boxy saloon of the eighties
    low=[(-2.02, .46, .03), (-1.96, .30, .05), (1.88, .27, .05), (2.03, .36, .03), (2.06, .60, .04), (2.03, .80, .05), (1.20, .925, .3), (.90, .95, .2), (-1.50, .955, .2), (-1.98, .94, .05), (-2.06, .74, .06)],
    plan=[(2.07, 0, 0), (2.05, .55, .10), (1.98, .76, .10), (1.40, .805, .3), (-1.45, .805, .3), (-1.98, .77, .10), (-2.05, .60, .08), (-2.07, 0, 0)],
    cabin=[(.92, .92, 0), (.36, 1.36, .16), (-.30, 1.42, .4), (-.98, 1.385, .18), (-1.46, .95, .04), (-1.44, .85, 0), (.90, .85, 0)],
    cabinHalf=.735, belt=.94, axles=(1.20, -1.22), wheel=(.29, .165), arch=.325, crease=((-2.1, .78), (2.1, .76), .006), lean=15, bow=.12, crown=.035, flare=.008, edge=.045, tumble=[.06, .035, .015, .005, 0, .004, .02, .06, .1, .15],
    doors=(.74, -.18, -1.02), pillarC=((-1.24, .95), (-.98, 1.36)), rearDoor=True, hood=.90,
    lamp=rect(.40, .69, .60, .745, .02), lampBack=1.9, tail=rect(.44, .85, .62, .80, .02), tailBack=-1.88,
    grille=[rect(-.38, .38, .60, .745, .015)], fog=None, chrome=True, bumpers=True, round=True,
    window=(.99, 1.32), plate=(.42, .53), lid=.64, boot=-1.52, rim='steel')
CARS['rover'] = dict(
    low=[(-2.18, .48, .05), (-2.02, .32, .08), (1.92, .28, .08), (2.18, .36, .06), (2.25, .62, .14), (2.21, .88, .14), (1.92, 1.01, .28), (1.18, 1.10, .3), (-1.60, 1.13, .3), (-2.12, 1.10, .08), (-2.22, .82, .14)],
    plan=[(2.26, 0, 0), (2.22, .46, .22), (2.04, .84, .24), (1.45, .945, .45), (-1.45, .945, .45), (-2.04, .87, .24), (-2.20, .64, .18), (-2.23, 0, 0)],
    cabin=[(1.24, 1.03, 0), (.44, 1.56, .36), (-.35, 1.66, .6), (-1.72, 1.60, .22), (-2.12, 1.08, .05), (-2.10, .95, 0), (1.20, .95, 0)],
    cabinHalf=.86, belt=1.09, axles=(1.38, -1.36), wheel=(.365, .235), arch=.415, crease=((-2.1, .94), (1.7, .86), .014), lean=17, flare=.030, tumble=[.09, .05, .022, .010, 0, 0, .012, .05, .11, .17],
    doors=(1.0, -.10, -1.20), pillarC=((-1.52, 1.09), (-1.80, 1.58)), rearDoor=True, hood=1.10, cladding=True, rails=True,
    lamp=[(.52, .78, .03), (.72, .775, .04), (1.05, .84, .03), (1.05, .92, .03), (.74, .875, .06), (.52, .85, .03)], lampBack=1.66,
    tail=[(.46, .86, .03), (1.05, .83, .04), (1.05, 1.02, .04), (.74, 1.04, .05), (.46, .965, .03)], tailBack=-1.82,
    grille=[[(-.46, .56, .05), (.46, .56, .05), (.50, .85, .05), (-.50, .85, .05)], [(-.62, .33, .03), (.62, .33, .03), (.54, .46, .04), (-.54, .46, .04)]], fog=(.76, .50, .05),
    window=(1.12, 1.52), plate=(.56, .74), lid=.66, rim='double')
CARS['van'] = dict(
    low=[(-2.68, .50, .04), (-2.60, .36, .05), (2.18, .30, .08), (2.48, .37, .06), (2.56, .66, .14), (2.50, .96, .16), (2.16, 1.14, .25), (1.80, 1.22, .2), (-2.0, 1.25, .2), (-2.68, 1.25, .04), (-2.70, .80, .10)],
    plan=[(2.57, 0, 0), (2.53, .50, .25), (2.32, .86, .28), (1.75, .985, .5), (-1.80, .985, .5), (-2.60, .955, .10), (-2.70, .85, .06), (-2.71, 0, 0)],
    cabin=[(2.02, 1.10, 0), (1.02, 1.90, .35), (.30, 1.985, .5), (-2.40, 1.985, .2), (-2.68, 1.90, .10), (-2.69, 1.05, 0), (1.98, 1.05, 0)],
    cabinHalf=.955, belt=1.18, axles=(1.62, -1.55), wheel=(.34, .215), arch=.385, crease=((-2.6, .92), (1.9, .90), .012), lean=7.5, taper=.01, middle=.6, bow=.16, roofCrown=.07, roofEdge=.10,
    doors=(1.42, .36, -.80), pillarC=((.40, 1.1), (.40, 1.95)), rearDoor=False, slide=True, hood=1.86,
    lamp=[(.52, .72, .04), (.74, .70, .05), (1.1, .80, .04), (1.1, 1.0, .05), (.80, .96, .08), (.54, .84, .04)], lampBack=1.96,
    tail=rect(.84, 1.1, .82, 1.28, .03), tailBack=-2.60,
    grille=[[(-.46, .74, .04), (.46, .74, .04), (.50, .88, .04), (-.50, .88, .04)], [(-.64, .36, .04), (.64, .36, .04), (.56, .56, .05), (-.56, .56, .05)]], fog=(.78, .46, .045), darkBumper=.62,
    window=(1.30, 1.80), split=True, plate=(.50, .70), lid=.90, rim='steel')

CARS['lorry'] = dict(       # the cab; the box behind it is a thing of its own
    low=[(1.10, .62, .04), (1.16, .48, .05), (3.34, .42, .06), (3.52, .48, .05), (3.57, .80, .12), (3.53, 1.20, .16), (3.44, 1.42, .16), (1.12, 1.42, .04), (1.08, 1.0, .1)],
    plan=[(3.58, 0, 0), (3.55, .60, .3), (3.40, .98, .24), (2.90, 1.07, .4), (1.40, 1.07, .2), (1.10, 1.03, .06), (1.08, .6, .1), (1.07, 0, 0)],
    cabin=[(3.46, 1.30, 0), (3.02, 2.16, .22), (2.60, 2.27, .3), (1.24, 2.25, .16), (1.09, 2.10, .08), (1.09, 1.20, 0), (3.44, 1.20, 0)],
    cabinHalf=1.045, belt=1.38, axles=(2.62, -2.05), wheel=(.40, .25), arch=.46, crease=None, lean=6, taper=.0, middle=2.2, bow=.14, roofCrown=.05, roofEdge=.10, tumble=[.05, .03, .02, .01, 0, 0, 0, .01, .02, .05],
    doors=(2.92, 1.58, 9.), pillarC=((1.68, 1.1), (1.68, 2.25)), rearDoor=False, hood=9., darkBumper=.74,
    lamp=[(.66, .60, .05), (.98, .60, .05), (1.2, .64, .04), (1.2, .84, .05), (.98, .82, .06), (.68, .80, .04)], lampBack=3.20, tail=rect(8, 9, .8, .9), tailBack=-9.,
    grille=[[(-.62, .92, .05), (.62, .92, .05), (.56, 1.22, .06), (-.56, 1.22, .06)], rect(-.52, .52, .50, .66, .03)], fog=(.82, .52, .04),
    window=(9., 9.5), plate=(.70, .78), lid=.9, rim='steel', box=True)
CARS['bus'] = dict(
    low=[(-5.95, .50, .06), (-5.85, .34, .08), (5.80, .30, .08), (5.96, .40, .06), (6.0, 1.0, .3), (5.94, 1.5, .1), (-5.98, 1.5, .1), (-6.0, 1.0, .2)],
    plan=[(6.02, 0, 0), (5.99, .80, .4), (5.80, 1.20, .28), (5.2, 1.275, .3), (-5.6, 1.275, .3), (-5.93, 1.18, .16), (-6.0, .85, .15), (-6.02, 0, 0)],
    cabin=[(5.98, 1.35, 0), (5.80, 2.72, .22), (5.50, 2.98, .3), (-5.70, 2.98, .25), (-5.96, 2.70, .16), (-5.99, 1.35, 0)],
    cabinHalf=1.27, belt=1.15, axles=(3.25, -2.75), wheel=(.48, .29), arch=.56, crease=None, lean=1.2, taper=0., middle=0., bow=.04, roofCrown=.03, roofEdge=.16, join=.05, flare=0., tumble=[.03, .02, .01, 0, 0, 0, 0, 0, 0, .02],
    doors=(5.4, 4.2, -1.), pillarC=((-5.4, 1.), (-5.4, 2.6)), rearDoor=False, hood=9.,
    lamp=[(.72, .62, .06), (1.0, .60, .06), (1.4, .66, .05), (1.4, .86, .06), (1.0, .82, .08), (.76, .80, .06)], lampBack=5.70, tail=rect(1.0, 1.4, .80, 1.35, .04), tailBack=-5.86,
    grille=[], fog=None, window=(1.55, 2.45), plate=(.48, .62), lid=.9, rim='steel', bus=True)


class Paint:
    """What lies at points of a shell: arrays a share of a texel sharp."""
    def __init__(self, shell, p, n, px):
        s = self.s = shell.s
        self.shell, self.p, self.n, self.px = shell, p, n, px
        m = len(p)
        self.color, self.paint = np.full((m, 3), .03), np.ones(m)
        self.rough, self.solid, self.lamp, self.high = np.full(m, .25), np.ones(m), np.zeros(m), np.zeros(m)

    def cover(self, inside, color=None, paint=0., rough=.5, solid=1., lamp=0., high=None):
        """inside: metres to the edge, positive within."""
        k = np.clip(inside / self.px + .5, 0, 1)
        if color is not None:
            self.color += (np.broadcast_to(color, self.color.shape) - self.color) * k[:, None]
        for name, v in (('paint', paint), ('rough', rough), ('solid', solid), ('lamp', lamp)):
            a = getattr(self, name)
            a += (np.broadcast_to(v, a.shape) - a) * k
        if high is not None:
            self.high += k * high

    def gap(self, d, where, wide=.0045):
        """A joint between panels, d metres away from its middle."""
        d = np.where(where, d, 1.)
        k = np.clip((max(wide, self.px * .8) * .5 - d) / self.px + .5, 0, 1) * min(1, wide / self.px + .35)
        self.color += (.004 - self.color) * k[:, None]
        self.paint *= 1 - k
        self.rough += (.8 - self.rough) * k
        self.high -= .004 * np.exp(-(d / max(.006, self.px * .9)) ** 2)


def dress_bus(q):
    """A city bus: one band of dark glass around, doors on the right, a board with the number over the windscreen."""
    S, s, p, n = q.shell, q.s, q.p, q.n
    x, y, z = p[:, 0], np.abs(p[:, 1]), p[:, 2]
    poly = lambda pts, u, v: -outline(rounded(pts), u, v)  # noqa: E731
    front, rear, flank = n[:, 0] > .45, n[:, 0] < -.45, np.abs(n[:, 1]) > .6
    dark = np.array([.010, .010, .011])
    q.cover(np.where(np.abs(n[:, 2]) < .8, .46 - z, -1), dark * 2, rough=.6)
    band = np.where(flank, np.minimum(z - 1.10, 2.62 - z), -1.)
    q.cover(np.minimum(band, x + 5.55), dark, rough=.12)
    part = np.abs(((x - .1) / 1.42 + .5) % 1 - .5) * 1.42 - .045
    pane = np.minimum(np.minimum(np.minimum(z - 1.18, 2.52 - z), part), np.minimum(x + 5.45, 5.30 - x))
    q.cover(np.where(flank, pane, -1.), dark, rough=.04, solid=0.)
    q.gap(np.abs(z - 2.18), flank & (pane > 0) & (np.abs(x) < 5.) & (np.floor((x - .1) / 1.42 + .5) % 2 == 0), .012)
    for k in np.arange(-5.2, 5.4, 1.42):
        q.gap(np.abs(x - k), flank & (z < 1.10) & (z > .46), .005)
    q.gap(np.abs(z - .74), flank, .004)
    for a, b in ((4.05, 5.25), (-.55, .75), (-4.75, -3.6)):      # doors: glass almost to the ground
        door = np.where(flank, np.minimum(np.minimum(x - a, b - x), np.minimum(z - .40, 2.50 - z)), -1.)
        q.cover(door + .03, dark * 1.6, rough=.4)
        leaf = np.minimum(door - .05, np.abs(x - (a + b) / 2) - .05)
        q.cover(leaf, dark, rough=.04, solid=0.)
    screen = np.where(front, np.minimum(1.12 - y, np.minimum(z - 1.05, 2.86 - z)), -1.)
    q.cover(screen + .05, dark, rough=.10)
    q.cover(np.minimum(screen, 2.42 - z), dark, rough=.04, solid=0.)
    board = np.where(front, np.minimum(.80 - y, np.minimum(z - 2.55, 2.76 - z)), -1.)
    cell = np.floor(p[:, 1] / .10).astype(int) * 7 + np.floor(z / .035).astype(int) * 13
    dots = (np.sin(cell * 12.9898) * 43758.5453) % 1 > .52
    q.cover(np.where(dots & (np.abs(((p[:, 1] / .10) % 1) - .5) < .4) & (np.abs(p[:, 1] + .55) > .08), np.minimum(board - .02, 1), -1.), (.75, .30, .03), rough=.3, lamp=.9)
    q.gap(np.abs(z - .98), np.abs(n[:, 0]) > .3)
    pane = np.where(rear, np.minimum(np.minimum(.98 - y, z - 1.62), 2.45 - z), -1.)
    q.cover(pane + .04, dark, rough=.12)
    q.cover(pane, dark, rough=.04, solid=0.)
    vent = np.where(rear, np.minimum(np.minimum(.80 - y, z - .85), 1.30 - z), -1.)
    q.cover(np.minimum(vent, .010 - np.abs((z / .05) % 1 - .5) * .05), dark, rough=.6, high=-.008)
    q.gap(np.abs(vent), rear)
    lampz = np.where(x > s['lampBack'], poly(s['lamp'], y, z), -1.)
    q.cover(lampz, (.03, .03, .032), rough=.07)
    for c in (.86, 1.03):
        q.cover(np.minimum(lampz - .004, .062 - np.hypot(y - c, z - .71)), (.40, .41, .43), rough=.06, lamp=.8)
    t = np.where(x < s['tailBack'], poly(s['tail'], y, z), -1.)
    q.cover(t + .01, dark, rough=.3)
    for c, col in ((.92, (.26, .010, .008)), (1.08, (.30, .10, .012)), (1.24, (.26, .010, .008))):
        q.cover(np.where(t > -.02, .070 - np.hypot((y - 1.13), z - c), -1.), col, rough=.07, lamp=.6 if col[1] < .05 else 0.)


def dress(q):
    """The whole look of a shell; q: Paint."""
    if q.s.get('bus'):
        return dress_bus(q)
    S, s, p, n = q.shell, q.s, q.p, q.n
    x, y, z = p[:, 0], np.abs(p[:, 1]), p[:, 2]
    poly = lambda pts, u, v: -outline(rounded(pts), u, v)  # noqa: E731
    front, rear, flank = n[:, 0] > .30, n[:, 0] < -.30, np.abs(n[:, 1]) > .55
    nose, stern = max(a[0] for a in s['low']), min(a[0] for a in s['low'])
    a, c = S.parts(p)
    cabin = c < a + .004
    belt, frame = s['belt'], .05
    roof = -S.cab(S.cabin_x(x, y), z + s.get('roofCrown', .10) * y * y)
    line = lambda k, t: np.interp(t, [k[0][1], k[1][1]], [k[0][0], k[1][0]])  # noqa: E731
    dark = np.array([.012, .012, .013])
    # panels
    dA, dB, dC = s['doors']
    sill = s['axles'][0] * 0 + min(a[1] for a in s['low']) + .10
    top = S.cab.lo[1] + .35 + 9
    arch = np.hypot(x - s['axles'][1], z - s['wheel'][0]) - s['arch'] - .055
    doorTop = roof - .022
    edge = lambda at: np.abs(x - at - .035 * np.sin((z - .3) * 2.6))  # noqa: E731
    in_door = (z > sill) & (doorTop > -.004)
    q.gap(edge(dA), flank & in_door & (z < belt + .03))
    q.gap(edge(dB), flank & in_door)
    if s['rearDoor'] or s.get('slide'):
        back = np.where(arch > 0, edge(dC), 1.)
        back = np.minimum(back, np.where((x < dC + .30) & (x > dC - .06) & (z < belt - .15), np.abs(arch), 1.)) if s['rearDoor'] else edge(dC - .35)
        q.gap(back, flank & in_door & ((arch > -.004) | (not s['rearDoor'])))
    first = dC if s['rearDoor'] else dB
    q.gap(np.abs(z - sill), flank & (x < dA) & (x > first + (.25 if s['rearDoor'] else 0)))
    q.gap(np.abs(doorTop), flank & cabin & (x < dA) & (x > first - .1) & (z > belt + .05))
    if s.get('slide'):
        q.gap(np.abs(z - 1.10), flank & (x < dC - .3) & (x > -2.45), .012)
    hoodY = s['plan'][2][1] - .10
    q.gap(np.abs(y - hoodY - .05 * np.clip((s['hood'] + .5 - x), 0, 1)), (n[:, 2] > .3) & (x > s['hood'] - .12) & (x < nose - .16) & ~cabin)
    q.gap(np.abs(x - (nose - .14 - .25 * y * y)), (n[:, 2] > .2) & (y < hoodY) & (z > .5) & (x > s['hood']))
    # tail gate or boot
    lid = s['lid']
    q.gap(np.abs(z - s['window'][0] + .0 + (s['window'][0] - (s['plate'][1] - .115))), rear & (y < lid + .1) & ~cabin)
    q.gap(np.abs(y - lid - .1), rear & (z > s['plate'][1] - .115) & (z < s['window'][0] + (.0 if s.get('boot') else 9)))
    if s.get('split'):
        q.gap(y, rear & (z > .5), .01)
    if s.get('boot'):
        q.gap(np.abs(y - lid - .06), (n[:, 2] > .6) & (x < s['boot'] + .02) & ~cabin)
    # fuel door
    fx, fz = s['axles'][1] + .02, belt - .12
    q.gap(np.abs(-outline(rounded(rect(fx - .085, fx + .085, fz - .085, fz + .06, .03)), x, z)), flank & (p[:, 1] < 9), .003)
    # lower plastic
    if s.get('cladding'):
        clad = np.maximum(sill + .035 - z, s['arch'] + .055 - np.minimum(*[np.hypot(x - k, z - s['wheel'][0]) for k in s['axles']]))
        q.cover(np.where(z < .95, clad, -1.), dark * 1.6, rough=.62)
        q.cover(np.where(np.abs(n[:, 0]) > .2, .50 - z, -1), dark * 1.6, rough=.62)
    else:
        q.cover(np.where(flank, sill - .055 - z, .245 + (rear * .07) - z), dark * 1.5, rough=.6)
    if s.get('darkBumper'):
        q.cover(np.where(np.abs(n[:, 0]) > .15, s['darkBumper'] - z, np.where((x > nose - .55) | (x < stern + .2), s['darkBumper'] - z, -1)), dark * 2, rough=.55)
        q.cover(np.where(flank, .07 - np.abs(z - .60), -1.) * 1., dark * 2, rough=.55)
    if s.get('bumpers'):
        band = .055 - np.abs(z - .49)
        q.cover(np.where((x > nose - .40) | (x < stern + .40), band, -1.), dark * 2.2, rough=.5, high=.012)
        q.cover(np.where((x > nose - .38) | (x < stern + .38), .008 - np.abs(z - .55), -1.), (.55, .56, .58), rough=.12)
        q.cover(np.where(flank, .016 - np.abs(z - .60), -1.), dark * 2, rough=.5)
    # windows of the flank
    A = line(((s['doors'][0] + .10, belt), (s['cabin'][1][0] + .12, s['cabin'][1][1])), z)
    glass = np.minimum(np.minimum(roof - frame, z - belt - .025), x - line(s['pillarC'], z) - 0)
    glass = np.minimum(glass, A - x + .10)
    if s.get('slide'):
        glass = np.minimum(glass, x - line(s['pillarC'], z))
    side = flank & (z > belt - .03) & (roof > .01)
    glass = np.where(side, glass, -1.)
    q.cover(glass + .020, dark, rough=.30, high=-.004)
    if s.get('chrome'):
        q.cover(np.where(side, .006 - np.abs(z - belt - .008), -1.) * (glass > -.03) - (glass <= -.03), (.62, .63, .65), rough=.10)
    bars = np.abs(x - dB - .035 * np.sin((z - .3) * 2.6)) - .040
    if s['rearDoor']:
        bars = np.minimum(bars, np.abs(x - dC - .10 - (z - belt) * .1) - .018)
    q.cover(np.minimum(glass, bars), dark, rough=.05, solid=0.)
    # windscreen and rear window
    wide = S.cabin_half(x, z) - y
    header = s['cabin'][1][1] - .035 - s.get('roofCrown', .1) * y * y
    screen = np.where(cabin & (n[:, 0] > .16) & (x > S.mid), np.minimum(np.minimum(wide - .055, header - z), z - s['cabin'][0][1] - .055), -1.)
    q.cover(screen + .018, dark, rough=.25, high=-.002)
    q.cover(np.minimum(screen - .012 - .02 * (z < belt + .03), 1), dark, rough=.05, solid=0.)
    # wipers' trough
    q.cover(np.where(cabin | (x < s['cabin'][0][0] + .05), np.where((n[:, 2] > .2) & (x > s['doors'][0]), .035 - np.abs(z - s['cabin'][0][1] - .055 + .07 * y * y), -1.), -1.), dark, rough=.7)
    z0, z1 = s['window']
    pane = np.where(cabin & (n[:, 0] < -.10) & (x < S.mid), np.minimum(np.minimum(wide - .085, z1 - z), z - z0), -1.)
    if s.get('split'):
        pane = np.minimum(pane, y - .06)
    q.cover(pane + .02, dark, rough=.25, high=-.002)
    q.cover(pane - .008, dark, rough=.05, solid=0.)
    heat = np.abs((z - z0) / .032 - np.round((z - z0) / .032)) * .032
    q.cover(np.where(pane > .03, .0012 - heat, -1.) - q.px * .35, (.05, .03, .02), rough=.3, solid=1.)
    # air
    for k, g in enumerate(s['grille']):
        d = np.where(front, poly(g, p[:, 1], z), -1.)
        if s.get('chrome') and not k:
            q.cover(d + .014, (.60, .61, .63), rough=.10, high=.006)
        q.cover(d, (.005, .005, .005), rough=.6, high=-.02)
        slat = .0075 - np.abs((z / .034) % 1 - .5) * .034
        post = .004 - np.abs((p[:, 1] / .07 + .5) % 1 - .5) * .07
        q.cover(np.minimum(d - .004, np.maximum(slat, post if k else -1)), dark * 3 if k else (.05, .05, .055), rough=.35, high=.012)
    if s.get('fog'):
        fy, fz2, fr = s['fog']
        d = np.where(front, fr + .035 - np.maximum(np.abs(y - fy) * .8, np.abs(z - fz2)), -1.)
        q.cover(d, dark, rough=.5, high=-.015)
        d = np.where(front, fr - np.hypot(y - fy, z - fz2), -1.)
        q.cover(d, (.40, .41, .42), rough=.08)
        q.cover(d - .012, (.13, .135, .14), rough=.05)
    # head lamps: a dark bowl under clear plastic, lenses, a line of light along the lower edge
    lampz = np.where((x > s['lampBack']) & (n[:, 0] > -.2), np.minimum(poly(s['lamp'], y, z), x - s['lampBack']), -1.)
    if s.get('bumpers'):
        lampz = np.where(front, lampz, -1.)
    q.gap(np.abs(lampz + .003), lampz > -.05, .004)
    flute = .5 + .5 * np.cos(y / .012 * 2 * np.pi)
    bright = s.get('round')
    q.cover(lampz, np.stack([(.22 + .30 * flute if bright else .020 + .03 * flute)] * 3, 1), rough=.07)
    if not bright:
        cy = np.mean([a[0] for a in s['lamp'][:3]]) - .03
        cz = np.mean([a[1] for a in s['lamp']])
        q.cover(np.where(z < cz - .012 + (y - cy) * .16, np.minimum(lampz - .006, .006 - np.abs(lampz - .013)), -1.), (.66, .68, .71), rough=.07, lamp=.55)
        r = .036 if s is not CARS['mini'] else .055
        for k in (0, 1) if r < .05 else (0,):
            d = np.minimum(lampz - .004, r - np.hypot(y - cy - .06 + k * .105 - .02, z - cz - (y - cy) * .16))
            rr = np.hypot(y - cy - .06 + k * .105 - .02, z - cz - (y - cy) * .16) / r
            q.cover(d, (.42, .43, .45), rough=.06)
            q.cover(d - .006, np.stack([.035 + .30 * np.exp(-((rr - .45) / .18) ** 2)] * 3, 1) * (.8, .9, 1.1), rough=.03, lamp=.9)
    else:
        q.cover(np.minimum(lampz - .012, .20), None, paint=0, rough=.07, lamp=.6)
        q.color[:] = np.where((lampz > .012)[:, None], (.30 + .28 * flute)[:, None], q.color)
    amber = np.where(lampz > 0, .045 - np.abs(x - s['lampBack'] - .05), -1.) if not bright else np.where(front, poly(rect(.70, .78, .60, .745, .01), y, z), -1.)
    q.cover(np.minimum(amber, lampz if not bright else amber) - .004, (.45, .16, .015), rough=.08)
    # tail lamps
    t = np.where((x < s['tailBack']) & (n[:, 0] < .2), np.minimum(poly(s['tail'], y, z), s['tailBack'] - x), -1.)
    q.gap(np.abs(t + .003), t > -.05, .004)
    grain = .5 + .5 * np.cos(y / .010 * 2 * np.pi) * np.cos(z / .010 * 2 * np.pi)
    q.cover(t, np.stack([.10 + .07 * grain, .0025 + .002 * grain, .003 + .002 * grain], 1), rough=.07)
    mid = np.mean([a[1] for a in s['tail']])
    inner = min(a[0] for a in s['tail'])
    q.cover(np.minimum(t - .010, .012 - np.abs(t - .022)), (.34, .012, .010), rough=.07, lamp=.75)
    q.cover(np.minimum(t - .030, np.minimum(.022 - np.abs(z - mid - .012), y - inner - .02)), (.26, .25, .24) if not s.get('split') else (.3, .11, .02), rough=.07)
    q.cover(np.minimum(t - .030, np.minimum(.014 - np.abs(z - mid + .035), y - inner - .10)), (.24, .075, .012), rough=.07)
    q.cover(np.where(rear, np.minimum(.018 - np.abs(z - .36), .07 - np.abs(y - .62)), -1.), (.30, .01, .008), rough=.12)
    # where the plate goes
    d = np.where(rear, poly(rect(-.30, .30, s['plate'][1] - .085, s['plate'][1] + .085, .03), p[:, 1], z), -1.)
    q.cover(d, None, paint=1., rough=.3, high=-.014)
    q.cover(np.where(rear, np.minimum(d + .02, .012 - np.abs(z - s['plate'][1] - .095)), -1.), (.5, .5, .52) if s.get('chrome') else dark, rough=.15)


def charts(shell, size=SIDE_PX):
    """The two pictures and how a point finds its place on them."""
    s = shell.s
    x0, x1 = min(a[0] for a in s['low']) - .03, max(a[0] for a in s['low']) + .03
    tall, half = max(a[1] for a in s['cabin']) + .03 - LOW, max(a[1] for a in s['plan']) + .06
    k = min((size - 8) / (x1 - x0), (size * .36) / tall)
    e = min((size - 12) / 2 / half, (size - 16 - (tall + half) * k) / tall)
    r0, r1, r2 = 4, 4 + int(tall * k) + 3, 4 + int(tall * k) + 3 + int(half * k) + 3
    place = {SIDE: (k, 4, r0, 0, 2), TOP: (k, 4, r1, 0, 1), 3: (e, 4, r2, 1, 2), 4: (e, size // 2 + 4, r2, 1, 2)}
    look, form = np.zeros((size, size, 4)), np.zeros((size, size, 4))
    form[..., :2], form[..., 2], form[..., 3], look[..., :3] = .5, .5, 1, .02
    areas = {SIDE: (x1 - x0, tall), TOP: (x1 - x0, half), 3: (half, tall), 4: (half, tall)}
    for c, (g, u0, v0, _, _) in place.items():
        w, h = int(areas[c][0] * g) + 1, int(areas[c][1] * g) + 1
        w, h = min(w, size - u0), min(h, size - v0)
        over = 2                    # texels are drawn finer and averaged
        u, v = np.meshgrid((np.arange(w * over) + .5) / over / g, (np.arange(h * over) + .5) / over / g)
        u, v = u.ravel(), v.ravel()
        o = np.zeros((len(u), 3))
        if c == SIDE:
            o[:, 0], o[:, 2], o[:, 1], way = u + x0, v + LOW, half + .1, np.array([0, -1., 0])
        elif c == TOP:
            o[:, 0], o[:, 1], o[:, 2], way = u + x0, v, tall + LOW + .1, np.array([0, 0, -1.])
        else:
            o[:, 1], o[:, 2], o[:, 0], way = u, v + LOW, (x1 + .1 if c == 3 else x0 - .1), np.array([-1. if c == 3 else 1., 0, 0])
        # the shell is even: a ray for every other texel is enough, what lies on it is drawn finer
        grid_ = o.reshape(h * over, w * over, 3)[1::4, 1::4]
        p, ok = shell.hit(grid_.reshape(-1, 3), way)
        n = shell.slope(p)
        fine = lambda a, order: np.stack([map_coordinates(a[..., i], np.meshgrid((np.arange(h * over) - 1) / 4, (np.arange(w * over) - 1) / 4, indexing='ij'), order=order, mode='nearest') for i in range(a.shape[-1])], -1)  # noqa: E731
        many = grid_.shape[:2]
        ok = fine(ok.reshape(*many, 1).astype(float), 1).ravel() > .99
        p, n = fine(p.reshape(*many, 3), 1).reshape(-1, 3), fine(n.reshape(*many, 3), 1).reshape(-1, 3)
        n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
        q = Paint(shell, p[ok], n[ok], 1 / g / over * 1.2)
        dress(q)
        full = np.zeros((len(u), 8))
        full[:, :3], full[:, 4:6], full[:, 6], full[:, 7] = .02, .5, .5, 1
        high = np.zeros(len(u))
        high[ok] = q.high
        high = high.reshape(h * over, w * over)
        dv, du = np.gradient(high, 1 / g / over)
        lamp = q.lamp > .05
        rough = np.where(lamp, .72 + .28 * np.clip(q.lamp, 0, 1), np.clip(q.rough, .02, 1) * .68)
        full[ok] = np.column_stack([np.sqrt(np.clip(q.color, 0, 1)), q.paint, np.clip(.5 + du.ravel()[ok] / 1.4, 0, 1), np.clip(.5 + dv.ravel()[ok] / 1.4, 0, 1), rough, q.solid])
        # the shell's own colour runs on past its edge, so that no texel at a seam is empty
        near = distance_transform_edt(~ok.reshape(h * over, w * over), return_distances=False, return_indices=True)
        full = full.reshape(h * over, w * over, 8)[near[0], near[1]].reshape(h, over, w, over, 8).mean((1, 3))
        look[v0:v0 + h, u0:u0 + w], form[v0:v0 + h, u0:u0 + w] = full[..., :4], full[..., 4:]

    def uv(p, chart):
        g, u0, v0, a, b = np.array([place[c] for c in chart]).T
        q = np.stack([p[..., 0] - x0, np.abs(p[..., 1]), p[..., 2] - LOW], -1)
        i = np.arange(len(p))[:, None]
        t = np.arange(3)[None]
        u = q[i, t, a.astype(int)[:, None]]
        v = q[i, t, b.astype(int)[:, None]]
        return np.stack([(u * g[:, None] + u0[:, None]) / size, (v * g[:, None] + v0[:, None]) / size], -1)
    return look, form, uv


def wheel(s, detail):
    """A wheel at the origin, its outside towards +y."""
    r, w = s['wheel'][0], s['wheel'][1]
    rim = r * (.66 if s['rim'] != 'steel' else .60)
    m = Mesh()
    n = (32, 16, 8, 6)[detail]
    if detail >= 2:
        v, f = lathe([(.01, w / 2 - .02), (rim, w / 2 - .02), (r, w / 2 - .03), (r, -w / 2)], n, 1)
        p, q = smooth(v, f, 50)
        inside = np.hypot(p[..., 0], p[..., 2]).max(1) < rim * 1.02
        return m.add(p[~inside], q[~inside], WHEEL, (.018, .018, .019), .85).add(p[inside], q[inside], WHEEL, (.16, .165, .17), .35)
    h = w / 2
    v, f = lathe([(rim - .012, h - .018), (rim + .004, h - .004), (rim + .03, h + .002), (r - .035, h), (r - .012, h - .012), (r, h - .035), (r, -h + .035), (r - .02, -h), (rim, -h)], n, 1)
    p, q = smooth(v, f, 45)
    m.add(p, q, WHEEL, (.020, .020, .021), .88)
    if not detail:         # grooves of the tread
        for y in (-.045, 0, .045):
            v, f = lathe([(r + .0006, y + .005), (r + .0006, y - .005)], n, 1)
            m.add(*smooth(v, f), WHEEL, (.004, .004, .004), .95)
    metal = (.42, .43, .45)
    if s['rim'] == 'steel':          # a cover of plastic
        v, f = lathe([(.001, h - .012), (.05, h - .012), (.07, h - .022), (rim * .62, h - .020), (rim * .9, h - .008), (rim, h - .016)], n, 1)
        m.add(*smooth(v, f), WHEEL, (.36, .37, .385), .38)
        if not detail:
            for k in range(9):
                a = k * 2 * math.pi / 9
                v, f = lathe([(.001, 0), (rim * .10, 0)], 8, 1)
                v = v * (1, 1, 1.) + (math.cos(a) * rim * .74, h - .0085, math.sin(a) * rim * .74)
                m.add(*smooth(v, f), WHEEL, (.006, .006, .006), .8)
        return m
    v, f = lathe([(rim, h - .016), (rim - .012, h - .020), (rim - .020, h - .05), (rim - .03, -h + .02)], n, 1)       # the barrel
    m.add(*smooth(v, f), WHEEL, (.20, .205, .21), .4)
    v, f = lathe([(.02, -h + .07), (rim * .66, -h + .07), (rim * .66, -h + .05)], n // 2, 1)                            # the brake
    m.add(*smooth(v, f), WHEEL, (.16, .15, .145), .35)
    v, f = lathe([(rim * .66, -h + .045), (rim - .03, -h + .045)], n // 2, 1)
    m.add(*smooth(v, f), WHEEL, (.008, .008, .008), .9)
    count, pair, thick = {'five': (5, .15, .15), 'ten': (10, 0, .085), 'double': (5, .22, .11)}[s['rim']]
    for k in range(count):
        for o in ((-pair, pair) if pair else (0,)):
            a = k * 2 * math.pi / count
            t = np.linspace(0, 1, 5 if not detail else 2)
            radius = .035 + (rim - .035 - .008) * t
            turn = a + o * (.35 + .65 * t)
            y = h - .030 + .014 * t - .016 * np.sin(t * np.pi)
            half = rim * thick * (.62 + .30 * np.abs(t - .45) * 2)
            c = np.stack([np.cos(turn) * radius, y, np.sin(turn) * radius], 1)
            across = np.stack([-np.sin(turn), 0 * t, np.cos(turn)], 1)
            out = np.array([0, 1., 0])
            rows = np.stack([c - across * half[:, None] - out * .035, c - across * half[:, None] * .86, c + across * half[:, None] * .86, c + across * half[:, None] - out * .035], 1)
            v, f = grid(rows)
            v2, q = smooth(v, f, 35)
            if np.einsum('ijk,k->ij', q, out).mean() < 0:
                v2, q = v2[:, ::-1], -q[:, ::-1]
            m.add(v2, q, WHEEL, metal, .28)
    v, f = lathe([(.001, h - .014), (.026, h - .014), (.034, h - .022), (.062, h - .030), (.066, h - .055)], n // 2, 1)
    m.add(*smooth(v, f, 30), WHEEL, metal, .3)
    if not detail:
        for k in range(5):
            a = (k + .5) * 2 * math.pi / 5
            v, f = lathe([(.001, 0), (.008, 0), (.008, -.01)], 6, 1)
            m.add(*smooth(v + (math.cos(a) * .048, h - .022, math.sin(a) * .048), f), WHEEL, (.10, .10, .11), .4)
    return m


def cabin(shell):
    """What is seen through the windows."""
    s, m = shell.s, Mesh()
    if s.get('bus'):
        for x in np.arange(-5.0, 3.6, .82):
            for y in (-.82, .82):
                if y < 0 and any(a < x < b for a, b in ((-1.0, 1.1), (-5.2, -3.2))):
                    continue
                for b in (box(x - .22, x + .22, y - .40, y + .40, .80, .88, .02), box(x - .28, x - .20, y - .40, y + .40, .85, 1.50, .03)):
                    m.add(*facets(*b), INSIDE, (.03, .05, .11), .85)
        for x in np.arange(-4.6, 4.2, 1.64):
            for y in (-.45, .45):
                m.add(*smooth(*tube([(x, y, .42), (x, y, 2.75)], .018, 6, False), 80), INSIDE, (.55, .38, .04), .35)
        m.add(*facets(*box(-5.7, 5.7, -1.2, 1.2, .40, .42)), INSIDE, (.05, .05, .052), .8)
        m.add(*facets(*box(-5.7, 5.7, -1.15, 1.15, 2.74, 2.76)), INSIDE, (.45, .45, .44), .7)
        m.add(*facets(*box(5.30, 5.75, -1.1, 1.1, .42, 1.12, .05)), INSIDE, (.02, .02, .021), .7)
        m.add(*facets(*box(4.55, 5.0, .35, .90, .85, 1.65, .06)), INSIDE, (.03, .03, .033), .85)
        return m
    floor, cloth, hard = .32, (.035, .036, .040), (.018, .018, .019)
    seat = s['belt'] - .47
    half = s['cabinHalf'] - .10
    front = s['cabin'][1][0] - .38
    rows = [front] if s.get('slide') or s.get('box') else [front, front - .80]

    def add(b, color, rough=.85, turn=0.):
        v, f = b
        m.add(*facets(v, f), INSIDE, color, rough)
    for k, x in enumerate(rows):
        for y in (-half * .52, half * .52):
            add(box(x - .26, x + .26, y - .24, y + .24, seat - .14, seat, .05), cloth)
            v, f = box(-.07, .07, y - .23, y + .23, 0, .50 if k and s.get('boot') else .62, .05)
            v[:, 0] += x - .28 - v[:, 2] * .32
            v[:, 2] += seat - .04
            add((v, f), cloth)
            if k and s.get('boot'):
                continue
            v, f = box(-.05, .05, y - .13, y + .13, 0, .17, .04)
            v[:, 0] += x - .50
            v[:, 2] += seat + .62
            add((v, f), cloth)
    nose = s['cabin'][0][0] - .10
    dash = np.array([[nose, s['belt'] - .02], [nose - .30, s['belt'] - .01], [nose - .48, s['belt'] - .07], [nose - .50, s['belt'] - .30], [nose - .30, floor]])
    rowsD = np.stack([np.column_stack([dash[:, 0], np.full(5, y), dash[:, 1]]) for y in (-half - .08, half + .08)])
    v, f = grid(rowsD, closed=False)
    m.add(*smooth(v, f, 50), INSIDE, hard, .7)
    add(box(min(a[0] for a in s['low']) + .3, nose, -half - .05, half + .05, floor - .02, floor), (.02, .02, .021))
    t = np.linspace(0, 2 * np.pi, 17)
    c = np.stack([.0 * t, np.cos(t) * .185, np.sin(t) * .185], 1)
    tilt = np.radians(24)
    c = np.stack([-c[:, 2] * -math.sin(tilt), c[:, 1], c[:, 2] * math.cos(tilt)], 1) + (nose - .60, half * .52, s['belt'] - .10)
    v, f = tube(c, .015, 6, False)
    m.add(*smooth(v, f, 80), INSIDE, (.012, .012, .012), .5)
    add(box(nose - .60, nose - .57, half * .52 - .06, half * .52 + .06, s['belt'] - .15, s['belt'] - .05, .01), hard, .5)
    add(box(s['cabin'][1][0] - .02, s['cabin'][1][0], -.11, .11, s['cabin'][1][1] - .16, s['cabin'][1][1] - .10), hard, .3)
    return m


def fittings(shell, detail):
    s, m = shell.s, Mesh()
    side = lambda x, z: shell.hit(np.array([[x, 1.6, z]]), np.array([0, -1., 0]))[0][0]  # noqa: E731
    dA, dB, dC = s['doors']
    dark = (.012, .012, .013)
    sides = 10 if not detail else 6
    if detail < 3 and not s.get('bus'):              # mirrors
        z = s['belt'] + .055
        at = side(dA - .22, z - .06)
        big = 1.25 if s.get('slide') else 1.
        t = np.linspace(0, np.pi, 6 if not detail else 4)
        for e in (-1, 1):
            rows = [np.stack([np.full(sides, 0.), np.cos(u) * .105 * max(k, .02) ** .5, np.sin(u) * .068 * big * max(k, .02) ** .5], 1) + (.07 - .13 * j, 0, 0) for u in [np.linspace(0, 2 * np.pi, sides, endpoint=False)] for j, k in enumerate((.05, .7, 1.)) ] if detail else \
                   [np.stack([np.full(sides, 0.), np.sign(np.cos(u)) * np.abs(np.cos(u)) ** .7 * .098 * k, np.sign(np.sin(u)) * np.abs(np.sin(u)) ** .7 * .062 * big * k], 1) + (x, 0, 0) for u in [np.linspace(0, 2 * np.pi, sides, endpoint=False)] for x, k in ((.085, .10), (.075, .50), (.045, .82), (0., .98), (-.05, 1.), (-.055, .95))]
            v, f = grid(rows)
            c = np.array([at[0], at[1] + .115, z + .02])
            v = (v + c) * (1, e, 1)
            f = f if e < 0 else f[:, ::-1]
            p, q = smooth(v, f, 60)
            if ((q * (p - c * (1, e, 1))).sum(-1)).mean() < 0:
                p, q = p[:, ::-1], -q[:, ::-1]
            m.add(p, q, METAL, (.5, .5, .5) if not s.get('darkBumper') and not s.get('bumpers') else dark, 1. if not s.get('darkBumper') and not s.get('bumpers') else .5)
            if detail < 2:
                v, f = lathe([(.001, 0), (.95, 0)], 14 if not detail else 6, 0)
                v = np.stack([np.full(len(v), -.052), v[:, 1] * .097, v[:, 2] * .062 * big], 1) + c
                m.add((v * (1, e, 1))[f], np.array([-1., 0, 0]), GLASS, (.02, .02, .022), .02)
                a = at.copy()
                v, f = tube([(a[0], a[1] - .02, z - .05), (c[0] - .01, c[1] - .03, z - .02)], .022, 6, False)
                m.add(*smooth(v * (1, e, 1), f), PLAIN, dark, .5)
    if s.get('box'):            # the load
        m.add(*facets(*box(-3.60, .98, -1.20, 1.20, .98, 3.18, .02 if detail < 2 else 0)), PLAIN, (.62, .625, .62), .42)
        m.add(*facets(*box(-3.55, 1.6, -.42, .42, .62, .98)), PLAIN, dark, .7)
        for e in (-1, 1):
            m.add(*facets(*box(-3.3, 2.0, e * 1.0 - .02, e * 1.0 + .02, .52, .88) if detail < 2 else box(-3.3, 2., e - .01, e + .01, .5, .9)), PLAIN, dark, .6)
            m.add(*facets(*box(-3.63, -3.60, e * .95 - .16, e * .95 + .16, .72, .86)), RED, (.24, .008, .006), .1)
            if detail < 2:
                for z in (1.0, 3.16):
                    m.add(*facets(*box(-3.61, .99, e * 1.205 - .008, e * 1.205 + .008, z - .04, z + .04)), METAL, (.45, .46, .47), .4)
                for y in (.04, 1.17):
                    m.add(*facets(*box(-3.625, -3.60, e * y - .02, e * y + .02, 1.0, 3.16)), METAL, (.45, .46, .47), .4)
    if s.get('bus'):
        if detail < 3:
            m.add(*facets(*box(-1.6, 1.8, -.75, .75, 2.98, 3.20, .10 if detail < 2 else 0)), PLAIN, (.55, .55, .55), .5)
        if detail < 2:
            for e in (-1, 1):
                m.add(*smooth(*tube([(5.75, e * 1.12, 2.55), (6.10, e * 1.28, 2.60), (6.18, e * 1.34, 2.42)], .018, 6), 70), PLAIN, dark, .5)
                m.add(*smooth(*box(6.10, 6.24, e * 1.34 - .11, e * 1.34 + .11, 1.98, 2.42, .04), 50), PLAIN, dark, .4)
                m.add(np.array([[[6.095, e * 1.34 - .09, 2.02], [6.095, e * 1.34 + .09, 2.02], [6.095, e * 1.34 + .09, 2.38]], [[6.095, e * 1.34 - .09, 2.02], [6.095, e * 1.34 + .09, 2.38], [6.095, e * 1.34 - .09, 2.38]]]), np.array([-1., 0, 0]), GLASS, (.02, .02, .022), .02)
        return plates(shell, m) if detail < 3 else m
    if detail < 2:              # handles, in the paint of the car
        for x in ((dB + .16,) if not s['rearDoor'] else (dB + .16, dC + .17)):
            z = s['belt'] - .125
            for e in (-1, 1):
                line = [side(x + u, z) + (0, o, 0) for u, o in ((-.09, -.004), (-.075, .022), (.07, .024), (.09, -.004))]
                v, f = tube(np.array(line) * (1, e, 1), [.008, .0125, .0125, .008], 6)
                m.add(*smooth(v, f, 70), METAL, (.5, .5, .5) if not s.get('bumpers') else dark, 1. if not s.get('bumpers') else .5)
    if detail < 2 and not s.get('box'):              # wipers
        for y0, y1 in ((-.08, .50), (-.66, -.10)) if not s.get('slide') else ((-.05, .66), (-.80, -.12)):
            o = np.array([[2.9, y, s['cabin'][0][1] + .065 + h] for y, h in ((y0, .02), (y1, .045))])
            p, _ = shell.hit(o, np.array([-1., 0, 0]), 9)
            v, f = tube(np.linspace(p[0], p[1], 4) + (.012, 0, .008), .007, 4)
            m.add(*smooth(v, f, 80), PLAIN, dark, .6)
    if s.get('rails') and detail < 2:
        for e in (-1, 1):
            x = np.linspace(-1.65, .10, 8)
            p, _ = shell.hit(np.stack([x, np.full(8, .62 * e), np.full(8, 2.2)], 1), np.array([0, 0, -1.]))
            p[1:-1, 2] += .045
            v, f = tube(p, .014, 6)
            m.add(*smooth(v, f, 70), METAL, (.05, .05, .055), .3)
    if not detail and not s.get('box'):              # a fin of the aerial, the pipe
        p, _ = shell.hit(np.array([[s['cabin'][3][0] + .28, 0, 2.9]]), np.array([0, 0, -1.]))
        if not s.get('bumpers'):
            v, f = grid([np.stack([np.array([.09, 0, -.05, 0]) * k - .05 * (1 - k), np.array([0, .018, 0, -.018]) * k, np.full(4, h)], 1) for h, k in ((-.01, 1.), (.03, .7), (.055, .2))])
            m.add(*smooth(v + p[0], f), METAL, (.5, .5, .5), 1.)
        v, f = lathe([(.022, 0), (.028, 0), (.028, .12)], 10, 0)
        m.add(*smooth(v + (min(a[0] for a in s['low']) + .16, -.48, min(a[1] for a in s['low']) + .015), f), PLAIN, (.20, .20, .21), .25)
    return plates(shell, m) if detail < 3 else m


def plates(shell, m):
    """The shader writes on them and sets their size by the country."""
    s = shell.s
    for x, z, e in ((9., s['plate'][0], 1), (-9., s['plate'][1], -1)):
        p, _ = shell.hit(np.array([[x * .75, 0, z], [x * .75, .24, z]]), np.array([-e * 1., 0, 0]), 9)
        if s.get('box') and e < 0:
            p[:, 0] = -3.6
        at = (p[:, 0] * e).max() * e + e * .008
        c = np.array([[at, -.26 * e, z - .056], [at, .26 * e, z - .056], [at, .26 * e, z + .056], [at, -.26 * e, z + .056]])
        uv = np.array([[0, 1], [1, 1], [1, 0], [0, 0]])
        f = np.array([[0, 1, 2], [0, 2, 3]])
        m.add(c[f], np.array([e, 0, 0.]), PLATE, (.7, .7, .7), .4, uv[f])
    return m


def under(s):
    m, x0, x1 = Mesh(), min(a[0] for a in s['low']) + .15, max(a[0] for a in s['low']) - .15
    z = min(a[1] for a in s['low']) + .03
    return m.add(*facets(*box(x0, x1, -.55, .55, z, z + .10)), INSIDE, (.01, .01, .01), .9)


def shell_meshes(shell, uv, layer):
    """The shell with its arches cut out, in four details."""
    import bpy
    s = shell.s
    v, f = shell.mesh(.02 if not s.get('bus') else .04)
    me = bpy.data.meshes.new('s')
    me.from_pydata(v.tolist(), [], f.tolist())
    o = bpy.data.objects.new('s', me)
    bpy.context.collection.objects.link(o)
    me.materials.append(bpy.data.materials.new('a'))
    for ax in s['axles']:
        for e in (-1, 1):
            half = max(a[1] for a in s['plan'])
            c, g = lathe([(.001, 0), (s['arch'], 0), (s['arch'], .5 + .28), (.001, .5 + .28)], 40, 1)
            c = c * (1, 1, 1) + (ax, half - .28, s['wheel'][0] + .005)
            c = c * (1, e, 1)
            g = g if e < 0 else g[:, ::-1]
            b = bpy.data.meshes.new('c')
            b.from_pydata(c.tolist(), [], g.tolist())
            b.validate()
            import bmesh
            bm = bmesh.new()
            bm.from_mesh(b)
            bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.002)
            bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
            bm.to_mesh(b)
            bm.free()
            q = bpy.data.objects.new('c', b)
            bpy.context.collection.objects.link(q)
            q.hide_render = True
            d = o.modifiers.new('d', 'BOOLEAN')
            d.operation, d.object, d.solver = 'DIFFERENCE', q, 'EXACT'
    bpy.context.view_layer.update()
    e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
    e.calc_loop_triangles()
    a = np.zeros(len(e.vertices) * 3)
    e.vertices.foreach_get('co', a)
    b = np.zeros(len(e.loop_triangles) * 3, np.int32)
    e.loop_triangles.foreach_get('vertices', b)
    v, f = a.reshape(-1, 3), b.reshape(-1, 3)
    for q in list(bpy.data.objects):
        bpy.data.objects.remove(q)
    out = []
    for count in (6400, 1500, 300, 110) if not s.get('bus') else (5200, 1100, 260, 90):
        a, b = thin(v, f, count)
        on = np.abs(shell(a)) < .03
        a[on] = shell.settle(a[on], 3)
        n = shell.slope(a)
        p, flat = facets(a, b)
        back = on[b].all(1) & ((flat[:, 0] * n[b].mean(1)).sum(-1) < -.55)
        b[back] = b[back][:, ::-1]
        p, flat = facets(a, b)
        skin = on[b].all(1) & ((flat[:, 0] * n[b].mean(1)).sum(-1) > .55)
        m = Mesh()
        g = flat[skin][:, 0]
        chart = np.where(np.abs(g[:, 1]) > .58, SIDE, np.where(g[:, 2] > np.abs(g[:, 0]) * .9, TOP, np.where(g[:, 0] > 0, 3, 4)))
        chart = np.where((g[:, 2] < -.6), 0, chart)
        ok = chart > 0
        t, nn, chart = p[skin][ok], n[b][skin][ok], chart[ok]
        m.add(t, nn, np.where(chart >= 3, END, chart), (.5, .5, .5), .25, uv(t, chart), layer)
        rest = np.ones(len(b), bool)
        rest[np.flatnonzero(skin)[ok]] = False
        m.add(p[rest], flat[rest], INSIDE, (.010, .010, .010), .9)
        out.append(m)
    return out


def make(name, layer):
    shell = Shell(CARS[name])
    s = shell.s
    look, form, uv = charts(shell)
    details = shell_meshes(shell, uv, layer)
    for d, m in enumerate(details):
        for k, ax in enumerate(s['axles']):
            if s.get('box') and ax < 0:
                m += wheel(s, d).moved((ax, .78, s['wheel'][0]), 0)
            for e in (-1, 1):
                w = wheel(s, d).moved(turn=0 if e > 0 else math.pi)
                m += w.moved((ax, e * (max(a[1] for a in s['plan']) - s['wheel'][1] / 2 - .022), s['wheel'][0]))
        m += fittings(shell, d)
        if d < 2:
            m += under(s)
        if not d:
            m += cabin(shell)
    size = (max(a[0] for a in s['low']) - min(a[0] for a in s['low']), 2 * max(a[1] for a in s['plan']), max(a[1] for a in s['cabin']))
    return size, details, look, form


def picture(path, look, form):
    from PIL import Image
    a = np.round(np.clip(np.concatenate([look, form]), 0, 1) * 255).astype(np.uint8)
    Image.fromarray(a, 'RGBA').save(path, quality=88, exact=True, method=4)


def main():
    a = argparse.ArgumentParser()
    a.add_argument('out')
    a.add_argument('--only')
    a.add_argument('--preview')
    q = a.parse_args()
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True)
    out = Path(q.out)
    out.mkdir(parents=True, exist_ok=True)
    models = []
    for i, name in enumerate(CARS):
        if q.only and name not in q.only.split(','):
            continue
        size, details, look, form = make(name, i)
        picture(out / f'cars_{i}.webp', look, form)
        print(name, [round(v, 2) for v in size], [len(m) for m in details], flush=True)
        pickle.dump((size, details), open(out / f'{name}.part', 'wb'))
        models.append((name, size, details, look, form))
    if q.preview:
        from preview import show
        show(models, q.preview)


if __name__ == '__main__':
    main()
