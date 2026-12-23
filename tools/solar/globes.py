#!/usr/bin/env python3
"""Maps of the solid round bodies of the Solar System for examples/atlas/orbit.js.

    python3 tools/solar/globes.py CACHE [--celestia CONTENT] [--out examples/solar] [id ...]

Takes the mosaics and height models of USGS Astrogeology (public domain) into CACHE, the moons of Uranus from
github.com/CelestiaProject/CelestiaContent (CC BY-SA 4.0), and writes
examples/solar/<id>/globe/ in the format of genesis_globe (docs/globe.md): globe.json, height.bin,
color.jpg, life.jpg, ground.jpg, clouds.jpg. What was measured and what is drawn is written in
globe.json (`relief`, `color`, `gap`) and repeated in the captions of examples/solar/bodies.json.
"""
import argparse, concurrent.futures as pool, json, math, os, pathlib, threading, urllib.request, zipfile, zlib
import numpy as np
from PIL import Image

Image.MAX_IMAGE_PIXELS = None
BASE = "https://asc-pds-services.s3.us-west-2.amazonaws.com/mosaic/"
HW, CW = 2048, 4096                      # width of the height map and of the colour map
ENC = "Enceladus/enceladus_cassini_iss_shapemodel_bland_2019/enceladus_2019pm_topography.tif"

# radius km, gravity g, albedo, colour of a grey mosaic (linear, relative), height model, mosaic,
# ground: soil and rock for the drawn detail; `drop`: metres of drawn large-scale relief where none is measured
BODIES = {
    "mercury": dict(name="Mercury", km=2439.4, g=.378, albedo=.14, tint=(1.06, 1.0, .90), sat=.12, dem="Mercury_Messenger_USGS_DEM_Global_665m_v2.tif", map="Mercury_MESSENGER_ClrMosaic_global_665m_v3.tif", au=.387, craters=1),
    "moon": dict(name="Moon", km=1737.4, g=.166, albedo=.12, tint=(1.06, 1.0, .90), dem="Lunar_LRO_LOLA_Global_LDEM_118m_Mar2014.tif", map="Lunar_LRO_LROC-WAC_Mosaic_global_100m_June2013.tif", au=1, craters=1),
    "io": dict(name="Io", km=1821.5, g=.183, albedo=.63, tint=(1.10, .97, .86), sat=.95, map="Io_GalileoSSI-Voyager_Global_Mosaic_ClrMerge_1km.tif", au=5.2, craters=0),
    "europa": dict(name="Europa", km=1560.8, g=.134, albedo=.67, tint=(1.07, 1.0, .88), map="Europa_Voyager_GalileoSSI_global_mosaic_500m.tif", au=5.2, craters=0, ice=1, rust=1),
    "ganymede": dict(name="Ganymede", km=2631.2, g=.146, albedo=.43, tint=(1.04, .99, .95), sat=.5, map="Ganymede_Voyager_GalileoSSI_Global_ClrMosaic_1435m.tif", au=5.2, craters=.6, ice=1),
    "callisto": dict(name="Callisto", km=2410.3, g=.126, albedo=.17, tint=(1.10, 1.0, .86), map="Callisto_Voyager_GalileoSSI_global_mosaic_1km.tif", au=5.2, craters=1),
    "mimas": dict(name="Mimas", km=198.2, g=.0065, albedo=.96, tint=(1.0, 1.0, .99), map="Mimas/Cassini_DLR_Mimas.zip!Cassini_DLR/MI_170630_DLR_basemap.tif", au=9.55, craters=1, ice=1),
    "enceladus": dict(name="Enceladus", km=252.1, g=.0115, albedo=1.38, tint=(.98, 1.0, 1.02), dem=ENC, map="Enceladus_Cassini_mosaic_global_110m.tif", au=9.55, craters=.3, ice=1),
    "tethys": dict(name="Tethys", km=531.1, g=.0149, albedo=1.23, tint=(1.01, 1.0, .97), map="Tethys_Cassini_mosaic_global_293m.tif", au=9.55, craters=1, ice=1),
    "dione": dict(name="Dione", km=561.4, g=.0237, albedo=1.0, tint=(1.01, 1.0, .97), map="Dione_Cassini_Voyager_mosaic_global_154m.tif", au=9.55, craters=1, ice=1),
    "rhea": dict(name="Rhea", km=763.5, g=.027, albedo=.95, tint=(1.03, 1.0, .95), map="Rhea_Cassini_Voyager_mosaic_global_417m.tif", au=9.55, craters=1, ice=1),
    "titan": dict(name="Titan", km=2574.7, g=.138, albedo=.22, tint=(1.35, 1.0, .55), map="Titan_ISS_P19658_Mosaic_Global_4km.tif", au=9.55, craters=0, air="titan"),
    "iapetus": dict(name="Iapetus", km=734.3, g=.0228, albedo=.4, tint=(1.08, 1.0, .88), map="Iapetus_Cassini_Voyager_mosaic_global_783m.tif", au=9.55, craters=1, ice=.6),
    "triton": dict(name="Triton", km=1353.4, g=.0794, albedo=.72, tint=(1.05, .99, .97), sat=.16, map="Triton_Voyager2_ClrMosaic_GlobalFill_600m.tif", au=30.1, craters=.1, ice=1),
    "pluto": dict(name="Pluto", km=1188.3, g=.063, albedo=.52, tint=(1.17, 1.0, .78), dem="Pluto_NewHorizons_Global_DEM_300m_Jul2017_16bit.tif", map="Pluto_NewHorizons_Global_Mosaic_300m_Jul2017_8bit.tif", au=39.5, craters=.6, ice=1),
    "charon": dict(name="Charon", km=606.0, g=.029, albedo=.37, tint=(1.03, 1.0, .95), dem="Charon_NewHorizons_Global_DEM_300m_Jul2017_16bit.tif", map="Charon_NewHorizons_Global_Mosaic_300m_Jul2017_8bit.tif", au=39.5, craters=1, ice=.6),
    "miranda": dict(name="Miranda", km=235.8, g=.0079, albedo=.32, tint=(1.01, 1.0, .97), map="celestia:hires/miranda.jpg", au=19.2, craters=1, ice=.8),
    "ariel": dict(name="Ariel", km=578.9, g=.0254, albedo=.53, tint=(1.03, 1.0, .95), map="celestia:hires/ariel.jpg", au=19.2, craters=.7, ice=.8),
    "umbriel": dict(name="Umbriel", km=584.7, g=.0204, albedo=.26, tint=(1.01, 1.0, .97), map="celestia:medres/umbriel.jpg", au=19.2, craters=1, ice=.5),
    "titania": dict(name="Titania", km=788.9, g=.0378, albedo=.35, tint=(1.05, 1.0, .92), map="celestia:medres/titania.jpg", au=19.2, craters=1, ice=.6),
    "oberon": dict(name="Oberon", km=761.4, g=.0365, albedo=.31, tint=(1.07, 1.0, .90), map="celestia:medres/oberon.jpg", au=19.2, craters=1, ice=.6),
    "ceres": dict(name="Ceres", km=469.7, g=.029, albedo=.09, tint=(1.0, 1.0, .97), dem="Ceres_Dawn_FC_HAMO_DTM_DLR_Global_60ppd_Oct2016.tif", map="Ceres_Dawn_FC_DLR_global_20ppd_Oct2015.tif", au=2.77, craters=1),
}


class Tif:
    """An uncompressed strip GeoTIFF, on disk or, for the lunar giants, row by row over HTTP."""
    def __init__(self, cache, key):
        import rasterio
        self.path, self.url = cache / pathlib.PurePath(key).name, BASE + key
        if "!" in key:                                       # a mosaic inside an archive
            archive, inner = key.split("!"); z = cache / pathlib.PurePath(archive).name
            if not z.exists(): urllib.request.urlretrieve(BASE + archive, z)
            if not self.path.exists():
                with zipfile.ZipFile(z) as f: self.path.write_bytes(f.read(inner))
        remote = "LRO" in key and not self.path.exists()
        if not remote and not self.path.exists():
            tmp = self.path.with_suffix(".part"); urllib.request.urlretrieve(self.url, tmp); tmp.rename(self.path)
        src = str(self.path)
        if remote:
            os.environ.setdefault("GDAL_DISABLE_READDIR_ON_OPEN", "EMPTY_DIR")
            os.environ.setdefault("CPL_VSIL_CURL_ALLOWED_EXTENSIONS", ".tif")
            ca = os.environ.get("SSL_CERT_FILE") or os.environ.get("REQUESTS_CA_BUNDLE")
            if ca: os.environ.setdefault("CURL_CA_BUNDLE", ca)
            src = "/vsicurl/" + self.url
        self.src, self.remote = src, remote
        with rasterio.open(src) as d:
            self.w, self.h, self.n, self.nodata = d.width, d.height, d.count, d.nodata
            self.scale = d.scales[0] if d.dtypes[0] != "uint8" else 1
            r = d.crs.to_dict()["R"]; x0 = d.bounds.left
            self.left = (d.crs.to_dict()["lon_0"] + math.degrees(x0 / r)) % 360     # east longitude of the left edge

    def reduced(self, w):
        """Area average on a w x w/2 grid that starts at 180 W; pixels without data are NaN."""
        import rasterio
        from rasterio.windows import Window
        h = w // 2; out = np.zeros((h, w, self.n), np.float64); cnt = np.zeros((h, w), np.float64)
        rows = np.linspace(0, self.h, h + 1).astype(int); cols = np.linspace(0, self.w, w + 1).astype(int)[:-1]
        local = threading.local()

        def band(y):
            if not hasattr(local, "d"): local.d = rasterio.open(self.src)
            a, b = rows[y], max(rows[y] + 1, rows[y + 1])
            pick = [(a, b - a)] if not self.remote else [(int(a + (b - a) * (k + .5) / 3), 1) for k in range(3)]
            s, c = np.zeros((self.n, w)), np.zeros(w)
            for y0, k in pick:
                p = local.d.read(window=Window(0, y0, self.w, k)).astype(np.float32); ok = np.abs(p[0]) < 1e30
                if self.nodata is not None: ok &= ~np.all(p == np.float32(self.nodata), 0)
                s += np.add.reduceat(np.where(ok, p, 0).sum(1), cols, 1); c += np.add.reduceat(ok.sum(0), cols)
            return y, s.T, c
        with pool.ThreadPoolExecutor(24 if self.remote else 4) as ex:
            for y, s, c in ex.map(band, range(h)): out[y], cnt[y] = s, c
        out = np.where(cnt[..., None] > 0, out / np.maximum(cnt, 1)[..., None], np.nan)
        return np.roll(out, round((self.left + 180) % 360 / 360 * w), 1) * self.scale


def voyager(path, w):
    """A map of a moon of Uranus from CelestiaContent. Its north is the pole of the spin; the names on the maps go by
    the IAU north, the other one, so the map is turned over. The plain half that nobody has seen becomes NaN."""
    v = np.asarray(Image.open(path).convert("L")).astype(np.float64)[::-1, ::-1]; h0, w0 = v.shape
    plain = np.bincount(v.astype(int)[:h0 // 3].ravel()).argmax(); hole = np.zeros_like(v, bool); near = np.abs(v - plain) <= 1.5
    box = lambda m, r: np.asarray(Image.fromarray(np.uint8(m * 255)).resize((w0 // r, h0 // r), Image.BOX).resize((w0, h0), Image.BILINEAR)) / 255.
    hole = box(near, 16) > .97; hole = box(hole, 8) > .02; v = np.where(hole, np.nan, v)
    im = np.asarray(Image.fromarray(np.where(hole, plain, v).astype(np.float32)).resize((w, w // 2), Image.BICUBIC)); hole = np.asarray(Image.fromarray(hole).resize((w, w // 2)))
    return np.where(hole, np.nan, im)[..., None]


def drawn(shape, seed):
    """Soft blotches over the globe, without a seam: tone for ground that nobody has seen."""
    from scipy.ndimage import map_coordinates
    h, w = shape; a = np.pi / 2 - (np.arange(h) + .5) / h * np.pi; o = (np.arange(w) + .5) / w * 2 * np.pi; g = np.random.default_rng(seed); out = np.zeros(shape)
    d = np.stack([np.cos(a)[:, None] * np.cos(o), np.sin(a)[:, None] * np.ones(w), np.cos(a)[:, None] * np.sin(o)])
    for k in range(6): n = 5 * 2 ** k; out += map_coordinates(g.normal(size=(64,) * 3), d * n / 2 + 100, order=1, mode="wrap") * .72 ** k
    return out / out.std()


def filled(a):
    """Pixels nobody saw take the mean of their surroundings, from fine to coarse; returns the share of the globe."""
    hole = np.isnan(a[..., 0]); lat = np.cos((np.arange(a.shape[0]) + .5) / a.shape[0] * np.pi - np.pi / 2)
    share = float((hole * lat[:, None]).sum() / (lat.sum() * a.shape[1]))
    if not hole.any(): return a, 0.
    levels = [(np.where(hole[..., None], 0, a), (~hole).astype(float))]
    while levels[-1][1].shape[0] > 2:
        v, c = levels[-1]; h, w = c.shape
        q = lambda x: x.reshape(h // 2, 2, w // 2, 2, *x.shape[2:]).sum((1, 3))
        c2 = q(c); v2 = q(v * c[..., None]) / np.maximum(c2, 1e-9)[..., None]; levels.append((v2, np.minimum(c2, 1)))
    v = levels[-1][0]
    for lo in reversed(levels[:-1]):
        h, w = lo[1].shape; up = np.stack([np.asarray(Image.fromarray(np.pad(v[..., i], ((0, 0), (1, 1)), "wrap").astype(np.float32)).resize((w + 4, h), Image.BICUBIC))[:, 2:-2] for i in range(v.shape[2])], -1)
        k = lo[1][..., None]; v = lo[0] * k + up * (1 - k)
    return v, share


def round_poles(a):
    """Near a pole a map pixel is narrower than what was seen: drop waves along the row that are shorter than a pixel of the equator."""
    h, w = a.shape[:2]; f = np.fft.rfft(a, axis=1); k = np.arange(f.shape[1])
    cut = np.maximum(np.sin((np.arange(h) + .5) / h * np.pi) * w / 2, 2)[:, None]; gain = np.where(cut > w * .48, 1, np.exp(-(k / cut) ** 2 * .7))
    return np.fft.irfft(f * gain[..., None], w, axis=1)


def encode(z):
    """height.bin: metres / 2 above zero, differences along a row, zigzag, low bytes then high bytes, zlib."""
    v = np.clip(np.rint(np.maximum(z / 2, 1)), 1, 32767).astype(np.int64); d = np.diff(v, axis=1, prepend=0)
    q = (((d << 1) ^ (d >> 63)) & 0xffff).astype(np.uint16).ravel()
    return zlib.compress((q & 255).astype(np.uint8).tobytes() + (q >> 8).astype(np.uint8).tobytes(), 9)


def smooth(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


def make(key, cache, out):
    b = BODIES[key]; to = out / key / "globe"; to.mkdir(parents=True, exist_ok=True)
    own = b["map"].startswith("celestia:"); a = voyager(CELESTIA / "textures" / b["map"][9:], CW) if own else Tif(cache, b["map"]).reduced(CW)
    hole = np.isnan(a[..., 0]); a, gap = filled(a)
    if own:                                               # these maps keep the true, weak contrast: a little more for the eye, and the unseen half gets quiet blotches
        m, sd = a[~hole].mean(), a[~hole].std(); a = m + (a - m) * 1.7 + (hole * drawn(hole.shape, len(key)) * sd * .6)[..., None]
    a = np.clip(round_poles(a) / 255, 0, 1) ** 1.9                          # mosaics are stretched for the eye
    Y = a @ [.3, .59, .11] if a.shape[2] == 3 else a[..., 0]
    lat = np.cos((np.arange(CW // 2) + .5) / (CW // 2) * np.pi - np.pi / 2); w = lat[:, None] / (lat.sum() * CW)
    if a.shape[2] == 3: a = Y[..., None] + (a - Y[..., None]) * b["sat"]           # colour mosaics are stretched too: closer to what an eye would see
    a = a * np.array(b["tint"])
    if b.get("rust"):                                                             # Europa: the cracks are brown, the plains are white ice
        k = 1 - smooth(.45, 1.15, Y / (Y * w).sum())[..., None]; a = a * (1 - k * np.array([.02, .16, .32]))
    if key == "iapetus": k = 1 - smooth(.35, 1.0, Y / (Y * w).sum())[..., None]; a = a * (1 + k * np.array([.10, -.08, -.22]))
    # A camera sets its exposure for the body: dark worlds are shown lighter than they are.
    goal = .13 + .30 * min(1, b["albedo"]); a = a * goal / (Y * w).sum(); a = np.clip(a, .004, .86 + .1 * np.tanh(a - .86))
    Image.fromarray(np.uint8(np.sqrt(a) * 255 + .5)).save(to / "color.jpg", quality=86, optimize=True, progressive=True)
    if "dem" in b:
        z, zgap = filled(Tif(cache, b["dem"]).reduced(HW)); z = round_poles(z)[..., 0]; lo = float(z.min()); lift = -lo + 100
    else: z, zgap, lift = np.zeros((HW // 2, HW)), 1., 1000.
    (to / "height.bin").write_bytes(encode(z + lift))
    mean = (a * w[..., None]).sum((0, 1)); half = (HW // 4, HW // 2)
    flat = lambda c: Image.fromarray(np.full((*half, 3), c, np.uint8))
    flat((0, 0, round(255 * .18 * b.get("ice", 0)))).save(to / "life.jpg", quality=90)       # ice: smooth ground, fewer stones
    flat((25 if not b.get("ice") else 0, 128, 128)).save(to / "ground.jpg", quality=90)
    flat((0, 0, 0)).save(to / "clouds.jpg", quality=90)
    c = [round(float(v), 4) for v in mean]; titan = b.get("air") == "titan"
    air = {"rayleighPermille": 0, "rayleighHeightM": 8000, "miePermille": 0, "mieHeightM": 1200, "mieTint": [1000, 1000, 1000], "ground": [0, 0, 0]}
    if titan: air = {"rayleighPermille": 2800, "rayleighHeightM": 21000, "miePermille": 9000, "mieHeightM": 60000, "mieTint": [1000, 640, 260], "ground": [150, 88, 30]}
    g = {"schema": 1, "name": b["name"], "seed": sum(map(ord, key)) * 7919, "width": HW, "radiusKm": b["km"], "gravityG": b["g"], "dayHours": 24, "tiltDeg": 0, "locked": False, "rocky": True,
         "stage": "none", "climate": "titan" if titan else "airless", "surfaceC": -179 if titan else 0, "pressurePa": 146700 if titan else 0, "heightM": [round(float((z + lift).min())), round(float((z + lift).max()))], "liftM": round(lift), "warmC": [0, 1],
         "relief": "measured" if "dem" in b else "drawn", "color": "measured", "gap": round(gap, 4), "reliefGap": round(zgap, 4), "plates": False, "sea": "none", "overcast": titan, "cratered": b["craters"] > 0, "craters": b["craters"], "rainMm": 0,
         "shares": {"ocean": 0, "ice": 0, "cloud": 0, "trees": 0}, "ground": {"kind": "ice" if b.get("ice") else "regolith", "soil": c, "rock": [round(v * .9, 4) for v in c], "sand": c},
         "plants": {"canopy": None, "ground": None, "aquatic": None}, "star": {"temperatureK": 5772, "color": [1, 1, 1], "radiusRad": round(.00465 / b["au"], 6), "fluxEarth": round(1 / b["au"] ** 2, 5)}, "air": air}
    if key == "io": g["volcanic"] = True                                                    # loads the set lava of Macro.h
    if titan: g["deckColor"] = [.80, .52, .20]; g["deckMarks"] = 0; g["deckAltM"] = 200000
    (to / "globe.json").write_text(json.dumps(g, ensure_ascii=False) + "\n", encoding="utf-8")
    return f"{key}: unseen {gap:.1%}, relief {'gap %.1f%%' % (100 * zgap) if 'dem' in b else 'drawn'} {g['heightM']}, {sum(f.stat().st_size for f in to.iterdir()) / 1e6:.1f} MB"


if __name__ == "__main__":
    p = argparse.ArgumentParser(); p.add_argument("cache", type=pathlib.Path); p.add_argument("--out", type=pathlib.Path, default=pathlib.Path("examples/solar")); p.add_argument("--celestia", type=pathlib.Path, help="a checkout of CelestiaContent, for the moons of Uranus"); p.add_argument("ids", nargs="*")
    o = p.parse_args(); CELESTIA = o.celestia; o.cache.mkdir(parents=True, exist_ok=True)
    for k in o.ids or BODIES: print(make(k, o.cache, o.out), flush=True)
