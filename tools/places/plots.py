"""Pieces of land as a satellite sees them, for examples/planet/Scars.h (docs/places.md): python3 tools/places/plots.py CACHE [id ...]

Sentinel-2 L2A of the open bucket sentinel-cogs gives the colour, 10 m; ESA WorldCover 2021 what grows there; the open terrain tiles the
slopes. The light of that day is taken out: a slope turned from the sun is brightened by what it lacks, ground in shadow gets the colour of
its own kind nearby. OUT: examples/world/plots/<id>.webp, four squares, as Scars.h describes. Needs numpy, scipy, rasterio, pillow.
"""
import json
import math
import os
import re
import sys
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from io import BytesIO
from pathlib import Path

os.environ.setdefault("GDAL_DISABLE_READDIR_ON_OPEN", "EMPTY_DIR")
import numpy as np
import rasterio
from PIL import Image, ImageDraw
from rasterio.transform import rowcol
from rasterio.warp import transform
from rasterio.windows import Window
from scipy.ndimage import binary_closing, binary_dilation, distance_transform_edt, gaussian_filter, label, map_coordinates, minimum_filter, uniform_filter

ROOT = Path(__file__).resolve().parents[2]
S2, COVER, TERRAIN = "https://sentinel-cogs.s3.us-west-2.amazonaws.com/", "https://esa-worldcover.s3.eu-central-1.amazonaws.com/v200/2021/map/", "https://s3.amazonaws.com/elevation-tiles-prod/terrarium/"
R = 6371000
# id: dots a side, the scene (tile/year/month/name). Chosen by eye: no cloud, high sun, the season the place is known by.
SCENES = {
    "lituya": (1024, "8/V/LL/2026/9/S2B_8VLL_20260925_0_L2A"),
    "pointreyes": (640, "10/S/EH/2026/7/S2A_10SEH_20260714_0_L2A"),
    "gekhasar": (1024, "38/T/ML/2026/8/S2C_38TML_20260823_0_L2A"),
    "tepehan": (320, "37/S/BA/2025/5/S2B_37SBA_20250524_0_L2A"),
    "rikuzentakata": (640, "54/S/WJ/2025/7/S2C_54SWJ_20250725_0_L2A"),
    "cruces": (1024, "18/H/XB/2026/1/S2B_18HXB_20260107_0_L2A"),
    "huashan": (1024, "49/S/CU/2026/10/S2A_49SCU_20261006_1_L2A"),
    "chernobyl": (768, "35/U/QT/2026/8/S2B_35UQT_20260822_0_L2A"),
    "fukushima": (320, "54/S/WG/2026/5/S2C_54SWG_20260518_0_L2A"),
    "beirut": (320, "36/S/YC/2025/8/S2B_36SYC_20250812_0_L2A"),
    "vajont": (640, "32/T/QS/2025/8/S2A_32TQS_20250812_0_L2A"),
    "banqiao": (480, "49/S/GS/2025/10/S2B_49SGS_20251028_0_L2A"),
    "moynaq": (320, "40/T/FP/2026/8/S2B_40TFP_20260823_0_L2A"),
    "bhopal": (96, "43/Q/GF/2025/12/S2A_43QGF_20251213_0_L2A"),
    "helens": (1280, "10/T/ES/2022/9/S2B_10TES_20220909_0_L2A"),
    "krakatoa": (1024, "48/M/WU/2025/8/S2B_48MWU_20250826_0_L2A"),
    "tambora": (1024, "50/L/PR/2023/7/S2A_50LPR_20230718_0_L2A"),
    "pelee": (1024, "20/P/PB/2024/3/S2B_20PPB_20240328_0_L2A"),
    "santorini": (1280, "35/S/LA/2024/6/S2A_35SLA_20240605_0_L2A"),
    "armero": (896, "18/N/WL/2024/8/S2A_18NWL_20240815_0_L2A"),
    "nyos": (768, "32/N/PN/2024/12/S2B_32NPN_20241216_0_L2A"),
    "vredefort": (1024, "35/J/NL/2024/3/S2A_35JNL_20240319_0_L2A"),
    "tunguska": (1024, "47/V/PH/2024/7/S2A_47VPH_20240707_0_L2A"),
    "kilauea": (640, "5/Q/KB/2025/1/S2C_5QKB_20250121_0_L2A"),
    "etna": (1024, "33/S/VB/2026/7/S2C_33SVB_20260720_0_L2A"),
    "stromboli": (512, "33/S/WC/2026/7/S2C_33SWC_20260720_0_L2A"),
    "nyiragongo": (704, "35/M/QU/2023/7/S2B_35MQU_20230721_0_L2A"),
    "masaya": (512, "16/P/EU/2026/2/S2B_16PEU_20260206_0_L2A"),
    "erta-ale": (512, "37/P/FR/2025/1/S2A_37PFR_20250117_0_L2A"),
    "chelyabinsk": (640, "41/U/LA/2023/2/S2A_41ULA_20230208_0_L2A"),
}

# A later day round the middle: scene and metres. Its ground is younger than the open heights and the cover of 2021, so neither is asked there.
LATER = {"krakatoa": ("48/M/WU/2026/9/S2B_48MWU_20260920_0_L2A", 1750)}

# Near infrared of a needle and of a broad leaf in the scene, where it is not .2 and .32.
BROAD = {"lituya": (.18, .28)}

# Where the open heights are a guess across water: outlines in shares of the plot. Bare ground there rises gently from the shore.
FLAT = {"lituya": [(.58, .43), (.62, .40), (.69, .38), (.74, .42), (.79, .47), (.79, .52), (.70, .50), (.62, .45)]}


def table():
    """Middle and half a side of every plot, from Plots.h."""
    text = (ROOT / "examples/planet/Plots.h").read_text("utf-8")
    return {m[0]: tuple(map(float, m[1:])) for m in re.findall(r'\{"([a-z0-9-]+)",(-?[\d.]+),(-?[\d.]+),([\d.]+)(?:,true)?\}', text)}


def get(url):
    with urllib.request.urlopen(url, timeout=60) as r:
        return r.read()


def grid(lat, lon, half, n):
    """Latitude and longitude of every dot: the plane that touches the globe at the middle, as Scars::paint() has it."""
    s = (np.arange(n) + .5) / n * 2 - 1
    x, y = np.meshgrid(s * half / R, -s * half / R)
    la, lo = math.radians(lat), math.radians(lon)
    up = np.array([math.cos(la) * math.cos(lo), math.cos(la) * math.sin(lo), math.sin(la)])
    east = np.array([-math.sin(lo), math.cos(lo), 0])
    north = np.cross(up, east)
    d = x[..., None] * east + y[..., None] * north + np.sqrt(1 - x * x - y * y)[..., None] * up
    return np.degrees(np.arcsin(d[..., 2])), np.degrees(np.arctan2(d[..., 1], d[..., 0]))


def read(url, lats, lons, order=1):
    """A raster at those places."""
    with rasterio.open("/vsicurl/" + url) as f:
        xs, ys = transform("EPSG:4326", f.crs, lons.ravel(), lats.ravel())
        inv = ~f.transform
        c, r = inv * (np.array(xs), np.array(ys))
        c0, r0, c1, r1 = max(int(c.min()) - 2, 0), max(int(r.min()) - 2, 0), min(int(c.max()) + 3, f.width), min(int(r.max()) + 3, f.height)
        a = f.read(1, window=Window(c0, r0, c1 - c0, r1 - r0)).astype(np.float32)
    return map_coordinates(a, [r - r0 - .5, c - c0 - .5], order=order, mode="nearest").reshape(lats.shape)


def cover(lats, lons):
    la, lo = math.floor(lats.min() / 3) * 3, math.floor(lons.min() / 3) * 3
    out = np.zeros(lats.shape)
    for a in range(la, math.floor(lats.max() / 3) * 3 + 1, 3):
        for o in range(lo, math.floor(lons.max() / 3) * 3 + 1, 3):
            name = f"{'N' if a >= 0 else 'S'}{abs(a):02d}{'E' if o >= 0 else 'W'}{abs(o):03d}"
            m = (lats >= a) & (lats < a + 3) & (lons >= o) & (lons < o + 3)
            if m.any():
                out[m] = read(COVER + f"ESA_WorldCover_10m_2021_v200_{name}_Map.tif", lats, lons, 0)[m]
    return out


def heights(lats, lons, z, cache):
    n = 2 ** z
    x, y = (lons + 180) / 360 * n, (1 - np.arcsinh(np.tan(np.radians(lats))) / math.pi) / 2 * n
    x0, x1, y0, y1 = int(x.min() - .01), int(x.max() + .01), int(y.min() - .01), int(y.max() + .01)
    big = np.zeros(((y1 - y0 + 1) * 256, (x1 - x0 + 1) * 256), np.float32)

    def one(q):
        f = cache / f"{z}-{q[0]}-{q[1]}.png"
        if not f.exists():
            f.write_bytes(get(f"{TERRAIN}{z}/{q[0]}/{q[1]}.png"))
        a = np.asarray(Image.open(f).convert("RGB"), np.float32)
        big[(q[1] - y0) * 256:(q[1] - y0 + 1) * 256, (q[0] - x0) * 256:(q[0] - x0 + 1) * 256] = a[..., 0] * 256 + a[..., 1] + a[..., 2] / 256 - 32768
    with ThreadPoolExecutor(12) as t:
        list(t.map(one, [(i, j) for i in range(x0, x1 + 1) for j in range(y0, y1 + 1)]))
    return map_coordinates(big, [(y - y0) * 256 - .5, (x - x0) * 256 - .5], order=1, mode="nearest")


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def make(name, cache):
    n, scene = SCENES[name]
    lat, lon, half = table()[name]
    lats, lons = grid(lat, lon, half, n)
    base = S2 + "sentinel-s2-l2a-cogs/" + scene + "/"
    p = json.loads(get(base + scene.split("/")[-1] + ".json"))["properties"]
    with ThreadPoolExecutor(7) as t:
        bands = [t.submit(read, base + b + ".tif", lats, lons) for b in ("B04", "B03", "B02", "B08", "B11")]
        kind, high = t.submit(cover, lats, lons), t.submit(heights, lats, lons, 13, cache)
        bands = [b.result() * 1e-4 for b in bands]
        # A tenth is added to every band of a scene since 2022; some say it is still in them though it is not: then the dark ground lies under it.
        raised = .1 if not p.get("earthsearch:boa_offset_applied", True) and np.percentile(bands[0], 1) > .09 else 0
        red, green, blue, nir, swir = (np.clip(b - raised, 0, 1.2) for b in bands)
        kind, high = kind.result(), high.result()
    rgb = np.stack([red, green, blue], -1)
    # The light of that day: sun on the slope against sun on flat ground, a fifth of it from the sky.
    d = 2 * half / n
    gy, gx = np.gradient(gaussian_filter(high, 1), d)
    el, az = math.radians(p["view:sun_elevation"]), math.radians(p["view:sun_azimuth"])
    up = 1 / np.sqrt(1 + gx * gx + gy * gy)
    sun = np.clip((math.sin(el) - gx * math.cos(el) * math.sin(az) + gy * math.cos(el) * math.cos(az)) * up, 0, None)
    lit = (.2 * (1 + up) / 2 + .8 * sun / math.sin(el))
    water = (kind == 80) | ((green - nir) / (green + nir + 1e-3) > .15) & (swir < .06)
    veg = (nir - red) / (nir + red + 1e-3)
    ice = ((green - swir) / (green + swir + 1e-3) > .45) & (green > .25) & ~water
    fair = rgb / np.clip(lit, .35, 1.8)[..., None]
    # Shadow: dark for its kind. Its colour comes from lit ground of the same kind around.
    groups = np.where(water, 0, np.where(ice, 1, np.where(kind == 10, 2, np.where(veg > .45, 3, 4))))
    out = fair.copy()
    for g in range(1, 5):
        m = groups == g
        if not m.any():
            continue
        good = m & (lit > .55)
        light = fair.mean(-1)
        mid = np.median(light[good]) if good.any() else .05
        good &= light > .45 * mid
        w = gaussian_filter(good.astype(np.float32), 40) + 1e-4
        near = np.stack([gaussian_filter(np.where(good, fair[..., c], 0), 40) / w for c in range(3)], -1)
        near = np.where((w > .004)[..., None], near, np.median(fair[good], 0) if good.any() else .05)
        dark = m * np.maximum(smooth(.75, .4, lit), smooth(.6, .35, light / np.maximum(near.mean(-1), 1e-3)))
        out += (dark * m)[..., None] * (near * np.clip((light / np.maximum(gaussian_filter(np.where(m, light, 0), 6) / np.maximum(gaussian_filter(m.astype(np.float32), 6), 1e-3), 1e-3)), .7, 1.3)[..., None] - out)
    # Shade is lit by the sky: its blue is not the ground's.
    out[..., 2] = np.where(ice | water, out[..., 2], np.minimum(out[..., 2], .55 * out[..., 1] + .4 * out[..., 0]))
    out[..., 0] = np.where(ice | water, out[..., 0], np.minimum(out[..., 0], 1.5 * out[..., 1]))
    soft = lambda m, s=.8: gaussian_filter(m.astype(np.float32), s)
    trees = soft((kind == 10) & ~water) * .9
    grass = soft(((kind == 20) | (kind == 30) | (kind == 40) | (kind == 90) | (kind == 100)) & (veg > .3) & ~water) * .85
    snow = soft(ice)
    bare = soft((groups == 4)) * (1 - trees) * (1 - snow)
    # A broad leaf throws back twice the near infrared of a needle.
    broad = soft(smooth(*BROAD.get(name, (.2, .32)), gaussian_filter(nir / np.clip(lit, .35, 1.8), 1)) * (kind == 10))
    broad = np.clip(broad / np.maximum(soft(kind == 10), .05), 0, 1)
    steep = smooth(.35, .7, np.hypot(gx, gy))
    rock, sand = bare * (.25 + .75 * steep), bare * (1 - steep) * .7
    if name in LATER:
        late, far = LATER[name]
        r2, g2, b2, n2 = (gaussian_filter(read(S2 + "sentinel-s2-l2a-cogs/" + late + "/" + b + ".tif", lats, lons) * 1e-4, .5) for b in ("B04", "B03", "B02", "B08"))
        s = (np.arange(n) + .5) * d - half
        x, y = np.meshgrid(s, -s)
        near = np.hypot(x, y)
        w = smooth(far, far - 60, near)
        wet = n2 < .07
        parts, _ = label(~wet & (near < far))
        wet = parts != parts[n // 2, n // 2]                                    # clouds over the water are no land
        haze = [.6 * (np.median(v[(near < far) & wet]) - c) for v, c in zip((r2, g2, b2), (.012, .022, .03))]
        now = np.stack([np.clip(v - h, .008, 1) for v, h in zip((r2, g2, b2), haze)], -1)
        out = out + (now - out) * w[..., None]
        water = np.where(near < far, wet, water)
        for m in (trees, grass, snow, broad):
            m *= 1 - w
        w = w * soft(~wet, 1)
        now = np.clip(now.mean(-1, keepdims=True) + (now - now.mean(-1, keepdims=True)) * 1.3, 0, 1)
        lava = w * smooth(.016, .034, now[..., 0] - now[..., 1])
        rock, sand = rock * (1 - w) + w * (.25 + .7 * lava), sand * (1 - w) + w * (.7 - .65 * lava)
        high = np.where(near < far, 1, high)
    # The sea: water that joins into a large sheet at its level. Lakes stay in the picture.
    parts, many = label(binary_closing(water, iterations=1) | water)
    sea = np.zeros(water.shape, bool)
    for i in range(1, many + 1):
        m = parts == i
        if m.sum() * d * d > 3e6 and np.median(high[m]) < 40:      # the open heights stand on the ellipsoid here and there
            sea |= m
    holes, many = label(~sea)      # wakes, floes and boats are no land
    size = np.bincount(holes.ravel())
    sea |= (size[holes] * d * d < 4000) & ~sea
    deep = np.clip((distance_transform_edt(sea) * d - 15) * .25, 0, 60) / 60      # nobody measured it; no shore of a fjord is a lagoon
    sheet = Image.new("L", (n, n))
    if name in FLAT:
        ImageDraw.Draw(sheet).polygon([(x * n, y * n) for x, y in FLAT[name]], fill=1)
    far = distance_transform_edt(~sea) * d
    low = np.clip(2 + 1.5 * far, 0, 60) / 60      # the open heights set a mountain into the water here and there: no wall at a shore is steeper
    # That mountain goes on over the first metres of land, as far as the heights there join those in the water
    # and the land behind lies lower; where a real slope goes on up, the limit above is enough.
    false = sea & (high > 25)
    for _ in range(round(130 / d)):
        weigh = uniform_filter(false.astype(np.float32), 3); near = uniform_filter(np.where(false, high, 0), 3) / np.maximum(weigh, 1e-3)
        false |= ~sea & (far < 130) & (weigh > .05) & (high > 25) & (np.abs(high - near) < 25)
    false &= minimum_filter(np.where(sea | false, 1e4, high), 9) < high - 15
    low = np.where(binary_dilation(false, iterations=1) & ~sea, np.minimum(low, np.clip(2 + .3 * far, 0, 41) / 60), low)
    low = np.where(low < 1, low * .7, 1)      # what lies between is WebP's noise, not a limit
    low = np.where((np.asarray(sheet) > 0) & (kind != 10) & (kind != 20), np.minimum(np.clip(2 + .035 * far, 0, 50) / 60 * .7, low), low)
    sea = soft(sea, 1)
    broad = gaussian_filter(broad, 2)      # sharp edges of one square would leave WebP's noise in the others
    q = lambda *v: (np.clip(np.stack(v, -1), 0, 1) * 255 + .5).astype(np.uint8)
    sheet = np.concatenate([q(*np.moveaxis(np.sqrt(np.clip(out, 0, 1)), -1, 0)), q(trees, grass, rock), q(sand, snow, sea), q(broad, deep, soft(low, 1))])
    if "-v" in sys.argv:
        print(np.percentile((nir / np.clip(lit, .35, 1.8))[(kind == 10) & (lit > .7)], [5, 20, 40, 50, 60, 80, 95]))
    to = ROOT / "examples/world/plots" / (name + ".webp")
    Image.fromarray(sheet).save(to, quality=88, method=6)
    print(name, scene.split("/")[-1], f"{to.stat().st_size / 1e6:.2f} MB, trees {trees.mean():.2f}, grass {grass.mean():.2f}, rock {rock.mean():.2f}, sand {sand.mean():.2f}, snow {snow.mean():.2f}")


if __name__ == "__main__":
    folder = Path(sys.argv[1])
    folder.mkdir(parents=True, exist_ok=True)
    for i in [a for a in sys.argv[2:] if a[0] != "-"] or SCENES:
        make(i, folder)
