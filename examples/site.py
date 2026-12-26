"""The GENESIS site: a home page, the atlas of planets and the page of TOI-715 b, ready for GitHub Pages.

    python3 examples/atlas.py --bin BUILD --out atlas --stage STAGE examples/planets/atlas.json
    python3 examples/site.py --atlas atlas --out site --world WORLD --stage STAGE --gltfpack GLTFPACK [--showcase page] [--model MODEL]
    python3 examples/site.py --out site --publish                    # push it to the gh-pages branch

* --atlas is a folder written by examples/atlas.py; its models are packed with gltfpack (meshopt, names kept);
* --stage is a build of examples/stage (docs/stage.md), the engine that draws the cards of creatures;
* --showcase is a folder written by examples/showcase.py (docs/showcase.md); without it the home page has no card for it;
* --world is a build of examples/world (docs/world-viewer.md): the scene of all planets; --gltfpack is the npm package `gltfpack` (its cli.js) or the native program.
* --model is a build of examples/site/forge (docs/own-system.md): the model of GENESIS for systems people put together.

The site lives in the `genesis/` folder of the gh-pages branch, beside the lunar demo that owns the root of the
address. --publish replaces that folder only, checks that nothing else changes, commits and pushes without force.
docs/site.md has the details. The pages are in Russian.
"""
import argparse
import concurrent.futures as cf
import datetime
import gzip
import hashlib
import io
import json
import math
import os
import re
import shutil
import struct
import subprocess
import tempfile
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
LIVE = "live"                                      # fresh orbits, written every day by .github/workflows/sky.yml
MOON, OLD = "moon", "genesis"                      # the lunar demo's folder; where the site lived until Dec 22 2026
SHELF = "cities"                                   # the branch with what does not fit into the site: cities, heights, heavy models
DOMAIN = "CNAME"                                   # GitHub Pages keeps the address of the site in this file: a publication that drops it takes the domain away
AHEAD = re.compile(r"\(\?<[=!]|\bstatic\s*\{")
PAST = "bygone"                                    # world/bygone/ of the viewer: animals of the Earth's past, asked for in their own age
ROOM = 950                                         # MB: GitHub Pages takes a gigabyte, and a day of work adds tens of megabytes
MOVED = """<!DOCTYPE html><html lang="ru"><meta charset="utf-8"><title>GENESIS</title><meta http-equiv="refresh" content="1;url={to}">
<script>location.replace("{to}"+location.search+location.hash)</script><a href="{to}">Сайт GENESIS переехал</a></html>
"""
URL = "https://nemi.space/"
HOME = "https://github.com/chromealex/nemi.space"      # the repository GitHub Pages serves the site from, branch gh-pages; the code, the shelf and the fresh orbits stay in this one
OLD_URL = "https://chromealex.github.io/AIVERSE-SDK-GENESIS/"      # the address until December 2026: it hands over what browsers keep (site/carry/)
LEAD = "kepler-452b"
NAMES = {"Earth": "Земля", "Mars": "Марс", "Venus": "Венера", "Planet of an F star": "Планета звезды класса F",
         "Super-Earth of a K star": "Суперземля звезды класса K",
         "Proxima Centauri b, near-infrared photosynthesis": "Proxima Centauri b, фотосинтез в инфракрасном свете"}
CREW = ["grazer", "canopy", "predator", "flyer", "swimmer", "crawler", "shrub", "ground", "aquatic"]
WALK = {"grazer": "Травоядное", "predator": "Хищник", "flyer": "Летун"}
# The animals of the walks (tools/blender/beasts.py). The Earth shows real animals of the real place. The rest are computed.
PLACES = ("earth", "planet-of-an-f-star-hypothetical", "kepler-452b", "super-earth-of-a-k-star-hypothetical")
HERDS = {"earth": {"elephant": {"label": "Саванный слон", "lane": 1, "start": .55, "herd": [[0, 0, 1], [-4.4, .3, .62], [-11.5, -.2, .94], [-15.4, .2, .5]]},
                   "zebra": {"label": "Бурчеллова зебра", "lane": 0, "start": .60, "herd": [[0, 0, 1], [-2.7, -.35, .97], [-6.4, .2, 1.02], [-9.2, -.2, .82], [-13.6, .25, 1]]},
                   "giraffe": {"label": "Масайский жираф", "lane": 2, "start": .40, "back": True, "herd": [[0, 0, 1], [-5.6, .4, .9], [-15, -.3, .97]]}},
         "grazer": {"lane": 1, "start": .55, "herd": [[0, 0, 1], [-3.1, .2, .9], [-5.8, -.15, .8], [-10, .1, .95]]}, "predator": {"lane": 0, "start": .45, "back": True, "herd": [[0, 0, 1], [-6.5, .1, .9]]}, "flyer": {"start": .7, "herd": [[0, 0, 1], [-1.6, .6, .95], [-2.9, -.4, 1.05]]}}
# The home page's slider shows how the body of this animal follows the gravity.
SLIDER = ("earth", "a.grazer.endo-endotherm-fur-2-0.tundra-polar-n")
BROAD = ("broad", "frond")        # leaves large enough to see their colour
TICKS = ["earth", "mars", LEAD, "super-earth-of-a-k-star-hypothetical", "toi-700d", "trappist-1e", "venus"]
NAV = """<nav class="site" aria-label="Сайт GENESIS"><a href="../" aria-label="GENESIS, главная"><img src="../genesis.svg" alt="GENESIS" width="126" height="48"></a><a href="../">Планеты</a><a href="../#atlas/earth">Атлас</a><a href="../#stars">Другие звёзды</a></nav>"""

ATLAS_MOVED = """<!DOCTYPE html>
<html lang="ru"><head><meta charset="utf-8"><title>Атлас жизни планет</title>
<script>location.replace('../'+location.search+'#atlas/'+(location.hash.slice(1)||'earth'))</script>
</head><body><a href="../#atlas/earth">Атлас</a></body></html>
"""

# Under the logo of every page, from the left edge of the sign to the right edge of the word (genesis.svg: 9.7 % and 91.3 % of its width).
# A product name: never translated. No link: the engine has no public page.
POWERED = (r'<a\1><span style="position:relative;display:block;line-height:0">\2<span class="powered" translate="no" style="position:absolute;left:9.7%;top:74%;font:400 10.2px/1 Geologica,sans-serif;'
           r'letter-spacing:0;white-space:nowrap;color:#F3EFE8;opacity:.8">powered by AIVERSE</span></span></a>')


def title(entry):
    name = entry["name"].replace(" (hypothetical)", "")
    out = NAMES.get(name, name)
    if entry["name"] != name:
        out += " (гипотетическая)"
    if (entry.get("request", {}).get("exoplanet") or {}).get("atmosphere") == "retained":
        out += " (с атмосферой)"
    return out


def box(path):
    """The corners of a GLB's mesh in metres, from the accessors: no need to unpack anything."""
    raw = Path(path).read_bytes()
    doc = json.loads(raw[20:20 + struct.unpack("<I", raw[12:16])[0]])
    at = [doc["accessors"][p["attributes"]["POSITION"]] for m in doc["meshes"] for p in m["primitives"]]
    return [min(a["min"][i] for a in at) for i in range(3)], [max(a["max"][i] for a in at) for i in range(3)]


def framing(low, high):
    """How examples/atlas.py frames a body: `r` is its longest side (the picture is 1.25 r high) and `feet` is
    where the middle of the ground under it falls in the picture, from the top."""
    r, up = max(h - l for l, h in zip(low, high)), (high[1] - low[1]) / 2
    x, y, z = 1, .55, 1.25
    n = math.sqrt(x * x + y * y + z * z)
    depth = r * 1.25 / (2 * math.tan(math.radians(15))) + up * y / n
    return {"r": round(r, 3), "feet": round(.5 + .5 * up * math.hypot(x, z) / n / (depth * math.tan(math.radians(15))), 3)}


def leaf(data):
    """The leaf of the planet's most widespread woody or tall plant, and the light it is built for."""
    plants = [s for s in data["species"] if s.get("leafColor") and s.get("pigments") and s["group"] != "aquatic"]
    if not plants:
        return None
    s = max(plants, key=lambda s: (s["group"] in ("canopy", "shrub"), s["leaf"] in BROAD, s["coverPermille"]))
    return {"id": s["id"], "rgb": s["leafColor"], "peakNm": s["pigments"]["peakNm"]}


STROLLS = {"earth": "amboseli", **{s: s for s in PLACES[1:]}}          # walks drawn by the engine: examples/world/walk/<name>.json


def walkers(data):
    """The animals of the walk: the largest one of each niche."""
    forms, out = {f["id"]: f for f in data["forms"]}, []
    for group in WALK:
        kind = [s for s in data["species"] if s["group"] == group and forms.get(s.get("mesh"), {}).get("glb")]
        if kind:
            out.append(max(kind, key=lambda s: s["massMg"]))
    return out if len(out) > 1 else []


def coated(src, name):
    """The dressed body of examples/coats.py, if it was made: the file and its ground and speed."""
    table = src / "coats" / "coats.json"
    facts = json.loads(table.read_text(encoding="utf-8")).get(name) if table.exists() else None
    return {"glb": f"atlas/{src.name}/coats/{name}.glb", "ground": facts["ground"], "speed": facts["speed"]} if facts else {}


def beast(name):
    """A body of tools/blender/beasts.py, if it was made: the file and its facts."""
    facts = HERE / "site" / "walk" / "beasts" / f"{name}.json"
    return {"glb": f"walk/beasts/{name}.glb", **json.loads(facts.read_text(encoding="utf-8"))} if facts.exists() else {}


def cast(src, slug, data):
    """The walk of the home page: real animals on the Earth, the largest computed animal of each niche elsewhere."""
    if slug not in PLACES:
        return None
    if slug in HERDS:
        return {"real": True, "animals": [{**beast(name), **how} for name, how in HERDS[slug].items()]}
    forms, animals = {f["id"]: f for f in data["forms"]}, []
    for s in walkers(data):
        group = s["group"]
        form, made = forms[s["mesh"]], beast(f"{slug}.{group}")
        if made and made["id"] != s["id"]:
            print(f"{slug}: the largest {group} is now {s['id']}, run tools/blender/beasts.py --kin again")
            made = {}
        low, high = box(src / form["glb"])
        body = made or {"glb": f"atlas/{slug}/{form['glb']}", "top": round(high[1], 3), "speed": round((form["export"].get("gait") or {}).get("speed", .8), 3), **coated(src, s["mesh"])}
        animals.append({**body, "id": s["id"], "label": WALK[group], "kg": s["massMg"] / 1e6, "flies": group == "flyer", "png": f"atlas/{slug}/{form['png']}", **HERDS[group]})
    return {"animals": animals} if len(animals) > 1 else None


def slider_forms(data, species):
    """The body of every plan the animal takes along the gravity slider."""
    forms, out = {f["id"]: f for f in data["forms"] + data.get("variantForms", [])}, {}
    for body in dict.fromkeys(species["sliders"]["gravityMilliG"]["body"]):
        form = forms.get(species["mesh"]) if body == species["topology"] else None
        out[body] = form or forms.get(f"v.{species['group']}.{body.replace('/', '-')}")
    return out


def slider(atlas):
    """One animal under gravity from 0.25 to 4 g: mass and body plan of each step, a picture of each body."""
    slug, name = SLIDER
    data = json.loads((atlas / slug / "atlas.json").read_text(encoding="utf-8"))
    species = next((s for s in data["species"] if s["id"] == name), None)
    if not species:
        raise SystemExit(f"{slug} no longer has {name}: pick another animal for SLIDER in examples/site.py")
    steps, bodies = species["sliders"]["gravityMilliG"], {}
    for body, form in slider_forms(data, species).items():
        if not form or not form.get("png"):
            raise SystemExit(f"no picture of the body {body}: pick another animal for SLIDER in examples/site.py")
        bodies[body] = {"png": f"atlas/{slug}/{form['png']}", "kg": form["export"]["mechanics"]["plannedMassKg"],
                        **coated(atlas / slug, "slider-" + re.sub(r"\W+", "-", body)),
                        **framing(*box(atlas / slug / form["glb"]))}
    kg = [m / 1e6 for m in steps["massMg"]]
    reach = max(bodies[b]["r"] * (m / bodies[b]["kg"]) ** (1 / 3) for b, m in zip(steps["body"], kg))
    return {"values": [g / 1000 for g in steps["values"]], "body": steps["body"], "kg": kg, "bodies": bodies,
            "reach": round(reach, 3)}


def strips(path, rows):
    """Marks a tall JPEG every so many rows, so that the page opens it a strip at a time (cutter() of examples/world/world.js)."""
    if not path.is_file():
        return
    from PIL import Image, JpegImagePlugin
    with Image.open(path) as image:
        across = 16 if JpegImagePlugin.get_sampling(image) == 2 else 8
        out = io.BytesIO()
        image.save(out, "JPEG", quality="keep", restart_marker_rows=rows // across, optimize=True)
    path.write_bytes(out.getvalue())


def ticks(cards):
    """Which planets are marked on the gravity slider: the first of TICKS that do not crowd each other."""
    marked = []
    for card_ in sorted((c for c in cards if c["slug"] in TICKS), key=lambda c: TICKS.index(c["slug"])):
        at = math.log2(card_["environment"]["gravityMilliG"] / 1000)
        near = min((abs(at - m) for m in marked), default=9)
        if near > .3:
            card_["tick"] = 1 if near > .7 else 2
            marked.append(at)


def luminosity(d):
    """Of the star, in Suns, from the light at the planet: the printed one of a small star has a single digit (Proxima 0.002)."""
    flux, au = d.get("fluxEarth"), d.get("semiMajorAU")
    return float(f"{flux * au * au:.4g}") if flux and au else d.get("starLuminositySun")


def facts(data, src):
    """The numbers behind the instruments of the main screen. A number the model does not give is left out."""
    d, e = {k: v.get("value") for k, v in data["exoplanet"]["derived"].items()}, data["environment"]
    air = {"CO₂": e["carbonDioxidePpm"] / 1e6, "O₂": e["oxygenPermille"] / 1000, "CH₄": (d.get("methanePpm") or 0) / 1e6}
    out = {"au": d.get("semiMajorAU"), "periodDays": d.get("periodDays"), "dayHours": d.get("dayHours"), "locked": bool(d.get("locked")),
           "eccentricity": d.get("eccentricity"), "starL": luminosity(d), "starM": d.get("starMassSun"),
           "ocean": e["oceanPermille"] / 1000, "gases": [["N₂", round(max(0, 1 - sum(air.values())), 4)], *([k, v] for k, v in air.items() if v > 1e-4)]}
    if data["exoplanet"]["derived"].get("eccentricity", {}).get("source") != "observed":
        out["roundAssumed"] = True               # nobody measured the shape of the orbit: the model takes a circle
    globe = src / "globe" / "globe.json"
    if globe.exists():
        g = json.loads(globe.read_text(encoding="utf-8"))
        out.update(warm=g["warmC"], relief=g["relief"], heights=g["heightM"])
    return {k: v for k, v in out.items() if v is not None}


def card(entry, data, src):
    """What the home page shows about a planet: its conditions, how much lives there and up to three pictures."""
    derived = data.get("exoplanet", {}).get("derived", {})
    pictures = {}
    for species in data["species"]:
        form = next((f for f in data["forms"] if f["id"] == species.get("mesh")), None)
        if form and form.get("png"):
            pictures.setdefault(species["group"], form["png"])
    kelvin = derived.get("surfaceK", {}).get("value")
    shown = {"leaf": leaf(data), "cast": cast(src, entry["slug"], data),
             "flux": derived.get("fluxEarth", {}).get("value"), "radius": derived.get("radiusEarth", {}).get("value"),
             "facts": facts(data, src),
             # A second version of the same planet would sit on top of the first one on the map.
             "main": not re.search("retained|infrared", entry["slug"])}
    return {**{k: v for k, v in shown.items() if v}, **{k: entry[k] for k in ("slug", "stage", "globe", "disc") if k in entry}, "title": title(entry),
            "environment": data["environment"], "starK": derived.get("starTemperatureK", {}).get("value"),
            "surfaceC": round(kelvin - 273.15) if kelvin else data["environment"]["temperatureC"],
            "animals": sum(s["kingdom"] == "animal" for s in data["species"]),
            "plants": sum(s["kingdom"] == "plant" for s in data["species"]),
            "crew": [pictures[g] for g in CREW if g in pictures][:3]}


# The main screen of phones, with its own viewers, until the scene on AIVERSE runs well there. Without this file they are not on the site.
OLD_VIEWER = HERE / "site" / "explore-old.js"
# What the pages take from examples/atlas: words, panels and the parts of an article. The planets themselves are world/.
PARTS = ("i18n", "star", "glass", "daytime", "lamp", "weather", "touch", "detail", "thermometer", "climate", "time", "words", "life")


def replaced(text, old, new):
    if old not in text:
        raise SystemExit(f"the page no longer has {old[:60]!r}: update examples/site.py")
    return text.replace(old, new)


def dressed(folder, nav):
    """The page of TOI-715 b in the present look and in every language: the template with the numbers of the built page."""
    page = (HERE / "showcase" / "index.html").read_text(encoding="utf-8")
    numbers = json.loads((folder / "numbers.json").read_text(encoding="utf-8"))
    data = re.search(r"\nconst D=(\{.*?\}),\$=", (folder / "index.html").read_text(encoding="utf-8")).group(1)
    page = re.sub(r"\{\{(\w+)\}\}", lambda m: numbers[m.group(1)], replaced(page, "/*DATA*/null", data))
    page = replaced(page, "<title>", '<link rel="icon" href="../icon.svg" type="image/svg+xml">\n<title>')
    page = replaced(page, "</head>", '<script src="../atlas/i18n.js"></script></head>')
    return replaced(page, "<header>", "<header>" + nav)


def viewer(world):
    """The commit the viewer was built from, 7 letters. A viewer that does not fit the page is not published: files it cannot do without,
    world.js of these sources, and an engine built from the same C++ (COMMIT.txt in its folder, first word)."""
    lost = [f for f in ("engine.wasm", "engine.js", "ground.wasm", "homes.wasm", "homes.js", "homes-worker.js", "homes-pool.js", "helm.js", "era.js", "lives.js", "inside.js", "neutrons.json", "suns.json", "rogues.json", "clusters.json", "clusters", "nebulae.json", "nebulae", "galaxies", "worlds.json", "wreck/skin.json", "landmarks", "sea", "walk") if not (world / f).exists()]
    if lost:
        raise SystemExit(f"{world}: no {', '.join(lost)}")
    if (world / "world.js").read_bytes() != (HERE / "world" / "world.js").read_bytes():
        raise SystemExit(f"{world}/world.js is not examples/world/world.js: build the viewer of these sources")
    if not (world / "COMMIT.txt").exists():
        raise SystemExit(f"{world}/COMMIT.txt is missing: the commit the engine was built from")
    commit = (world / "COMMIT.txt").read_text(encoding="utf-8").split()[0]
    code = ["examples/world/*.h", "examples/world/*.cpp", "examples/planet/*.h", "examples/planet/*.cpp", "src/Globe.h", "src/GlobeFiles.h"]
    changed = subprocess.run(["git", "diff", "--name-only", commit, "--", *code], cwd=ROOT, capture_output=True, text=True)
    changed = [f for f in changed.stdout.split() if "_check" not in f] if not changed.returncode else [changed.stderr.strip()]
    if changed:
        raise SystemExit(f"the engine of {commit[:7]} is older than the sources: {', '.join(changed[:5])}")
    if not list((HERE / "places" / "models").glob("*.glb")):
        raise SystemExit("examples/places/models has no wrecks")
    return commit[:7]


def build(a):
    a.engine = viewer(a.world)
    if a.out.exists():
        if any(a.out.iterdir()) and not (a.out / "site.js").exists():
            raise SystemExit(f"{a.out} is not empty and is not a built site")
        shutil.rmtree(a.out)
    atlas = a.out / "atlas"
    atlas.mkdir(parents=True)
    index = json.loads(re.search(r"=(\[.*\]);", (a.atlas / "planets.js").read_text(encoding="utf-8"), re.S).group(1))
    cards, models = [], []
    for entry in index:
        src, dst = a.atlas / entry["slug"], atlas / entry["slug"]
        (dst / "forms").mkdir(parents=True)
        shutil.copy(src / "atlas.js", dst)
        data = json.loads((src / "atlas.json").read_text(encoding="utf-8"))
        for form in data["forms"] + data.get("variantForms", []):
            if form.get("png"):
                shutil.copy(src / form["png"], dst / "forms")
            if form.get("glb"):
                models.append((src / form["glb"], dst / form["glb"]))
        if (src / "globe").is_dir():
            shutil.copytree(src / "globe", dst / "globe")
            strips(dst / "globe" / "photo.jpg", 512)
        if (src / "evolution").is_dir():           # the time slider, examples/evolution.py
            shutil.copytree(src / "evolution", dst / "evolution")
            for sheet in ("maps.jpg", "drift.jpg"):
                strips(dst / "evolution" / sheet, 256)
        if (src / "coats").is_dir():               # dressed bodies of examples/coats.py
            shutil.copytree(src / "coats", dst / "coats", ignore=shutil.ignore_patterns("*.json"))
        cards.append({**card(entry, data, src), **({"ages": True} if (dst / "evolution").is_dir() else {})})
    ticks(cards)

    def pack(job):
        run = ["node", a.gltfpack] if a.gltfpack.endswith(".js") else [a.gltfpack]
        # Names stay (the page paints parts by joint names); float UVs: grass and needles tile far past 1.
        r = subprocess.run([*run, "-i", job[0], "-o", job[1], "-cc", "-kn", "-km", "-vtf"], capture_output=True, text=True)
        if r.returncode:
            raise SystemExit(f"gltfpack {job[0].name}: {r.stderr or r.stdout}")
    if a.gltfpack:
        with cf.ThreadPoolExecutor(os.cpu_count() or 2) as pool:
            list(pool.map(pack, models))
    else:
        for src, dst in models:
            shutil.copy(src, dst)
    shutil.copy(a.atlas / "planets.js", atlas)
    for js in (HERE / "atlas").glob("*.js"):
        if js.stem in PARTS or OLD_VIEWER.exists():
            shutil.copy(js, atlas)
    if OLD_VIEWER.exists():
        shutil.copy(HERE / "atlas" / "milkyway.jpg", atlas)
        for kit in ("plants", "sea", "ground", "heights", "macro", "fauna"):      # what orbit.js loads near the ground and under water
            shutil.copytree(HERE / "atlas" / kit, atlas / kit)
        for kit, reader in (("plants", "forest.js"), ("sea", "sea-life.js"), ("sea", "sea.js")):      # the same files lie in world/
            same = all((a.world / kit / f.relative_to(atlas / kit)).exists() for f in (atlas / kit).rglob("*") if f.is_file()) if (atlas / kit).exists() else True
            if same:
                shutil.rmtree(atlas / kit, ignore_errors=True)
                code = (atlas / reader).read_text(encoding="utf-8")
                (atlas / reader).write_text(replaced(code, f'HERE + "{kit}/', f'HERE + "../world/{kit}/'), encoding="utf-8")
    shutil.copytree(HERE / "atlas" / "lang", atlas / "lang")
    nav = NAV
    page = ATLAS_MOVED                             # the atlas is a tab of the main screen; links given out before go on to the article
    (atlas / "index.html").write_text(page, encoding="utf-8")
    home = (HERE / "site" / "index.html").read_text(encoding="utf-8")
    solar = HERE / "solar"                         # bodies of the Solar System
    if (solar / "bodies.json").exists():
        shutil.copytree(solar, a.out / "solar", ignore=None if OLD_VIEWER.exists() else shutil.ignore_patterns("*.js"))     # the data; world/ draws it
        for heights in ("moon/heights", "mars/heights"):                                    # 66 and 91 MB: read from --peaks, else only for a viewer that reads them
            if a.peaks or heights not in (a.world / "world.js").read_text(encoding="utf-8"):
                shutil.rmtree(a.out / "solar" / heights, ignore_errors=True)
    shutil.copytree(HERE / "site/sound", a.out / "sound")   # recordings and words of sound.js (docs/sound.md)
    shutil.copytree(HERE / "site/fonts", a.out / "fonts")   # AIVERSE Display with its licence: the words before the film (explore.js)
    shutil.copytree(HERE / "site/universe-voice", a.out / "universe-voice")   # the teller of the history of the Universe (docs/cosmos.md)
    if (HERE / "site/universe-reel").is_dir(): shutil.copytree(HERE / "site/universe-reel", a.out / "universe-reel")     # the dinosaurs of that film as a video, for ?dive=0 (tools/site/reel.js)
    shutil.copytree(HERE / "catalog", a.out / "catalog")   # every known planet (docs/catalog.md), complete as it is
    craft = HERE / "craft"                         # spacecraft around the bodies: craft.js and its models
    if (craft / "craft.js").exists():
        shutil.copytree(craft, a.out / "craft")
    places = HERE / "places"                       # known disasters on the Earth: places.js, its data and the wrecks
    if (places / "places.js").exists():
        shutil.copytree(places, a.out / "places")
    shutil.copytree(HERE / "site" / "alien", a.out / "alien")      # «Неземная жизнь»: invented systems (docs/alien-systems.md)
    shutil.copytree(HERE / "site" / "ancient", a.out / "ancient")  # buttons and portraits of the Earth's past animals (docs/bygone.md)
    shutil.copytree(HERE / "site" / "films", a.out / "films")      # «Планеты из фильмов» (docs/film-planets.md)
    if a.model:                                     # «Собрать свою систему»: forge.js with the model of site/forge/build.sh beside it (docs/own-system.md)
        shutil.copytree(HERE / "site" / "forge", a.out / "forge", ignore=lambda d, names: [n for n in names if not n.endswith((".js", ".css", ".webp", "universe"))])
        for part in ("model-core", "surface-core"):
            for kind in (".js", ".wasm"):
                shutil.copy(a.model / (part + kind), a.out / "forge")
    if a.showcase:
        shutil.copytree(a.showcase, a.out / "toi-715b")
        built = a.out / "toi-715b" / "index.html"
        built.write_text(dressed(built.parent, nav), encoding="utf-8")
    else:
        home = re.sub(r"<!--showcase-->.*<!--/showcase-->", "", home, flags=re.S)
    # The first picture needs one answer of the server: the looks and what puts the picture in its place are in the page itself.
    opening = HERE / "site" / "open" / "open.json"
    home = re.sub(r'<link rel="stylesheet" href="([\w/]+\.css)">\n?', lambda m: "<style>" + (HERE / "site" / m[1]).read_text(encoding="utf-8") + "</style>\n", home)
    home = home.replace('<script src="opening.js"></script>', "<script>window.GENESIS_OPEN=" + (opening.read_text(encoding="utf-8").strip() if opening.exists() else "{}") + ";\n" + (HERE / "site" / "opening.js").read_text(encoding="utf-8") + "</script>")
    if opening.exists():
        shutil.copytree(opening.parent, a.out / "open", ignore=shutil.ignore_patterns("*.json"))
    (a.out / "index.html").write_text(home, encoding="utf-8")
    shutil.copytree(HERE / "site" / "stories", a.out / "stories")   # the articles, one file a language
    if (HERE / "site" / "film").exists():
        shutil.copytree(HERE / "site" / "film", a.out / "film")     # what is seen from the places of the atlas (tools/site/film.js)
    (a.out / "carry.html").write_text(carry("carry.html"), encoding="utf-8")      # takes the journal and the systems of a visitor from the old address
    for f in (HERE / "site").iterdir():
        if f.is_file() and f.name != "index.html":
            shutil.copy(f, a.out)
    globes = {f"{f.parent.relative_to(a.out).as_posix()}/": json.loads(f.read_text(encoding="utf-8")) for d in ("atlas", "solar") for f in sorted((a.out / d).glob("*/globe/globe.json"))}
    (a.out / "globes.json").write_text(json.dumps(globes, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")     # one request instead of one for every globe (scene.js)
    (a.out / "ground").mkdir()                      # the ground under the grazers of the gravity block (weight.js)
    for kind in ("earth", "rock"):
        for part in ("colour", "normal", "orm"):
            shutil.copy(a.kit / f"{kind}_{part}.jpg", a.out / "ground")
    shutil.copytree(a.stage, a.out / "stage")       # the engine of the cards: creatures, microbes, the grazer beside its pole (docs/stage.md)
    # Every planet and the walks are drawn by the one viewer on AIVERSE (examples/world/build.sh, site/scene.js)
    shutil.copytree(a.world, a.out / "world")
    if a.cities.startswith("http"):                 # 130 MB of famous buildings lie beside the cells of the cities (ground-worker.js reads them there)
        for f in (a.out / "world" / "landmarks").glob("*.bin"):
            f.unlink()
    for model in (m for d in ("craft/models", "world/walk", "places/models") for m in (a.out / d).glob("*.glb")):      # packed under the same name: craft.js and world.js see it by the first bytes
        model.write_bytes(gzip.compress(model.read_bytes(), 9, mtime=0))
    past = (a.out / "world" / PAST).exists()
    address = away(a.out, a.models, a.keep_models)
    walks = {c["slug"]: {"slug": c["slug"], "live": STROLLS[c["slug"]], "cast": c["cast"], "surfaceC": c["surfaceC"], "environment": c["environment"]} for c in cards
             if c.get("cast") and c["slug"] in STROLLS and (a.world / "walk" / f"{STROLLS[c['slug']]}.json").exists()}
    (a.out / "walk").mkdir()
    (a.out / "walk" / "walks.json").write_text(json.dumps(walks, ensure_ascii=False), encoding="utf-8")
    for name in ("LICENSE", "LICENSE-NONCOMMERCIAL.txt", "LICENSE-CC-BY-NC.txt", "LICENSE-CC-BY.txt", "LICENSE-APACHE.txt", "NOTICE"):          # the licences ask for them beside the data
        shutil.copy(ROOT / name, a.out / (name if name.endswith(".txt") else name + ".txt"))
    shutil.copy(ROOT / "brand" / "symbol-on-dark.svg", a.out / "genesis.svg")
    shutil.copy(HERE / "site" / "aiverse.svg", a.out / "aiverse.svg"); shutil.copy(HERE / "site" / "genesis-own.svg", a.out / "genesis-own.svg")      # the last picture of the film, wordmark-light.svg of the engine
    shutil.copy(ROOT / "brand" / "icon-on-dark.svg", a.out / "icon.svg")
    site = {"date": datetime.date.today().isoformat(), "lead": LEAD, "planets": cards, "solar": (solar / "bodies.json").exists(),
            "craft": (craft / "craft.js").exists(),
            "cities": a.cities, "peaks": a.peaks, "relief": a.relief, "models": address and address + "models/", "past": address and past and address + PAST + "/", "forge": bool(a.model), "alien": (a.out / "world" / "animals" / "aera.drifter.glb.gz").exists(), "films": True, "places": (places / "places.js").exists(), "pages": {"toi-715-b": "toi-715b/"} if a.showcase else {},
             "herds": (a.out / "world" / "animals" / "fauna.json").exists(),
             "walks": list(walks), "gravity": slider(a.atlas)}
    (a.out / "site.js").write_text("window.SITE=" + json.dumps(site, ensure_ascii=False) + ";\n", encoding="utf-8")
    lighten(a.out)
    stamp(a.out, a.engine)
    size = sum(f.stat().st_size for f in a.out.rglob("*") if f.is_file())
    print(f"{a.out}: {len(cards)} planets, {len(models)} models, {size / 1e6:.1f} MB")


def heavy(out):
    """Models that only a visit close up asks for, {name in the branch: file of the site}: spacecraft and whole wrecks. The light twins of wrecks and the
    probes of the first picture (*.glb.gz) stay in the site."""
    return {**{f"models/{d}/{f.name}": f for d in ("craft", "places") for f in sorted((out / d / "models").glob("*.glb"))},
            **{f"{PAST}/{f.relative_to(out / 'world' / PAST).as_posix()}": f for f in sorted((out / "world" / PAST).rglob("*")) if f.is_file()}}      # animals of the Earth's past


def blobs(files):
    """The names git gives to these files: whether the branch has the same ones is seen without a download."""
    names = subprocess.run(["git", "hash-object", "--no-filters", "--stdin-paths"], cwd=ROOT, input="\n".join(str(f.resolve()) for f in files.values()), check=True, capture_output=True, text=True).stdout.split()
    return dict(zip(files, names))


def shelf():
    """The branch `cities` as it is now: its commit and its models, {name: blob}."""
    git = lambda *a: subprocess.run(["git", *a], cwd=ROOT, check=True, capture_output=True, text=True).stdout
    git("fetch", "--depth", "1", "origin", SHELF)
    commit = git("rev-parse", "FETCH_HEAD").strip()
    return commit, {name: head.split()[2] for head, name in (line.split("\t") for line in git("ls-tree", "-r", commit, "models/", PAST + "/").splitlines())}


def away(out, address, keep=False):
    """GitHub Pages holds a gigabyte: the heavy models lie in the branch `cities`, and the site asks for them at the address of a commit, so that a build
    always gets its own models. Returns that address: models/ and bygone/ lie under it."""
    if not address:
        return None
    files = heavy(out)
    commit, there = shelf()
    lost = [name for name, blob in blobs(files).items() if there.get(name) != blob]
    if lost:
        raise SystemExit(f"{len(lost)} models are not in the branch {SHELF} yet ({', '.join(lost[:4])} ...): run examples/site.py --out {out} --push-models, then build again")
    if not keep:
        for f in files.values():
            f.unlink()
    return f"{address}{commit}/"


def push_models(a):
    """Adds the heavy models of a built site to the branch `cities`. Nothing is taken away there: older builds ask for theirs by the commit."""
    files, (commit, there) = heavy(a.out), shelf()
    names = blobs(files)
    fresh = {name: f for name, f in files.items() if there.get(name) != names[name]}
    if not fresh:
        print("the branch has them all")
        return
    with tempfile.TemporaryDirectory(prefix="genesis-shelf-") as d:
        env = {**os.environ, "GIT_INDEX_FILE": str(Path(d) / "index")}
        git = lambda *args, text=None: subprocess.run(["git", *args], cwd=ROOT, env=env, input=text, check=True, capture_output=True, text=True).stdout.strip()
        git("read-tree", commit)
        git("hash-object", "-w", "--no-filters", "--stdin-paths", text="\n".join(str(f.resolve()) for f in fresh.values()))
        git("update-index", "--add", "--index-info", text="".join(f"100644 {names[name]}\t{name}\n" for name in fresh))
        made = git("commit-tree", git("write-tree"), "-p", commit, "-m", "Models of spacecraft and wrecks for the site" + (f"\n\n{a.trailer}" if a.trailer else ""))
        git("push", "origin", f"{made}:refs/heads/{SHELF}")
    print(f"{len(fresh)} models, {sum(f.stat().st_size for f in fresh.values()) / 1e6:.0f} MB: {SHELF} {made[:8]}")


def lighten(out):
    """What stands between a first visit and the living planet, made lighter (docs/site.md). The server packs text and modules with gzip only.

    * every height.bin packed tighter, the same bytes inside;
    * <module>.wasm.br beside the modules of the viewer, for browsers that open brotli themselves;
    * first-height.bin, first-life.jpg, first-ground.jpg: maps of half the size, for the first picture only;
    * cloud-light.jpg and earth-small.webp: pictures for the screen of a phone."""
    import io
    from PIL import Image
    from evolution import read_heights, write_heights

    def tight(path):
        old = path.read_bytes()
        new = zlib.compress(zlib.decompress(old), 9)
        if len(new) < len(old):
            path.write_bytes(new)

    def picture(src, dst, size, **how):
        with Image.open(src) as im:
            im = im.convert("RGB")
            made = io.BytesIO()
            (im.resize(size, Image.BOX) if size != im.size else im).save(made, **how)
        dst.write_bytes(made.getvalue())

    def globe(path):
        maps, whole = path.parent, path.stat().st_size > 2e5
        tight(path)
        if whole and all((maps / f).exists() for f in ("life.jpg", "ground.jpg", "globe.json")):
            z = read_heights(path)
            h, w = z.shape
            write_heights(maps / "first-height.bin", z.reshape(h // 2, 2, w // 2, 2).mean(axis=(1, 3)))
            tight(maps / "first-height.bin")
            for name in ("life", "ground"):        # three numbers a pixel, not colours: each channel keeps its size
                picture(maps / f"{name}.jpg", maps / f"first-{name}.jpg", (w // 4, h // 4), format="JPEG", quality=90, subsampling=0, optimize=True)
        else:
            whole = False
        if whole and (maps / "cloud-layer.jpg").exists():
            picture(maps / "cloud-layer.jpg", maps / "cloud-light.jpg", (2048, 1024), format="JPEG", quality=78, subsampling=0, optimize=True, progressive=True)
        return f"{maps.relative_to(out).as_posix()}/" if whole and maps.parent.parent.name in ("atlas", "solar") else None

    with cf.ThreadPoolExecutor(os.cpu_count() or 2) as pool:
        first = [g for g in pool.map(globe, sorted(out.rglob("height.bin"))) if g]
    globes = json.loads((out / "globes.json").read_text(encoding="utf-8"))
    for g in first:
        globes[g]["first"] = True
    (out / "globes.json").write_text(json.dumps(globes, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    picture(out / "world" / "earth-half.jpg", out / "world" / "earth-small.webp", (2048, 1024), format="WEBP", quality=88, method=6)
    code = "const z=require('zlib'),f=require('fs');for(const p of process.argv.slice(1)){const b=f.readFileSync(p);f.writeFileSync(p+'.br',z.brotliCompressSync(b,{params:{[z.constants.BROTLI_PARAM_LGWIN]:24,[z.constants.BROTLI_PARAM_SIZE_HINT]:b.length}}))}"
    subprocess.run(["node", "-e", code, *(str(out / "world" / f) for f in ("engine.wasm", "ground.wasm", "homes.wasm"))], check=True)


NARROW, WIDE = "(max-width:820px)", "(min-width:821px)"
UPRIGHT = 1100      # an iPad of 11 and 13 inches held upright is 834 to 1032 pixels wide


def upright(text):
    """A large tablet held upright gets the page of a phone, the picture over the whole screen; on its side, the wide one. The sources know one border,
    820 pixels, in styles and in scripts; here every question about it learns of tablets, so that no two rules of a page answer differently."""
    def query(m):
        tall = f"(max-width:{UPRIGHT}px) and (orientation:portrait)"
        out = []
        for q in m[1].split(","):
            q = q.strip()
            if NARROW in q:
                out += [q, q.replace(NARROW, tall)]
            elif WIDE in q:
                out += [q.replace(WIDE, f"{WIDE} and (orientation:landscape)"), q.replace(WIDE, f"(min-width:{UPRIGHT + 1}px)")]
            else:
                out.append(q)
        return m[0].replace(m[1], ",".join(out))
    text = re.sub(r"@media\s*([^{};]*(?:820|821)px[^{};]*)\{", query, text)
    text = re.sub(r"matchMedia\((['\"])([^'\"]*820px[^'\"]*)\1\)", lambda m: f"matchMedia({m[1]}{query(re.match('(.*)', m[2]))}{m[1]})", text)
    asked = f"(window.GENESIS_TALL||(window.GENESIS_TALL=matchMedia('(max-width:820px),(max-width:{UPRIGHT}px) and (orientation:portrait)'))).matches"
    return re.sub(r"\binnerWidth ?(?:< ?821|<= ?820)\b", asked, re.sub(r"\binnerWidth ?(?:> ?820|>= ?821)\b", "!" + asked, text))


def stamp(out, engine):
    """Every page asks for its scripts and styles by the version of this build: a browser that keeps old files
    for ten minutes (GitHub Pages allows that) must not mix them with the new page."""
    for f in out.rglob("*"):
        if f.suffix in (".js", ".css") or f.name == "index.html":
            if f.relative_to(out).parts[0] in ("moon", "stage", "toi-715b", "catalog") or not re.search(r"\b82[01]\b", old := f.read_text(encoding="utf-8")):
                continue
            if (new := upright(old)) != old:
                f.write_text(new, encoding="utf-8")
    pages, own = [p for p in out.rglob("index.html")], re.compile(r'((?:src|href)="(?!https?:)[^"?#]+\.(?:js|css))"')
    files = sorted(f for f in out.rglob("*") if f.suffix in (".js", ".css", ".json", ".html"))
    v = "?v=" + hashlib.sha256(b"".join(f.read_bytes() for f in files)).hexdigest()[:10]
    # The engine, its modules and the workers start only together: they carry a mark of their own, so that a build with the same engine is not fetched anew.
    pair = "?e=" + hashlib.sha256(b"".join(f.read_bytes() for f in sorted((out / "world").glob("*")) if f.suffix in (".js", ".wasm"))).hexdigest()[:10]
    # Which build a screenshot shows: the commit and the time, small in the corner of every page.
    head = subprocess.run(["git", "rev-parse", "--short=7", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
    when = datetime.datetime.now(datetime.timezone(datetime.timedelta(hours=3))).strftime("%d.%m.%Y %H:%M")
    mark = f'<small class="build" aria-hidden="true" style="position:fixed;left:8px;bottom:3px;z-index:9;pointer-events:none;font:11px/1 sans-serif;color:#fff;opacity:.85;text-shadow:0 0 2px #000,0 0 3px #000,0 1px 5px #000">{when} · {head} · {engine}</small>\n'
    for p in pages:
        text = own.sub(lambda m: m.group(1) + v + '"', p.read_text(encoding="utf-8"))
        text = text.replace("<head>", f"<head><script>window.GENESIS_V='{v}';window.GENESIS_PAIR='{pair}';window.GENESIS_PACKED=true</script>", 1)
        text = re.sub(r'<a([^>]*)>(<img[^>]*genesis\.svg[^>]*>)</a>', POWERED, text, count=1)
        p.write_text(text.replace("</body>", mark + "</body>", 1), encoding="utf-8")


TRIAL = "site-check"


def carry(name):
    """A page of site/carry/ with the two addresses written into it."""
    text = (HERE / "site" / "carry" / name).read_text(encoding="utf-8")
    for key, value in {"NEW": URL, "OLD": OLD_URL, "BASE": "/" + OLD_URL.split("/", 3)[3]}.items():
        text = text.replace("{{" + key + "}}", value)
    return text


def leave(a):
    """The old address after the move: one page that hands over what the browser keeps and opens the same place at the new address. Also there: the fresh orbits,
    which sky.yml and lunar-ephemeris.yml write and the scripts read from this branch by its raw address."""
    def git(*args, cwd=ROOT):
        return subprocess.run(["git", *args], cwd=cwd, check=True, capture_output=True, text=True).stdout.strip()
    git("fetch", "--depth", "1", "origin", "gh-pages")
    now, tree = git("rev-parse", "FETCH_HEAD"), Path(tempfile.mkdtemp(prefix="genesis-old-"))      # FETCH_HEAD is not known in another worktree
    git("worktree", "add", "--no-checkout", "--detach", str(tree), now)
    try:
        git("read-tree", "--empty", cwd=tree)
        git("checkout", now, "--", ".nojekyll", LIVE, f"{MOON}/lro.json", f"{MOON}/vsm/lro.json", cwd=tree)
        for name in ("index.html", "404.html"):
            (tree / name).write_text(carry("moved.html"), encoding="utf-8")
        git("add", "-A", "-f", ".", cwd=tree)
        git("commit", "-m", f"The site has moved to {URL}" + (f"\n\n{a.trailer}" if a.trailer else ""), cwd=tree)
        if a.trial:
            print("not pushed:", git("rev-parse", "HEAD", cwd=tree), *git("ls-tree", "-r", "--name-only", "HEAD", cwd=tree).splitlines(), sep="\n")
        else:
            git("push", "origin", "HEAD:gh-pages", cwd=tree)
            print(f"{OLD_URL} leads to {URL}")
    finally:
        git("worktree", "remove", "--force", str(tree))


def publish(a):
    def git(*args, cwd=ROOT):
        return subprocess.run(["git", *args], cwd=cwd, check=True, capture_output=True, text=True).stdout.strip()
    if not (a.out / "site.js").exists():
        raise SystemExit(f"{a.out} is not a built site")
    broken = [str(f.relative_to(a.out)) for f in sorted(a.out.rglob("*.js")) if "three" not in f.parts and (re.search(rb"^(<<<<<<< |>>>>>>> )", f.read_bytes(), re.M)
              or f.parent.name == "lang" and subprocess.run(["node", "--check", str(f)], capture_output=True).returncode)]
    old = [str(f.relative_to(a.out)) for f in sorted(a.out.rglob("*")) if f.suffix in (".js", ".html") and MOON not in f.parts and AHEAD.search(f.read_text(encoding="utf-8", errors="replace"))]
    if old:                                        # one such place and Safari before 16.4 drops the whole file: an iPad showed an empty page
        raise SystemExit("not published, Safari before 16.4 cannot read (?<= or (?<! or static {} in: " + ", ".join(old))
    if broken:                                     # a merge left half done takes a language or the whole page away
        raise SystemExit("not published, these scripts are broken: " + ", ".join(broken))
    source = git("rev-parse", "--short", "HEAD")
    tree = Path(tempfile.mkdtemp(prefix="genesis-pages-"))
    git("fetch", "--depth", "1", HOME, "gh-pages")
    git("worktree", "add", "--detach", str(tree), "FETCH_HEAD")
    try:
        moving = not (tree / MOON).exists()
        if moving:                                 # once: the lunar demo used to live at the root of the address
            (tree / MOON).mkdir()
            for f in list(tree.iterdir()):
                if f.name not in (".git", ".nojekyll", DOMAIN, MOON, OLD):
                    f.rename(tree / MOON / f.name)
        for f in list(tree.iterdir()):
            if f.name not in (".git", ".nojekyll", DOMAIN, MOON, LIVE):
                shutil.rmtree(f) if f.is_dir() else f.unlink()
        shutil.copytree(a.out, tree, dirs_exist_ok=True)
        for page in ("", "atlas/", "toi-715b/"):   # links given out before the move
            (tree / OLD / page).mkdir(parents=True, exist_ok=True)
            (tree / OLD / page / "index.html").write_text(MOVED.format(to="../" * (1 + page.count("/")) + page), encoding="utf-8")
        (tree / "vsm").mkdir()
        (tree / "vsm" / "index.html").write_text(MOVED.format(to=f"../{MOON}/vsm/"), encoding="utf-8")
        total = sum(f.stat().st_size for f in tree.rglob("*") if f.is_file() and ".git" not in f.relative_to(tree).parts) / 1e6
        print(f"the site takes {total:.0f} MB of 1000")
        if total > a.room:
            raise SystemExit(f"not published: {total:.0f} MB, more than {a.room}. Move what is asked for on demand to the branch {SHELF} (heavy())")
        git("add", "-A", "-f", ".", cwd=tree)
        if not git("status", "--porcelain", cwd=tree):
            print("nothing to publish")
            return
        names = git("diff", "--cached", "--name-only", "--no-renames", cwd=tree).splitlines()
        # The lunar thread owns moon/: after the move the site never touches it.
        if not moving and any(n.startswith(MOON + "/") for n in names):
            raise SystemExit("the commit would touch files of " + MOON)
        git("commit", "-m", f"Publish the GENESIS site from {source}" + (f"\n\n{a.trailer}" if a.trailer else ""), cwd=tree)
        # A trial is the same commit on a branch nobody serves: Windows opens it first (windows-start.yml), then it goes to gh-pages as it is.
        git("push", *(["origin", "--force", f"HEAD:refs/heads/{TRIAL}"] if a.trial else [HOME, "HEAD:gh-pages"]), cwd=tree)
        print(f"{len(names)} files changed, {git('rev-parse', '--short', 'HEAD', cwd=tree)}: {URL}")
    finally:
        git("worktree", "remove", "--force", str(tree))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--atlas", type=Path, help="folder written by examples/atlas.py")
    ap.add_argument("--out", type=Path, default=Path("site"))
    ap.add_argument("--kit", type=Path, default=HERE / "scene" / "kit", help="folder with the soil and rock maps")
    ap.add_argument("--stage", type=Path, default=os.environ.get("GENESIS_STAGE"), help="build of examples/stage (docs/stage.md)")
    ap.add_argument("--gltfpack", default="", help="gltfpack program or its cli.js; without it the models stay unpacked")
    ap.add_argument("--showcase", type=Path, help="folder written by examples/showcase.py")
    ap.add_argument("--peaks", default="https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/cities/peaks/", help="address of <body>/heights/ with the measured heights of the Moon and Mars, in the same branch; empty: they are put into the site")
    ap.add_argument("--relief", default="https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/relief/", help="address of the small heights of the whole Earth (tools/globe/earth_relief.py), in the branch `relief`; empty: the ground waits for the open archive of heights")
    ap.add_argument("--cities", default="https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/cities/", help="address of the cells of the cities; they live in the branch `cities`, the site has no room for them")
    ap.add_argument("--models", default="https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/", help="address of the branch with the heavy models, a commit follows; empty: they stay in the site")
    ap.add_argument("--keep-models", action="store_true", help="the site keeps its copies of the heavy models too, for pages of the build before")
    ap.add_argument("--push-models", action="store_true", help="add the heavy models of a built site to that branch")
    ap.add_argument("--room", type=int, default=ROOM, help="publish nothing larger than this, MB")
    ap.add_argument("--world", type=Path, help="folder written by examples/world/build.sh: the scene of all worlds, on AIVERSE")
    ap.add_argument("--model", type=Path, help="folder written by examples/site/forge/build.sh: GENESIS for the tab «Собрать свою систему»; without it the site has no such tab")
    ap.add_argument("--publish", action="store_true", help=f"push the built site to gh-pages of {HOME}")
    ap.add_argument("--leave", action="store_true", help=f"put the page of site/carry/ at {OLD_URL}, once {URL} works; with --trial nothing is pushed")
    ap.add_argument("--trial", action="store_true", help=f"with --publish: put the commit on the branch {TRIAL} instead, to be opened on Windows before it is served")
    ap.add_argument("--trailer", default="", help="last lines of the commit message")
    a = ap.parse_args()
    if a.push_models:
        push_models(a)
        return
    if a.leave:
        leave(a)
        return
    if a.atlas:
        if not a.stage or not a.world:
            ap.error("--stage and --world are needed to build")
        build(a)
    elif not a.publish:
        ap.error("give --atlas to build, --publish to push, or both")
    if a.publish:
        publish(a)


if __name__ == "__main__":
    main()
