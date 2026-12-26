"""genesis_evolution: a planet from the disc it was born in to the death of its star, as data for the
time slider of the atlas (examples/atlas/time.js, docs/planet-time.md).

    python3 examples/evolution.py --bin BUILD --out atlas            # every planet of a finished atlas
    python3 examples/evolution.py --bin BUILD --out atlas earth mars # the named folders

examples/atlas.py calls it for every planet with a globe. It writes <planet>/evolution/:

    evolution.json   frames (age, climate, air, water, star, colours, which map), events, the chances
                     of life by age, the scale of the slider
    maps.jpg         one cell of 1024 x 256 per map: left red trees, green grass, blue ice; right red
                     thick cloud, green cirrus, blue loose sand

Where a frame comes from is written in it (`from`):

    model    the plugin's `exoplanet` method at that age (`atAgeGyr`) and `genesis_globe` for the maps,
             from 10 million years after birth to the end of the star's main sequence, 20 Gyr at most
    rocks    Earth's own record where the model is known to miss it: global glaciations
    papers   what the model does not cover: birth in the disc, the magma ocean and its steam (Hamano
             et al. 2013), the red giant (Schroeder & Smith 2008, scaled by the star's lifetime)

Assumptions: continents and mountains stay where they are today, because nobody can compute where they
were on another planet and Earth's own are unknown for most of its past; the sea level follows the
model's share of ocean. An unknown moment of birth is taken as 50 million years for the final assembly
(10 million around a red dwarf, where orbits are short). Air and temperature derived for other ages
are shifted by what the same model misses today, while the climate stays of today's kind; so are
Earth's forests, grass and ice, which satellites have mapped.
"""
import argparse
import concurrent.futures as cf
import json
import math
import os
import re
import shutil
import subprocess
import tempfile
import zlib
from pathlib import Path

os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")        # the ages already share the cores
import numpy as np
from PIL import Image

import drift

HERE = Path(__file__).resolve().parent
EXE = ".exe" if os.name == "nt" else ""
W, H = 512, 256
STEP = 0.5            # Gyr between frames; the changes of climate between them are found by bisection
LAST = 20.0           # the model's last age, Gyr
SUN_GYR = 4.57
TIP = 1.217           # the tip of the red giant branch over the main sequence: 12.17 / 10.0 Gyr
STAGES = ["none", "subsurface", "microbial", "plants", "animals"]

# What is known from rocks, craters and other papers. `t`: Gyr after birth; for the past of the Solar
# System `ago` in Gyr before today. The words live in examples/atlas/time.js under the same id.
# `moves`: told only where the continents move.
PLATES = {"cite": "Cao et al. 2024, Geoscience Frontiers 15, 101922", "url": "https://doi.org/10.1016/j.gsf.2024.101922"}
FACTS = {
    "earth": [
        {"id": "moon", "ago": 4.51, "cite": "Barboni et al. 2017, Science Advances 3, e1602365", "url": "https://pmc.ncbi.nlm.nih.gov/articles/PMC5226643"},
        {"id": "zircon", "ago": 4.4, "cite": "Wilde et al. 2001, Nature 409, 175", "url": "https://www.nature.com/articles/35051550"},
        {"id": "stromatolites", "ago": 3.48, "cite": "Djokic et al. 2017, Nature Communications 8, 15263", "url": "https://www.nature.com/articles/ncomms15263"},
        {"id": "snowball0", "ago": 2.4, "cite": "Hoffman et al. 2017, Science Advances 3, e1600983", "url": "https://pmc.ncbi.nlm.nih.gov/articles/PMC5677351"},
        {"id": "oxygen", "ago": 2.22, "cite": "Poulton et al. 2021, Nature 592, 232", "url": "https://www.nature.com/articles/s41586-021-03393-7"},
        {"id": "snowball1", "ago": 0.69, "cite": "Hoffman et al. 2017, Science Advances 3, e1600983", "url": "https://pmc.ncbi.nlm.nih.gov/articles/PMC5677351"},
        {"id": "snowball2", "ago": 0.6365, "cite": "Hoffman et al. 2017, Science Advances 3, e1600983", "url": "https://pmc.ncbi.nlm.nih.gov/articles/PMC5677351"},
        {"id": "animals", "ago": 0.558, "cite": "Bobrovskiy et al. 2018, Science 361, 1246"},
        {"id": "landplants", "ago": 0.47, "cite": "Rubinstein et al. 2010, New Phytologist 188, 365", "url": "https://ui.adsabs.harvard.edu/abs/2010NewPh.188..365R"},
        {"id": "columbia", "ago": 1.6, "moves": True, **PLATES},
        {"id": "rodinia", "ago": 0.9, "moves": True, **PLATES},
        {"id": "gondwana", "ago": 0.54, "moves": True, **PLATES},
        {"id": "oldPangaea", "ago": 0.3, "moves": True, **PLATES},
        {"id": "greatDying", "ago": 0.2519, "cite": "Burgess, Bowring & Shen 2014, PNAS 111, 3316", "url": "https://doi.org/10.1073/pnas.1317692111"},
        {"id": "atlantic", "ago": 0.17, "moves": True, **PLATES},
        {"id": "jurassic", "ago": 0.152, "cite": "Trujillo & Kowallis 2015, Geology of the Intermountain West 2, 1"},
        {"id": "lastDinosaurs", "ago": 0.067, "cite": "Renne et al. 2013, Science 339, 684; Horner, Goodwin & Myhrvold 2011, PLoS ONE 6, e16574", "url": "https://doi.org/10.1126/science.1230492"},
        {"id": "pangaea", "ago": -0.25, "cite": "Farnsworth et al. 2023, Nature Geoscience 16, 901", "url": "https://www.nature.com/articles/s41561-023-01259-3"},
    ],
    "mars": [{"id": "valleys", "ago": 3.7, "cite": "Fassett & Head 2008, Icarus 195, 61"}],
    "venus": [{"id": "venusSea", "ago": 4.2, "cite": "Turbet et al. 2021, Nature 598, 276; Way & Del Genio 2020, JGR Planets 125, e2019JE006276", "url": "https://arxiv.org/abs/2110.08801"}],
}
# Global ice in Earth's record, Gyr ago (from, to). The length of the oldest one is not known: a mark of 20 Myr.
SNOWBALLS = [(2.41, 2.39), (0.717, 0.659), (0.640, 0.635)]
LAND_PLANTS_AGO = 0.47
EARTH_LIFE = {"life": 3.48, "oxygen": 2.22, "animals": 0.558}
CITES = {
    "disc": {"cite": "Mamajek 2009, AIP Conf. Proc. 1158, 3", "url": "https://arxiv.org/abs/0906.5011"},
    "melt": {"cite": "Hamano, Abe & Genda 2013, Nature 497, 607", "url": "https://www.nature.com/articles/nature12163"},
    "giant": {"cite": "Schroeder & Smith 2008, MNRAS 386, 155", "url": "https://arxiv.org/abs/0801.4031"},
    "mars": {"cite": "Dauphas & Pourmand 2011, Nature 473, 489", "url": "https://www.nature.com/articles/nature10077"},
    "c3": {"cite": "Lovelock & Whitfield 1982, Nature 296, 561; Graham et al. 2024, PSJ 5, 255", "url": "https://arxiv.org/abs/2409.10714"},
}


def smooth(a, b, v):
    t = min(1.0, max(0.0, (v - a) / (b - a)))
    return t * t * (3 - 2 * t)


# ---- heights: the coding of height.bin (examples/Globe.cpp) ----------------------------------------
def read_heights(path):
    raw = np.frombuffer(zlib.decompress(path.read_bytes()), np.uint8)
    n = raw.size // 2
    w = int(round(math.sqrt(2 * n)))
    zig = raw[:n].astype(np.int32) | raw[n:].astype(np.int32) << 8
    step = (zig >> 1) ^ -(zig & 1)
    v = np.cumsum(step.reshape(w // 2, w), axis=1).astype(np.int16).astype(np.float32)
    return np.where(v > 0, v * 2, v * 8)


def write_heights(path, z):
    v = np.clip(np.round(np.where(z > 0, np.maximum(z / 2, 1), z / 8)), -32768, 32767).astype(np.int32)
    d = np.diff(v, axis=1, prepend=0).astype(np.int16).astype(np.int32)
    zig = ((d << 1) ^ (d >> 31)).astype(np.uint16).ravel()
    path.write_bytes(zlib.compress(np.concatenate([(zig & 255).astype(np.uint8), (zig >> 8).astype(np.uint8)]).tobytes(), 6))


def sea_level(z, share):
    """The height below which `share` of the sphere lies."""
    if share <= 0:
        return -1e5
    h, w = z.shape
    area = np.repeat(np.sin((np.arange(h) + .5) / h * np.pi), w)
    order = np.argsort(z, axis=None)
    total = np.cumsum(area[order])
    return float(z.ravel()[order[min(np.searchsorted(total, share * total[-1]), order.size - 1)]])


# ---- the model at one age ---------------------------------------------------------------------------
class Model:
    def __init__(self, bin_dir, req):
        self.exe, self.globe = str(bin_dir / f"genesis_exoplanet{EXE}"), str(bin_dir / f"genesis_globe{EXE}")
        self.req = req
        self.kept = {}

    def request(self, age, **more):
        req = json.loads(json.dumps(self.req))
        name = req.pop("planet", None)
        ex = req.get("exoplanet") or {}
        ex = {**({"planet": name} if name else {}), **ex, **more}
        if age is not None:
            ex["atAgeGyr"] = round(age, 5)
        return {**req, "exoplanet": ex}

    def at(self, age, **more):
        key = (age, *more)
        if key not in self.kept:
            r = subprocess.run([self.exe, json.dumps(self.request(age, **more)["exoplanet"])], capture_output=True, text=True, encoding="utf-8")
            if r.returncode:
                raise RuntimeError(r.stderr.strip())
            self.kept[key] = json.loads(r.stdout)
        return self.kept[key]

    def state(self, age):
        reply = self.at(age)
        d = {k: v["value"] if isinstance(v, dict) else v for k, v in reply["derived"].items()}
        v = reply["verdict"]
        c = v["climate"]
        d.update(climate=c, stage=v["stage"], liquid=bool(v["liquidWater"]), surface=v["surface"])
        return d


def kind(d):
    """What the eye tells apart: between two ages of different kinds the change is searched for."""
    return d["climate"], d["liquid"], d["oceanPermille"] > 0, STAGES.index(d["stage"]) >= 3


def anchored(d, now, base):
    """The same model misses today's measured air by a factor: other ages of today's kind of climate get it too."""
    out = {"surfaceC": d["surfaceK"] - 273.15, "pressurePa": d["pressurePa"], "co2": d["carbonDioxidePpm"] / 1e6, "o2": d["oxygenPermille"] / 1e3}
    if d is now or kind(d)[:3] != kind(base)[:3]:
        return out
    out["surfaceC"] += now["surfaceK"] - base["surfaceK"]
    out["pressurePa"] *= now["pressurePa"] / max(base["pressurePa"], 1e-9)
    odds = lambda s: min(max(s, 1e-9), 1 - 1e-9) / (1 - min(max(s, 1e-9), 1 - 1e-9))
    o = odds(out["co2"]) * odds(now["carbonDioxidePpm"] / 1e6) / odds(base["carbonDioxidePpm"] / 1e6)
    out["co2"] = o / (1 + o)
    return out


def giant(x):
    """Luminosity over the end of the main sequence and temperature of a star at `x` lifetimes, 1..TIP.
    Both ends are Schroeder & Smith (2008), 1.84 L and 5751 K to 2730 L and 2602 K; between them the
    rise is a drawn curve that quickens as the core grows."""
    left, soft, power = TIP - x, .000065, .9
    grown = ((TIP - 1 + soft) / (left + soft)) ** power
    top = ((TIP - 1 + soft) / soft) ** power
    f = math.log(grown) / math.log(top)
    return math.exp(f * math.log(2730 / 1.84)), f


def build(bin_dir, folder, req, log):
    dst = folder / "evolution"
    globe_dir = folder / "globe"
    if not (globe_dir / "height.bin").exists():
        log("  evolution: no globe, skipped")
        return False
    m = Model(bin_dir, req)
    now = m.state(None)
    if now["surface"] == "envelope":
        log("  evolution: a deep envelope has no surface to follow, skipped")
        return False
    today = json.loads((globe_dir / "globe.json").read_text(encoding="utf-8"))
    seed = re.search(r'"seed":"?(\d+)', (globe_dir / "globe.json").read_text(encoding="utf-8")).group(1)
    name = req.get("planet") or (req.get("exoplanet") or {}).get("planet") or ""
    age, life, a = now["ageGyr"], now["mainSequenceGyr"], now["semiMajorAU"]
    solar = name in FACTS
    end = min(LAST, life)

    # ---- ages: a grid, today, and both sides of every change of climate ----
    grid = sorted({.01, .05, .2, *[round(STEP * i, 3) for i in range(1, int(end / STEP) + 1) if STEP * i < 8 or i % 2 == 0], round(end - 1e-3, 3)})
    grid = [t for t in grid if abs(t - age) > .06 and t <= end]
    base = m.state(age + 1e-4)                     # what the model alone says about today
    with cf.ThreadPoolExecutor(os.cpu_count() or 2) as pool:
        list(pool.map(m.state, grid))
        around = sorted(grid + [age + 1e-4])

        def change(pair):
            lo, hi = pair
            if kind(m.state(lo)) == kind(m.state(hi)):
                return []
            while hi - lo > .004:
                mid = round((lo + hi) / 2, 5)
                if kind(m.state(mid)) == kind(m.state(lo)):
                    lo = mid
                else:
                    hi = mid
            return [lo, hi]
        ages = sorted({*grid, *[t for r in pool.map(change, zip(around, around[1:])) for t in r]})
    ages = [t for t in ages if t in grid or abs(t - age) > .004]

    # ---- maps: genesis_globe at every age, on today's relief under that age's sea ----
    z = read_heights(globe_dir / "height.bin")
    k = z.shape[1] // W
    small = z.reshape(H, k, W, k).mean(axis=(1, 3))
    past_plants = age - LAND_PLANTS_AGO if name == "earth" else None
    # What satellites see on the land today (genesis_globe --cover): the model's own map of today misses it by `miss`.
    seen = None
    if today.get("cover") == "measured":
        seen = np.asarray(Image.open(globe_dir / "life.jpg").convert("RGB").resize((W, H), Image.BOX)).astype(np.float32)

    def draw(t):
        d = now if t is None else m.state(t)
        level = sea(d)
        return (d, level, *paint(t, small - level))

    def sea(d):
        share = d["oceanPermille"] / 1000 if d["liquid"] or d["oceanPermille"] >= 500 else 0
        return sea_level(small, share) if share else 0.0

    def paint(t, relief):
        with tempfile.TemporaryDirectory(prefix="evolution-") as tmp:
            tmp = Path(tmp)
            write_heights(tmp / "relief.bin", relief)
            r = subprocess.run([m.globe, json.dumps(m.request(t)), str(tmp / "g"), "--width", str(W), "--seed", seed, "--relief", str(tmp / "relief.bin")],
                               capture_output=True, text=True, encoding="utf-8")
            if r.returncode:
                raise RuntimeError(r.stderr.strip())
            g = json.loads((tmp / "g" / "globe.json").read_text(encoding="utf-8"))
            pic = lambda n: np.asarray(Image.open(tmp / "g" / n).convert("RGB").resize((W, H), Image.BILINEAR))
            life_map, ground, clouds = pic("life.jpg").copy(), pic("ground.jpg"), pic("clouds.jpg").copy()
        clouds[..., 2] = ground[..., 0]
        return g, life_map, clouds

    with cf.ThreadPoolExecutor(os.cpu_count() or 2) as pool:
        drawn = dict(zip([None, *ages], pool.map(draw, [None, *ages])))

    area = np.repeat(np.sin((np.arange(H) + .5) / H * np.pi)[:, None], W, 1)
    share = lambda layer: float(np.average(layer, weights=area)) / 255
    if seen is not None:
        plain = drawn[None][3].astype(np.float32)
        miss = seen - plain

        def corrected(d, life_map):
            """The model's map of another age moved by today's miss, less of it where less grows or lies than today."""
            if d is not now and kind(d)[:3] != kind(base)[:3]:
                return life_map
            left = np.array([min(1, share(life_map[..., i]) / max(share(plain[..., i]), 1e-3)) for i in range(3)], np.float32)
            moved = life_map + miss * left
            moved[..., 1] += seen[..., 0] * (1 - left[0]) * left[1]                # grass takes the place of lost forests
            return np.clip(np.round(moved), 0, 255).astype(np.uint8)
        drawn = {t: (d, level, g, corrected(d, life_map), clouds) for t, (d, level, g, life_map, clouds) in drawn.items()}

    leafless = lambda ppm: smooth(60, 150, ppm)     # C3 plants stop near 150 ppm of CO2 (Lovelock & Whitfield 1982)
    frames, cells = [], []

    def cell(life_map, clouds):
        cells.append(np.concatenate([life_map, clouds], axis=1))
        return len(cells) - 1

    def frame(t, key, source="model"):
        d, level, g, life_map, clouds = drawn[key]
        s = anchored(d, now, base)
        lm = life_map.copy()
        at = age if key is None else t
        if past_plants is not None and at < past_plants:
            lm[..., :2] = 0
        elif at > age:
            ppm, ppm0 = s["co2"] * 1e6, now["carbonDioxidePpm"]
            woods = lm[..., 0].copy()
            lm[..., 0] = (woods * min(1, leafless(ppm) / max(leafless(ppm0), 1e-3))).astype(np.uint8)
            if seen is not None:                    # measured forests have no grass under them: it takes their place
                lm[..., 1] = np.minimum(255, lm[..., 1].astype(int) + woods - lm[..., 0])
        star = g["star"]
        over = d["climate"] == "runaway" and g["overcast"]
        plants = g["plants"]
        f = {"t": round(at, 5), "from": source, "climate": d["climate"], "stage": d["stage"], "sea": g["sea"], "locked": bool(d["locked"]),
             "surfaceC": round(s["surfaceC"], 1), "pressurePa": float(f"{s['pressurePa']:.4g}"), "co2": float(f"{s['co2']:.3g}"), "o2": float(f"{s['o2']:.3g}"), "ch4": float(f"{(d.get('methanePpm') or 0) / 1e6:.3g}"),
             "warm": [round(c + s["surfaceC"] - (d["surfaceK"] - 273.15)) for c in g["warmC"]],
             "waterOceans": d["waterOceans"], "ocean": round(g["shares"]["ocean"], 3), "ice": round(g["shares"]["ice"] if seen is None else share((lm[..., 2] > 127) * 255.0), 3),
             "trees": round(share(lm[..., 0]), 3),
             "level": round(level) if g["sea"] != "none" else None, "map": cell(lm, clouds),
             "lum": float(f"{d.get('luminosityAtAgeSun', d['starLuminositySun']):.4g}"), "starK": round(star["temperatureK"]), "starRad": float(f"{star['radiusRad']:.3g}"),
             "flux": float(f"{d['fluxEarth']:.4g}"), "light": star["color"], "over": 1 if over else 0,
             "air": [g["air"]["rayleighPermille"], g["air"]["rayleighHeightM"], g["air"]["miePermille"], g["air"]["mieHeightM"], *g["air"]["mieTint"]],
             "soil": g["ground"]["soil"], "rock": g["ground"]["rock"], "sand": g["ground"]["sand"], "cratered": bool(g["cratered"]),
             "leaf": (plants["canopy"] or {}).get("leafColor"), "herb": (plants["ground"] or {}).get("leafColor")}
        frames.append(f)
        return f

    for t in ages:
        frame(t, t)
    frame(age, None)
    frames.sort(key=lambda f: f["t"])

    events = []
    say = lambda i, t, source, **more: events.append({"id": i, "t": round(t, 5), "from": source, **more})

    # ---- Earth's global glaciations: the rocks know them, the model does not ----
    if name == "earth":
        for since, until in SNOWBALLS:
            t0, t1, soft = age - since, age - until, .003
            near = min((f for f in frames if f["t"] < past_plants), key=lambda f: abs(f["t"] - t0))
            here = cells[near["map"]].copy()
            here[:, :W, :2], here[:, :W, 2] = 0, 255
            here[:, W:, :2] = here[:, W:, :2] // 3
            cells.append(here)
            ice = {**near, "from": "rocks", "climate": "snowball", "sea": "ice", "surfaceC": None, "warm": None, "ice": 1.0, "map": len(cells) - 1}
            frames = [f for f in frames if not t0 - soft <= f["t"] <= t1 + soft]
            frames += [{**near, "t": round(t0 - soft, 5)}, {**ice, "t": round(t0, 5)}, {**ice, "t": round(t1, 5)}, {**near, "t": round(t1 + soft, 5)}]
            frames.sort(key=lambda f: f["t"])
        # Forests came with the land plants, not with the model's step in between.
        i = next(i for i, f in enumerate(frames) if f["t"] >= past_plants)
        bare = json.loads(json.dumps(frames[i - 1]))
        bare["t"] = round(past_plants, 5)
        frames.insert(i, bare)

    # ---- birth: the disc, the assembly, the magma ocean, its steam ----
    if name == "earth":
        born = age - 4.51
    elif name == "mars":
        born = .005                               # half of Mars within 1.8 Myr (Dauphas & Pourmand 2011)
    else:
        born = .010 if now["starMassSun"] < .6 else .050
    first = m.state(.01)
    young = now.get("youngRunawayMyr", 0) / 1000
    hot = first["climate"] == "runaway"
    # Beyond the critical distance the melt is solid within several Myr; inside it stays under its steam until
    # the water is lost, up to about 100 Myr (Hamano et al. 2013).
    dry = next((f["t"] for f in frames if f["waterOceans"] < .01), .1) if hot else 0
    steam_until = max(young, min(max(dry, born + .01), .1)) if hot or young > born else 0
    melt = born + min(max(steam_until - born, .004), .1)
    calm = max(steam_until, melt + (.001 if name == "mars" else .015))
    frames = [f for f in frames if f["t"] > calm]
    start = json.loads(json.dumps(frames[0]))
    sun0 = {k: start[k] for k in ("lum", "flux")}
    pre = lambda t, **kw: {**start, "t": round(t, 5), "from": "papers", "climate": "birth", "stage": "none", "o2": None, "co2": None, "ch4": None, "warm": None, "pressurePa": None, "surfaceC": None,
                           "waterOceans": None, "ocean": 0, "ice": 0, "trees": 0, **sun0, **kw}
    early = [pre(0, grow=.02, disc=1, melt=1, steam=0), pre(min(.003, born * .5), grow=.42, disc=.75, melt=1, steam=0),
             pre(max(min(.008, born * .8), born * .5 + 1e-4), grow=.8, disc=.12, melt=1, steam=0),
             pre(born, grow=1, disc=0, melt=1, steam=.15, climate="magma", surfaceC=1700),
             pre(melt, grow=1, disc=0, melt=.12, steam=.9, climate="magma", surfaceC=1100),
             pre(min(melt + .001, calm * .999), grow=1, disc=0, melt=0, steam=1, climate="steam")]
    if calm - melt > .004:
        early.append(pre(calm - .001, grow=1, disc=0, melt=0, steam=.9, climate="steam"))
    settled = {**start, "t": round(calm, 5)}
    early = [f for i, f in enumerate(early) if i == 0 or f["t"] > early[i - 1]["t"]]
    frames = early + [settled] + frames
    say("disc", 0, "papers", **CITES["disc"])
    if name != "earth":
        say("born", born, "papers", assumed=name != "mars", **(CITES["mars"] if name == "mars" else {}))
    say("magma", (born + melt) / 2, "papers", untilMyr=round(melt * 1000), long=bool(steam_until > born + .02), **CITES["melt"])
    if start["sea"] == "water":
        say("rain", calm, "papers", **CITES["melt"])

    # ---- what the model itself finds on the way ----
    model = [f for f in frames if f["from"] == "model"]
    for p, q in zip(model, model[1:]):
        if p["climate"] != q["climate"] and q["climate"] != "giant-star" and not (abs(p["t"] - age) < .01 or abs(q["t"] - age) < .01):
            say({"runaway": "runaway", "frozen": "frozen", "airless": "airless", "temperate": "thaw"}.get(q["climate"], "climate"), q["t"], "model", climate=q["climate"])
    greens = [f for f in model if f["t"] >= age and f["trees"] > 0]
    if greens and greens[0]["trees"] > 0 and now["carbonDioxidePpm"] > 150:
        after = [f for f in model if f["t"] >= age and f["climate"] == "temperate"]
        for p, q in zip(after, after[1:]):
            if p["co2"] * 1e6 >= 150 > q["co2"] * 1e6:
                x = math.log(p["co2"] / 150e-6) / math.log(p["co2"] / q["co2"])
                say("c3", p["t"] + x * (q["t"] - p["t"]), "model", **CITES["c3"])
                break
    if solar:
        for e in FACTS[name]:
            say(e["id"], age - e["ago"], "rocks" if e["ago"] > 0 else "papers", **{k: e[k] for k in ("cite", "url", "moves") if k in e})

    # ---- the star leaves the main sequence ----
    last, swallowed = frames[-1], False
    if life <= LAST / TIP:
        radius0 = math.sqrt(last["lum"]) * (5772 / last["starK"]) ** 2
        for x in (1.0, 1.04, 1.1, 1.15, 1.185, 1.2, 1.208, 1.2125, 1.215, 1.2162, 1.2167, TIP):
            up, f = giant(x)
            lum, star_k = last["lum"] * up, last["starK"] * (2602 / 5751) ** f
            r = radius0 * math.sqrt(up) * (last["starK"] / star_k) ** 2
            warm = up ** .25
            even = 278.3 * (lum / a ** 2) ** .25               # K, the heat spread round the planet
            ground = max((last["surfaceC"] + 273.15) * warm, even)
            swallowed = swallowed or r * .00465 >= a
            red = f ** .7
            dry = ground > 278 + 95 * smooth(1e3, 1e5, last["pressurePa"])     # where the sea would have boiled away
            frames.append({**last, **({"sea": "none", "ocean": 0, "level": None} if dry else {}), "t": round(life * x, 5), "from": "papers", "climate": "giant-star", "stage": "none", "o2": None, "co2": None, "ch4": None, "warm": None, "pressurePa": None,
                           "surfaceC": round(ground - 273.15), "waterOceans": 0, "lum": float(f"{lum:.4g}"), "flux": float(f"{lum / a ** 2:.4g}"), "starK": round(star_k),
                           "starRad": float(f"{min(r * .00465 / a, 1):.3g}"), "light": [1, round(1 - .38 * red, 3), round(1 - .68 * red, 3)],
                           "over": round(last["over"] * (1 - smooth(500, 900, ground - 273.15)), 2), "melt": round(smooth(1350, 1750, ground), 2), "swallow": 1 if swallowed else 0,
                           "trees": 0, "ice": 0 if ground > 273 else last["ice"]})
        say("giant", life, "papers", **CITES["giant"])
        say("swallowed" if swallowed else "tip", life * TIP, "papers", **CITES["giant"])
    stop = frames[-1]["t"]
    if life > LAST / TIP:
        say("beyond", stop, "model", lifetimeGyr=float(f"{life:.3g}"))

    # ---- the slider: birth and the red giant take little time but much of what happens ----
    b = calm * 1.25
    scale = [[0, 0], [round(born, 5), .07], [round(b, 5), .15]]
    if life <= LAST / TIP:
        scale += [[round(life, 5), .85], [round(life * 1.2, 5), .92], [round(stop, 5), 1]]
    else:
        scale += [[round(stop, 5), 1]]

    # ---- the chances of life by age (paper B) ----
    chances = None
    try:
        bio = m.at(None, biosphere={"curves": True})["biosphere"]
        chances = {h["name"]: [[c[0], c[1], c[3], c[6]] for c in h["curves"] if c[0] <= stop + .5] for h in bio["hypotheses"]}
    except (RuntimeError, KeyError) as e:
        log(f"  evolution: no chances of life ({e})")
    record = {k: round(age - v, 4) for k, v in EARTH_LIFE.items()} if name == "earth" else None

    dst.mkdir(parents=True, exist_ok=True)
    used = sorted({f["map"] for f in frames})
    for f in frames:
        f["map"] = used.index(f["map"])
        f.setdefault("grow", 1)
        for key in ("disc", "melt", "steam", "swallow"):
            f.setdefault(key, 0)
    # ---- plates that move: Earth's own record (examples/drift.py) ----
    plates = HERE / "planets" / f"{name}-plates.json"
    if plates.exists():
        zero = sea(now)
        times, numbers = drift.build(plates, dst, age, small - zero, seen, drawn[None][3].astype(np.float32) if seen is None else plain,
                                     lambda t: sea(m.state(t)) - zero, lambda t, relief: paint(t, relief)[1:], [f["t"] for f in frames if f["from"] == "model"], SNOWBALLS, log)
        for f in frames:
            if f["from"] != "papers" and f["sea"] != "none":
                f["ocean"], f["ice"], f["trees"] = (round(float(np.interp(f["t"], times, [n[i] for n in numbers])), 3) for i in range(3))
    sheet = np.concatenate([cells[i] for i in used], axis=0)
    Image.fromarray(sheet).save(dst / "maps.jpg", quality=80, subsampling=0)
    out = {"schema": 1, "name": today["name"], "id": name, "nowGyr": age, "bornGyr": round(born, 5), "endGyr": stop, "mainSequenceGyr": life, "semiMajorAU": a,
           "measured": solar, "relief": today["relief"], "cover": today.get("cover", "model"), "radiusKm": today["radiusKm"], "gravityG": today["gravityG"], "dayHours": now.get("dayHours"), "periodDays": now.get("periodDays"), "scale": scale, "drift": {"known": round(age - drift.KNOWN / 1000, 5), "dated": round(age - drift.DATED / 1000, 5)} if plates.exists() else None, "maps": len(used), "cell": [W, H],
           "frames": frames, "events": sorted(events, key=lambda e: e["t"]), "chances": chances, "record": record}
    (dst / "evolution.json").write_text(json.dumps(out, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    log(f"  evolution: {len(frames)} frames, {len(used)} maps, {frames[0]['t']}..{stop:.3g} Gyr, {(dst / 'maps.jpg').stat().st_size // 1024} KB")
    return True


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("planets", nargs="*", help="folders of the atlas (all without names)")
    ap.add_argument("--bin", type=Path, required=True)
    ap.add_argument("--out", type=Path, default=Path("atlas"))
    a = ap.parse_args()
    page = a.out / "planets.js"
    listed = json.loads(re.search(r"=(\[.*\]);", page.read_text(encoding="utf-8"), re.S).group(1))
    missing = set(a.planets) - {p["slug"] for p in listed}
    if missing:
        ap.error(f"not in {page}: {', '.join(sorted(missing))}")
    for p in listed:
        if a.planets and p["slug"] not in a.planets:
            continue
        print(p["slug"], flush=True)
        p.pop("evolution", None)
        if build(a.bin, a.out / p["slug"], p["request"], lambda s: print(s, flush=True)):
            p["evolution"] = True
    for name in ("index.html", "i18n.js", "words.js", "star.js", "space.js", "time.js"):          # a page made before the slider learns it
        shutil.copy(HERE / "atlas" / name, a.out / name)
    shutil.copytree(HERE / "atlas" / "lang", a.out / "lang", dirs_exist_ok=True)
    page.write_text("window.PLANETS=" + json.dumps(listed, ensure_ascii=False) + ";\n", encoding="utf-8")


if __name__ == "__main__":
    main()
