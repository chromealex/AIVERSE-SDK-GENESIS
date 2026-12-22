"""Facades of the Earth's towns, built in Blender and photographed square on: OUT/facade_<n>_look.png and _form.png.

  bv/bin/python facades.py OUT [names]        needs bpy, numpy, pillow, openexr

Every module is one bay of one storey, 3 x 3 m, and meets itself on all sides; examples/world/Cities.h lays them over the walls
that the map gives. Nothing here is a photograph of a real house: the kinds follow countries and times.
  look  rgb: square root of the reflectance with the shade of the corners in it; a: how much the paint of the house colours it (.6 = the paint itself)
  form  rg: normal to the right and up; b: .45 metres behind the wall (0) to .65 before it (1); a: glass
"""
import math, os, sys, tempfile
import bpy, numpy as np
from PIL import Image

W, SIDE, FINE = 3.0, 512, 1536
OUT = sys.argv[1]
os.makedirs(OUT, exist_ok=True)

# ---- materials: a colour, and in the pass index what it is: 1 painted, 2 fixed, 3 glass
MATS = {}


def material(name, color, index, image=None, rough=None):
    if name in MATS:
        return MATS[name]
    m = bpy.data.materials.new(name)
    m.pass_index = index
    m.use_nodes = True
    n, l = m.node_tree.nodes, m.node_tree.links
    n.clear()
    out, d = n.new('ShaderNodeOutputMaterial'), n.new('ShaderNodeBsdfDiffuse')
    d.inputs['Color'].default_value = (*color, 1)
    l.new(d.outputs[0], out.inputs[0])
    if image is not None:
        geo, sep, com = n.new('ShaderNodeNewGeometry'), n.new('ShaderNodeSeparateXYZ'), n.new('ShaderNodeCombineXYZ')
        l.new(geo.outputs['Position'], sep.inputs[0])
        for a, b in (('X', 'X'), ('Z', 'Y')):
            k = n.new('ShaderNodeMath'); k.operation = 'DIVIDE'; k.inputs[1].default_value = W
            l.new(sep.outputs[a], k.inputs[0]); l.new(k.outputs[0], com.inputs[b])
        for i, im in enumerate(image):
            t = n.new('ShaderNodeTexImage'); t.image = im; t.interpolation = 'Linear'
            l.new(com.outputs[0], t.inputs[0])
            if i == 0:
                l.new(t.outputs[0], d.inputs['Color'])
            else:
                b = n.new('ShaderNodeBump'); b.inputs['Distance'].default_value = .012; b.inputs['Strength'].default_value = 1
                l.new(t.outputs[0], b.inputs['Height']); l.new(b.outputs[0], d.inputs['Normal'])
    MATS[name] = m
    return m


def picture(name, a):
    im = bpy.data.images.new(name, a.shape[1], a.shape[0], float_buffer=True)
    im.colorspace_settings.name = 'Non-Color'
    im.pixels.foreach_set(np.dstack([a, np.ones(a.shape[:2] + (3 - a.shape[2] + 1,))]).astype(np.float32).ravel() if a.ndim == 3 else np.dstack([a] * 3 + [np.ones_like(a)]).astype(np.float32).ravel())
    return im


def masonry(seed, long, high, joint, bond=.5, spread=.22, pale=.75):
    """Bricks or blocks as a tile of 3 x 3 m: reflectance and height."""
    n, r = 1536, np.random.default_rng(seed)
    y, x = np.mgrid[0:n, 0:n] * (W / n)
    row = np.floor(y / high).astype(int)
    u = x / long + (row % 2) * bond
    col = np.floor(u).astype(int) % round(W / long)
    tone = r.normal(.6, .6 * spread * .5, (round(W / high), round(W / long))).clip(.3, .95)[row % round(W / high), col]
    e = np.minimum(np.minimum(u % 1, 1 - u % 1) * long, np.minimum(y / high % 1, 1 - y / high % 1) * high)
    t = np.clip((e - joint * .5) / .004, 0, 1)
    f = np.fft.rfft2(r.normal(size=(n, n))); k = np.hypot(np.fft.fftfreq(n)[:, None], np.fft.rfftfreq(n)[None]) * n
    rough = np.fft.irfft2(f * np.exp(-(k / 260) ** 2) / np.maximum(k, 6), (n, n)); rough /= rough.std()
    color = (tone * (1 + .07 * rough)) * t + pale * (1 - t) * (1 + .05 * rough)
    return picture(f'm{seed}', np.repeat(color[..., None], 3, 2)), picture(f'h{seed}', (t * .8 + .06 * rough).clip(0, 1.2))


def smooth(seed, streaks=.0):
    """Plaster: a little uneven, without a seam."""
    n, r = 1024, np.random.default_rng(seed)
    k = np.hypot(np.fft.fftfreq(n)[:, None], np.fft.rfftfreq(n)[None]) * n
    f = np.fft.rfft2(r.normal(size=(n, n)))
    a, b = (np.fft.irfft2(f * w, (n, n)) for w in (np.exp(-(k / 25) ** 2) / np.maximum(k, 2), np.exp(-(k / 350) ** 2)))
    a, b = a / a.std(), b / b.std()
    return picture(f'p{seed}', np.repeat((.6 * (1 + .05 * a + .03 * b))[..., None], 3, 2)), picture(f'q{seed}', (.5 + .10 * b).clip(0, 1))


PAINT = lambda: material('paint', (.6,) * 3, 1, smooth(3))
TRIM = lambda: material('trim', (.78,) * 3, 1)
BRICK = lambda: material('brick', (.6,) * 3, 1, masonry(5, .25, .075, .011))
STONE = lambda: material('stone', (.6,) * 3, 1, masonry(6, .75, .375, .008, spread=.10, pale=.42))
RUSTIC = lambda: material('rustic', (.6,) * 3, 1, masonry(7, 1.5, .375, .026, spread=.03, pale=.40))
CONCRETE = lambda: material('concrete', (.6,) * 3, 1, smooth(8))
FRAME = lambda: material('frame', (.72, .71, .68), 2)
DARK = lambda: material('dark', (.035, .037, .04), 2)
WOOD = lambda: material('wood', (.13, .065, .035), 2)
STEEL = lambda: material('steel', (.32, .33, .34), 2)
ZINC = lambda: material('zinc', (.38, .40, .42), 2)
GLASS = lambda: material('glass', (.02, .022, .024), 3)
CLOTH = lambda: material('cloth', (.42, .07, .05), 2)
GREEN = lambda: material('shutter', (.09, .16, .12), 2)
WHITE = lambda: material('white', (.7, .7, .68), 2)
SIGN = lambda: material('sign', (.10, .13, .20), 2)

# ---- shapes: x to the right, z up, y away from the street
ALL = []


def keep(o, m):
    o.data.materials.clear(); o.data.materials.append(m); ALL.append(o); return o


def box(x0, x1, z0, z1, y0, y1, m, bevel=.008):
    """From x0 to x1, z0 to z1; y0 is the front. What runs past both edges runs on over the neighbours in one piece."""
    along, up = x0 < 0 and x1 > W, z0 < 0 and z1 > W
    if along:
        x0, x1 = -W, 2 * W
    if up:
        z0, z1 = -W, 2 * W
    bpy.ops.mesh.primitive_cube_add(size=1, location=((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
    o = bpy.context.object; o.scale = (abs(x1 - x0), abs(y1 - y0), abs(z1 - z0)); bpy.ops.object.transform_apply(location=False, rotation=False)
    if bevel:
        b = o.modifiers.new('b', 'BEVEL'); b.width = min(bevel, .3 * min(abs(x1 - x0), abs(z1 - z0), abs(y1 - y0))); b.segments = 2
    o['along'], o['up'] = along, up
    return keep(o, m)


def rod(a, b, r, m):
    from mathutils import Vector
    a, b = Vector(a), Vector(b); d = b - a
    bpy.ops.mesh.primitive_cylinder_add(vertices=10, radius=r, depth=d.length, location=(a + b) / 2)
    o = bpy.context.object; o.rotation_mode = 'QUATERNION'; o.rotation_quaternion = d.to_track_quat('Z', 'Y'); bpy.ops.object.shade_smooth()
    return keep(o, m)


def arch(x0, x1, z0, z1, rise=0, point=False):
    """An outline of an opening: straight sides, over them a segment of a circle or a pointed arch of `rise`."""
    o = [(x0, z0), (x1, z0), (x1, z1 - rise)]
    mid, half = (x0 + x1) / 2, (x1 - x0) / 2
    if rise:
        for i in range(1, 16):
            t = i / 16
            if point:
                s = 1 - 2 * t; z = (1 - abs(s) ** 1.7) ** .8
            else:
                s = math.cos(math.pi * t) if rise >= half * .98 else 1 - 2 * t; z = math.sqrt(max(1 - s * s, 0)) if rise >= half * .98 else 1 - s * s
            o.append((mid + half * s, z1 - rise + rise * z))
    return o + [(x0, z1 - rise)]


def sheet(outline, holes, y0, y1, m, bevel=.006):
    """A slab with holes in it."""
    c = bpy.data.curves.new('w', 'CURVE'); c.dimensions = '2D'; c.fill_mode = 'BOTH'; c.extrude = (y1 - y0) / 2 - bevel; c.bevel_depth = bevel; c.bevel_resolution = 1; c.offset = -bevel
    for p in [outline, *holes]:
        s = c.splines.new('POLY'); s.points.add(len(p) - 1); s.use_cyclic_u = True
        for q, (x, z) in zip(s.points, p):
            q.co = (x, z, 0, 1)
    o = bpy.data.objects.new('w', c); bpy.context.collection.objects.link(o)
    o.rotation_euler = (math.pi / 2, 0, 0); o.location = (0, (y0 + y1) / 2, 0)
    return keep(o, m)


def wall(holes, m, y=0.0):
    all = [[(x + i * W, z + k * W) for x, z in h] for h in holes for i in (-1, 0, 1) for k in (-1, 0, 1)]
    o = sheet([(-W, -W), (2 * W, -W), (2 * W, 2 * W), (-W, 2 * W)], all, y, .42, m); o['along'] = o['up'] = True
    return o


def window(x0, x1, z0, z1, y=.17, rise=0, bars=(1, 1), frame=.055, m=None, point=False, sash=False):
    """A frame with panes; bars: how many uprights and how many crosspieces; the glass stands behind them."""
    m = m or FRAME()
    out = arch(x0 - .01, x1 + .01, z0 - .01, z1 + .01, rise, point)
    sheet(out, [arch(x0 + frame, x1 - frame, z0 + frame, z1 - frame, max(rise - frame * .5, 0), point)], y, y + .07, m)
    for i in range(bars[0]):
        x = x0 + (x1 - x0) * (i + 1) / (bars[0] + 1); box(x - frame * .55, x + frame * .55, z0, z1 - rise * .15, y + .005, y + .06, m)
    for i in range(bars[1]):
        z = z0 + (z1 - z0) * ((.5 if sash else .68) if bars[1] == 1 else (i + 1) / (bars[1] + 1)); box(x0, x1, z - frame * .5, z + frame * .5, y + .01, y + .06, m)
    sheet(arch(x0 - .02, x1 + .02, z0 - .02, z1 + .02, rise, point), [], y + .045, y + .055, GLASS(), .001)


def sill(x0, x1, z, m, out=.09, high=.06):
    box(x0 - .06, x1 + .06, z - high, z, -out, .2, m)


def surround(x0, x1, z0, z1, m, wide=.14, out=.045, rise=0):
    sheet(arch(x0 - wide, x1 + wide, z0, z1 + wide, rise and rise + wide * .4), [arch(x0, x1, z0 - .1, z1, rise)], -out, .02, m)


def railing(x0, x1, z0, z1, y, m, gap=.11, curls=False):
    box(x0, x1, z1 - .045, z1, y - .025, y + .025, m); box(x0, x1, z0 + .05, z0 + .075, y - .012, y + .012, m, .003)
    n = max(1, round((x1 - x0) / gap))
    for i in range(n):
        x = x0 + (x1 - x0) * (i + .5) / n; rod((x, y, z0), (x, y, z1), .009, m)
    if curls:
        for i in range(n // 2):
            x = x0 + (x1 - x0) * (i + .5) / (n // 2)
            for z, r in ((z0 + .28, .085), (z1 - .20, .05)):
                bpy.ops.mesh.primitive_torus_add(major_radius=r, minor_radius=.010, major_segments=20, minor_segments=6, location=(x, y, z), rotation=(math.pi / 2, 0, 0)); keep(bpy.context.object, m)


def band(z0, z1, out, m, bevel=.01):
    box(-.3, W + .3, z0, z1, -out, .1, m, bevel)


def cooler(x, z, y=-.30):
    """An air conditioner on its bracket."""
    box(x - .42, x + .42, z, z + .56, y, y + .27, WHITE(), .02); bpy.ops.mesh.primitive_torus_add(major_radius=.2, minor_radius=.012, location=(x - .12, y - .004, z + .28), rotation=(math.pi / 2, 0, 0)); keep(bpy.context.object, STEEL())
    for i in range(9):
        box(x - .32, x + .08, z + .09 + i * .045, z + .098 + i * .045, y - .008, y, STEEL(), 0)
    for s in (-.3, .3):
        box(x + s - .015, x + s + .015, z - .04, z, y, .05, STEEL(), 0)


# ---- the modules
def paris_a():
    wall([arch(.95, 2.05, .02, 2.45)], STONE()); window(.95, 2.05, .02, 2.45, .2, bars=(1, 2)); surround(.95, 2.05, .02, 2.45, TRIM(), .16, .05)
    box(.75, 2.25, 2.62, 2.74, -.14, .05, TRIM()); band(2.86, 2.97, .06, TRIM()); band(-.05, .03, .30, TRIM()); railing(0, W, .03, .98, -.24, DARK(), .125, True)


def paris_b():
    wall([arch(.98, 2.02, .35, 2.4)], STONE()); window(.98, 2.02, .35, 2.4, .2, bars=(1, 2)); surround(.98, 2.02, .35, 2.4, TRIM(), .15, .04); sill(.9, 2.1, .35, TRIM()); band(2.88, 2.96, .05, TRIM())
    railing(.98, 2.02, .36, .82, -.02, DARK(), .1, True); box(1.36, 1.64, 2.4, 2.66, -.09, .05, TRIM())
    for x0, x1 in ((.40, .95), (2.05, 2.6)):
        box(x0, x1, .36, 2.38, -.075, -.03, WHITE(), .006)
        for i in range(24):
            box(x0 + .05, x1 - .05, .44 + i * .08, .48 + i * .08, -.09, -.06, WHITE(), 0)


def plaster_a():
    wall([arch(.95, 2.05, .75, 2.4)], PAINT()); window(.95, 2.05, .75, 2.4, bars=(1, 1)); surround(.95, 2.05, .75, 2.4, TRIM()); sill(.85, 2.15, .75, TRIM(), .13, .08)
    box(.72, 2.28, 2.62, 2.70, -.17, .02, TRIM()); box(.80, 2.20, 2.54, 2.62, -.10, .02, TRIM()); sheet([(.80, 2.69), (2.20, 2.69), (1.5, 2.93)], [], -.12, .02, TRIM())
    for x in (.86, 2.14):
        box(x - .07, x + .07, .50, .68, -.09, .02, TRIM())


def plaster_b():
    wall([arch(.92, 2.08, .80, 2.35)], PAINT()); window(.92, 2.08, .80, 2.35, bars=(2, 0)); surround(.92, 2.08, .80, 2.35, TRIM(), .11, .03); sill(.86, 2.14, .80, ZINC(), .10, .035); band(2.86, 2.94, .05, TRIM())
    box(.98, 2.02, .22, .62, -.025, .02, TRIM())


def panel_a():
    wall([arch(.65, 2.35, .85, 2.35)], CONCRETE(), .012); window(.65, 2.35, .85, 2.35, .13, bars=(2, 0), frame=.06); sill(.65, 2.35, .85, ZINC(), .07, .03)
    for x in (-.02, W - .0):      # the joints between the panels, filled with mastic
        box(x - .012, x + .032, -.2, W + .2, .004, .03, STEEL(), 0)
    box(-.2, W + .2, -.012, .028, .004, .03, STEEL(), 0)


def panel_b():
    # A loggia: a slab, a screen, half of them glazed by those who live there.
    wall([(arch(.12, 2.88, .10, 2.72))], CONCRETE(), .012); box(-.1, W + .1, -.2, W + .2, .62, .68, CONCRETE(), 0); box(.08, 2.92, .06, 1.10, -.10, -.03, CONCRETE(), .01); box(.05, 2.95, -.02, .10, -.12, .5, TRIM())
    for i in range(14):
        box(.16 + i * .195, .24 + i * .195, .16, 1.04, -.118, -.10, CONCRETE(), .004)
    window(.12, 1.52, 1.10, 2.70, -.05, bars=(1, 0), frame=.05); window(1.52, 2.88, 1.10, 2.70, -.05, bars=(1, 1), frame=.05)


def block_a():
    wall([arch(.78, 2.22, .85, 2.35)], BRICK()); window(.78, 2.22, .85, 2.35, .14, bars=(2, 0)); sill(.78, 2.22, .85, ZINC(), .08, .03); box(.6, 2.4, 2.35, 2.55, -.006, .05, CONCRETE())


def block_b():
    wall([arch(.35, 1.15, .06, 2.35), arch(1.15, 2.35, .85, 2.35)], BRICK()); window(1.15, 2.35, .85, 2.35, .14, bars=(1, 0)); window(.35, 1.15, .06, 2.35, .14, bars=(0, 1)); box(.2, 2.8, -.08, .06, -.42, .1, CONCRETE()); railing(.2, 2.8, .06, 1.08, -.38, STEEL(), .13)
    box(.24, 2.76, .16, .98, -.375, -.36, material('sheeting', (.42, .50, .52), 2), 0)


def terrace_a():
    wall([arch(.92, 2.08, .62, 2.45, .16)], BRICK()); window(.92, 2.08, .62, 2.45, .13, .16, bars=(1, 1), sash=True, frame=.07); sill(.86, 2.14, .62, TRIM(), .10, .12)
    n = 11
    for i in range(n):          # a flat arch of bricks on edge
        t = (i + .5) / n - .5; o = box(-.047, .047, 0, .25, -.012, .05, BRICK(), .004); o.location = (1.5 + t * 1.28, .02, 2.44 + .16 * (1 - 4 * t * t) - .02); o.rotation_euler = (0, t * .35, 0)
    band(2.87, 2.95, .03, BRICK())


def terrace_b():
    terrace_a()
    # The iron way out of a fire: a grating, a railing, a flight of steps.
    for i in range(16):
        box(-.1, W + .1, .03, .045, -.42 + i * .025, -.41 + i * .025, DARK(), 0)
    railing(0, W, .04, .95, -.42, DARK(), .16); rod((.25, -.33, .05), (2.75, -.33, W - .02), .022, DARK()); rod((.65, -.33, .05), (W + .1, -.33, W - .2), .022, DARK())
    for i in range(11):
        box(.40 + i * .228, .66 + i * .228, .22 + i * .262, .24 + i * .262, -.38, -.26, DARK(), 0)


def office_a():
    wall([arch(.12, 2.88, .80, 2.55)], CONCRETE(), .01); window(.12, 2.88, .80, 2.55, .22, bars=(1, 0), frame=.05, m=STEEL()); box(-.1, .09, -.2, W + .2, -.16, .05, CONCRETE(), .015); box(W - .09, W + .1, -.2, W + .2, -.16, .05, CONCRETE(), .015); band(.66, .74, .05, TRIM())


def tower_a():
    # A curtain of glass: panes of the storey, an opaque pane before the floor, thin aluminium.
    box(-.2, W + .2, -.2, W + .2, .06, .10, GLASS(), 0); box(-.2, W + .2, 0, .52, .045, .07, material('spandrel', (.055, .065, .072), 3), 0)
    for x in (0, 1.5, W):
        box(x - .028, x + .028, -.2, W + .2, -.07, .06, STEEL(), .005)
    for z in (0, .52, W):
        box(-.2, W + .2, z - .022, z + .022, -.015, .06, STEEL(), .004)


def south_a():
    wall([arch(1.0, 2.0, .55, 2.35)], PAINT()); window(1.0, 2.0, .55, 2.35, .16, bars=(1, 1), m=WOOD()); surround(1.0, 2.0, .55, 2.35, TRIM(), .10, .02); sill(.95, 2.05, .55, TRIM(), .10, .05)
    for x0, x1 in ((.46, .99), (2.01, 2.54)):
        sheet(arch(x0, x1, .56, 2.36), [arch(x0 + .06, x1 - .06, .64, 1.36), arch(x0 + .06, x1 - .06, 1.46, 2.28)], -.07, -.03, GREEN(), .004)
        for i in range(27):
            o = box(x0 + .05, x1 - .05, .66 + i * .061, .715 + i * .061, -.062, -.052, GREEN(), 0); o.rotation_euler = (.5, 0, 0)


def south_b():
    south_a(); box(.55, 2.45, .42, .52, -.40, .1, TRIM()); railing(.55, 2.45, .52, 1.35, -.36, DARK(), .12, True)
    for i in range(5):
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2, radius=.10 + .02 * (i % 3), location=(.85 + i * .33, -.42, .98)); keep(bpy.context.object, material('leaves', (.05, .10, .025), 2))


def east_a():
    wall([arch(.45, 2.0, .95, 2.35)], PAINT()); window(.45, 2.0, .95, 2.35, .14, bars=(1, 0), m=STEEL(), frame=.045); sill(.45, 2.0, .95, TRIM(), .07, .05); cooler(2.42, 1.05); rod((2.86, -.05, -.2), (2.86, -.05, W + .2), .045, ZINC()); box(.3, 2.15, 2.46, 2.52, -.30, .1, TRIM())


def east_b():
    wall([arch(.3, 2.7, .10, 2.42)], PAINT()); box(-.1, W + .1, -.2, W + .2, .60, .66, PAINT(), 0); window(.35, 2.65, .10, 2.42, .30, bars=(2, 0), m=STEEL(), frame=.045); box(-.05, W + .05, -.06, .10, -.44, .3, TRIM()); box(.0, W, .10, .30, -.44, -.36, TRIM()); railing(0, W, .30, 1.08, -.40, STEEL(), .10); cooler(.62, .16, .0)


def church_a():
    wall([arch(.98, 2.02, .0, 2.8, .72, True)], STONE()); window(.98, 2.02, .0, 2.8, .26, .72, bars=(1, 3), frame=.05, m=TRIM(), point=True)
    for d, y in ((.10, -.02), (.20, -.07)):
        sheet(arch(.98 - d, 2.02 + d, -.1, 2.8 + d * .9, .74, True), [arch(.98 - d + .07, 2.02 + d - .07, -.2, 2.8 + d * .9 - .07, .72, True)], y, .1, TRIM())
    box(-.1, .16, -.2, W + .2, -.34, .05, STONE()); box(W - .16, W + .1, -.2, W + .2, -.34, .05, STONE())


def works_a():
    r = 15
    for i in range(-1, r + 1):
        box(i * W / r + .03, (i + .55) * W / r + .03, -.2, W + .2, -.035, .02, PAINT(), .012)
    box(-.2, W + .2, -.2, W + .2, 0, .05, PAINT(), 0)


def works_b():
    works_a(); box(.1, 2.9, 1.5, 2.6, -.05, .1, STEEL(), .01); window(.16, 2.84, 1.56, 2.54, -.055, bars=(4, 1), frame=.035, m=STEEL())


def house_a():
    # Boards one over another.
    for i in range(-1, 21):
        o = box(-.2, W + .2, i * .15, i * .15 + .165, -.028, -.008, PAINT(), .003); o.rotation_euler = (-.09, 0, 0)
    for o in [o for o in ALL]:
        b = o.modifiers.new('hole', 'BOOLEAN'); b.operation = 'DIFFERENCE'; b.object = CUT
    box(-.2, .98, -.2, W + .2, .03, .05, DARK(), 0); window(.98, 2.02, .78, 2.32, .02, bars=(1, 1), sash=True); surround(.98, 2.02, .78, 2.32, TRIM(), .12, .055); sill(.88, 2.12, .78, TRIM(), .09, .05)


def shop_a():
    wall([arch(.10, 2.90, .35, 2.18)], STONE()); window(.10, 2.90, .35, 2.18, .10, bars=(1, 0), frame=.045, m=DARK()); box(-.02, W + .02, 2.24, 2.78, -.10, .05, SIGN(), .015); box(.03, W - .03, 2.29, 2.73, -.115, -.09, SIGN(), .01)
    for i, w in enumerate((.20, .16, .22, .07, .18, .20)):       # letters nobody can read
        x = .72 + i * .27; box(x, x + w, 2.40, 2.62 if i % 3 else 2.66, -.15, -.11, WHITE(), .01)
    band(2.88, 3.0, .07, TRIM())


def shop_b():
    wall([arch(.10, 1.95, .45, 2.20), arch(2.05, 2.90, .02, 2.20)], STONE()); window(.10, 1.95, .45, 2.20, .10, bars=(0, 0), frame=.05, m=WOOD()); window(2.05, 2.90, .02, 2.20, .16, bars=(0, 1), frame=.09, m=WOOD()); band(2.88, 3.0, .07, TRIM())
    o = box(-.001, W + .001, 0, .015, -.62, .0, CLOTH(), 0); o.rotation_euler = (.62, 0, 0); o.location = (o.location.x, -.27, 2.38); box(-.0, W, 2.03, 2.18, -.535, -.525, CLOTH(), 0)


def ground_a():
    wall([arch(1.0, 2.0, .85, 2.30, .16)], RUSTIC()); sheet(arch(.86, 2.14, .8, 2.46, .2), [arch(1.0, 2.0, .7, 2.30, .16)], -.05, .1, TRIM()); window(1.0, 2.0, .85, 2.30, .15, .16, bars=(1, 1)); sill(1.0, 2.0, .85, TRIM()); band(2.86, 3.0, .10, TRIM()); band(-.1, .5, .05, CONCRETE())
    for i in range(7):
        rod((1.07 + i * .143, .05, .86), (1.07 + i * .143, .05, 2.2), .010, DARK())


def ground_b():
    wall([arch(.90, 2.10, .0, 2.55, .3)], RUSTIC()); sheet(arch(.74, 2.26, -.1, 2.74, .36), [arch(.90, 2.10, -.2, 2.55, .3)], -.06, .1, TRIM()); band(2.86, 3.0, .10, TRIM())
    box(.90, 2.10, 0, 2.12, .16, .22, WOOD(), 0); window(.90, 2.10, 2.12, 2.55, .15, .28, bars=(1, 0), m=WOOD())
    for x in (.96, 1.53):
        for z0, z1 in ((.15, .85), (.98, 1.95)):
            box(x + .05, x + .46, z0, z1, .12, .17, WOOD(), .02)
    rod((1.44, .08, .95), (1.44, .08, 1.25), .014, STEEL()); box(.7, 2.3, -.1, .06, -.35, .2, CONCRETE())


def entry_a():
    # The door of a block of flats: a canopy, a steel door, letter boxes.
    wall([arch(1.0, 2.0, .10, 2.2)], CONCRETE()); box(1.0, 2.0, .1, 2.2, .10, .16, material('door', (.16, .10, .075), 2), .01); box(1.36, 1.42, .95, 1.2, .04, .1, STEEL()); box(.45, 2.55, 2.38, 2.52, -.60, .1, CONCRETE()); box(2.14, 2.34, 1.25, 1.55, -.03, .02, STEEL()); box(.8, 2.2, -.1, .10, -.5, .2, CONCRETE())


def closed_a():
    wall([arch(.2, 2.8, .02, 2.35)], CONCRETE()); box(.12, 2.88, 2.30, 2.62, -.12, .05, STEEL(), .02)
    for i in range(29):
        rod((.2, .06, .06 + i * .08), (2.8, .06, .06 + i * .08), .036, ZINC())


JOINERY = lambda: material('joinery', (.6,) * 3, 1, smooth(9))
SURROUND = lambda: material('surround', (.66,) * 3, 1)
GOLD = lambda: material('gold', (.55, .42, .16), 2)
LEAVES = lambda: material('leaves', (.05, .10, .025), 2)
FLOWERS = lambda: material('flowers', (.50, .035, .03), 2)


def flowers(x0, x1, y, z, seed):
    """A box of geraniums."""
    r = np.random.default_rng(seed); box(x0, x1, z - .17, z, y - .09, y + .09, material('box', (.12, .06, .035), 2), .01)
    for i in range(int((x1 - x0) * 80)):
        p = (r.uniform(x0, x1), y + r.uniform(-.13, .10), z + abs(r.normal(0, .10))); m = FLOWERS() if r.random() < .30 else LEAVES()
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1, radius=r.uniform(.018, .042), location=p); keep(bpy.context.object, m)
    for i in range(int((x1 - x0) * 45)):       # what hangs over the edge
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1, radius=r.uniform(.016, .034), location=(r.uniform(x0, x1), y - .12, z - r.uniform(0, .28))); keep(bpy.context.object, LEAVES())


def panel(x0, x1, z0, z1, y, m, rim=.05):
    """A raised field in a frame of moulding."""
    sheet(arch(x0, x1, z0, z1), [arch(x0 + rim, x1 - rim, z0 + rim, z1 - rim)], y - .025, y + .01, m, .008); box(x0 + rim * 1.7, x1 - rim * 1.7, z0 + rim * 1.7, z1 - rim * 1.7, y - .015, y + .01, m, .012)


def paris_c():
    wall([arch(.95, 2.05, .02, 2.45)], STONE()); window(.95, 2.05, .02, 2.45, .2, bars=(1, 2)); surround(.95, 2.05, .02, 2.45, TRIM(), .13, .035); band(2.88, 2.96, .05, TRIM())
    box(.80, 2.20, -.05, .03, -.36, .1, TRIM()); railing(.84, 2.16, .03, .95, -.32, DARK(), .11, True); rod((.84, -.32, .93), (.84, .02, .93), .014, DARK()); rod((2.16, -.32, .93), (2.16, .02, .93), .014, DARK()); flowers(.95, 2.05, -.33, .86, 4)


def plaster_c():
    wall([arch(.93, 2.07, .72, 2.45, .57)], PAINT()); window(.93, 2.07, .72, 2.45, .16, .57, bars=(1, 1)); surround(.93, 2.07, .72, 2.45, TRIM(), .13, .05, .57); box(1.38, 1.62, 2.42, 2.72, -.12, .02, TRIM(), .015); sill(.86, 2.14, .72, TRIM(), .14, .08)
    for i in range(7):          # a blind balustrade under the sill
        x = .93 + (i + .5) * 1.14 / 7; rod((x, -.03, .16), (x, -.03, .60), .038, TRIM()); bpy.ops.mesh.primitive_uv_sphere_add(segments=12, ring_count=8, radius=.062, location=(x, -.03, .32)); keep(bpy.context.object, TRIM())
    box(.86, 2.14, .06, .15, -.10, .02, TRIM()); band(2.86, 2.95, .06, TRIM())
    for x in (.22, W - .22):
        box(x - .16, x + .16, -.2, W + .2, -.05, .02, TRIM(), .01)


def fascia(m):
    # The joinery is what takes a colour here, the shop's own; so the stone over it is of no house in particular.
    box(-.2, W + .2, 2.26, 2.78, -.13, .05, m, .01); box(-.2, W + .2, 2.78, 2.86, -.27, .05, m, .02); box(-.2, W + .2, 2.72, 2.78, -.19, .05, m, .015); box(-.2, W + .2, 2.22, 2.28, -.17, .05, m, .015); box(-.2, W + .2, 2.86, W + .1, -.02, .4, material('over', (.40, .37, .31), 2), 0)


def pilaster(x, m):
    box(x - .13, x + .13, -.1, 2.24, -.14, .4, m, .01); panel(x - .10, x + .10, .52, 2.02, -.14, m, .03); box(x - .15, x + .15, -.1, .42, -.17, .05, m, .012); box(x - .15, x + .15, 2.10, 2.24, -.18, .05, m, .015)


def shop_c():
    # A front of joinery, as shopkeepers of the nineteenth century had them put before the stone.
    m = JOINERY(); fascia(m); pilaster(0, m); pilaster(W, m); box(0, W, -.1, .58, -.08, .4, m, 0); panel(.22, 1.46, .10, .50, -.08, m); panel(1.54, 2.78, .10, .50, -.08, m); box(.1, 2.9, .58, .66, -.16, .3, m, .015)
    window(.13, 2.87, .66, 2.22, .04, bars=(1, 0), frame=.07, m=m); box(.13, 2.87, 1.80, 1.85, .02, .10, m, .008)


def shop_d():
    m = JOINERY(); fascia(m); pilaster(0, m); pilaster(W, m)
    for x0, x1 in ((.1, .95), (2.05, 2.9)):
        box(x0, x1, -.1, .58, -.08, .4, m, 0); panel(x0 + .08, x1 - .05, .10, .50, -.08, m); box(x0, x1, .58, .66, -.16, .3, m, .015); window(x0 + .03, x1, .66, 2.22, .04, bars=(0, 0), frame=.07, m=m)
    box(.95, 1.02, -.1, 2.24, -.02, .42, m, .01); box(1.98, 2.05, -.1, 2.24, -.02, .42, m, .01); box(1.0, 2.0, -.1, .02, -.05, .5, CONCRETE(), 0)       # the door stands back
    window(1.03, 1.97, 1.92, 2.24, .30, bars=(0, 0), frame=.05, m=m); window(1.06, 1.94, .62, 1.88, .32, bars=(0, 0), frame=.10, m=m); box(1.06, 1.94, 0, .64, .32, .42, m, 0); panel(1.16, 1.84, .14, .54, .32, m); rod((1.80, .24, .95), (1.80, .24, 1.30), .016, GOLD())


def shop_e():
    # An arch in the wall with a shop behind it.
    wall([arch(.42, 2.58, .0, 2.55, 1.08)], RUSTIC()); sheet(arch(.28, 2.72, -.1, 2.69, 1.22), [arch(.42, 2.58, -.2, 2.55, 1.08)], -.05, .1, TRIM()); box(1.36, 1.64, 2.48, 2.80, -.12, .05, TRIM(), .015); band(2.86, W, .10, TRIM())
    window(.42, 2.58, .48, 2.55, .24, 1.08, bars=(2, 0), frame=.06, m=DARK()); box(.42, 2.58, 1.72, 1.80, .22, .32, DARK(), .008); box(.42, 2.58, -.1, .50, .20, .4, TRIM(), .01)


def gate_a():
    # The gate to a courtyard: two leaves under an arch, a grille in the light above.
    m = material('leaf', (.030, .052, .040), 2); wall([arch(.52, 2.48, .0, 2.72, .98)], STONE()); sheet(arch(.32, 2.68, -.1, 2.92, 1.18), [arch(.52, 2.48, -.2, 2.72, .98)], -.09, .1, SURROUND()); box(1.34, 1.66, 2.62, 2.94, -.17, .05, SURROUND(), .02)
    box(.5, 2.5, -.1, 2.0, .26, .34, m, 0); box(.5, 2.5, 1.92, 2.06, .16, .34, m, .02); box(1.47, 1.53, 0, 1.92, .20, .30, m, .01)
    for x0 in (.56, 1.56):
        panel(x0, x0 + .88, .10, .66, .26, m, .06); panel(x0, x0 + .88, .76, 1.40, .26, m, .06); panel(x0, x0 + .88, 1.48, 1.86, .26, m, .05); bpy.ops.mesh.primitive_torus_add(major_radius=.05, minor_radius=.012, location=(x0 + .44, .20, 1.08), rotation=(math.pi / 2, 0, 0)); keep(bpy.context.object, GOLD())
    window(.52, 2.48, 1.73, 2.72, .28, .98, bars=(0, 0), frame=.05, m=m)
    for i in range(9):
        t = math.pi * (i + .5) / 9; rod((1.5, .24, 2.04), (1.5 + .9 * math.cos(t), .24, 2.06 + .6 * math.sin(t)), .011, DARK())
    for x in (.44, 2.56):       # stones that kept the wheels off
        rod((x, -.16, -.1), (x, -.10, .42), .10, SURROUND())


def ground_c():
    wall([arch(.98, 2.02, .62, 2.55)], STONE()); surround(.98, 2.02, .62, 2.55, SURROUND(), .12, .03); window(.98, 2.02, .62, 2.55, .22, bars=(1, 2)); sill(.98, 2.02, .62, SURROUND(), .10, .10); band(2.86, W, .09, SURROUND()); box(-.2, W + .2, -.2, .36, -.05, .05, SURROUND(), .01)
    for i in range(8):
        x = 1.03 + i * .134; rod((x, .04, .64), (x, .04, 2.54), .012, DARK())
    for z in (.85, 1.6, 2.35):
        box(.98, 2.02, z, z + .03, .03, .05, DARK(), 0)
    box(1.30, 1.70, .10, .26, -.06, .0, DARK(), 0)         # air for the cellar


NAMES = ['paris_a', 'paris_b', 'plaster_a', 'plaster_b', 'panel_a', 'panel_b', 'block_a', 'block_b', 'terrace_a', 'terrace_b', 'office_a', 'tower_a', 'south_a', 'south_b', 'east_a', 'east_b', 'church_a', 'works_a', 'works_b',
         'house_a', 'shop_a', 'shop_b', 'ground_a', 'ground_b', 'entry_a', 'closed_a', 'paris_c', 'plaster_c', 'shop_c', 'shop_d', 'shop_e', 'gate_a', 'ground_c']
CUT = None


def render(name):
    global CUT
    import OpenEXR
    bpy.ops.wm.read_factory_settings(use_empty=True); MATS.clear(); ALL.clear(); CUT = None
    if name == 'house_a':
        bpy.ops.mesh.primitive_cube_add(size=1, location=(1.5, 0, 1.55)); CUT = bpy.context.object; CUT.scale = (1.06, 1, 1.54); CUT.hide_render = True
    globals()[name]()
    s = bpy.context.scene
    # The neighbours stand around, so shade and what juts out go on over the edge.
    for o in list(ALL):
        for i, k in ((-1, 0), (1, 0), (0, -1), (0, 1), (-1, -1), (1, 1), (-1, 1), (1, -1)):
            if i and o.get('along') or k and o.get('up'):
                continue
            c = o.copy(); c.location = (o.location.x + i * W, o.location.y, o.location.z + k * W); bpy.context.collection.objects.link(c)
            if CUT and any(q.type == 'BOOLEAN' for q in c.modifiers):
                h = CUT.copy(); h.location = (CUT.location.x + i * W, 0, CUT.location.z + k * W); bpy.context.collection.objects.link(h); h.hide_render = True
                for q in c.modifiers:
                    if q.type == 'BOOLEAN':
                        q.object = h
    cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; cam.ortho_scale = W; e = bpy.data.objects.new('c', cam); e.location = (W / 2, -5, W / 2); e.rotation_euler = (math.pi / 2, 0, 0); bpy.context.collection.objects.link(e); s.camera = e
    s.world = bpy.data.worlds.new('w'); s.world.light_settings.distance = .9
    s.render.engine = 'CYCLES'; s.cycles.samples = 16; s.cycles.use_denoising = False; s.cycles.max_bounces = 0; s.cycles.pixel_filter_type = 'BOX'; s.cycles.use_adaptive_sampling = False
    s.render.resolution_x = s.render.resolution_y = FINE; s.render.threads_mode = 'FIXED'; s.render.threads = int(os.environ.get('THREADS', '4'))
    v = s.view_layers[0]; v.use_pass_z = v.use_pass_normal = v.use_pass_diffuse_color = v.use_pass_ambient_occlusion = v.use_pass_material_index = True
    s.render.image_settings.media_type = 'MULTI_LAYER_IMAGE'
    s.render.image_settings.file_format = 'OPEN_EXR_MULTILAYER'; s.render.image_settings.color_depth = '32'
    s.render.filepath = os.path.join(tempfile.gettempdir(), f'facade-{name}-{os.getpid()}.exr'); bpy.ops.render.render(write_still=True)
    with OpenEXR.File(s.render.filepath, separate_channels=True) as f:
        ch = {(q.header.get('name') or '') + '/' + k: np.asarray(c.pixels) for q in f.parts for k, c in q.channels.items()}
    os.remove(s.render.filepath)
    get = lambda q: ch[f'ViewLayer.{q}/ViewLayer.{q}' if '.' not in q else 'ViewLayer.{0}/ViewLayer.{0}.{1}'.format(*q.split('.'))]
    p = FINE // SIDE; small = lambda a: a.reshape(SIDE, p, SIDE, p, *a.shape[2:]).mean((1, 3))
    rgb, normal = np.dstack([get('Diffuse Color.' + c) for c in 'RGB']), np.dstack([get('Normal.' + c) for c in 'XYZ'])
    index, shade = np.round(get('Material Index.X')), .35 + .65 * np.clip(get('Ambient Occlusion.R'), 0, 1)
    look = np.sqrt(np.clip(small(rgb * shade[..., None]), 0, 1)); paint, glass = (small((index == i).astype(np.float32)) for i in (1, 3))
    n = small(normal); n /= np.maximum(np.linalg.norm(n, axis=2, keepdims=True), 1e-6); y = small(np.clip(get('Depth.Z'), 4, 6)) - 5       # metres behind the plane of the wall
    form = np.dstack([n[..., 0] * .5 + .5, n[..., 2] * .5 + .5, np.clip((.45 - y) / 1.1, 0, 1), glass])
    save = lambda a, t: Image.fromarray(np.round(a * 255).astype(np.uint8), 'RGBA').save(f'{OUT}/facade_{name}_{t}.png')
    save(np.dstack([look, paint]), 'look'); save(form, 'form')


for q in sys.argv[2:] or NAMES:
    render(q)
    print(q, flush=True)
