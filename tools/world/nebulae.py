#!/usr/bin/env python3
"""Nebulae of the common scene: examples/world/nebulae.json and examples/world/nebulae/.

  nebulae.py --raw DIR [--only ID] [--look DIR]   builds the bodies of gas from the photographs in DIR (<file of SHOTS>.webp or .jpg)
  nebulae.py --list                                writes nebulae.json alone
  nebulae.py --far                                 writes nebulae/far.webp: all of them as they stand in a distant sky, made of the bodies already built
  nebulae.py --rows                                 the places for nebulae_check.cpp
  nebulae.py --check                               the list is the one written here and every file fits it (ctest world_nebulae_data)

What is measured: the place, the distance, the size on the sky, the photograph with its scale and its turn. Seen from the Sun a nebula of the
scene is its photograph. How deep in it every wisp lies nobody has measured for most of them: the depth is laid out here by the shape that papers
give each one (a shell, a bowl, columns, two wings), and `depth` says which. docs/nebulae.md.

Photographs: esahubble.org, noirlab.edu and eso.org, CC BY 4.0; the pages are SHOTS[...]['page'].
The dust-free light of a body is found as in a scanner: a cloud of the given shape is corrected again and again until its shadow towards the Sun is
the photograph; round bodies are at the same time asked to look alike from the side, so that no wisp turns into a rod along the line of sight.
A body, all in units of half the longer side of the photograph, x to its right, y up, z to the Sun:
  <id>-gas.webp    light, 8 x 8 slices from the far side to the near, square roots of shares of the densest
  <id>-dust.webp   dust the same way, grey; the four bodies without dust have a black one
  <id>.webp        what the photograph has finer than the slices: the share of light, (2 v)^2
  <id>.bin         'GNB2', u16 columns, rows, slices, 0, stars, 1 for bodies seen through; f32 half width, half height, half depth, densest light, densest dust, 0;
                   stars: i16 x, y, z (1/16384), u8 r, g, b, light
  far.webp         8 x 6 pictures of 128: every body seen from the Sun, from its right and from above, in the order of the list; square roots of light,
                   alpha: what goes through its dust, from a quarter up
"""
import argparse, json, pathlib, struct, sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT = ROOT / 'examples/world/nebulae'
LIST = ROOT / 'examples/world/nebulae.json'
SIDE, DEEP, STARS = 128, 64, 900
FAR = 8, 6            # pictures of far.webp across and down: three for a nebula

ESA = 'https://esahubble.org/images/{}/'
LAB = 'https://noirlab.edu/public/images/{}/'
ESO = 'https://www.eso.org/public/images/{}/'
# ra, dec: the middle of the photograph, degrees; wide: arc minutes across and up; north: degrees from up, to the left.
SHOTS = {
    'heic0601a': dict(ra=83.79054, dec=-5.41398, wide=[30.03, 30.03], north=0.0, page=ESA, credit='NASA, ESA, M. Robberto (STScI/ESA) and the Hubble Space Telescope Orion Treasury Project Team', bands='B, V, H-alpha, I, Z'),
    'heic1501a': dict(ra=274.71967, dec=-13.83944, wide=[4.53, 4.72], north=35.0, page=ESA, credit='NASA, ESA/Hubble and the Hubble Heritage Team', bands='[O III], H-alpha + [N II], [S II]'),
    'heic0515a': dict(ra=83.63554, dec=22.01524, wide=[6.41, 6.41], north=0.0, page=ESA, credit='NASA, ESA and Allison Loll/Jeff Hester (Arizona State University). Acknowledgement: Davide De Martin (ESA/Hubble)', bands='[O III], [O I], [S II]'),
    'heic1310a': dict(ra=283.39671, dec=33.02893, wide=[2.10, 2.10], north=11.7, page=ESA, credit='NASA, ESA, and C. Robert O\u2019Dell (Vanderbilt University)', bands='He II, [O III], [N II]'),
    'heic0414a': dict(ra=269.63858, dec=66.63282, wide=[1.17, 1.17], north=144.6, page=ESA, credit='ESA, NASA, HEIC and The Hubble Heritage Team (STScI/AURA)', bands='[O III], H-alpha, [N II]'),
    'heic0910h': dict(ra=258.43233, dec=-37.10348, wide=[2.35, 2.74], north=-128.4, page=ESA, credit='NASA, ESA and the Hubble SM4 ERO Team', bands='[O II], [O III], He II, H-alpha, [N II], [S II]'),
    'heic0609a': dict(ra=350.85875, dec=58.81487, wide=[8.55, 6.15], north=0.4, page=ESA, credit='NASA, ESA, and the Hubble Heritage (STScI/AURA)-ESA/Hubble Collaboration. Acknowledgement: Robert A. Fesen (Dartmouth College, USA) and James Long (ESA/Hubble)', bands='visible and near infrared'),
    'heic1206a': dict(ra=84.57117, dec=-69.12590, wide=[13.41, 10.73], north=35.0, page=ESA, credit='NASA, ESA, ESO, D. Lennon and E. Sabbi (ESA/STScI), J. Anderson, S. E. de Mink, R. van der Marel, T. Sohn, and N. Walborn (STScI), N. Bastian (Excellence Cluster, Munich), L. Bedin (INAF, Padua), E. Bressert (ESO), P. Crowther (Sheffield), A. de Koter (Amsterdam), C. Evans (UKATC/STFC, Edinburgh), A. Herrero (IAC, Tenerife), N. Langer (AifA, Bonn), I. Platais (JHU) and H. Sana (Amsterdam)', bands='visible and near infrared, H-alpha, [O III]'),
    'noirlab2424a': dict(ra=98.04567, dec=4.91767, wide=[94.75, 80.62], north=0.0, page=LAB, credit='CTIO/NOIRLab/DOE/NSF/AURA. Image processing: T.A. Rector (University of Alaska Anchorage/NSF NOIRLab), D. de Martin & M. Zamani (NSF NOIRLab)', bands='[O III], H-alpha, [S II]'),
    'noao1209a': dict(ra=312.45179, dec=30.42952, wide=[173.10, 173.97], north=-0.6, page=LAB, credit='T.A. Rector (University of Alaska Anchorage) and WIYN/NOIRLab/NSF/AURA', bands='[O III], H-alpha, [S II]'),
    'noao-m45': dict(ra=56.55438, dec=24.11007, wide=[68.68, 50.13], north=-90.7, page=LAB, credit='NOIRLab/NSF/AURA/T.A. Rector (University of Alaska Anchorage), R. Cool (University of Arizona) and WIYN', bands='B, V, I'),
    'eso0907a': dict(ra=337.41071, dec=-20.83717, wide=[28.02, 25.94], north=0.1, page=ESO, credit='ESO', bands='blue, [O III], H-alpha + [N II]'),
    'eso0202a': dict(ra=85.24579, dec=-2.45823, wide=[6.53, 6.72], north=89.9, page=ESO, credit='ESO', bands='B, V, R'),
    'eso0905a': dict(ra=161.26513, dec=-59.68462, wide=[33.37, 33.09], north=0.2, page=ESO, credit='ESO/IDA/Danish 1.5 m/R.Gendler, J-E. Ovaldsen, C. Thone, and C. Feron', bands='U, V, R, I, [O III], H-alpha'),
    'eso0930a': dict(ra=270.67479, dec=-22.97116, wide=[13.89, 22.82], north=0.2, crop=[0., .34, 1., 1.], page=ESO, credit='ESO', bands='B, V, R'),
}
T = lambda t, u: {'title': t, 'url': u}
VILLA = T('Maíz Apellániz et al.: distances from Gaia EDR3 (2022)', 'https://arxiv.org/abs/2110.01464')
# mid: what the wheel leads to, shares of half the photograph's longer side, x right, y up; z: how far that lies behind (-) or before the middle of the depth.
# deep: half the depth in the same unit. bright: magnitudes of a square second of arc in V, about, for the eye's own view. depth: how the depth was laid out.
NEBULAE = [
    dict(id='orion-nebula', shot='heic0601a', kind='birth', pc=390, deep=.62, mid=[.0977, -.0302, .05], bright=17.4,
         name={'ru': 'Туманность Ориона', 'en': 'Orion Nebula'}, also=['M42', 'NGC 1976', 'M43'], depth='bowl', myr=1, sources=[VILLA, T("O'Dell: the Orion Nebula and its associated population (2001)", 'https://doi.org/10.1146/annurev.astro.39.1.99')]),
    dict(id='pillars', shot='heic1501a', kind='birth', pc=1697, deep=.95, mid=[-.18, .32, -.25], bright=20.5,
         name={'ru': 'Столпы Творения', 'en': 'Pillars of Creation'}, also=['M16', 'NGC 6611', 'Eagle Nebula', 'Туманность Орёл'], depth='pillars', myr=2, sources=[VILLA, T('McLeod et al.: which pillar stands nearer (2015)', 'https://arxiv.org/abs/1504.03323'), T('Karim et al.: the pillars along the line of sight (2023)', 'https://arxiv.org/abs/2309.14637')]),
    dict(id='rosette', shot='noirlab2424a', kind='birth', pc=1421, deep=.8, mid=[.03, -.02, 0], bright=22.5,
         name={'ru': 'Туманность Розетка', 'en': 'Rosette Nebula'}, also=['NGC 2237', 'NGC 2244', 'Caldwell 49'], depth='cavity', myr=2, sources=[VILLA, T('Mužić et al.: stars of the Rosette (2022)', 'https://arxiv.org/abs/2209.13302')]),
    dict(id='tarantula', shot='heic1206a', kind='birth', galaxy='lmc', pc=49590, deep=.7, mid=[-.42, .28, 0], bright=19.5,
         name={'ru': 'Туманность Тарантул', 'en': 'Tarantula Nebula'}, also=['30 Doradus', 'NGC 2070', 'LMC'], depth='cloud', myr=2, sources=[T('Pietrzyński et al.: distance of the Large Magellanic Cloud (2019)', 'https://arxiv.org/abs/1903.08096')]),
    dict(id='merope-nebula', shot='noao-m45', kind='mirror', pc=135.8, deep=.72, mid=[-.25, .06, 0], bright=22.5,
         name={'ru': 'Туманность Меропы', 'en': 'Merope Nebula'}, also=['NGC 1435', 'NGC 1432', 'M45'], depth='veil', myr=None, sources=[T('Gaia Collaboration: distance of the Pleiades (2018)', 'https://arxiv.org/abs/1804.09378')]),
    dict(id='ring-nebula', shot='heic1310a', kind='death', pc=790, deep=.95, mid=[.0115, -.0052, 0], bright=17.9,
         name={'ru': 'Туманность Кольцо', 'en': 'Ring Nebula'}, also=['M57', 'NGC 6720'], depth='barrel', kyr=4, sources=[T('Wesson et al.: distance and shape, Webb (2024)', 'https://arxiv.org/abs/2308.09027')]),
    dict(id='cats-eye', shot='heic0414a', kind='death', pc=1310, deep=.95, mid=[.004, -.014, 0], bright=15.5,
         name={'ru': 'Туманность Кошачий Глаз', 'en': "Cat's Eye Nebula"}, also=['NGC 6543', 'Caldwell 6'], depth='shells', kyr=1, sources=[T('Clairmont, Steffen, Koning: its shape in depth (2022)', 'https://arxiv.org/abs/2209.01313')]),
    dict(id='butterfly', shot='heic0910h', kind='death', pc=1170, deep=.5, mid=[.055, .092, 0], bright=17.5,
         name={'ru': 'Туманность Бабочка', 'en': 'Butterfly Nebula'}, also=['NGC 6302', 'Bug Nebula', 'Caldwell 69'], depth='wings', kyr=2.2, sources=[T('Meaburn et al.: distance and age (2008)', 'https://arxiv.org/abs/0711.4359')]),
    dict(id='crab-nebula', shot='heic0515a', kind='blast', pc=1900, deep=.95, mid=[.06, -.03, 0], star='crab', calm=.35, bright=20.5,
         name={'ru': 'Крабовидная туманность', 'en': 'Crab Nebula'}, also=['M1', 'NGC 1952', 'SN 1054'], depth='threads', born=1054, sources=[T('Lin et al.: distance (2023)', 'https://arxiv.org/abs/2306.01617'), T('Martin, Milisavljevic, Drissen: the nebula in 3D (2021)', 'https://arxiv.org/abs/2101.02709')]),
    dict(id='cas-a-remnant', shot='heic0609a', kind='blast', pc=3330, deep=.72, mid=[-.02, -.03, 0], star='cas-a', calm=.3, bright=23.5,
         name={'ru': 'Остаток взрыва Кассиопея A', 'en': 'Cassiopeia A'}, also=['Cas A', 'SN 1680'], depth='ball', born=1680, sources=[T('Milisavljevic, Fesen: bubbles inside Cassiopeia A (2015)', 'https://arxiv.org/abs/1501.07283')]),
    dict(id='veil-nebula', shot='noao1209a', kind='blast', pc=725, deep=1.0, mid=[.0, .06, 0], bright=23,
         name={'ru': 'Туманность Вуаль', 'en': 'Veil Nebula'}, also=['Cygnus Loop', 'Петля Лебедя', 'NGC 6960', 'NGC 6992'], depth='ball', kyr=20, sources=[T('Fesen et al.: distance from Gaia EDR3 (2021)', 'https://arxiv.org/abs/2109.05368')]),
    dict(id='helix-nebula', shot='eso0907a', kind='death', pc=200, deep=.95, mid=[-.0, .02, 0], bright=20.5,
         name={'ru': 'Туманность Улитка', 'en': 'Helix Nebula'}, also=['NGC 7293', 'Caldwell 63', 'Eye of God'], depth='barrel', kyr=10.6, sources=[T("O'Dell: its shape in depth (2005)", 'https://arxiv.org/abs/astro-ph/0505539'), T('SIMBAD, Gaia: distance', 'https://simbad.u-strasbg.fr/simbad/sim-basic?Ident=NGC+7293')]),
    dict(id='horsehead-nebula', shot='eso0202a', kind='dark', pc=400, deep=.9, mid=[-.1, .3, .1], bright=23,
         name={'ru': 'Туманность Конская Голова', 'en': 'Horsehead Nebula'}, also=['Barnard 33', 'IC 434'], depth='horse', myr=5, sources=[T('Abergel et al.: the Horsehead with Webb (2024)', 'https://arxiv.org/abs/2404.15816')]),
    dict(id='carina-nebula', shot='eso0905a', kind='birth', pc=2350, deep=.75, mid=[-.05, -.15, 0], bright=20.5,
         name={'ru': 'Туманность Киля', 'en': 'Carina Nebula'}, also=['NGC 3372', 'Eta Carinae', 'Эта Киля', 'Caldwell 92', 'Keyhole'], depth='cloud', myr=3, sources=[T('Shull, Darling, Danforth: distance from Gaia EDR3 (2021)', 'https://arxiv.org/abs/2103.07922')]),
    dict(id='trifid-nebula', shot='eso0930a', kind='birth', pc=1250, deep=.8, mid=[-.05, -.25, 0], bright=20.5,
         name={'ru': 'Трёхраздельная туманность', 'en': 'Trifid Nebula'}, also=['M20', 'NGC 6514'], depth='globe', myr=.5, sources=[T('Kalari: distance and young stars of the Trifid (2021)', 'https://arxiv.org/abs/2111.01902')]),
]
CENTRES = {'heic1310a': (.0115, -.0052, .60, .45, -13), 'eso0907a': (0., -.05, .50, .42, 20)}          # rings: middle, half axes, turn


# ---- the bodies

def build(raw, only, look):
    import cv2, numpy as np
    from scipy import ndimage as nd
    G = lambda a, s: cv2.GaussianBlur(a.astype(np.float32), (0, 0), s)
    ramp = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
    linear = lambda a: np.where(a <= .04045, a / 12.92, ((np.maximum(a, 0) + .055) / 1.055) ** 2.4)
    coded = lambda a: np.where(a <= .0031308, np.maximum(a, 0) * 12.92, 1.055 * np.maximum(a, 1e-9) ** (1 / 2.4) - .055)

    def fill(img, mask):       # what lies under the mask, from its surroundings: the widest blur first
        m = (mask == 0).astype(np.float32); own = img.astype(np.float32) * m[..., None]; res = None
        for s in (64, 32, 16, 8, 4, 2, 1.2):
            b = G(m, s); c = G(own, s) / np.maximum(b, 1e-4)[..., None]; t = np.clip(b / .12, 0, 1)[..., None]; res = c if res is None else res * (1 - t) + c * t
        soft = np.clip(G(m, 1.) * 2 - 1, 0, 1)[..., None]
        return img * soft + res * (1 - soft)

    def starless(img, big=()):          # round peaks go, threads stay; what went comes back as points of light
        h, w = img.shape[:2]; L = img.max(2).astype(np.float32); mask = np.zeros((h, w), np.uint8); peaks = []
        for s in (1.2, 2., 3.2, 5., 8.):
            g = G(L, s); d = lambda i, j: cv2.Sobel(g, cv2.CV_32F, i, j, ksize=3) * s * s / 4; xx, yy, xy = d(2, 0), d(0, 2), d(1, 1)
            t = (xx + yy) / 2; q = np.sqrt(((xx - yy) / 2) ** 2 + xy ** 2); weak, strong = -(t + q), -(t - q); near = np.sqrt(G(weak * weak, s * 8))
            at = (weak == cv2.dilate(weak, np.ones((3, 3)))) & (weak > .5 * np.maximum(strong, 1e-6)) & (weak > np.maximum(.03, 2.6 * near))
            peaks += [(float(weak[y, x]), s, x, y) for y, x in zip(*np.nonzero(at))]
        peaks.sort(reverse=True); stars = []; taken = np.zeros((h, w), bool); around = cv2.medianBlur((L * 255).astype(np.uint8), 31) / 255.
        a = np.linspace(0, 2 * np.pi, 24, endpoint=False)
        for v, s, x, y in peaks:
            if taken[y, x]: continue
            r = int(np.ceil(s * 2.2))
            while r < 70:
                X = np.clip((x + np.cos(a) * r).astype(int), 0, w - 1); Y = np.clip((y + np.sin(a) * r).astype(int), 0, h - 1)
                if np.median(L[Y, X]) < max(around[y, x] * 1.12 + .03, .02): break
                r += 2 if r < 20 else 4
            r = int(r * 1.15 + 1.5); cv2.circle(mask, (int(x), int(y)), r, 255, -1); m = np.zeros((h, w), np.uint8); cv2.circle(m, (int(x), int(y)), max(r // 2, 2), 1, -1); taken |= m > 0
            stars.append((x, y, r, img[max(y - 1, 0):y + 2, max(x - 1, 0):x + 2].reshape(-1, 3).max(0), v))
        for x, y, r in big: cv2.circle(mask, (x, y), r, 255, -1)
        return fill(img, mask), stars

    def noise(shape, seed, slope=3.4, low=1.5):       # fractal noise that repeats, 0 mean, 1 deviation
        r = np.random.default_rng(seed); f = np.fft.rfftn(r.standard_normal(shape).astype(np.float32)); k = np.sqrt(sum(np.square(g) for g in np.meshgrid(*[np.fft.fftfreq(n) * max(shape) for n in shape[:-1]], np.fft.rfftfreq(shape[-1]) * max(shape), indexing='ij')))
        f *= np.where(k < low, 0, np.maximum(k, 1e-3) ** (-slope / 2)); a = np.fft.irfftn(f, shape, axes=range(len(shape))); return ((a - a.mean()) / a.std()).astype(np.float32)

    OUT.mkdir(parents=True, exist_ok=True)
    for number, n in enumerate(NEBULAE):
        if only and n['id'] != only: continue
        file = next(p for e in ('webp', 'jpg', 'png') if (p := raw / f"{n['shot']}.{e}").exists())
        img = cv2.imread(str(file))[..., ::-1] / 255.; img = cut(img, SHOTS[n['shot']].get('crop')); k = 1024 / max(img.shape[:2]); img = cv2.resize(img, None, fx=k, fy=k, interpolation=cv2.INTER_AREA).astype(np.float32); h, w = img.shape[:2]
        side = min(h, w); y0, x0 = (h - side) // 2, (w - side) // 2; cv2.imwrite(str(OUT / (n['id'] + '-face.webp')), np.round(np.clip(cv2.resize(img[y0:y0 + side, x0:x0 + side], (176, 176), interpolation=cv2.INTER_AREA), 0, 1)[..., ::-1] * 255).astype(np.uint8), [cv2.IMWRITE_WEBP_QUALITY, 82])       # its face on the wheel of the site
        big = {'noao-m45': [(518, 136, 70), (377, 370, 60), (752, 475, 65), (517, 668, 70), (836, 605, 55), (720, 517, 26), (915, 450, 45), (678, 690, 40)], 'heic1501a': [(103, 272, 60), (405, 378, 40), (302, 53, 30)], 'heic0609a': [(757, 382, 40)], 'eso0202a': [(790, 75, 48), (46, 317, 42), (829, 914, 34), (887, 1007, 50), (860, 114, 20), (976, 487, 22), (57, 270, 22), (289, 18, 18)]}.get(n['shot'], [])
        clean, stars = starless(img, big); lin = linear(np.clip(clean, 0, 1)).astype(np.float32); L = lin @ np.array([.2126, .7152, .0722], np.float32)
        big_ = max(w, h) / 2; ax, ay, deep = w / 2 / big_, h / 2 / big_, n['deep']; nx, ny, nz = (int(np.ceil(SIDE * v / 8 - 1e-6)) * 8 for v in (ax, ay, .5)); nz = DEEP
        Y, X = np.meshgrid((h / 2 - np.arange(h) - .5) / big_, (np.arange(w) + .5 - w / 2) / big_, indexing='ij'); small = lambda a: cv2.resize(a.astype(np.float32), (nx, ny), interpolation=cv2.INTER_AREA)
        x, y = small(X), small(Y); z = ((np.arange(nz) + .5) / nz * 2 - 1).astype(np.float32)[None, None] * deep; x3, y3 = x[..., None], y[..., None]; dz = 2 * deep / nz
        N = lambda seed, slope=3.4, low=1.5: noise((SIDE, SIDE, DEEP), number * 100 + seed, slope, low)[:ny, :nx]; N2 = lambda seed, slope=3., low=1.5: noise((SIDE, SIDE), number * 100 + seed + 50, slope, low)[:ny, :nx]
        bell = lambda q: np.exp(-np.square(q)); edge = lambda f=.12: small(ramp(0, f, np.minimum(ax - np.abs(X), ay - np.abs(Y)) / 1.)[...])
        fine = np.exp(.75 * N(1, 2.6)); dust = np.zeros((ny, nx, nz), np.float32); haze = None; back = None; fade = np.ones((h, w), np.float32); tint = None; sides = 0.
        wisp = lambda seed, t=.35: ramp(-t, t, N2(seed, 2.6))         # which wall of a shell a wisp hangs on: whole wisps, not dots
        def shell(front, rear, width, seed, share=.5):      # two walls, each a crumpled sheet
            s = wisp(seed)[..., None] * .9 + .05; a = bell((z - front[..., None] - .05 * N2(seed + 1)[..., None] - .03 * N(seed + 2)) / width); b = bell((z + rear[..., None] - .05 * N2(seed + 3)[..., None] - .03 * N(seed + 2)) / width); return a * s + b * (1 - s)
        def split(s, most=.98): b = np.minimum(np.stack([G(-nd.maximum_filter(-lin[..., c], int(s * 1.5)), s) for c in range(3)], -1), lin * most); return lin - b, b
        kind = n['depth']
        if kind in ('barrel', 'shells', 'threads', 'ball', 'wings'): lin = np.maximum(lin - np.median(np.concatenate([lin[:, :12].reshape(-1, 3), lin[:, -12:].reshape(-1, 3), lin[:12].reshape(-1, 3), lin[-12:].reshape(-1, 3)]), 0) * 1.3, 0)
        sharp = lin
        if kind == 'barrel':        # a ring of gas seen almost along its axis, two faint cones along the sight
            cx, cy, au, av, a = CENTRES[n['shot']]; a = np.radians(a); U = np.hypot(((X - cx) * np.cos(a) + (Y - cy) * np.sin(a)) / au, (-(X - cx) * np.sin(a) + (Y - cy) * np.cos(a)) / av); u = small(U); sharp, back = split(9, .9); tilt = (.35 * y)[..., None]
            r3 = np.sqrt(u[..., None] ** 2 + ((z - tilt) / .78) ** 2) + .05 * N(3) + .05 * N(9, 2.6); prior = bell((r3 - 1) / .16) * (.35 + bell((z - tilt) / .45)) + .30 * bell((u[..., None] - 1.15) / .45) * bell((z - tilt) / .3); haze = bell(r3 / .85) + .06 * bell(r3 / 1.4)
            dust = .5 * prior * ramp(.8, 2., fine) * small(ramp(.02, .2, L))[..., None]; tint = by_radius(lin, U, r3, np)
        elif kind == 'shells':
            sides = 0.5
            a = np.radians(-18); X1, Y1 = X - .004, Y + .014; rot = lambda q: (X1 * np.cos(q) + Y1 * np.sin(q), -X1 * np.sin(q) + Y1 * np.cos(q)); p, q = rot(a); u1 = np.hypot(p / .13, q / .185); u2 = np.hypot(p / .27, q / .41); r = np.hypot(X1, Y1)
            sharp, back = split(26, .92); in1 = small(ramp(1.15, .95, u1)); su1, su2, sr = small(u1), small(u2), small(r)[..., None]
            one = shell(np.sqrt(np.maximum(1 - su1 ** 2, .01)) * .13, np.sqrt(np.maximum(1 - su1 ** 2, .01)) * .13, .035, 3); two = shell(np.sqrt(np.maximum(1 - su2 ** 2, .01)) * .27, np.sqrt(np.maximum(1 - su2 ** 2, .01)) * .27, .06, 6)
            rings = bell(np.hypot(sr, z) / .5) * (.7 + .3 * np.cos(np.hypot(sr, z) * 2 * np.pi / .062)); out = small(ramp(1.0, 1.35, u2))[..., None]; prior = one * in1[..., None] + two * (1 - in1[..., None]) * (1 - out) + rings * out; haze = bell(np.hypot(sr, z) / .42) * (.75 + .25 * np.cos(np.hypot(sr, z) * 2 * np.pi / .062)) + .1 * bell(np.hypot(sr, z) / .8)
        elif kind == 'threads':       # the Crab: a thick crust of threads around a glow
            sides = 0.6
            a = np.radians(38); X1, Y1 = X - .03, Y - .02; p, q = X1 * np.cos(a) + Y1 * np.sin(a), -X1 * np.sin(a) + Y1 * np.cos(a); body = G((L > .012).astype(np.float32), 14); inside = nd.distance_transform_edt(body > .5) / big_; H = small(np.sqrt(np.maximum(inside * (1.25 - inside), 0)))      # half thickness: the outline blown up
            sharp, back = split(13, .85); t = ramp(-.5, .9, N2(9, 2.4)); H1 = H * (.55 + .4 * t); prior = shell(H1, H * (.55 + .4 * ramp(-.5, .9, N2(10, 2.4))), .075, 4) + .06 * bell(z / np.maximum(H, .05)[..., None])
            haze = bell(np.sqrt((x3 - .03) ** 2 + (y3 - .02) ** 2 + z * z) / .5) * ramp(1.05, .7, np.abs(z) / np.maximum(H, .05)[..., None]); dust = 2.2 * prior * small(ramp(.03, .3, sharp.max(2)))[..., None]; fade = ramp(.0, .05, np.minimum(ax - np.abs(X), ay - np.abs(Y)))
        elif kind == 'ball':
            if n['shot'] == 'noao1209a': cx, cy, R, wide = 0., .04, .985, .03
            else: cx, cy, R, wide = -.055, .03, .44, .055
            r = np.hypot(X - cx, Y - cy); c = small(np.sqrt(np.maximum(1 - (r / R) ** 2, .0025))) * R; prior = shell(np.minimum(c, deep * .93), np.minimum(c, deep * .93), wide, 4); floor = (.02, .006)[R < .5]; sharp = np.maximum(lin - floor, 0) * (1 + floor); keep = G((sharp.max(2) > .03).astype(np.float32), 4); sharp = sharp * ramp(.12, .4, keep)[..., None]
            if R < .5: fade = ramp(1.75, 1.45, r / R)
        elif kind == 'wings':         # two funnels in the plane of the sky, round about their axis
            a = np.radians(64); X1, Y1 = X - .055, Y - .092; s, t = X1 * np.cos(a) + Y1 * np.sin(a), -X1 * np.sin(a) + Y1 * np.cos(a); on = (G(L, 6) > .010); W = np.zeros((h, w), np.float32); bins = np.clip(((s + 1.3) / 2.6 * 260).astype(int), 0, 259); half = np.zeros(260)
            for b in range(260): q = np.abs(t[(bins == b) & on]); half[b] = np.percentile(q, 96) if len(q) > 30 else 0
            half = np.maximum(nd.gaussian_filter1d(half, 5), .03); W = half[bins]; e = np.clip(np.abs(t) / W, 0, 1); H = small(W * np.sqrt(np.maximum(1 - e * e, .01))); H = np.minimum(H, deep * .9); sharp, back = split(12, .8)
            prior = shell(H * .95, H * .95, .05, 4) + .1 * bell(z / np.maximum(H, .04)[..., None]); haze = bell(z / np.maximum(H * .8, .05)[..., None]); dust = 1.2 * prior * small(ramp(.03, .3, L))[..., None]; dust += 14 * bell(np.sqrt(((small(s))[..., None]) ** 2 / .02 ** 2 + (small(t)[..., None] ** 2 + z * z) / .07 ** 2)); fade = ramp(0, .10, np.minimum(ax - np.abs(X), ay - np.abs(Y)))
            tint = turned(lin, small(s), small(t), z, a, (.055, .092), (w, h, big_), np, cv2)
        elif kind == 'cavity':       # the Rosette: a thick shell that its stars have blown hollow
            sides = 0.7
            r = np.hypot(X - .03, Y + .02); sr = small(r)[..., None]; r3 = np.sqrt(sr ** 2 + z * z) + .07 * N(3, 3.); sharp, back = split(10, .72); wall = ramp(.24, .42, r3) * ramp(.95, .66, r3)
            prior = wall * np.exp(1.0 * N(5, 2.8)) * (.3 + shell(np.sqrt(np.maximum(.55 ** 2 - small(r) ** 2, .03)), np.sqrt(np.maximum(.55 ** 2 - small(r) ** 2, .03)), .22, 6)); haze = wall * np.exp(.7 * N(8)) + .03 * bell(r3 / .6); dark = small(ramp(.55, .25, L / np.maximum(G(L, 9), 1e-3)))
            dust = 1.4 * prior + 40 * dark[..., None] * bell((z - np.sqrt(np.maximum(.6 ** 2 - sr ** 2, .02))) / .05); fade = ramp(.98, .62, np.hypot(X, Y * 1.08))
        elif kind == 'cloud':
            sides = 0.7
            sharp, back = split(8, .8); S = small(G(L, 14)); S = S / S.max(); z0 = .16 * N2(3, 3.4) + .22 * (S - .3) - .05; prior = bell((z - z0[..., None] - .07 * N(4, 2.8)) / (.05 + .05 * S[..., None])) + .22 * np.exp(1.1 * N(5, 2.8)) * bell((z - .5 * z0[..., None]) / .35)
            haze = np.exp(.9 * N(7)) * bell(z / .42); dust = 2.2 * prior * (.4 + small(ramp(.05, .3, sharp.max(2)))[..., None]); fade = ramp(1.0, .55, np.hypot(X / ax, Y / ay))
        elif kind == 'bowl':          # Orion: the lit inner side of a hollow in a dark cloud, a thin veil before it
            Sx, Sy = .0977, -.0302; r = np.hypot(X - Sx, Y - Sy); S = G(L, 10); S = S / S.max(); sharp, back = split(16, .62); m43 = bell(np.hypot(X + .39, Y - .60) / .17)
            wall = -.20 + .42 * r ** 1.35 + .05 * small_up(N2(3, 3.2), w, h, cv2) * ramp(0, .4, r) + .10 * (S - .3) * ramp(.05, .3, r) - .16 * m43; bar = bell((-(X - Sx) * .72 - (Y - Sy) * .69 - .115) / .02) * bell(((X - Sx) * .69 - (Y - Sy) * .72) / .22); wall = wall + .09 * bar; zw = small(wall)[..., None]
            prior = bell((z - zw - .022 * N(4, 2.6)) / .035) + .10 * np.exp(.9 * N(5)) * bell((z - zw - .16) / .15) * (z > zw - .02); haze = np.exp(.7 * N(7)) * bell((z - zw - .20) / .16) * (z > zw - .05)
            bay = small(ramp(.75, .3, L / np.maximum(G(L, 30), 1e-3)) * bell(np.hypot(X + .15, Y - .14) / .22))[..., None]; dust = 26 * ramp(zw - .03, zw - .16, z) * ramp(zw - .62, zw - .40, z) * np.exp(.5 * N(8)) + 6 * bay * bell((z - zw - .24) / .05); fade = ramp(1.02, .62, np.hypot(X, Y))
        elif kind == 'pillars':      # columns of dust, round, each at its own depth; what glows behind them glows around them too
            M, Z0 = pillar_masks(img, X, Y, np, cv2, nd, G, ramp); inside = nd.distance_transform_edt(M > .5) / big_; R = nd.maximum_filter(inside, 61); R = G(R, 14); H = np.sqrt(np.maximum(inside * (2 * np.maximum(R, inside) - inside), 0)) * (M > .5); H = G(H, 2.); H = H + .025 * small_up(N2(3, 2.4), w, h, cv2) * (M > .5) * ramp(0, .04, inside) + .05 * (G(L, 3) / np.maximum(G(L, 24), 1e-3) - 1).clip(-.6, .8) * ramp(0, .05, inside)
            m = small(M)[..., None]; h1 = np.maximum(small(H), .012)[..., None]; c = small(G(Z0, 5))[..., None]; q = (z - c) / h1; body = m * ramp(1.12, .86, np.abs(q)); front = m * bell((z - c - h1) / .024); rear = m * bell((z - c + h1) / .024)
            back = fill(lin, (G(M, 5) > .10).astype(np.uint8) * 255); rim = (1 - m) * small(ramp(.10, 0, nd.distance_transform_edt(M < .5) / big_))[..., None] * bell((z - c) / (.05 + .5 * np.maximum(small(G(H, 9)), .02)[..., None])); sharp = lin * M[..., None] + np.maximum(lin - back, 0) * (1 - M[..., None]); back = np.minimum(back, lin * (1 - M[..., None]) + back * M[..., None])
            prior = front + rear + rim * .6 + 1e-3; dust = 150 * body; haze = np.exp(.8 * N(7)) * bell((z + .42) / .42) * (1 - body); fade = ramp(0, .46, np.minimum(ax - np.abs(X), ay - np.abs(Y)) + .09 * small_up(N2(11, 3.2), w, h, cv2) * ramp(0, .15, np.minimum(ax - np.abs(X), ay - np.abs(Y)))) * ramp(1.22, .62, np.hypot(X, Y)); fade = np.maximum(fade, 0)
        elif kind == 'horse':        # a cloud of dust before a far curtain of glowing hydrogen
            m0 = np.zeros((h, w), np.uint8); cv2.fillPoly(m0, [np.round(np.array([(105, 290), (110, 235), (150, 205), (215, 180), (235, 140), (265, 88), (290, 90), (330, 108), (385, 130), (440, 138), (485, 165), (500, 210), (524, 260), (528, 330), (520, 400), (500, 480), (450, 560), (440, 660), (-20, 660), (-20, 565), (60, 535), (150, 510), (230, 470), (275, 420), (282, 340), (280, 262), (230, 290), (160, 322), (112, 312)]) * w / 622).astype(np.int32)], 255); M = G((m0 > 0).astype(np.float32), 5); M = np.clip(M * 1.6 - .3, 0, 1); M = M * (.35 + .65 * ramp(.75, .45, G(lin, 3)[..., 0] ** .45))
            inside = nd.distance_transform_edt(m0 > 0) / big_; H = np.sqrt(np.maximum(inside * (.62 - inside), 0)) * .9; H = G(H, 4) + .02 * small_up(N2(3, 2.4), w, h, cv2) * ramp(0, .06, inside) + .05 * (G(L, 3) / np.maximum(G(L, 24), 1e-3) - 1).clip(-.6, .8) * ramp(0, .06, inside); m = small(M)[..., None]; h1 = np.maximum(small(H), .015)[..., None]; lean = (.035 * N2(5, 3.6) + .25 * ramp(-.1, -.9, y))[..., None]; q = (z - lean) / h1
            body = m * ramp(.98, .55, np.abs(q) + .10 * N(6, 2.4)); back = fill(lin, (G(M, 4) > .06).astype(np.uint8) * 255); sharp = lin * G(M, 2)[..., None] + np.maximum(lin - back, 0) * (1 - M[..., None]); back = np.minimum(back, lin * (1 - M[..., None]) + back * M[..., None]); back = G(back, 6)
            prior = m * (bell((z - lean - h1) / .03) + .6 * bell((z - lean + h1) / .03)) + (1 - m) * small(ramp(.08, 0, nd.distance_transform_edt(m0 == 0) / big_))[..., None] * bell((z - lean) / .10) + 1e-3; dust = 34 * body; haze = np.exp(.6 * N(7)) * bell((z + .62 - .08 * N2(8)[..., None]) / .16) * (1 - body)
            fade = ramp(0, .46, np.minimum(ax - np.abs(X), ay - np.abs(Y)) + .09 * small_up(N2(11, 3.2), w, h, cv2) * ramp(0, .15, np.minimum(ax - np.abs(X), ay - np.abs(Y)))) * ramp(1.22, .62, np.hypot(X, Y)); fade = np.maximum(fade, 0)
        elif kind == 'globe':        # a ball of glowing gas, cut by lanes of dust, before a cloud that only throws light back
            cx, cy, R = -.06, -.27, .62; sides = .6; r = np.hypot(X - cx, Y - cy); sr = small(r)[..., None]; r3 = np.sqrt(sr ** 2 + z * z) / R + .06 * N(3) + .05 * N(9, 2.6); sharp, back = split(9, .8); ball = ramp(1.08, .9, r3); far = small(ramp(.85, 1.15, r / R))[..., None]
            prior = ball * (.35 + ramp(.35, .8, r3)) * np.exp(.7 * N(5, 2.8)) + far * bell((z + .25 - .10 * N2(6)[..., None]) / .14) * np.exp(.8 * N(7)); haze = ball + far * bell((z + .25) / .2); dark = small(ramp(.80, .40, G(L, 1.5) / np.maximum(G(L, 26), 1e-3)))[..., None]; front = np.sqrt(np.maximum(.55 ** 2 - sr ** 2, .0)) * .75
            dust = 16 * dark * bell((z - front - .04 * N2(8)[..., None]) / .05) + .8 * prior; fade = ramp(1.12, .62, np.hypot(X / ax, Y / ay))
        elif kind == 'veil':        # the dust lies at the bright stars that light it: Alcyone, Electra, Maia, Merope at their distances (Hipparcos)
            near = [np.exp(-((x - px) ** 2 + (y - py) ** 2) / .06) + 1e-6 for px, py in ((-.002, .503), (0, -.532), (.451, -.162), (-.281, .047))]
            sharp, back = split(20, .8); S = small(G(L, 25)); S = S / S.max(); z0 = .07 * N2(3, 3.4) + sum(pz * v for pz, v in zip((.421, .569, -.552, .251), near)) / sum(near); prior = bell((z - z0[..., None] - .03 * N(4)) / .05); haze = bell((z - .6 * z0[..., None] - .05 * N(6)) / (.06 + .12 * S[..., None])); dust = .5 * prior * S[..., None]; fade = ramp(1.0, .5, np.hypot(X / ax, Y / ay))
        if back is None: back = np.zeros_like(lin)
        if haze is None: haze = np.zeros_like(prior)
        fade3 = small(fade)[..., None]; ends = ramp(deep, deep * .80, np.abs(z)); prior = np.maximum(prior, 0) * (.35 + fine) * ends + 1e-6 * ends; haze = np.maximum(haze, 0) * ends + 1e-7 * ends; dust = np.maximum(dust, 0) * ends * fade3
        clear = np.exp(-(np.cumsum(dust[..., ::-1], -1)[..., ::-1] - .5 * dust) * dz)          # what of its light reaches the Sun
        shown = lin if kind in ('pillars', 'horse') else sharp + back; front = np.stack([small(shown[..., c] * fade) for c in range(3)], -1); part = [np.stack([small(v[..., c] * fade) for c in range(3)], -1)[:, :, None] for v in (sharp, back)]
        unit = lambda p: p / np.maximum((p * clear).sum(-1, keepdims=True) * dz, 1e-7)
        A, B = np.minimum(unit(prior), 60), haze / np.maximum(haze.sum(-1, keepdims=True) * dz, .15) if kind in ('pillars', 'horse') else np.minimum(unit(haze), 30)        # behind a column nothing shows how bright the haze is: as beside it
        soft = lambda v, k: nd.gaussian_filter(v, (k, k, k * (2 * ax / nx) / dz, 0))
        if tint is not None: V = tint * (A * .5 + B * .5)[..., None]; V /= np.maximum(V.max(), 1e-6)
        elif sides: V = nd.gaussian_filter(front, (7, 7, 0))[:, :, None] * (A * small(L * fade)[..., None] ** .3 + B)[..., None]
        else: V = part[0] * A[..., None] + soft(part[1] * B[..., None], 1.5)
        hold = soft((A + B)[..., None], 1.); hold = np.clip(hold / (.10 * np.percentile(hold[hold > 1e-3], 90)), 0, 1) if tint is not None or sides else 1.          # the shape stays the shape
        eps = .0005; T = clear[..., None]; round_ = bool(sides) or tint is not None; plain = np.stack([G(front[..., c], 1. if kind in ('threads', 'ball') else 1.6) for c in range(3)], -1) if round_ else front       # finer than this is left to `detail`, which fades towards the side
        if sides:              # what the body should show from the side and from above: the like of its front
            pick = lambda ys, xs: cv2.remap(plain.astype(np.float32), xs.astype(np.float32), ys.astype(np.float32), cv2.INTER_LINEAR, borderMode=cv2.BORDER_CONSTANT); share = z[0, 0] / deep; share_y = share
            if kind == 'ball': share, share_y = (z[0, 0] - cx) / ax, (z[0, 0] + cy) / ay
            side = pick(*np.meshgrid(np.arange(ny), (1 - share) / 2 * nx - .5, indexing='ij')); top_ = pick(*np.meshgrid((1 - share_y) / 2 * ny - .5, np.arange(nx), indexing='ij')).transpose(1, 0, 2); dx = 2 * ax / nx; dy = 2 * ay / ny
        for step in range(26 if round_ else 4):
            if sides and step < 16:
                V *= np.clip((side[:, None] + eps) / (V.sum(1, keepdims=True) * dx + eps), .3, 2.5) ** sides; V *= np.clip((top_[None] + eps) / (V.sum(0, keepdims=True) * dy + eps), .3, 2.5) ** (sides * .7)
            if round_ and step < 13: V = soft(V, .8) * hold
            if round_ and step == 16: V *= np.exp((.35 if kind == 'shells' else .7) * N(20, 2.7))[..., None]
            if round_ and step >= 17: V = np.minimum(V, 3 * soft(V, 2.5) + eps)           # no rods along the line of sight
            V *= np.clip((plain[:, :, None] + eps) / ((V * T).sum(2, keepdims=True) * dz + eps), .3, 3.3) ** (T if not round_ else 1.)
        shadow = np.stack([cv2.resize(((V * T).sum(2) * dz)[..., c].astype(np.float32), (w, h), interpolation=cv2.INTER_LINEAR) for c in range(3)], -1); lit = shown * fade[..., None]
        detail = np.clip((lit + .012) / (shadow + .012), 0, 4); top = [float(max(np.percentile(V.max(-1), 99.98), 1e-3)), float(max(np.percentile(dust, 99.9), 1e-3))]
        code = [np.round(255 * np.sqrt(np.clip(v / t, 0, 1))).astype(np.uint8) for v, t in zip((V[..., ::-1], dust), top)]; ident = n['id']
        for v, e, q in zip(code, ('gas', 'dust'), (80, 66)):
            sheet = np.zeros((SIDE * 8, SIDE * 8) + v.shape[3:], np.uint8)
            for s in range(nz): sheet[s // 8 * SIDE:s // 8 * SIDE + ny, s % 8 * SIDE:s % 8 * SIDE + nx] = v[:, :, s]
            cv2.imwrite(str(OUT / f'{ident}-{e}.webp'), sheet, [cv2.IMWRITE_WEBP_QUALITY, q])
        cv2.imwrite(str(OUT / f'{ident}.webp'), np.round(cv2.resize(np.sqrt(detail), (w + 4 & ~7, h + 4 & ~7), interpolation=cv2.INTER_AREA)[..., ::-1] * 127.5).astype(np.uint8),       # blocks of the video card: whole, at half size too
                    [cv2.IMWRITE_WEBP_QUALITY, 80])
        r = np.random.default_rng(number + 7); points = []
        for sx, sy, rad, colour, v in sorted(stars, key=lambda s: -s[2] * float(s[3].max()))[:STARS]:
            px, py = (sx + .5 - w / 2) / big_, (h / 2 - sy - .5) / big_; c = linear(np.clip(colour, 0, 1)); c = c / max(c.max(), 1e-3); c = np.sqrt(c * .75 + .25)
            i, j = min(int((px + ax) / (2 * ax) * nx), nx - 1), min(int((ay - py) / (2 * ay) * ny), ny - 1); free = clear[j, i]; choice = [pz for pz in r.uniform(-1, 1, 24) if free[int((pz + 1) / 2 * (nz - 1))] > .4]; pz = (choice[0] if choice else .97) * deep; pz *= 1.15 if r.random() < .5 else .8       # where the dust would hide it, it stands before the dust
            points.append(struct.pack('<hhhBBBB', *[int(np.clip(q * 16384, -32767, 32767)) for q in (px, py, pz)], *[int(q * 255) for q in c], int(np.clip(rad * 10 * float(colour.max()), 6, 255))))
        (OUT / f'{ident}.bin').write_bytes(b'GNB2' + struct.pack('<6H6f', nx, ny, nz, 0, len(points), int(round_), ax, ay, deep, *top, 0) + b''.join(points))
        print(ident, nx, ny, nz, 'densest', [round(t, 2) for t in top], len(points), 'stars', sum((OUT / f'{ident}{e}').stat().st_size for e in ('.webp', '-gas.webp', '-dust.webp', '.bin')) // 1024, 'KB', flush=True)
        if look: cv2.imwrite(str(look / f'{ident}.jpg'), np.hstack([img * 255, coded(np.clip(sharp, 0, 1)) * 255, coded(np.clip(back, 0, 1)) * 255, coded(np.clip(shadow * detail, 0, 1)) * 255])[..., ::-1].astype(np.uint8))


def cut(img, share):
    if not share: return img
    h, w = img.shape[:2]; return img[int(share[1] * h):int(share[3] * h), int(share[0] * w):int(share[2] * w)]


def by_radius(lin, U, r3, np):       # the colours a ring has from its middle outwards, given to every place of the body by its own distance from the middle
    edge = np.linspace(0, 2.6, 66); k = np.digitize(U, edge); c = np.array([np.median(lin[k == i], 0) if (k == i).sum() > 50 else (0, 0, 0) for i in range(1, 66)]); mid = (edge[1:] + edge[:-1]) / 2
    return np.stack([np.interp(r3, mid, c[:, i]) for i in range(3)], -1) + 1e-5


def turned(lin, s, t, z, a, middle, size, np, cv2):         # the photograph turned about the axis of the two wings
    w, h, big = size; s, t = s[..., None], t[..., None]; rho = np.sqrt(t * t + z * z); share = (1 + t / np.maximum(rho, 1e-3)) / 2; s = np.broadcast_to(s, rho.shape); out = 0
    soft = cv2.GaussianBlur(lin.astype(np.float32), (0, 0), 3)
    for sign, part in ((1, share), (-1, 1 - share)):
        X = middle[0] + s * np.cos(a) - sign * rho * np.sin(a); Y = middle[1] + s * np.sin(a) + sign * rho * np.cos(a); u, v = (X * big + w / 2).astype(np.float32), (h / 2 - Y * big).astype(np.float32); k = u.shape
        out = out + part[..., None] * cv2.remap(soft, u.reshape(k[0], -1), v.reshape(k[0], -1), cv2.INTER_LINEAR).reshape(k + (3,))
    return out + 1e-5


def small_up(a, w, h, cv2): return cv2.resize(a, (w, h), interpolation=cv2.INTER_CUBIC)


def pillar_masks(img, X, Y, np, cv2, nd, G, ramp):
    """The three pillars and their foot, outlined by hand on heic1501a (pixels of 982 x 1024), narrowed to what is brown or dark in the picture."""
    h, w = img.shape[:2]; k = w / 982
    # Outline and depth, shares: P1 above stands behind the stars, its foot, P2 and P3 before them (McLeod et al. 2015), about a parsec from one to the next; drawn closer together to stay in one box.
    parts = [(-.34, [(280, 215), (292, 178), (330, 152), (372, 130), (430, 128), (456, 160), (440, 190), (400, 210), (398, 290), (380, 400), (372, 470), (300, 520), (262, 470), (276, 380), (290, 290)]),
             (-.10, [(255, 500), (330, 480), (380, 440), (412, 440), (412, 490), (380, 505), (420, 545), (470, 560), (500, 600), (520, 700), (480, 790), (400, 770), (330, 745), (240, 770), (235, 640)]),
             (.10, [(498, 420), (520, 340), (560, 275), (590, 272), (608, 300), (600, 380), (570, 450), (560, 520), (600, 520), (640, 500), (664, 520), (670, 640), (690, 800), (600, 880), (470, 830), (470, 640), (490, 520)]),
             (.30, [(650, 505), (664, 440), (680, 422), (702, 428), (708, 470), (712, 560), (700, 640), (660, 640), (640, 560)]),
             (.0, [(280, 1024), (276, 900), (270, 800), (300, 790), (360, 830), (470, 830), (560, 840), (650, 800), (690, 800), (700, 850), (676, 900), (680, 1024)])]
    M = np.zeros((h, w), np.float32); Z = np.zeros((h, w), np.float32); W = np.zeros((h, w), np.float32)
    for depth, p in parts:
        m = np.zeros((h, w), np.uint8); cv2.fillPoly(m, [np.round(np.array(p) * k).astype(np.int32)], 255); s = m / 255.; M = np.maximum(M, s); g = G(s.astype(np.float32), 18); Z += depth * g; W += g
    wide = cv2.dilate(M, np.ones((41, 41))); s = G(img.astype(np.float32), 1.5) if img.ndim == 2 else np.stack([G(img[..., c], 1.5) for c in range(3)], -1); brown = s[..., 0] - .5 * (s[..., 1] + s[..., 2]); dark = s.max(2)
    like = ((brown > .035) | (dark < .26)) & (wide > .5); core = cv2.erode(M, np.ones((25, 25))) > .5; m = (like | core).astype(np.uint8); m = cv2.morphologyEx(m, cv2.MORPH_CLOSE, np.ones((9, 9))); m = cv2.morphologyEx(m, cv2.MORPH_OPEN, np.ones((5, 5)))
    lab, c = nd.label(m); keep = np.zeros_like(m)
    for i in range(1, c + 1):
        if (lab == i).sum() > 900: keep[lab == i] = 1
    keep = nd.binary_fill_holes(keep).astype(np.float32); return keep, Z / np.maximum(W, 1e-3) * ramp(0, .02, W)


# ---- the pictures of a distant sky

def far():
    import cv2, numpy as np
    sheet = np.zeros((FAR[1] * SIDE, FAR[0] * SIDE, 4), np.float32); sheet[..., 3] = 1
    for i, n in enumerate(NEBULAE):
        nx, ny, nz, _, _, _, ax, ay, deep, *top = struct.unpack('<6H6f', (OUT / (n['id'] + '.bin')).read_bytes()[4:40])
        part = lambda e: cv2.imread(str(OUT / f"{n['id']}-{e}.webp"))
        cube = lambda a: np.stack([a[s // 8 * SIDE:s // 8 * SIDE + ny, s % 8 * SIDE:s % 8 * SIDE + nx] for s in range(nz)], 2).astype(np.float32) / 255       # row down, column, slice to the Sun
        gas, dust = cube(part('gas')) ** 2 * top[0], cube(part('dust')[..., :1]) ** 2 * top[1]
        fine = cv2.resize(cv2.imread(str(OUT / (n['id'] + '.webp'))), (nx, ny), interpolation=cv2.INTER_AREA).astype(np.float32) / 127.5
        # Three ways to look, each as the shader of Nebulae.h adds the light up: from the Sun; from the right, up stays up; from above, the Sun below.
        for k, (order, step, wide, high) in enumerate((((0, 1, 2), 2 * deep / nz, ax, ay), ((0, 2, 1), 2 * ax / nx, deep, ay), ((2, 1, 0), 2 * ay / ny, ax, deep))):
            g, d = gas.transpose(*order, 3), dust.transpose(*order, 3)
            if k == 1: g, d = g[:, ::-1], d[:, ::-1]            # its right is away from the Sun
            if k == 2: g, d = g[:, :, ::-1], d[:, :, ::-1]      # rows of the photograph go down: the last of them is the lowest
            x = d * step; before = np.cumsum(x[:, :, ::-1], 2)[:, :, ::-1] - x; seen = np.exp(-before) * np.where(x > 1e-3, (1 - np.exp(-x)) / np.maximum(x, 1e-3), 1)
            light, through = (g * seen).sum(2) * step, np.exp(-x.sum(2)); light = light * fine ** 2 if k == 0 else light
            light *= .85 * light.max(-1, keepdims=True) / (light.max(-1, keepdims=True) + .006)
            w, h = max(8, round(SIDE * wide)), max(8, round(SIDE * high)); at = i * 3 + k; y, x0 = at // FAR[0] * SIDE + (SIDE - h) // 2, at % FAR[0] * SIDE + (SIDE - w) // 2
            tile = cv2.resize(np.concatenate([np.sqrt(np.clip(light, 0, 1)), through], -1), (w, h), interpolation=cv2.INTER_AREA)
            sheet[max(y, 0):y + h, max(x0, 0):x0 + w] = tile[:SIDE, :SIDE]
    # No light at the edge of a picture: the small ones of the video card would carry it to the neighbour.
    e = np.minimum(np.arange(SIDE), np.arange(SIDE)[::-1]) / 8; e = np.clip(np.tile(np.minimum(e[:, None], e[None]), (FAR[1], FAR[0])), 0, 1)[..., None]
    sheet[..., :3] *= e; sheet[..., 3:] = 1 - (1 - sheet[..., 3:]) * e
    sheet[..., 3] = .25 + .75 * sheet[..., 3]        # under an alpha of nothing WebP keeps no light
    cv2.imwrite(str(OUT / 'far.webp'), np.round(sheet * 255).astype(np.uint8), [cv2.IMWRITE_WEBP_QUALITY, 84])
    print('far.webp', sheet.shape[1], sheet.shape[0], (OUT / 'far.webp').stat().st_size // 1024, 'KB')


# ---- the list

def framed(shot):        # a photograph cut to a part of itself has another middle and another width
    import math
    s = SHOTS[shot]; c = s.get('crop')
    if not c: return s
    w, h = s['wide']; x, y, a = ((c[0] + c[2]) / 2 - .5) * w / 60, (.5 - (c[1] + c[3]) / 2) * h / 60, math.radians(s['north']); north, east = y * math.cos(a) - x * math.sin(a), -y * math.sin(a) - x * math.cos(a)
    return s | dict(ra=round(s['ra'] + east / math.cos(math.radians(s['dec'])), 5), dec=round(s['dec'] + north, 5), wide=[round(w * (c[2] - c[0]), 2), round(h * (c[3] - c[1]), 2)])


def entry(n):
    import math
    s = framed(n['shot']); unit = n['pc'] * math.tan(math.radians(max(s['wide']) / 120)); a, ra, dec = (math.radians(v) for v in (s['north'], s['ra'], s['dec']))
    to = [math.cos(dec) * math.cos(ra), math.cos(dec) * math.sin(ra), math.sin(dec)]; north = [-math.sin(dec) * math.cos(ra), -math.sin(dec) * math.sin(ra), math.cos(dec)]; east = [-math.sin(ra), math.cos(ra), 0]
    up = [math.cos(a) * p - math.sin(a) * q for p, q in zip(north, east)]; right = [-math.sin(a) * p - math.cos(a) * q for p, q in zip(north, east)]
    mid = n['mid']                                # with a neutron star inside, a little aside: the star is a body of its own
    at = [n['pc'] * t + unit * (mid[0] * r + mid[1] * u - mid[2] * t) for t, r, u in zip(to, right, up)]; far = math.sqrt(sum(v * v for v in at))
    out = dict(id=n['id'], name=n['name'], also=n['also'], kind=n['kind'], ra=round(math.degrees(math.atan2(at[1], at[0])) % 360, 6), dec=round(math.degrees(math.asin(at[2] / far)), 6), pc=round(far, 5),
               middle=dict(ra=s['ra'], dec=s['dec'], north=s['north'], pc=n['pc']), half=round(unit, 5), wide=s['wide'], bright=n['bright'], depth=n['depth'])
    out['frame'] = dict(at=[round(n['pc'] * t, 6) for t in to], right=[round(v, 7) for v in right], up=[round(v, 7) for v in up])
    if 'star' in n:             # near it the layer of neutron stars has the sky: how near, parsecs
        q = next(q for q in json.loads((LIST.parent / 'neutrons.json').read_text(encoding='utf-8'))['neutrons'] if q['id'] == n['star']); a, d = math.radians(q['ra']), math.radians(q['dec'])
        out |= dict(calm=n['calm'], heart=[round(q['pc'] * v, 6) for v in (math.cos(d) * math.cos(a), math.cos(d) * math.sin(a), math.sin(d))])
    for k in ('star', 'myr', 'kyr', 'born', 'galaxy'):
        if n.get(k) is not None: out[k] = n[k]
    return out | dict(photo=dict(page=s['page'].format(n['shot']), credit=s['credit'], bands=s['bands'], licence='CC BY 4.0'), sources=n['sources'])


def text(): return json.dumps({'nebulae': [entry(n) for n in NEBULAE]}, ensure_ascii=False, indent=1) + '\n'


def rows():
    for q in json.loads(text())['nebulae']: f = q['frame']; print(q['id'], *f['at'], q['half'], *f['right'], q['bright'], *f['up'], q.get('calm', 0), *q.get('heart', [0, 0, 0]), 0)


def check():
    bad = [] if LIST.exists() and LIST.read_text(encoding='utf-8') == text() else ['nebulae.json is not what nebulae.py writes: run nebulae.py --list']
    f = OUT / 'far.webp'; b = f.read_bytes()[:30] if f.exists() else b''
    if b[12:16] != b'VP8X' or [int.from_bytes(b[k:k + 3], 'little') + 1 for k in (24, 27)] != [v * SIDE for v in FAR] or len(NEBULAE) * 3 > FAR[0] * FAR[1]: bad.append('far.webp: missing or of another size, run nebulae.py --far')
    for n in NEBULAE:
        for e in ('.webp', '-gas.webp', '-dust.webp', '-face.webp'):
            f = OUT / (n['id'] + e); head = f.read_bytes()[:12] if f.exists() else b''
            if head[:4] != b'RIFF' or head[8:] != b'WEBP': bad.append(f'{f.name}: no picture')
        f = OUT / (n['id'] + '.webp'); b = f.read_bytes()[:30] if f.exists() else b''
        if b[12:16] == b'VP8 ' and any((v & 0x3fff) % 8 for v in struct.unpack('<2H', b[26:30])): bad.append(f'{f.name}: sides not of whole blocks, a video card drops it')
        f = OUT / (n['id'] + '.bin'); b = f.read_bytes() if f.exists() else b''
        if b[:4] != b'GNB2': bad.append(f'{f.name}: missing or of another make'); continue
        nx, ny, nz, _, stars, _, ax, ay, deep, *top = struct.unpack('<6H6f', b[4:40]); w = framed(n['shot'])['wide']
        if max(nx, ny) != SIDE or nz != DEEP or len(b) != 40 + stars * 10 or min(top) < 0: bad.append(f'{f.name}: sizes do not fit')
        if abs(ay / ax - w[1] / w[0]) > .02 or abs(deep - n['deep']) > 1e-4: bad.append(f'{f.name}: another shape than the photograph')
    print('\n'.join(bad) or f'{len(NEBULAE)} nebulae in order'); return 1 if bad else 0


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('--raw', type=pathlib.Path); a.add_argument('--only'); a.add_argument('--look', type=pathlib.Path); a.add_argument('--list', action='store_true'); a.add_argument('--rows', action='store_true'); a.add_argument('--far', action='store_true'); a.add_argument('--check', action='store_true'); o = a.parse_args()
    if o.check: return check()
    if o.rows: rows(); return 0
    if o.far: far(); return 0
    if not o.raw and not o.list: a.error('nothing to do: --raw, --list or --check')
    if o.raw: build(o.raw, o.only, o.look); far()
    LIST.write_text(text(), encoding='utf-8'); print('nebulae.json', len(NEBULAE)); return 0


if __name__ == '__main__': sys.exit(main())
