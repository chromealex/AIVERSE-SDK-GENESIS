#!/usr/bin/env python3
"""Other galaxies for the world viewer (examples/world/Galaxies.h).

    python3 tools/world/galaxies.py --raw DIR      makes the files again (needs numpy, scipy, Pillow)
    python3 tools/world/galaxies.py --check        the files are whole and agree with holes.json (CTest world_galaxies_data)

DIR holds
  2mrs.bin, 2mrs.types  2MASS Redshift Survey, 44599 galaxies (Huchra and others 2012, ApJS 199, 26), table twomassrsc of HEASARC (NASA),
                        TAP https://heasarc.gsfc.nasa.gov/xamin/vo/tap: rows of 18 bytes, ra and dec as big as float32, then int16 of the
                        K magnitude, of the logarithm of the whole radius (arcsec) and of the axis ratio, all times 1000, int32 cz (km/s);
                        types: morph_type of the rows, joined by |
  near.json             Updated Nearby Galaxy Catalog, 869 galaxies (Karachentsev and others 2013, AJ 145, 101), table neargalcat, rows as objects
  ngc.csv               database_files/NGC.csv of github.com/mattiaverga/OpenNGC (CC BY-SA 4.0): place angles, names, magnitudes, and the galaxies the survey does not have
  *.webp                pictures of SDSS (CC BY 4.0), 560 px, 1.25 diameters of PICTURES wide, north above:
                        https://skyserver.sdss.org/dr18/SkyServerWS/ImgCutout/getjpeg

galaxies.bin, little endian: "GXY1", three uint32: galaxies, named ones, points of the web; then
  a galaxy, 12 bytes: int16 x, y, z the direction from the Sun, ICRF; uint16 distance, parsecs .5*2^(n/1950); uint8 radius, kpc .05*2^(n/24);
                      uint8 kind (0 disc, 1 ball, 2 ragged, 3 our own) * 64 + light * 16 + picture; uint8 axis ratio *127, 128: which side is nearer;
                      uint8 place angle of the long axis, degrees *256/180
  a named one, 16 letters; they stand first, those in holes.json under the same name
  a point of the web, three uint16: a place in a box that repeats. Drawn: nobody has counted the galaxies there
galaxies.webp: 4 x 4 discs, laid flat, the long axis to the right, 1.18 radii from the middle to the edge.
galaxies.json: names for the page. facts/: what is known of each, galaxy_facts.py.
"""
import json, math, struct, sys
from pathlib import Path

import galaxy_facts as facts

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "examples/world/galaxies"
SIDE, EDGE = 512, 1.18
# id: diameter on the picture (arcmin), axis ratio, place angle; the order is that of the types, from Sab to Scd, then ragged ones.
PICTURES = [("n488", 5.6, .72, 13), ("n4725", 11, .70, 36), ("m91", 6.5, .81, 150), ("m95", 8.5, .66, 11), ("n5248", 7.5, .68, 110), ("m100", 9, .88, 160), ("n4535", 8, .73, 0),
            ("m61", 7, 1, 0), ("m99", 6.5, .90, 68), ("n3631", 5.8, 1, 0), ("n3184", 8.5, 1, 0), ("m74", 11.5, 1, 0), ("n3486", 8, .72, 80), ("m101", 28, 1, 0), ("n4214", 9, 1, 0), ("n4449", 6.5, 1, 0)]
TILE = {k[0]: i for i, k in enumerate(PICTURES)}
PLAIN = {1: ["n488", "n4725"], 2: ["n488", "n4725"], 3: ["n5248", "n4725", "m100"], 4: ["n5248", "m100", "n3631", "n3486"], 5: ["m99", "n3631", "m74", "n3486", "n3184"], 6: ["n3184", "m101", "m74", "n3486"]}
BARRED = {1: ["m95", "m91"], 2: ["m95", "m91"], 3: ["m91", "m95", "m61"], 4: ["m61", "n4535"], 5: ["n4535", "m61"], 6: ["n4535", "n3184"]}
# Named ones: id, ra, dec, Mpc, radius kpc (0: of the catalogue), kind, picture, axis ratio, place angle, nearer side (+1: the side 90 degrees on from the
# place angle is the far one), names. Distances of those with a hole in holes.json are those of the holes, or the hole would stand beside its galaxy.
D, B, R, H = 0, 1, 2, 3
NAMED = [
    ("milky-way", 266.405, -28.9362, .00815, 17.5, H, "m61", 1, 0, 1, "Млечный Путь", "Milky Way"),
    ("m31", 10.684583, 41.269167, .765, 22, D, "m100", .25, 35, 1, "Туманность Андромеды", "Andromeda Galaxy"),
    ("m87", 187.705931, 12.391123, 16.8, 38, B, "n488", .86, 153, 1, "M87", "M87"),
    ("cen-a", 201.365062, -43.019113, 3.8, 19, B, "n488", .8, 35, 1, "Центавр A", "Centaurus A"),
    ("ngc-4258", 184.739583, 47.303889, 7.576, 21, D, "m100", .39, 150, -1, "NGC 4258", "NGC 4258"),
    ("perseus-a", 49.950667, 41.511695, 77.5, 45, B, "n488", .8, 110, 1, "NGC 1275", "NGC 1275"),
    ("ton-618", 187.10375, 31.477222, 5580, 60, B, "n488", .85, 40, 1, "", ""),
    ("3c-273", 187.277915, 2.052388, 647, 40, B, "n488", .72, 55, 1, "", ""),
    ("lmc", 80.8938, -69.7561, .0496, 5, R, "n4449", .85, 170, 1, "Большое Магелланово Облако", "Large Magellanic Cloud"),
    ("smc", 13.1867, -72.8286, .0628, 3.5, R, "n4214", .6, 45, 1, "Малое Магелланово Облако", "Small Magellanic Cloud"),
    ("m33", 23.4621, 30.6599, .85, 8.7, D, "m74", .61, 23, 1, "M33, Треугольник", "M33, Triangulum"),
    ("m81", 148.8882, 69.0653, 3.63, 15.7, D, "n488", .52, 157, 1, "M81, Боде", "M81, Bode’s Galaxy"),
    ("m82", 148.9697, 69.6794, 3.53, 6.6, R, "n4449", .4, 66, 1, "M82, Сигара", "M82, Cigar Galaxy"),
    ("m83", 204.2538, -29.8657, 4.92, 14.1, D, "m61", .89, 45, 1, "M83", "M83"),
    ("ngc-253", 11.8880, -25.2882, 3.94, 20.4, D, "n5248", .22, 53, 1, "Скульптор", "Sculptor Galaxy"),
    ("m51", 202.4696, 47.1952, 8.4, 16, D, "m100", .85, 170, 1, "M51, Водоворот", "M51, Whirlpool"),
    ("m101", 210.8023, 54.3490, 6.9, 28, D, "m101", 1, 0, 1, "M101, Вертушка", "M101, Pinwheel"),
    ("m104", 189.9976, -11.6231, 9.3, 16.2, D, "n488", .20, 90, -1, "M104, Сомбреро", "M104, Sombrero"),
    ("ngc-6946", 308.7180, 60.1539, 5.89, 17.3, D, "m99", .85, 60, 1, "NGC 6946", "NGC 6946"),
    ("ic-342", 56.7021, 68.0961, 3.28, 17, D, "n3184", .95, 0, 1, "IC 342", "IC 342"),
    ("m49", 187.4450, 8.0004, 16.7, 25, B, "n488", .83, 155, 1, "M49, скопление Девы", "M49, Virgo Cluster"),
    ("m100", 185.7288, 15.8223, 16.8, 22, D, "m100", .88, 160, 1, "M100", "M100"),
    ("ngc-1399", 54.6209, -35.4507, 20, 26, B, "n488", .93, 0, 1, "Скопление Печи", "Fornax Cluster"),
    ("ngc-4696", 192.2052, -41.3111, 42, 45, B, "n488", .8, 95, 1, "Скопление Центавра", "Centaurus Cluster"),
    ("ngc-3311", 159.1780, -27.5283, 55, 40, B, "n488", .9, 30, 1, "Скопление Гидры", "Hydra Cluster"),
    ("eso-137-6", 243.7680, -60.9070, 70, 50, B, "n488", .8, 40, 1, "Скопление Наугольника", "Norma Cluster"),
    ("ngc-4889", 195.0338, 27.9770, 100, 55, B, "n488", .66, 80, 1, "Скопление Волос Вероники", "Coma Cluster"),
    ("ngc-6166", 247.1594, 39.5513, 130, 60, B, "n488", .7, 35, 1, "Скопление Abell 2199", "Abell 2199 Cluster"),
    ("ngc-383", 16.8540, 32.4126, 68, 30, B, "n488", .9, 30, 1, "Скопление Рыб", "Pisces Cluster"),
]
CLUSTERS = {"m87": (8, 3000, 16.8, 1.1), "ngc-1399": (3.5, 2400, 20, .7), "perseus-a": (2.2, 8500, 77.5, 1.6), "ngc-4889": (2, 9800, 100, 1.8), "ngc-4696": (3, 5600, 42, 1.2), "ngc-3311": (2.2, 5200, 55, 1.1), "eso-137-6": (2.2, 7000, 70, 1.4)}      # degrees, cz up to, Mpc, depth Mpc


# Names in the other languages of the site; what is not here is written as in English.
WORDS = {
    "milky-way": {"de": "Milchstraße", "es": "Vía Láctea", "fr": "Voie lactée", "ja": "天の川銀河", "pt": "Via Láctea", "zh": "银河系"},
    "m31": {"de": "Andromedagalaxie", "es": "Galaxia de Andrómeda", "fr": "Galaxie d’Andromède", "ja": "アンドロメダ銀河", "pt": "Galáxia de Andrômeda", "zh": "仙女座星系"},
    "cen-a": {"es": "Centauro A", "fr": "Centaurus A", "ja": "ケンタウルス座A", "pt": "Centauro A", "zh": "半人马座A"},
    "lmc": {"de": "Große Magellansche Wolke", "es": "Gran Nube de Magallanes", "fr": "Grand Nuage de Magellan", "ja": "大マゼラン雲", "pt": "Grande Nuvem de Magalhães", "zh": "大麦哲伦云"},
    "smc": {"de": "Kleine Magellansche Wolke", "es": "Pequeña Nube de Magallanes", "fr": "Petit Nuage de Magellan", "ja": "小マゼラン雲", "pt": "Pequena Nuvem de Magalhães", "zh": "小麦哲伦云"},
    "m33": {"de": "M33, Dreiecksgalaxie", "es": "M33, galaxia del Triángulo", "fr": "M33, galaxie du Triangle", "ja": "M33、さんかく座銀河", "pt": "M33, galáxia do Triângulo", "zh": "M33，三角座星系"},
    "m81": {"de": "M81, Bodes Galaxie", "es": "M81, galaxia de Bode", "fr": "M81, galaxie de Bode", "ja": "M81、ボーデの銀河", "pt": "M81, galáxia de Bode", "zh": "M81，波德星系"},
    "m82": {"de": "M82, Zigarrengalaxie", "es": "M82, galaxia del Cigarro", "fr": "M82, galaxie du Cigare", "ja": "M82、葉巻銀河", "pt": "M82, galáxia do Charuto", "zh": "M82，雪茄星系"},
    "ngc-253": {"de": "Sculptor-Galaxie", "es": "Galaxia del Escultor", "fr": "Galaxie du Sculpteur", "ja": "ちょうこくしつ座銀河", "pt": "Galáxia do Escultor", "zh": "玉夫座星系"},
    "m51": {"de": "M51, Whirlpool-Galaxie", "es": "M51, galaxia del Remolino", "fr": "M51, galaxie du Tourbillon", "ja": "M51、子持ち銀河", "pt": "M51, galáxia do Redemoinho", "zh": "M51，涡状星系"},
    "m101": {"de": "M101, Feuerradgalaxie", "es": "M101, galaxia del Molinete", "fr": "M101, galaxie du Moulinet", "ja": "M101、回転花火銀河", "pt": "M101, galáxia do Cata-vento", "zh": "M101，风车星系"},
    "m104": {"de": "M104, Sombrerogalaxie", "es": "M104, galaxia del Sombrero", "fr": "M104, galaxie du Sombrero", "ja": "M104、ソンブレロ銀河", "pt": "M104, galáxia do Sombreiro", "zh": "M104，草帽星系"},
    "m49": {"de": "M49, Virgo-Haufen", "es": "M49, cúmulo de Virgo", "fr": "M49, amas de la Vierge", "ja": "M49、おとめ座銀河団", "pt": "M49, aglomerado de Virgem", "zh": "M49，室女座星系团"},
    "ngc-1399": {"de": "Fornax-Haufen", "es": "Cúmulo de Fornax", "fr": "Amas du Fourneau", "ja": "ろ座銀河団", "pt": "Aglomerado de Fornax", "zh": "天炉座星系团"},
    "ngc-4696": {"de": "Centaurus-Haufen", "es": "Cúmulo de Centauro", "fr": "Amas du Centaure", "ja": "ケンタウルス座銀河団", "pt": "Aglomerado de Centauro", "zh": "半人马座星系团"},
    "ngc-3311": {"de": "Hydra-Haufen", "es": "Cúmulo de Hidra", "fr": "Amas de l’Hydre", "ja": "うみへび座銀河団", "pt": "Aglomerado da Hidra", "zh": "长蛇座星系团"},
    "eso-137-6": {"de": "Norma-Haufen", "es": "Cúmulo de Norma", "fr": "Amas de la Règle", "ja": "じょうぎ座銀河団", "pt": "Aglomerado de Norma", "zh": "矩尺座星系团"},
    "ngc-4889": {"de": "Coma-Haufen", "es": "Cúmulo de Coma", "fr": "Amas de la Chevelure", "ja": "かみのけ座銀河団", "pt": "Aglomerado de Coma", "zh": "后发座星系团"},
    "ngc-6166": {"de": "Haufen Abell 2199", "es": "Cúmulo Abell 2199", "fr": "Amas Abell 2199", "ja": "銀河団 Abell 2199", "pt": "Aglomerado Abell 2199", "zh": "星系团 Abell 2199"},
    "ngc-383": {"de": "Fische-Haufen", "es": "Cúmulo de Piscis", "fr": "Amas des Poissons", "ja": "うお座銀河団", "pt": "Aglomerado de Peixes", "zh": "双鱼座星系团"},
}
ROUND = {"m49", "ngc-1399", "ngc-4696", "ngc-3311", "eso-137-6", "ngc-4889", "ngc-6166", "ngc-383"}       # the name is that of a cluster, its middle galaxy stands for it


def chance(*key):
    import hashlib
    return int.from_bytes(hashlib.sha256("|".join(map(str, key)).encode()).digest()[:6], "big") / 2 ** 48


def way(ra, dec):
    a, d = math.radians(ra), math.radians(dec)
    return (math.cos(d) * math.cos(a), math.cos(d) * math.sin(a), math.sin(d))


def row(at, mpc, radius, kind, light, tile, ratio, angle, side):
    n = min(max(round(math.log2(mpc * 1e6 / .5) * 1950), 0), 65535)
    r = min(max(round(math.log2(max(radius, .05) / .05) * 24), 0), 255)
    return struct.pack("<3hH4B", *(round(c * 32767) for c in at), n, r, kind << 6 | light << 4 | tile, round(min(max(ratio, 0), 1) * 127) | (128 if side < 0 else 0), int((angle % 180) * 256 / 180) & 255)


def survey(raw):
    """2MRS: place, distance by its speed, radius, type. Speeds inside a cluster say nothing about places: its members stand together."""
    import numpy as np
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    from scipy.spatial import cKDTree
    a = np.fromfile(raw / "2mrs.bin", np.dtype([("ra", "<f4"), ("dec", "<f4"), ("k", "<i2"), ("r", "<i2"), ("q", "<i2"), ("v", "<i4")]))
    t = np.array((raw / "2mrs.types").read_text().split("|"))
    ok = (a["v"] > -2000) & (a["v"] < 90000) & (a["k"] > -30000) & (a["r"] > -30000)
    a, t = a[ok], t[ok]
    ra, dec = np.radians(a["ra"].astype(float)), np.radians(a["dec"].astype(float))
    p = np.stack([np.cos(dec) * np.cos(ra), np.cos(dec) * np.sin(ra), np.sin(dec)], 1)
    pole, centre = np.array(way(192.8595, 27.1284)), np.array(way(266.405, -28.9362))
    v = a["v"] + 300 * (p @ np.cross(pole, centre))                        # against the Local Group
    # Friends of friends: nearer than .35 Mpc across the sky and 400 km/s along it, wider where the survey sees only the brightest.
    far = np.maximum(v, 200) / 73
    pairs = cKDTree(p).query_pairs(.02, output_type="ndarray")
    i, j = pairs.T
    across, d = np.linalg.norm(p[i] - p[j], axis=1), (far[i] + far[j]) / 2
    wide = np.clip((d / 40) ** .5, .8, 2)
    near = (across * d < .35 * wide) & (np.abs(v[i] - v[j]) < 400 * wide ** .5) & (d > 11)
    n, group = connected_components(coo_matrix((np.ones(near.sum()), (i[near], j[near])), (len(p), len(p))), False)
    size = np.bincount(group); mean = np.bincount(group, v) / size
    rnd = np.random.default_rng(20261223)
    mpc = np.maximum(v, 200) / 73
    many = size[group] >= 4
    depth = np.minimum(.12 * size[group] ** .5, 1.8) * rnd.normal(size=len(p)) * .7
    mpc = np.where(many, mean[group] / 73 + depth, mpc)
    # Our own streaming towards Virgo and the rest would throw the nearest far off: nothing that is not in the near catalogue stands nearer than its edge.
    mpc = np.maximum(mpc, 9 + 2 * rnd.random(len(p)))
    for name, (deg, top, dist, deep) in CLUSTERS.items():
        q = next(x for x in NAMED if x[0] == name); c = np.array(way(q[1], q[2]))
        sep = np.degrees(np.arccos(np.clip(p @ c, -1, 1)))
        low = 0 if name in ("m87", "ngc-1399") else top - 3800
        m = (sep < deg) & (a["v"] > low) & (a["v"] < top)
        mpc[m] = dist + np.clip(rnd.normal(size=m.sum()), -2, 2) * deep * .6
        many |= m; m &= many; group[m] = n + list(CLUSTERS).index(name)
    return p, mpc, 10 ** (a["r"] / 1000) / 206265 * mpc * 1000, a["k"] / 1000 - 5 * np.log10(mpc) - 25, np.clip(a["q"] / 1000, .1, 1), t, a, np.where(many, group, -1)


def spiral(kind, key):
    """The picture for a type of the catalogues: its own number, B: with a bar."""
    n = min(max(kind[0], 1), 6)
    pick = (BARRED if kind[1] else PLAIN)[n]
    return TILE[pick[int(chance("tile", key) * len(pick))]]


def web(n=12000, cells=96, seed=7):
    """Places of galaxies drawn as gravity gathers them: Zel'dovich's step from a smooth start, spectrum of cold dark matter, box of 600 Mpc."""
    import numpy as np
    rnd = np.random.default_rng(seed); box = 600.
    k1 = np.fft.fftfreq(cells, box / cells) * 2 * np.pi; k = np.stack(np.meshgrid(k1, k1, k1, indexing="ij")); kk = np.sqrt((k ** 2).sum(0)); kk[0, 0, 0] = 1
    q = kk / .2; t = np.log(1 + 2.34 * q) / (2.34 * q) * (1 + 3.89 * q + (16.1 * q) ** 2 + (5.46 * q) ** 3 + (6.71 * q) ** 4) ** -.25
    f = np.fft.fftn(rnd.normal(size=(cells,) * 3)) * np.sqrt(kk ** .96) * t * np.exp(-(kk * 5) ** 2 / 2); f[0, 0, 0] = 0
    delta = np.fft.ifftn(f).real; f *= 1.05 / delta.std()
    move = np.stack([np.fft.ifftn(1j * k[i] / kk ** 2 * f).real for i in range(3)], -1)
    at = (np.stack(np.meshgrid(*[np.arange(cells) * box / cells] * 3, indexing="ij"), -1) + move).reshape(-1, 3) % box
    # Denser places have more of them than their share.
    c = 60; cell = (at / box * c).astype(int) % c; dens = np.zeros((c,) * 3); np.add.at(dens, tuple(cell.T), 1)
    w = dens[tuple(cell.T)] ** 1.3; pick = rnd.choice(len(at), n, replace=False, p=w / w.sum())
    return ((at[pick] + rnd.normal(size=(n, 3)) * .8) % box / box * 65535.99).astype("<u2")


def flat(raw):
    """Pictures laid flat, foreground stars taken out."""
    import numpy as np
    from PIL import Image
    from scipy.ndimage import binary_dilation, gaussian_filter, map_coordinates, median_filter
    sheet = np.zeros((SIDE * 4, SIDE * 4, 3), np.uint8)
    for n, (name, _, ratio, angle) in enumerate(PICTURES):
        a = np.asarray(Image.open(raw / f"{name}.webp").convert("RGB"), np.float32) / 255
        half = a.shape[0] / 2; y, x = np.mgrid[:a.shape[0], :a.shape[1]]
        r = np.hypot(x - half, y - half) / (half / 1.25)
        calm = np.stack([median_filter(a[..., i], 11) for i in range(3)], -1); peak = a.max(-1) - calm.max(-1)
        warm = a[..., 0] - a[..., 2] - (calm[..., 0] - calm[..., 2])
        star = ((peak > .28) & (r > .3)) | ((peak > .10) & (warm > .05) & (r > .12)) | ((peak > .07) & (r > .85)) | ((a[..., 0] > a[..., 1] * 1.45) & (a[..., 0] > .2) & (r > .1))
        star = binary_dilation(star, iterations=3); wide = np.stack([np.asarray(Image.fromarray(median_filter(a[::4, ::4, i], 9)).resize(a.shape[1::-1], Image.BILINEAR)) for i in range(3)], -1)
        soft = gaussian_filter(star.astype(np.float32), 1)[..., None]; a = a * (1 - soft) + wide * soft
        thin = .13 if n < 14 else .35; c = math.sqrt(max((ratio ** 2 - thin ** 2) / (1 - thin ** 2), .01))
        v, u = np.mgrid[:SIDE, :SIDE]; u, v = ((u + .5) / SIDE * 2 - 1) * EDGE, ((v + .5) / SIDE * 2 - 1) * EDGE
        p = math.radians(angle); e, north = u * math.sin(p) + v * c * math.cos(p), u * math.cos(p) - v * c * math.sin(p)
        s = half / 1.25; at = [half - north * s, half - e * s]                # east is to the left
        o = np.stack([map_coordinates(a[..., i], at, order=1, mode="constant") for i in range(3)], -1)
        rim = np.clip((1.16 - np.hypot(u, v)) / .3, 0, 1)[..., None]; back = np.median(o[(np.hypot(u, v) > 1.05) & (np.hypot(u, v) < 1.16)], 0)
        o = np.clip(o - back * .9 - .012, 0, 1) * (rim * rim * (3 - 2 * rim))
        o *= .92 / max(np.percentile(o.max(-1), 99.7), .3)
        sheet[n // 4 * SIDE:(n // 4 + 1) * SIDE, n % 4 * SIDE:(n % 4 + 1) * SIDE] = (np.clip(o, 0, 1) * 255 + .5).astype(np.uint8)
    return Image.fromarray(sheet)


def make(raw):
    import numpy as np
    from scipy.spatial import cKDTree
    ngc = facts.opened(raw); ngc_at = np.array([way(r["ra"], r["dec"]) for r in ngc]); used = set()
    # A row of OpenNGC belongs to the galaxy nearest to it, and only to one.
    def fit(places, reach):
        d, i = cKDTree(places).query(ngc_at, distance_upper_bound=reach / 3438); best = {}
        for n in np.argsort(d):
            if d[n] < 9 and i[n] not in best and n not in used: best[int(i[n])] = int(n); used.add(int(n))
        return best
    rows, known = [], []
    named_at = np.array([way(q[1], q[2]) for q in NAMED]); taken_tree = cKDTree(named_at[1:])
    near = [g for g in json.loads((raw / "near.json").read_text()) if g["distance"] > .03 and g["linear_diameter"] == g["linear_diameter"]]
    near_at = np.array([way(g["ra"], g["dec"]) for g in near]); near_tree = cKDTree(near_at); own, all_near, k = fit(named_at[1:], 3), fit(near_at, 1.5), 0
    for n, q in enumerate(NAMED):
        rows.append(row(way(q[1], q[2]), q[3], q[4], q[5], 3 if q[0] != "smc" else 2, TILE[q[6]], q[7], q[8], q[9]))
        d, i = near_tree.query(named_at[n]); f = {"names": [q[11]] if q[11] else []}
        if n and d < 4 / 3438 and near[i]["distance"] > .5 * q[3] and near[i]["linear_diameter"] > q[4] * .5: f = facts.near(near[i]); f["names"].insert(0, q[11])
        if n - 1 in own: facts.add(f, ngc[own[n - 1]])
        elif d < 4 / 3438 and int(i) in all_near: facts.add(f, ngc[all_near[int(i)]])
        f.update(ra=q[1], dec=q[2], d=q[3], r=q[4], kd=q[5], pa=q[8]); known.append(f)
    rest = []
    for n, (g, p) in enumerate(zip(near, near_at)):
        if taken_tree.query(p)[0] < 4 / 3438: continue
        t, key = g["morph_type"], g["name"]; q = g["axial_ratio"] if g["axial_ratio"] == g["axial_ratio"] else .8
        kind = B if t <= 0 else R if t >= 9 else D
        tile = 0 if kind == B else 14 + int(chance("tile", key) * 2) if kind == R else spiral((t, False), key)
        m = g["abs_bmag"] if g["abs_bmag"] == g["abs_bmag"] else -12; f = facts.near(g); r = ngc[all_near[n]] if n in all_near else None
        if r: facts.add(f, r)
        f.update(ra=g["ra"], dec=g["dec"], r=g["linear_diameter"] / 2, kd=kind, pa=r and facts.number(r["PosAng"])); turn = float(r["PosAng"]) if r and r["PosAng"] else chance("angle", key) * 180
        rest.append((m, row(p, g["distance"], g["linear_diameter"] / 2, kind, 3 if m < -19 else 2 if m < -16 else 1 if m < -13 else 0, tile, q, turn, 1 if chance("side", key) < .5 else -1), f, -1))
    p, mpc, radius, light, ratio, types, a, group = survey(raw)
    skip = (near_tree.query(p)[0] < 2.5 / 3438) & (mpc < 25) | (taken_tree.query(p)[0] < 3 / 3438)
    index = np.nonzero(~skip)[0]; mine = fit(p[index], 1.5); count = len(index)
    for n, i in enumerate(index):
        s = types[i]; digits = "".join(c for c in s[:3] if c in "-0123456789"); t = int(digits) if digits.lstrip("-") else 98; bar = "B" in s or "X" in s; key = f"{p[i][0]:.5f}{p[i][1]:.5f}"
        f = {"names": [], "t": None if t >= 11 or t < -9 else facts.TYPES.get(max(t, -5)), "v": int(a["v"][i]), "k": float(a["k"][i]) / 1000, "q": float(ratio[i]), "how": "c" if group[i] >= 0 else "v"}
        r = ngc[mine[n]] if n in mine else None
        if r:
            wide = [facts.number(r[c]) for c in ("MajAx", "MinAx")]           # the infrared survey sees the bar where blue light has the whole disc
            if all(wide): ratio[i] = f["q"] = min(wide[1] / wide[0], 1)
        if r: facts.add(f, r)
        h = r["Hubble"] if r else ""
        if (t >= 11 or t < -9) and h and "?" not in h: t = -4 if h[:1] == "E" else -1 if h[:2] == "S0" else 9 if h[:1] == "I" or h.endswith("m") else {"a": 1, "b": 3, "c": 5, "d": 6}.get(h[-1:], t); bar = h[:2] in ("SA", "SB") and "B" in h
        if t >= 11 or t < -9:       # no type: by chance, as often as among those that have one
            t = -4 if chance("type", key) < (.45 if light[i] < -25 else .25) else 1 + int(chance("spiral", key) * 6); bar = chance("bar", key) < .4
        kind = B if t <= 0 else R if t >= 9 else D; turn = float(r["PosAng"]) if r and r["PosAng"] else chance("angle", key) * 180
        tile = 0 if kind == B else 14 + int(chance("tile", key) * 2) if kind == R else spiral((t, bar), key); m = light[i] + 3.8
        x = p[i]; f.update(ra=math.degrees(math.atan2(x[1], x[0])) % 360, dec=math.degrees(math.asin(x[2])), d=float(mpc[i]), r=float(min(radius[i], 90)), s=.4 * (3.28 - float(light[i])) + math.log10(.6), i=facts.tilt(float(ratio[i]), .2) if kind == D else None, kd=kind, pa=r and facts.number(r["PosAng"]))
        f.setdefault("a", 2 * 10 ** (float(a["r"][i]) / 1000) / 60)
        rest.append((m, row(x, mpc[i], min(radius[i], 90), kind, 3 if m < -20.5 else 2 if m < -18.5 else 1 if m < -16.5 else 0, tile, ratio[i], turn, 1 if chance("side", key) < .5 else -1), f, int(group[i])))
    # NGC and IC to the last: what the survey is too shallow for has its speed there.
    pole, centre = np.array(way(192.8595, 27.1284)), np.array(way(266.405, -28.9362)); all_tree = cKDTree(np.concatenate([p, near_at, named_at])); more = 0
    for n, r in enumerate(ngc):
        v, size = facts.number(r["RadVel"]), facts.number(r["MajAx"])
        if n in used or r["Type"] != "G" or v is None or v < 1000 or v > 40000 or not size or all_tree.query(ngc_at[n])[0] < 1.5 / 3438: continue
        d = (v + 300 * float(ngc_at[n] @ np.cross(pole, centre))) / 73; f = {"names": [], "how": "v"}; facts.add(f, r); key, h = r["Name"], r["Hubble"]; q = f.get("q") or .8
        t = -4 if h[:1] == "E" else -1 if h[:2] == "S0" else 9 if h[:1] == "I" or h.endswith("m") else {"a": 1, "b": 3, "c": 5, "d": 6}.get(h[-1:], 0) or (-4 if chance("type", key) < .25 else 1 + int(chance("spiral", key) * 6))
        kind = B if t <= 0 else R if t >= 9 else D; tile = 0 if kind == B else 14 + int(chance("tile", key) * 2) if kind == R else spiral((t, "B" in h), key)
        kpc = min(size / 2 / 3438 * d * 1000, 90); m = (f.get("b") or 15) - 5 * math.log10(d) - 25; f.update(ra=r["ra"], dec=r["dec"], d=d, r=kpc, i=facts.tilt(q, .2) if kind == D else None, kd=kind, pa=facts.number(r["PosAng"]))
        if f.get("k"): f["s"] = .4 * (3.28 - (f["k"] - 5 * math.log10(d) - 25)) + math.log10(.6)
        rest.append((m, row(ngc_at[n], d, kpc, kind, 3 if m < -20.5 else 2 if m < -18.5 else 1 if m < -16.5 else 0, tile, q, float(r["PosAng"]) if r["PosAng"] else chance("angle", key) * 180, 1 if chance("side", key) < .5 else -1), f, -1)); more += 1
    # Known by their pictures and in neither list: name, others, right ascension, declination, speed, B, type, half of the long axis in minutes, axis ratio, place angle.
    for names, ra, dec, v, blue, t, half, q, turn in (
            (["Cartwheel Galaxy", "ESO 350-40", "PGC 2248"], 9.4213, -33.7163, 9050, 15.2, "S-R", .55, .80, 165), (["Hoag's Object", "PGC 54559"], 229.3115, 21.5854, 12740, 16.2, "RSA0", .28, .96, 0),
            (["NGC 3310", "UGC 5786", "Arp 217", "PGC 31650"], 159.6911, 53.5034, 991, 11.28, "SABb", .95, .96, 10), (["ESO 137-1"], 243.3640, -60.7640, 4680, 14.2, "SBc", .6, .45, 9)):
        x = np.array(way(ra, dec)); d = 18. if v < 1000 else v / 73; kpc = half / 3438 * d * 1000; m = blue - 5 * math.log10(d) - 25
        f = dict(names=names, ra=ra, dec=dec, d=d, r=kpc, v=v, b=blue, t=t, q=q, how="v", kd=D, pa=turn, a=2 * half, i=facts.tilt(q, .2))
        rest.append((m, row(x, d, kpc, D, 3 if m < -20.5 else 2 if m < -18.5 else 1, spiral((4, False), names[0]), q, turn, 1), f, -1)); more += 1
    for q in rest:
        if "NGC 4039" in q[2]["names"] and "NGC 4038" not in q[2]["names"]: q[2]["names"].insert(1, "NGC 4038")
    # The brightest first: a phone takes the beginning.
    rest.sort(key=lambda q: q[0]); w = web(); rows += [q[1] for q in rest]; lead, many = {}, {}
    for n, q in enumerate(rest):
        if q[3] >= 0: lead.setdefault(q[3], n + len(NAMED)); many[q[3]] = many.get(q[3], 0) + 1
    for q in rest:
        if q[3] >= 0 and many[q[3]] > 3: q[2].update(g=many[q[3]], l=lead[q[3]])
        elif q[2]["how"] == "c": q[2]["how"] = "v"
        known.append(q[2])
    OUT.mkdir(parents=True, exist_ok=True); people = facts.more(raw, known); facts.write(OUT / "facts", known, people)
    (OUT / "galaxies.bin").write_bytes(b"GXY1" + struct.pack("<3I", len(rows), len(NAMED), len(w)) + b"".join(rows) + b"".join(q[0].encode().ljust(16, b"\0") for q in NAMED) + w.tobytes())
    flat(raw).save(OUT / "galaxies.webp", quality=84, method=6)
    listed(count + len(near) + more)
    print(len(rows), "galaxies,", count, "of 2MRS,", more, "of OpenNGC alone,", *(f"{f.name} {f.stat().st_size}" for f in OUT.iterdir()))


def listed(measured):
    """galaxies.json: what the page has to know of the named ones; the number of galaxies around the middle of a cluster is counted in galaxies.bin."""
    b = (OUT / "galaxies.bin").read_bytes(); n = struct.unpack("<I", b[4:8])[0]; places = []
    for i in range(n):
        x, y, z, d = struct.unpack("<3hH", b[16 + i * 12:][:8]); m = .5 * 2 ** (d / 1950) / 1e6; k = m / math.hypot(x, y, z); places.append((x * k, y * k, z * k))
    names = {}
    for id, ra, dec, mpc, kpc, kind, tile, q, turn, _, ru, en in NAMED:
        if not ru: continue
        g = names[id] = {"ru": ru, "en": en, **WORDS.get(id, {}), "ra": ra, "dec": dec, "mpc": mpc, "kpc": kpc, "kind": ["disc", "ball", "ragged", "home"][kind], "flat": q, "turn": turn}
        if tile == id: g["own"] = True          # the picture of its disc is its own
        if id in ROUND: c = [v * mpc for v in way(ra, dec)]; g["round"] = sum(math.dist(c, p) < 3 for p in places)      # within 3 Mpc
    (OUT / "galaxies.json").write_text(json.dumps({"source": "tools/world/galaxies.py", "retrieved": "2026-12-23", "galaxies": n, "measured": measured, "rows": [q[0] for q in NAMED], "names": names}, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")


def check():
    b = (OUT / "galaxies.bin").read_bytes(); n, m, w = struct.unpack("<3I", b[4:16]); bad = []
    if b[:4] != b"GXY1" or len(b) != 16 + n * 12 + m * 16 + w * 6: bad.append("galaxies.bin: size")
    ids = [b[16 + n * 12 + i * 16:][:16].rstrip(b"\0").decode() for i in range(m)]
    if ids != [q[0] for q in NAMED]: bad.append("galaxies.bin: names")
    names = json.loads((OUT / "galaxies.json").read_text(encoding="utf-8"))
    if set(names["names"]) != {q[0] for q in NAMED if q[10]} or names["galaxies"] != n: bad.append("galaxies.json: names or number")
    holes = {h["id"]: h for h in json.loads((ROOT / "examples/world/holes.json").read_text(encoding="utf-8"))["holes"]}
    for h in holes.values():
        if h["pc"] > 5e5 and h["id"] not in ids and "place" not in h.get("drawn", []): bad.append(h["id"] + ": a hole in no galaxy")
    for i, k in enumerate(ids):
        x, y, z, d, r, kind, q, a = struct.unpack("<3hH4B", b[16 + i * 12:][:12]); mpc = .5 * 2 ** (d / 1950) / 1e6
        if k in holes:
            h = holes[k]; c = sum(p * q for p, q in zip(way(h["ra"], h["dec"]), (x, y, z))) / math.hypot(x, y, z)
            if c < math.cos(math.radians(.02)) or abs(mpc / (h["pc"] / 1e6) - 1) > .002: bad.append(f"{k}: {mpc} Mpc, not where its hole is")
    parts = [json.loads((OUT / f"facts/{i}.json").read_text(encoding="utf-8")) for i in range(math.ceil(n / facts.PART))]; told = [r for q in parts for r in q["r"]]; find = json.loads((OUT / "facts/find.json").read_text(encoding="utf-8"))
    if len(told) != n or any(q["k"] != facts.KEYS for q in parts) or len(find["names"]) != len(find["rows"]) or find["names"] != sorted(find["names"]) or max(find["rows"]) >= n: bad.append("facts: rows or names")
    else:
        for i in range(0, n, 97):       # the rows tell of the same galaxies
            x, y, z, d = struct.unpack("<3hH", b[16 + i * 12:][:8]); f = dict(zip(facts.KEYS, told[i])); c = way(f["ra"], f["dec"])
            if (x * c[0] + y * c[1] + z * c[2]) / math.hypot(x, y, z) < math.cos(math.radians(.03)) or abs(.5 * 2 ** (d / 1950) / 1e6 / f["d"] - 1) > .007: bad.append(f"facts: row {i} is another galaxy")
    shots = json.loads((OUT / "photos.json").read_text(encoding="utf-8")); discs = json.loads((OUT / "own/list.json").read_text(encoding="utf-8"))
    if {q[0] for q in shots.values()} != {f.name for f in (OUT / "photos").iterdir()} or not all(len(q) == 5 and all(q) for q in shots.values()): bad.append("photos.json: a picture, an author or a licence is missing")
    if {k + ".webp" for k in discs} != {f.name for f in (OUT / "own").glob("*.webp")} or not set(discs) <= set(shots): bad.append("own/list.json: discs, or their authors")
    # Measured: Virgo is the crowd it is, and nothing stands inside our Galaxy.
    near = virgo = 0; c = way(187.7, 12.4)
    for i in range(1, n):
        x, y, z, d = struct.unpack("<3hH", b[16 + i * 12:][:8]); mpc = .5 * 2 ** (d / 1950) / 1e6; near += mpc < .03
        virgo += 14 < mpc < 20 and (x * c[0] + y * c[1] + z * c[2]) / 32767 > math.cos(math.radians(8))
    if near: bad.append(f"{near} inside the Galaxy")
    if virgo < 150: bad.append(f"only {virgo} galaxies in Virgo")
    if n < 40000: bad.append(f"only {n} galaxies")
    print("\n".join(bad) or f"{n} galaxies, {virgo} in Virgo: ok"); return 1 if bad else 0


if __name__ == "__main__":
    if "--names" in sys.argv: sys.exit(listed(json.loads((OUT / "galaxies.json").read_text(encoding="utf-8"))["measured"]))      # galaxies.json alone, without the raw tables
    if "--check" in sys.argv: sys.exit(check())
    if "--raw" not in sys.argv: sys.exit(__doc__)
    make(Path(sys.argv[sys.argv.index("--raw") + 1]))
