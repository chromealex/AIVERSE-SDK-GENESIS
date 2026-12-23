"""The data of the desktop application: the published site with everything it asks the net for lying beside it (docs/desktop.md).

    python3 tools/desktop/bundle.py --site GH_PAGES --shelf CITIES --relief RELIEF --out DATA

--site and --shelf are checkouts of the branches gh-pages and cities, --relief is made by relief.py. The scene and the pages stay as they are
published: only addresses change, and every change is counted, so a site that has moved on stops the build instead of losing a layer in silence.
The application answers three addresses itself, `far/heights/`, `far/map/` and `far/aircraft.bin` (serve.mjs says how): from the disk, then from
the net when there is one, and at once with "there is none" when there is not.
"""
import argparse
import concurrent.futures as cf
import json
import os
import re
import shutil
import urllib.request
from pathlib import Path

HOME = "https://chromealex.github.io/AIVERSE-SDK-GENESIS/"
RAW = "https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/"
FONT = "https://fonts.googleapis.com/css2?family=Geologica:wght@100..900&display=swap"
# The viewer before the one scene and what only it reads; the lunar page of its own.
OLD = ["moon", "genesis", "explore-old.js", "places/places-old.js", "atlas/ground", "atlas/fauna", "atlas/macro", "atlas/heights", "world/index.html", ".git", ".nojekyll", ".gitattributes",
       *(f"atlas/{n}.js" for n in ("orbit", "ground", "fauna", "macro", "forest", "ice", "water", "sea", "sea-life", "clouds", "landforms", "heights", "space", "sites")),
       "solar/solar.js", "solar/dive.js", "solar/rock.js", "solar/probe.js"]

# A tile the application does not have is grown from the nearest wider one that it has: smooth, with the step of the measurements told to the scene, which draws
# the finer relief itself (planet/Heights.h).
GROWN = r"""
const grids = new Map();
async function grid(z, x, y, stop, turn) {      // heights of a tile, 256 x 256, and its sources
  const n = 2 ** z; x = ((x % n) + n) % n; y = Math.max(0, Math.min(n - 1, y)); const name = `terrarium/${z}/${x}/${y}`; let t = grids.get(name);
  if (!t) {
    t = (async () => {
      const [b, by] = await archive(name + '.png', stop, turn), v = new Float32Array(65536), up = /^up:(\d+)$/.exec(by);
      if (!up) { const raw = await png(b), c = raw.length / 65536; for (let i = 0; i < 65536; i++) v[i] = raw[i * c] * 256 + raw[i * c + 1] + raw[i * c + 2] / 256 - 32768; return { v, by, raw }; }
      const Z = +up[1], k = 2 ** (z - Z), side = 256 * 2 ** Z, at = [], X = x * 256 / k, Y = y * 256 / k, from = [Math.floor(X - .5) - 1, Math.floor(Y - .5) - 1], w = Math.ceil(256 / k) + 4, near = new Map();
      for (let j = 0; j < w; j++) for (let i = 0; i < w; i++) { const p = Math.max(0, Math.min(side - 1, from[1] + j)), q = from[0] + i, key = Math.floor(q / 256) + ',' + (p >> 8); if (!near.has(key)) near.set(key, null); at.push([key, (p & 255) * 256 + (((q % 256) + 256) % 256)]); }
      await Promise.all([...near.keys()].map(async key => { const [a, b] = key.split(',').map(Number); near.set(key, (await grid(Z, a, b, stop, turn)).v); }));
      const low = Float32Array.from(at, ([key, i]) => near.get(key)[i]), W = t => [((2 - t) * t - 1) * t / 2, ((3 * t - 5) * t * t + 2) / 2, ((4 - 3 * t) * t + 1) * t / 2, (t - 1) * t * t / 2];
      const line = s => Array.from({ length: 256 }, (_, i) => { const u = s + (i + .5) / k - .5, a = Math.floor(u); return [a, W(u - a)]; }), cols = line(X), rows = line(Y);
      for (let j = 0; j < 256; j++) for (let i = 0; i < 256; i++) { const [a, p] = cols[i], [b, q] = rows[j]; let h = 0; for (let m = 0; m < 4; m++) { const o = (b - 1 + m - from[1]) * w + a - 1 - from[0]; h += q[m] * (low[o] * p[0] + low[o + 1] * p[1] + low[o + 2] * p[2] + low[o + 3] * p[3]); } v[j * 256 + i] = h; }
      const raw = new Uint8Array(196608); for (let i = 0; i < 65536; i++) { const e = Math.round((v[i] + 32768) * 256); raw[3 * i] = e >> 16; raw[3 * i + 1] = e >> 8 & 255; raw[3 * i + 2] = e & 255; }
      return { v, by: Z > 10 ? 'srtm/grown' : Z > 8 ? 'gmted/grown_mea075' : 'gmted/grown', raw };
    })();
    grids.set(name, t); t.catch(() => grids.delete(name)); if (grids.size > 40) grids.delete(grids.keys().next().value);
  }
  return t;
}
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


def fonts(out):
    """The type of the page and the letters of Chinese and Japanese, from Google Fonts (all of them under the SIL Open Font License)."""
    (out / "fonts").mkdir()
    for name, weights in (("Geologica", "100..900"), ("Noto Sans SC", "300..800"), ("Noto Sans JP", "300..800")):
        word, url = name.lower().replace(" ", "-"), f"https://fonts.googleapis.com/css2?family={name.replace(' ', '+')}:wght@{weights}&display=swap"
        ask = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.0 Safari/605.1.15"})
        css = urllib.request.urlopen(ask, timeout=30).read().decode()
        files = {u: f"{word}-{i}.woff2" for i, u in enumerate(dict.fromkeys(re.findall(r"url\((https://[^)]+)\)", css)))}
        with cf.ThreadPoolExecutor(8) as pool:
            for f, data in zip(files.values(), pool.map(lambda u: urllib.request.urlopen(u, timeout=60).read(), files)):
                (out / "fonts" / f).write_bytes(data)
        (out / "fonts" / f"{word}.css").write_text(re.sub(r"url\((https://[^)]+)\)", lambda m: f"url({files[m[1]]})", css), encoding="utf-8")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    for name in ("site", "shelf", "relief", "out"):
        ap.add_argument("--" + name, type=Path, required=True)
    a = ap.parse_args()
    out = a.out
    if out.exists():
        raise SystemExit(f"{out} is there already")
    lay(a.site, out, OLD)
    for part in ("cells", "net", "over", "world", "landmarks"):
        lay(a.shelf / part, out / "cities" / part)
    for f in ("index.bin", "runways.bin", "README.md"):
        shutil.copy(a.shelf / f, out / "cities")
    lay(a.shelf / "peaks", out / "peaks")
    lay(a.relief, out / "far" / "heights")
    with urllib.request.urlopen(RAW + "aircraft/aircraft.bin", timeout=60) as r:
        (out / "far" / "aircraft.bin").write_bytes(r.read())
    for f in ("index.html", "site.js", "explore.js", "world/world.js", "world/ground-worker.js", "toi-715b/index.html", "atlas/i18n.js"):
        own(out / f)
    fonts(out)

    swap(out, "site.js", (f'"cities": "{RAW}cities/"', '"cities": "cities/"', 1), (f'"peaks": "{RAW}cities/peaks/"', '"peaks": "peaks/"', 1))
    text = (out / "site.js").read_text(encoding="utf-8")
    text, n = re.subn(r'"models": "https://[^"]+"', '"models": ""', text)
    if n != 1 or "https://raw." in text:
        raise SystemExit("site.js still asks the net for data")
    (out / "site.js").write_text(text, encoding="utf-8")
    lost = [f.name for part in ("craft", "places") for f in (a.shelf / "models" / part).glob("*.glb") if not (out / part / "models" / f.name).exists()]
    if lost:                                       # the site keeps no copies of its own any more
        for part in ("craft", "places"):
            lay(a.shelf / "models" / part, out / part / "models")
    swap(out, "world/world.js",
         ("['https://s3.amazonaws.com/elevation-tiles-prod/', 'https://elevation-tiles-prod.s3.us-east-1.amazonaws.com/']", "[HERE + '../far/heights/', HERE + '../far/heights/']", 1),
         (f"'{RAW}aircraft/aircraft.bin'", "HERE + '../far/aircraft.bin'", 1),
         ("far = /^https:/.test(url)", "far = /^https?:/.test(url)", 1))      # the map of the towns comes from the application, over http
    swap(out, "world/ground-worker.js",
         ("const STORE = 'https://overturemaps-extras-us-west-2.s3.us-west-2.amazonaws.com/'", "const STORE = new URL('../far/map/', self.location.href).href", 1),
         ("const got = await archive(name + '.png', stop, own.turn), raw = await png(got[0]), [, z, x, y] = name.split('/').map(Number); held([raw, got[1]],", "const [, z, x, y] = name.split('/').map(Number), { raw, by } = await grid(z, x, y, stop, own.turn); held([raw, by],", 1),
         ("/// A piece of a file; from a server", GROWN.strip() + "\n/// A piece of a file; from a server", 1),
         ("async function mapTile(theme, z, x, y, only, turn = 1) {", "const mapTile = (...a) => mapped(...a).catch(e => { if (/: 4\\d\\d$|^no release/.test(e.message)) return EMPTY; throw e; });      // without a net a town that is not at hand has no houses\nasync function mapped(theme, z, x, y, only, turn = 1) {", 1))
    swap(out, "explore.js", ("link=()=>{const u=new URL(location.href),", f"link=()=>{{const u=new URL('{HOME}'),", 1))      # the link is for others: they have no application
    swap(out, "atlas/i18n.js", ("l.href=`https://fonts.googleapis.com/css2?family=${f.replace(/ /g,'+')}:wght@300..800&display=swap`", "l.href=new URL('../fonts/'+f.toLowerCase().replace(/ /g,'-')+'.css',I18N).href", 1),
         ("function font(c){", "const I18N=document.currentScript.src;\nfunction font(c){", 1))
    link = '<link rel="preconnect" href="https://fonts.googleapis.com"><link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>\n'
    swap(out, "index.html", (link, "", 1), (FONT, "fonts/geologica.css", 1),
         ("https://github.com/chromealex/AIVERSE-SDK-GENESIS/blob/main/examples/solar/CREDITS.md", "CREDITS.txt", 2))
    shutil.copy(out / "solar" / "CREDITS.md", out / "CREDITS.txt")
    page = (out / "toi-715b" / "index.html").read_text(encoding="utf-8")
    page = re.sub(r"https://fonts\.googleapis\.com/css2\?family=Geologica[^\"']*", "../fonts/geologica.css", page)
    (out / "toi-715b" / "index.html").write_text(page, encoding="utf-8")
    files = [f for f in out.rglob("*") if f.is_file()]
    print(len(files), "files,", round(sum(f.stat().st_size for f in files) / 1e6), "MB")


if __name__ == "__main__":
    main()
