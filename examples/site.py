"""The GENESIS site: a home page, the atlas of planets and the page of TOI-715 b, ready for GitHub Pages.

    python3 examples/atlas.py --bin BUILD --out atlas --three THREE examples/planets/atlas.json
    python3 examples/site.py --atlas atlas --out site --three THREE --gltfpack GLTFPACK [--showcase page]
    python3 examples/site.py --out site --publish                    # push it to the gh-pages branch

* --atlas is a folder written by examples/atlas.py; its models are packed with gltfpack (meshopt, names kept)
  and its page gets three.js from the site itself instead of a CDN;
* --showcase is a folder written by examples/showcase.py (docs/showcase.md); without it the home page has no card for it;
* --three is an unpacked `three` 0.160 package, --gltfpack the npm package `gltfpack` (its cli.js) or the native program.

The site lives in the `genesis/` folder of the gh-pages branch, beside the lunar demo that owns the root of the
address. --publish replaces that folder only, checks that nothing else changes, commits and pushes without force.
docs/site.md has the details. The pages are in Russian.
"""
import argparse
import concurrent.futures as cf
import datetime
import json
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
FOLDER = "genesis"
URL = "https://chromealex.github.io/AIVERSE-SDK-GENESIS/genesis/"
LEAD = "kepler-452b"
NAMES = {"Earth": "Земля", "Mars": "Марс", "Venus": "Венера", "Planet of an F star": "Планета звезды класса F",
         "Super-Earth of a K star": "Суперземля звезды класса K",
         "Proxima Centauri b, near-infrared photosynthesis": "Proxima Centauri b, фотосинтез в инфракрасном свете"}
CREW = ["grazer", "canopy", "predator", "flyer", "swimmer", "crawler", "shrub", "ground", "aquatic"]
NAV = """<nav class="site" aria-label="Сайт GENESIS"><a href="../" aria-label="GENESIS, главная"><img src="../genesis.svg" alt="GENESIS"></a><a href="../#planets">Все планеты</a></nav>"""


def title(entry):
    name = entry["name"].replace(" (hypothetical)", "")
    out = NAMES.get(name, name)
    if entry["name"] != name:
        out += " (гипотетическая)"
    if (entry.get("request", {}).get("exoplanet") or {}).get("atmosphere") == "retained":
        out += " (с атмосферой)"
    return out


def card(entry, data):
    """What the home page shows about a planet: its conditions, how much lives there and up to three pictures."""
    derived = data.get("exoplanet", {}).get("derived", {})
    pictures = {}
    for species in data["species"]:
        form = next((f for f in data["forms"] if f["id"] == species.get("mesh")), None)
        if form and form.get("png"):
            pictures.setdefault(species["group"], form["png"])
    kelvin = derived.get("surfaceK", {}).get("value")
    return {**{k: entry[k] for k in ("slug", "stage", "globe", "disc") if k in entry}, "title": title(entry),
            "environment": data["environment"], "starK": derived.get("starTemperatureK", {}).get("value"),
            "surfaceC": round(kelvin - 273.15) if kelvin else data["environment"]["temperatureC"],
            "animals": sum(s["kingdom"] == "animal" for s in data["species"]),
            "plants": sum(s["kingdom"] == "plant" for s in data["species"]),
            "crew": [pictures[g] for g in CREW if g in pictures][:3]}


def three_files(three, sources):
    """The files of three.js that the pages import, with everything those files import themselves."""
    found, queue = set(), ["build/three.module.js"]
    for text in sources:
        queue += ["examples/jsm/" + m for m in re.findall(r"three/addons/([\w/.-]+\.js)", text)]
    while queue:
        name = os.path.normpath(queue.pop()).replace(os.sep, "/")
        if name not in found:
            found.add(name)
            text = (Path(three) / name).read_text(encoding="utf-8")
            queue += [f"{os.path.dirname(name)}/{m}" for m in re.findall(r"""from\s*['"](\.[^'"]+\.js)['"]""", text)]
    return sorted(found)


def replaced(text, old, new):
    if old not in text:
        raise SystemExit(f"the page no longer has {old[:60]!r}: update examples/site.py")
    return text.replace(old, new)


def build(a):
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
        cards.append(card(entry, data))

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
        shutil.copy(js, atlas)
    page = (HERE / "atlas" / "index.html").read_text(encoding="utf-8")
    page = replaced(page, "<!--site-nav-->", NAV)
    page = replaced(page, '<script src="glbs.js" onerror="window.GLBURL={}"></script>\n', "")
    page = replaced(page, "https://unpkg.com/three@0.160.0/", "../three/")
    page = replaced(page, "<title>", '<link rel="icon" href="../icon.svg" type="image/svg+xml">\n<title>')
    (atlas / "index.html").write_text(page, encoding="utf-8")
    pages = [f.read_text(encoding="utf-8") for f in atlas.glob("*.js")] + [page]
    for f in three_files(a.three, pages):
        (a.out / "three" / f).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(Path(a.three) / f, a.out / "three" / f)
    shutil.copy(Path(a.three) / "LICENSE", a.out / "three")

    home = (HERE / "site" / "index.html").read_text(encoding="utf-8")
    if a.showcase:
        shutil.copytree(a.showcase, a.out / "toi-715b")
    else:
        home = re.sub(r"<!--showcase-->.*<!--/showcase-->", "", home, flags=re.S)
    (a.out / "index.html").write_text(home, encoding="utf-8")
    shutil.copy(HERE / "site" / "moon.jpg", a.out)
    shutil.copy(ROOT / "brand" / "symbol-on-dark.svg", a.out / "genesis.svg")
    shutil.copy(ROOT / "brand" / "icon-on-dark.svg", a.out / "icon.svg")
    site = {"date": datetime.date.today().strftime("%d.%m.%Y"), "lead": LEAD, "planets": cards}
    (a.out / "site.js").write_text("window.SITE=" + json.dumps(site, ensure_ascii=False) + ";\n", encoding="utf-8")
    size = sum(f.stat().st_size for f in a.out.rglob("*") if f.is_file())
    print(f"{a.out}: {len(cards)} planets, {len(models)} models, {size / 1e6:.1f} MB")


def publish(a):
    def git(*args, cwd=ROOT):
        return subprocess.run(["git", *args], cwd=cwd, check=True, capture_output=True, text=True).stdout.strip()
    if not (a.out / "site.js").exists():
        raise SystemExit(f"{a.out} is not a built site")
    source = git("rev-parse", "--short", "HEAD")
    tree = Path(tempfile.mkdtemp(prefix="genesis-pages-"))
    git("fetch", "--depth", "1", "origin", "gh-pages")
    git("worktree", "add", "--detach", str(tree), "FETCH_HEAD")
    try:
        if (tree / FOLDER).exists():
            shutil.rmtree(tree / FOLDER)
        shutil.copytree(a.out, tree / FOLDER)
        git("add", "-A", "-f", FOLDER, cwd=tree)
        changed = git("status", "--porcelain", cwd=tree).splitlines()
        if not changed:
            print("nothing to publish")
            return
        # The lunar demo owns everything outside the folder.
        names = git("diff", "--cached", "--name-only", "--no-renames", cwd=tree).splitlines()
        if any(not n.startswith(FOLDER + "/") for n in names) or len(names) != len(set(names)):
            raise SystemExit("the commit would touch files outside " + FOLDER)
        git("commit", "-m", f"Publish the GENESIS site from {source}" + (f"\n\n{a.trailer}" if a.trailer else ""), cwd=tree)
        git("push", "origin", "HEAD:gh-pages", cwd=tree)
        print(f"{len(names)} files changed, {git('rev-parse', '--short', 'HEAD', cwd=tree)}: {URL}")
    finally:
        git("worktree", "remove", "--force", str(tree))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--atlas", type=Path, help="folder written by examples/atlas.py")
    ap.add_argument("--out", type=Path, default=Path("site"))
    ap.add_argument("--three", default=os.environ.get("GENESIS_THREE"), help="unpacked three package (node_modules/three)")
    ap.add_argument("--gltfpack", default="", help="gltfpack program or its cli.js; without it the models stay unpacked")
    ap.add_argument("--showcase", type=Path, help="folder written by examples/showcase.py")
    ap.add_argument("--publish", action="store_true", help="push the built site to gh-pages")
    ap.add_argument("--trailer", default="", help="last lines of the commit message")
    a = ap.parse_args()
    if a.atlas:
        if not a.three:
            ap.error("--three is needed to build")
        build(a)
    elif not a.publish:
        ap.error("give --atlas to build, --publish to push, or both")
    if a.publish:
        publish(a)


if __name__ == "__main__":
    main()
