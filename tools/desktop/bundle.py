"""The data of the desktop application: the published site with everything it asks the net for lying beside it (docs/desktop.md).

    python3 tools/desktop/bundle.py --site GH_PAGES --shelf CITIES --earth EARTH --scene SCENE --out DATA

--scene is the scene without the station, of the same commit as the published one (scene.sh). --site and --shelf are checkouts of the branches gh-pages and cities, --earth holds relief.bin and towns.bin (relief.py, towns.py). The scene and the pages stay as they are
published: only addresses change, and every change is counted, so a site that has moved on stops the build instead of losing a layer in silence.
The application answers four addresses itself, `far/heights/`, `far/town/`, `far/map/` and `far/aircraft.bin` (serve.mjs says how): from the disk, then from
the net when there is one, and at once with "there is none" when there is not.
"""
import argparse
import concurrent.futures as cf
import json
import os
import re
import shutil
import time
import urllib.request
import zlib
from pathlib import Path

import without

HOME = "https://chromealex.github.io/AIVERSE-SDK-GENESIS/"
RAW = "https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/"
FONT = "https://fonts.googleapis.com/css2?family=Geologica:wght@100..900&display=swap"
# The viewer before the one scene and what only it reads; the lunar page of its own.
OLD = ["moon", "genesis", "explore-old.js", "places/places-old.js", "atlas/ground", "atlas/fauna", "atlas/macro", "atlas/heights", "world/index.html", ".git", ".nojekyll", ".gitattributes",
       *(f"atlas/{n}.js" for n in ("orbit", "ground", "fauna", "macro", "forest", "ice", "water", "sea", "sea-life", "clouds", "landforms", "heights", "space", "sites")),
       "solar/solar.js", "solar/dive.js", "solar/rock.js", "solar/probe.js"]

# The map of the towns (Shelf.h): whole tiles as Overture has them, `light` ones with houses set up along their ways. For those a quick net is asked first.
TOWN = """const built = new BroadcastChannel('genesis-built');
async function mapTile(theme, z, x, y, only, turn = 1) {
  const net = () => mapped(theme, z, x, y, only, turn).catch(e => { if (/: 4\\d\\d$|^no release/.test(e.message)) return null; throw e; }); if (only) return await net() || EMPTY;
  const r = await fetch(new URL(`../far/town/${theme}/${z}/${x}/${y}`, self.location.href)), kind = r.headers.get('x-kind'), kept = new Uint8Array(await r.arrayBuffer()); if (kind === 'whole') return kept;
  const got = await net(); if (got && got.length) return got; if (theme === 'buildings' && kept.length) built.postMessage(x + '-' + y); return kept;
}
"""
# Houses that were set up and not mapped are named as such, beside the names of the sources.
MADE = """
  { const all = new Set(), said = credit.textContent, words = { ru: 'Дома здесь расставлены расчётом: число и размер по карте', en: 'Houses here are placed by calculation: number and size from the map', es: 'Las casas están colocadas por cálculo: número y tamaño según el mapa', pt: 'As casas estão colocadas por cálculo: número e tamanho segundo o mapa', fr: 'Maisons placées par calcul : nombre et taille selon la carte', de: 'Häuser hier rechnerisch gesetzt: Anzahl und Größe nach der Karte', zh: '此处房屋由计算摆放：数量和大小取自地图', ja: 'ここの家は計算で配置：数と大きさは地図による' };
    new BroadcastChannel('genesis-built').onmessage = e => all.add(e.data);
    setInterval(() => { if (credit.hidden) return; const s = view.state(), n = 16384, a = s.lat * Math.PI / 180, x = Math.floor((s.lon + 180) / 360 * n), y = Math.floor((1 - Math.asinh(Math.tan(a)) / Math.PI) / 2 * n); let near = false;
      if (s.altitude < 6000) for (let j = -1; j < 2; j++) for (let i = -1; i < 2; i++) near = near || all.has((x + i) + '-' + (y + j)); const text = near ? said + ' · ' + (words[T.code] || words.en) : said; if (credit.textContent !== text) credit.textContent = text; }, 1000); }"""


EARTH = """The packed Earth of this application (far/) is not under the licence of GENESIS.

far/towns.bin   A database derived from Overture Maps: (c) OpenStreetMap contributors, Overture Maps Foundation, and the makers named at
                https://docs.overturemaps.org/attribution/. Made available under the Open Database License 1.0, https://opendatacommons.org/licenses/odbl/1-0/.
                Shapes were simplified, and in thinly built places only the number and the size of the houses are kept. The programs that make and
                read it: https://github.com/chromealex/AIVERSE-SDK-GENESIS/tree/main/tools/desktop

far/relief.bin  Heights changed (rounded, packed) from Terrain Tiles, https://registry.opendata.aws/terrain-tiles/. Their sources: 3DEP, SRTM, GMTED2010
                courtesy of the U.S. Geological Survey; ETOPO1 - NOAA; ArcticDEM - Polar Geospatial Center, DigitalGlobe, NSF awards 1043681, 1559691,
                1542736; EU-DEM - produced using Copernicus data and information funded by the European Union; Kartverket (CC BY 4.0); Geoscience
                Australia (CC BY 4.0); LINZ (CC BY 3.0 NZ); offene Daten Oesterreichs (CC BY 3.0 AT); Environment Agency (OGL v3); Open Government
                Licence - Canada; INEGI.

far/aircraft.bin  adsb.lol, Open Database License 1.0.

All other sources: CREDITS.txt and NOTICE.txt.
"""


def swap(root, name, *pairs):
    f = root / name
    text = f.read_text(encoding="utf-8")
    for old, new, times in pairs:
        if text.count(old) != times:
            raise SystemExit(f"{name}: `{old[:70]}` stands there {text.count(old)} times, not {times}: the site has changed, look at bundle.py")
        text = text.replace(old, new)
    f.write_text(text, encoding="utf-8")


def lay(src, dst, skip=()):
    """Hard links where the disk allows: the data are more than a gigabyte."""
    def put(a, b):
        try:
            os.link(a, b)
        except OSError:
            shutil.copy2(a, b)
    shutil.copytree(src, dst, copy_function=put, dirs_exist_ok=True, ignore=lambda d, names: [n for n in names if (Path(d) / n).relative_to(src).as_posix() in skip])


def own(f):
    """A file of its own before it is written: a link would change the checkout too."""
    data = f.read_bytes()
    f.unlink()
    f.write_bytes(data)


def press(f):
    """Files that shrink lie packed (raw deflate, `name.pressed`); the application unpacks them as it hands them out."""
    data = f.read_bytes()
    pack = zlib.compressobj(9, zlib.DEFLATED, -15)
    small = pack.compress(data) + pack.flush()
    if len(small) > .95 * len(data):
        return 0
    f.with_name(f.name + ".pressed").write_bytes(small)
    f.unlink()
    return len(data) - len(small)


def bring(ask):
    for turn in range(5):
        try:
            with urllib.request.urlopen(ask, timeout=60) as r:
                return r.read()
        except OSError:                              # the server of the fonts likes to hang up
            if turn == 4:
                raise
            time.sleep(2 + 3 * turn)


def fonts(out):
    """The type of the page and the letters of Chinese and Japanese, from Google Fonts (all of them under the SIL Open Font License)."""
    (out / "fonts").mkdir(exist_ok=True)      # the site has letters of its own there
    for name, weights in (("Geologica", "100..900"), ("Noto Sans SC", "300..800"), ("Noto Sans JP", "300..800")):
        word, url = name.lower().replace(" ", "-"), f"https://fonts.googleapis.com/css2?family={name.replace(' ', '+')}:wght@{weights}&display=swap"
        ask = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.0 Safari/605.1.15"})
        css = bring(ask).decode()
        files = {u: f"{word}-{i}.woff2" for i, u in enumerate(dict.fromkeys(re.findall(r"url\((https://[^)]+)\)", css)))}
        with cf.ThreadPoolExecutor(8) as pool:
            for f, data in zip(files.values(), pool.map(bring, files)):
                (out / "fonts" / f).write_bytes(data)
        (out / "fonts" / f"{word}-OFL.txt").write_bytes(bring(f"https://raw.githubusercontent.com/google/fonts/main/ofl/{word.replace('-', '')}/OFL.txt"))      # the licence travels with the letters
        (out / "fonts" / f"{word}.css").write_text(re.sub(r"url\((https://[^)]+)\)", lambda m: f"url({files[m[1]]})", css), encoding="utf-8")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    for name in ("site", "shelf", "earth", "scene", "out"):
        ap.add_argument("--" + name, type=Path, required=True)
    a = ap.parse_args()
    out = a.out
    if out.exists():
        raise SystemExit(f"{out} is there already")
    made, seen = ((f / "COMMIT.txt").read_text(encoding="utf-8").split()[0] for f in (a.scene, a.site / "world"))
    if made != seen:
        raise SystemExit(f"the scene in {a.scene} is of {made[:9]}, that of the site of {seen[:9]}: run scene.sh for it")
    lay(a.site, out, OLD)
    for part in ("cells", "net", "over", "world", "landmarks"):
        lay(a.shelf / part, out / "cities" / part)
    for f in ("index.bin", "runways.bin", "README.md"):
        shutil.copy(a.shelf / f, out / "cities")
    lay(a.shelf / "peaks", out / "peaks")
    lay(a.shelf / "bygone", out / "bygone")
    lay(a.earth, out / "far")
    (out / "far" / "aircraft.bin").write_bytes(bring(RAW + "aircraft/aircraft.bin"))
    for f in ("index.html", "site.js", "explore.js", "scene.js", "world/world.js", "world/ground-worker.js", "toi-715b/index.html", "atlas/i18n.js"):
        own(out / f)
    fonts(out)

    swap(out, "site.js", (f'"cities": "{RAW}cities/"', '"cities": "cities/"', 1), (f'"peaks": "{RAW}cities/peaks/"', '"peaks": "peaks/"', 1),
         (f'"relief": "{RAW}relief/"', '"relief": ""', 1))      # the application unpacks finer heights itself
    text = (out / "site.js").read_text(encoding="utf-8")
    text, n = re.subn(r'"models": "https://[^"]+"', '"models": ""', text)
    text, m = re.subn(r'"past": (?:"https://[^"]+"|false)', '"past": "bygone/"', text)
    if (n, m) != (1, 1) or "https://raw." in text:
        raise SystemExit("site.js still asks the net for data")
    (out / "site.js").write_text(text, encoding="utf-8")
    lost = [f.name for part in ("craft", "places") for f in (a.shelf / "models" / part).glob("*.glb") if not (out / part / "models" / f.name).exists()]
    if lost:                                       # the site keeps no copies of its own any more
        for part in ("craft", "places"):
            lay(a.shelf / "models" / part, out / part / "models")
    swap(out, "world/world.js",
         ("['https://s3.amazonaws.com/elevation-tiles-prod/', 'https://elevation-tiles-prod.s3.us-east-1.amazonaws.com/']", "[HERE + '../far/heights/', HERE + '../far/heights/']", 1),
         (f"'{RAW}aircraft/aircraft.bin'", "HERE + '../far/aircraft.bin'", 1))
    for f in ("engine.js", "engine.wasm"):
        (out / "world" / f).unlink()
        shutil.copyfile(a.scene / f, out / "world" / f)
    for f in ("engine.wasm.br", "ground.wasm.br", "homes.wasm.br"):      # they are packed once, by press()
        (out / "world" / f).unlink()
    swap(out, "world/world.js", ("BROTLI = PACKED && ", "BROTLI = false && ", 1))
    swap(out, "index.html", ("if(light)try{new DecompressionStream('brotli');br='.br';}catch(_){}", "", 1), ("GENESIS_PACKED?['engine.wasm.br','ground.wasm.br']:[]", "GENESIS_PACKED?[]:[]", 1))
    swap(out, "world/ground-worker.js",
         ("const STORE = 'https://overturemaps-extras-us-west-2.s3.us-west-2.amazonaws.com/'", "const STORE = new URL('../far/map/', self.location.href).href", 1),
         ("async function mapTile(theme, z, x, y, only, turn = 1) {", TOWN + "async function mapped(theme, z, x, y, only, turn = 1) {", 1))
    swap(out, "scene.js", ("canvas.after(credit);", "canvas.after(credit);" + MADE, 1))
    swap(out, "explore.js", ("link=()=>{const u=new URL(location.href),", f"link=()=>{{const u=new URL('{HOME}'),", 1))      # the link is for others: they have no application
    swap(out, "atlas/i18n.js", ("l.href=`https://fonts.googleapis.com/css2?family=${f.replace(/ /g,'+')}:wght@300..800&display=swap`", "l.href=new URL('../fonts/'+f.toLowerCase().replace(/ /g,'-')+'.css',I18N).href", 1),
         ("function font(c){", "const I18N=document.currentScript.src;\nfunction font(c){", 1))
    (out / "LICENSE-EARTH.txt").write_text(EARTH, encoding="utf-8")
    link = '<link rel="preconnect" href="https://fonts.googleapis.com"><link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>\n'
    swap(out, "index.html", (link, "", 1), (FONT, "fonts/geologica.css", 1),
         ("https://github.com/chromealex/AIVERSE-SDK-GENESIS/blob/main/examples/solar/CREDITS.md", "CREDITS.txt", 2))
    shutil.copy(out / "solar" / "CREDITS.md", out / "CREDITS.txt")
    page = (out / "toi-715b" / "index.html").read_text(encoding="utf-8")
    page = re.sub(r"https://fonts\.googleapis\.com/css2\?family=Geologica[^\"']*", "../fonts/geologica.css", page)
    (out / "toi-715b" / "index.html").write_text(page, encoding="utf-8")
    without.remove(out)
    loose = [f for f in out.rglob("*") if f.is_file() and out / "far" not in f.parents and f.suffix in (".js", ".json", ".css", ".html", ".csv", ".svg", ".glb", ".wasm", ".bin")]
    with cf.ThreadPoolExecutor() as pool:
        print("packed away", round(sum(pool.map(press, loose)) / 1e6), "MB")
    files = [f for f in out.rglob("*") if f.is_file()]
    print(len(files), "files,", round(sum(f.stat().st_size for f in files) / 1e6), "MB")


if __name__ == "__main__":
    main()
