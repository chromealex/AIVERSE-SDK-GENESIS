"""genesis_atlas: a planet's possible flora and fauna as an interactive tree of life, with a 3D
model (GLB), a picture (PNG), a description and the reasons behind every species.

    python3 examples/atlas.py --bin BUILD --out atlas earth mars toi-700d kepler-452b
    python3 examples/atlas.py --bin BUILD --out atlas '{"exoplanet":{"planet":"trappist-1e","atmosphere":"retained"}}'
    python3 examples/atlas.py --bin BUILD --out atlas my-planet.json      # any exoplanet/world request
    python3 examples/atlas.py --bin BUILD --out atlas examples/planets/atlas.json   # the public atlas (docs/site.md)

Every planet argument is a catalogue id (`genesis_exoplanet --list`), a JSON request or a file
holding one. For each planet the script

1. asks the plugin for its atlas (method `atlas`, src/Atlas.h, docs/atlas.md) through
   `genesis_exoplanet --method atlas`: stage of life, tree, species, mesh forms and reasons;
2. meshes every form into a GLB with `genesis_export asset` (animals: one
   blended skin with gait clips, on failure the SDF mesher with, then without clips, then tubes,
   each under --budget seconds; plants: tubes, static);
   each finished animal is measured and checked against its planet (src/Mechanics.h,
   docs/mechanics.md): a body whose legs, muscles, wings or warmth cannot hold there gets no
   model; its species stays in the tree with the reason;
   bodies that only the ensemble gives (`variantForms`) are meshed the same way;
3. renders every GLB to a PNG in headless Chromium with three.js (Node Playwright, like
   examples/gait_preview.py; pass --three DIR with an unpacked `three` package, or the page
   loads three from a CDN);
4. draws the planet as a globe with `genesis_globe` (docs/globe.md) into `<out>/<planet>/globe/`
   and takes its portrait `globe/orbit.jpg` with examples/atlas/orbit.js (--no-globe leaves it out);
   examples/evolution.py adds its story from birth to the death of the star (`evolution/`, docs/planet-time.md);
5. writes `<out>/<planet>/atlas.json`, `atlas.js` (the same data for file:// pages),
   `forms/<form>.glb`, `forms/<form>.png`, and `<out>/index.html`: the planet from orbit in the
   header (examples/atlas/space.js), the tree, a card per species
   (picture, 3D viewer, description, reasons with the planet's numbers and sources).

Open `<out>/index.html` through any local web server (python3 -m http.server) for the 3D viewer;
the tree, pictures and reasons also work from file://.

Assumptions and limits: everything comes from the plugin's models (docs/atlas.md lists them);
species that share a niche, body topology and size class (x1.6) share one mesh; microbes have
no mesh. The page text is Russian; the reasons the plugin writes in English are translated by
patterns in the page, so a new reason sentence shows in English until a pattern is added.
"""
import argparse
import concurrent.futures as cf
import functools
import http.server
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import threading
from pathlib import Path

HERE = Path(__file__).resolve().parent
EXE = ".exe" if os.name == "nt" else ""


STAR_KEYS = {"starTemperatureK", "starLuminositySun", "starRadiusSun", "starMassSun", "semiMajorAU", "periodDays",
             "massEarth", "minimumMassEarth", "radiusEarth"}


def request_of(arg):
    """A catalogue id, a JSON request or a file. Catalogue values without "exoplanet" are wrapped in it."""
    if arg.lstrip().startswith("{"):          # first: a long request is no valid file name
        req = json.loads(arg)
    elif Path(arg).is_file():
        req = json.loads(Path(arg).read_text(encoding="utf-8"))
    else:
        return {"planet": arg}
    if "planet" not in req and "exoplanet" not in req and STAR_KEYS & req.keys():
        req = {"exoplanet": req}
    return req


def slug_of(req, data):
    ex = req.get("exoplanet") or {}
    base = req.get("planet") or ex.get("planet") or data.get("name") or "planet"
    extra = [] if not ex.get("planet") else [f"{k}-{v}" for k, v in sorted(ex.items()) if k != "planet"]
    extra += [f"{k}-{v}" for k, v in sorted(req.items()) if k not in ("planet", "exoplanet")]
    s = "-".join([str(base)] + extra).lower()
    return re.sub(r"[^a-z0-9._-]+", "-", s).strip("-")[:80]


def atlas(bin_dir, req, runs):
    # Real planets get the odds of life beside the verdict and the minds node (odds, habitat, technology ceiling).
    full = {"odds": 1, "minds": 1, **req} if "planet" in req or "exoplanet" in req else dict(req)
    # Every trait gets its share of many runs with uncertain prices (docs/evidence.md).
    full.setdefault("ensemble", runs)
    out = subprocess.run([str(bin_dir / f"genesis_exoplanet{EXE}"), "--method", "atlas", json.dumps(full)],
                         capture_output=True, text=True, encoding="utf-8")
    if out.returncode:
        raise SystemExit(f"atlas {json.dumps(req)}: {out.stderr.strip()}")
    return json.loads(out.stdout)


def home(data, species):
    """The planet as the species lives it: the climate of its largest biome."""
    env = dict(data["environment"])
    own = [b for b in data.get("biomes", []) if b["id"] in species.get("biomes", [])]
    if own:
        b = max(own, key=lambda x: x["areaPpm"])
        env["temperatureC"] = round(b["meanTenthsC"] / 10)
        env["swingC"] = max(0, round((b["meanTenthsC"] - b["coldestTenthsC"]) / 10))
    return env


def mesh(bin_dir, form, folder, budget, log, judge=None):
    """One form -> forms/<id>.glb. Returns the mesher used or None. `judge`: the planet and the plan
    the finished body is checked against (src/Mechanics.h); one that cannot live there loses its model."""
    vec = folder / f"{form['id']}.vector.json"
    vec.write_text(json.dumps(form["vector"]), encoding="utf-8")
    glb = folder / f"{form['id']}.glb"
    exe = str(bin_dir / f"genesis_export{EXE}")
    ladder = [("tubes", ["--tubes", "--static"])] if form["kingdom"] == "plant" else \
        [("blend+gait", ["--blend"]), ("sdf+gait", []), ("sdf", ["--static"]), ("tubes", ["--tubes", "--static"])]
    checked = []
    if judge and form["kingdom"] == "animal":
        planet = folder / f"{form['id']}.planet.json"
        planet.write_text(json.dumps(judge), encoding="utf-8")
        checked = ["--mechanics", str(planet), "--gravity", str(judge["environment"]["gravityMilliG"] / 1000)]
    for name, flags in ladder:
        try:
            r = subprocess.run([exe, "asset", str(vec), str(glb), "--name", form["id"], *checked, *flags],
                               capture_output=True, text=True, timeout=budget)
            if r.returncode == 0 and glb.exists():
                said = (r.stdout + r.stderr).strip().splitlines()
                log(f"  {form['id']} {form['key']}: {name} ({said[-1] if said else ''})")
                report = json.loads(Path(str(glb) + ".json").read_text(encoding="utf-8")).get("mechanics")
                if report:
                    form["mechanics"] = report
                    bad = [c["id"] for c in report["checks"] if c["verdict"] == "fail"]
                    if bad:
                        log(f"  {form['id']} rejected by mechanics: {', '.join(bad)}")
                        glb.unlink()
                        Path(str(glb) + ".json").unlink()
                        (folder / f"{form['id']}.png").unlink(missing_ok=True)
                        return None
                return name
            log(f"  {form['id']} {name} failed: {(r.stderr or r.stdout).strip().splitlines()[-1:]}")
        except subprocess.TimeoutExpired:
            log(f"  {form['id']} {name} over {budget} s")
    return None


RENDER = r"""<!doctype html><html><body style="margin:0;background:transparent">
<script type="importmap">{"imports":{"three":"THREE/build/three.module.js","three/addons/":"THREE/examples/jsm/"}}</script>
<script type="module">
import * as THREE from 'three';
import {GLTFLoader} from 'three/addons/loaders/GLTFLoader.js';
const W=640,H=480;
const renderer=new THREE.WebGLRenderer({antialias:true,alpha:true,preserveDrawingBuffer:true});
renderer.setSize(W,H);renderer.outputColorSpace=THREE.SRGBColorSpace;renderer.shadowMap.enabled=true;
document.body.appendChild(renderer.domElement);
window.shoot=async(url,sky)=>{
  const scene=new THREE.Scene();
  scene.add(new THREE.HemisphereLight(sky||0xdfe8ff,0x6b5a45,1.6));
  const sun=new THREE.DirectionalLight(0xffffff,2.4);sun.position.set(3,6,4);sun.castShadow=true;
  sun.shadow.mapSize.set(2048,2048);scene.add(sun);
  const g=await new GLTFLoader().loadAsync(url);
  const root=g.scene;scene.add(root);
  if(g.animations.length){const m=new THREE.AnimationMixer(root);
    const c=g.animations.find(a=>a.name==='Idle')||g.animations.find(a=>/^(Swim|Walk|Flap|Slither|Glide)/.test(a.name))||g.animations[0];
    m.clipAction(c).play();m.setTime(c.name==='Idle'?0:c.duration*0.3);}
  root.traverse(o=>{if(o.isMesh){o.castShadow=true;o.frustumCulled=false;}});
  root.updateMatrixWorld(true);
  const box=new THREE.Box3().setFromObject(root),size=box.getSize(new THREE.Vector3()),c=box.getCenter(new THREE.Vector3());
  const r=Math.max(size.x,size.y,size.z);
  const ground=new THREE.Mesh(new THREE.CircleGeometry(r*1.2,64),new THREE.ShadowMaterial({opacity:.28}));
  ground.rotation.x=-Math.PI/2;ground.position.y=box.min.y;ground.receiveShadow=true;scene.add(ground);
  sun.shadow.camera.left=sun.shadow.camera.bottom=-r*2;sun.shadow.camera.right=sun.shadow.camera.top=r*2;
  sun.position.set(c.x+r*2,c.y+r*4,c.z+r*3);sun.target.position.copy(c);scene.add(sun.target);
  sun.shadow.camera.near=r*.1;sun.shadow.camera.far=r*12;sun.shadow.camera.updateProjectionMatrix();
  const cam=new THREE.PerspectiveCamera(30,W/H,r/100,r*100);
  const dir=new THREE.Vector3(1,.55,1.25).normalize();
  const dist=r/(2*Math.tan(Math.PI*30/360))*1.25;
  cam.position.copy(c).addScaledVector(dir,dist);cam.lookAt(c);
  renderer.setClearColor(0x000000,0);renderer.render(scene,cam);
  return renderer.domElement.toDataURL('image/png');
};
window.ready=true;
</script></body></html>"""

NODE = r"""
const {chromium}=require('playwright');const fs=require('fs');
(async()=>{const [url,list]=process.argv.slice(2);const jobs=JSON.parse(fs.readFileSync(list,'utf8'));
const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
const p=await b.newPage({viewport:{width:640,height:480}});p.on('pageerror',e=>console.error(e.message));
await p.goto(url);await p.waitForFunction('window.ready===true');
for(const j of jobs){try{const d=await p.evaluate(([u,s])=>window.shoot(u,s),[j.url,j.sky]);
fs.writeFileSync(j.png,Buffer.from(d.split(',')[1],'base64'));console.log('png',j.png);}catch(e){console.error('fail',j.url,e.message);}}
await b.close();})();
"""


def render(out_dir, jobs, three):
    """Renders [(glb, png, sky)] with three.js in headless Chromium."""
    if not jobs:
        return
    page = RENDER.replace("THREE/", "/three/" if three else "https://unpkg.com/three@0.160.0/")
    tmp = Path(tempfile.mkdtemp(prefix="atlas-render-"))
    (tmp / "render.html").write_text(page, encoding="utf-8")
    (tmp / "render.js").write_text(NODE, encoding="utf-8")
    root = out_dir.resolve()

    class Handler(http.server.SimpleHTTPRequestHandler):
        def translate_path(self, path):
            path = path.split("?")[0]
            if path == "/render.html":
                return str(tmp / "render.html")
            if three and path.startswith("/three/"):
                return str(Path(three) / path[len("/three/"):])
            return str(root / path.lstrip("/"))

        def log_message(self, *a):
            pass

    srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    base = f"http://127.0.0.1:{srv.server_address[1]}"
    lst = [{"url": base + "/" + g.resolve().relative_to(root).as_posix(), "png": str(p), "sky": s} for g, p, s in jobs]
    (tmp / "jobs.json").write_text(json.dumps(lst), encoding="utf-8")
    env = dict(os.environ)
    subprocess.run(["node", str(tmp / "render.js"), base + "/render.html", str(tmp / "jobs.json")], env=env, check=False)
    srv.shutdown()
    shutil.rmtree(tmp, ignore_errors=True)


ORBIT = r"""
const {chromium}=require('playwright');const fs=require('fs');
(async()=>{const [url,maps,out,thumb]=process.argv.slice(2);
const b=await chromium.launch({args:['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
const p=await b.newPage({viewport:{width:320,height:180}});p.on('pageerror',e=>console.error(e.message));
await p.goto(url);
const d=await p.evaluate(async maps=>{const c=document.querySelector('canvas');
  const v=await GenesisOrbit.mount(c,{maps,manual:true,preserve:true,spin:false,mobile:false,size:[1920,1080],anchor:{x:.5,y:.5,radius:.4}});
  const all=v.capture(),t=document.createElement('canvas'),g=t.getContext('2d');t.width=t.height=512;       // the disc alone, on nothing
  g.beginPath();g.arc(256,256,235.5,0,7);g.clip();g.imageSmoothingQuality='high';g.drawImage(all,960-432/.92,540-432/.92,864/.92,864/.92,0,0,512,512);
  return [all.toDataURL('image/jpeg',.88),t.toDataURL('image/webp',.86)];},maps);
[out,thumb].forEach((f,i)=>fs.writeFileSync(f,Buffer.from(d[i].split(',')[1],'base64')));await b.close();})().catch(e=>{console.error(e.message);process.exit(1);});
"""


# Body of a computed swimmer or water plant -> the model of tools/blender/sea.py that carries its plan.
def sea_plan(topology):
    if topology.startswith("frond/"):
        return "plan_frond"
    if topology.startswith("tuft/"):
        return "plan_tuft"
    for word in ("radial", "tentacled", "flippered"):
        if topology.endswith("/" + word):
            return "plan_" + word
    return "plan_finned" if topology.startswith("endo/") else None


def sealife(data):
    """Who lives in the seas of a computed planet, for the way under water (examples/atlas/sea-life.js, docs/sea.md)."""
    marine = {b["id"]: b for b in data["biomes"] if b.get("marine")}
    forms = {v["topology"]: v for v in data.get("variantForms", []) if v["group"] in ("swimmer", "aquatic")}
    life = []
    for s in data["species"]:
        if s["group"] not in ("swimmer", "aquatic") or not s.get("viable", True):
            continue
        homes = [b for b in s["biomes"] if b in marine]
        for v in s.get("variants", []):
            plan = sea_plan(v["topology"])
            if not homes or not plan:
                continue
            row = {"kind": s["group"], "plan": plan, "biomes": homes, "share": v["share"], "shown": v["shown"], "id": s["id"]}
            if s["group"] == "aquatic":
                row |= {"height": s["heightMm"] / 1000, "colors": [s["leafColor"], s["leafColor"]]}
            elif v["shown"]:
                row |= {"length": s["lengthMm"] / 1000, "width": s["widthMm"] / 1000, "height": s["depthMm"] / 1000, "colors": [s["color"], s["accent"]]}
            else:
                body = (forms.get(v["topology"]) or {}).get("vector")
                if not body:
                    continue
                row |= {"length": body["length"], "width": body["width"], "height": body["depth"], "colors": [body["color"], body["accent"]]}
            life.append(row)
    return {"schema": 1, "biomes": [{"id": b["id"], "kind": b["kind"], "lat": b["latMeanTenths"] / 10, "tempC": b["meanTenthsC"] / 10} for b in marine.values()], "life": life}


def globe(bin_dir, out_dir, folder, req, log):
    """The planet's maps and its portrait from orbit. A machine without the generator or Chromium goes without."""
    exe = bin_dir / f"genesis_globe{EXE}"
    dst = folder / "globe"
    if not exe.exists():
        log(f"  no {exe.name} in {bin_dir}: no globe")
        return
    cmd = [str(exe), json.dumps(req), str(dst)]
    # Measured worlds: heights and, where the ground is seen from space, its colour.
    name = req.get("planet") or (req.get("exoplanet") or {}).get("planet") or ""
    for option, data in (("--relief", f"{name}-relief.bin"), ("--color", f"{name}-color.jpg"), ("--cover", f"{name}-cover.jpg"), ("--photo", f"{name}-photo.jpg")):
        if name and (HERE / "planets" / data).is_file():
            cmd += [option, str(HERE / "planets" / data)]
    r = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8")
    log(f"  globe: {(r.stdout if r.returncode == 0 else r.stderr).strip()}")
    if r.returncode:
        return
    (dst / "orbit.jpg").unlink(missing_ok=True)
    computed = folder / "atlas.js"
    if computed.exists() and name != "earth":
        text = computed.read_text(encoding="utf-8")
        (dst / "sea.json").write_text(json.dumps(sealife(json.JSONDecoder().raw_decode(text[text.index("]=") + 2:])[0]), separators=(",", ":")), encoding="utf-8")
    root = out_dir.resolve()

    class Handler(http.server.SimpleHTTPRequestHandler):
        def do_GET(self):
            if self.path == "/":
                body = b"<!doctype html><canvas></canvas><script src='/orbit.js'></script>"
                self.send_response(200)
                self.send_header("Content-Type", "text/html")
                self.end_headers()
                self.wfile.write(body)
            else:
                super().do_GET()

        def translate_path(self, path):
            return str(HERE / "atlas" / path[1:]) if path.endswith((".js", "/milkyway.jpg")) and (HERE / "atlas" / path[1:]).exists() or path.startswith(("/plants/", "/sea/", "/ground/", "/heights/", "/macro/", "/fauna/")) else str(root / path.split("?")[0].lstrip("/"))

        def log_message(self, *a):
            pass

    srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    with tempfile.TemporaryDirectory(prefix="atlas-orbit-") as tmp:
        script = Path(tmp) / "orbit-shot.js"
        script.write_text(ORBIT, encoding="utf-8")
        try:
            p = subprocess.run(["node", str(script), f"http://127.0.0.1:{srv.server_address[1]}/", f"/{folder.name}/globe/", str(dst / "orbit.jpg"), str(dst / "thumb.webp")],
                               capture_output=True, text=True, encoding="utf-8", timeout=300)
            if p.returncode:
                log(f"  orbit.jpg failed: {p.stderr.strip()[:400]}")
        except (OSError, subprocess.TimeoutExpired) as e:
            log(f"  orbit.jpg failed: {e}")
    srv.shutdown()


def evolution(bin_dir, folder, req, log):
    """The planet from its birth to the death of its star (examples/evolution.py), for the slider of the page."""
    try:
        import evolution as story
    except ImportError as e:                     # numpy or Pillow is missing: the page goes without the slider
        log(f"  evolution skipped: {e}")
        return False
    try:
        return story.build(bin_dir, folder, req, log)
    except (RuntimeError, OSError) as e:
        log(f"  evolution failed: {e}")
        return False


def sky_of(data):
    """Sky light tint from the star's red share: bluish under the Sun, amber under a red dwarf."""
    red = data.get("environment", {}).get("redPermille", 500)
    t = max(0.0, min(1.0, (red - 500) / 400))
    c = [round(0xdf + (0xff - 0xdf) * t), round(0xe8 + (0xc0 - 0xe8) * t), round(0xff + (0x90 - 0xff) * t)]
    return (c[0] << 16) | (c[1] << 8) | c[2]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("planets", nargs="*")
    ap.add_argument("--bin", type=Path, required=True, help="build directory with genesis_exoplanet and genesis_export")
    ap.add_argument("--out", type=Path, default=Path("atlas"))
    ap.add_argument("--three", default=os.environ.get("GENESIS_THREE"), help="unpacked three package (node_modules/three)")
    ap.add_argument("--budget", type=int, default=120, help="seconds per mesher attempt")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 2)
    ap.add_argument("--ensemble", type=int, default=1024, help="runs behind the share of every trait, 0..4096 (docs/evidence.md)")
    ap.add_argument("--no-mesh", action="store_true", help="atlas data and page only")
    ap.add_argument("--no-globe", action="store_true", help="no planet from orbit (globe/)")
    ap.add_argument("--globe-only", action="store_true", help="draw globe/ again for the folders of a finished atlas in --out (all, or the named ones)")
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    index = []
    lock = threading.Lock()

    def log(s):
        with lock:
            print(s, flush=True)

    if a.globe_only:
        page = a.out / "planets.js"
        listed = json.loads(re.search(r"=(\[.*\]);", page.read_text(encoding="utf-8"), re.S).group(1))
        missing = set(a.planets) - {p["slug"] for p in listed}
        if missing:
            ap.error(f"not in {page}: {', '.join(sorted(missing))}")
        for p in listed:
            if a.planets and p["slug"] not in a.planets:
                continue
            log(p["slug"])
            globe(a.bin, a.out, a.out / p["slug"], p["request"], log)
            p.pop("globe", None)
            if (a.out / p["slug"] / "globe" / "orbit.jpg").exists():
                p["globe"] = True
        page.write_text("window.PLANETS=" + json.dumps(listed, ensure_ascii=False) + ";\n", encoding="utf-8")
        for script in (HERE / "atlas").glob("*.js"):
            shutil.copy(script, a.out / script.name)
        shutil.copy(HERE / "atlas" / "milkyway.jpg", a.out)
        for models in ("plants", "sea", "ground", "heights", "macro", "fauna"):
            shutil.copytree(HERE / "atlas" / models, a.out / models, dirs_exist_ok=True)
        return
    if not a.planets:
        ap.error("name a planet")

    # A file with a "planets" list (examples/planets/atlas.json, the public atlas) stands for its planets.
    args = []
    for arg in a.planets:
        listed = json.loads(Path(arg).read_text(encoding="utf-8")).get("planets") if arg.endswith(".json") and Path(arg).is_file() else None
        args += [x if isinstance(x, str) else json.dumps(x) for x in listed] if listed else [arg]
    for arg in args:
        req = request_of(arg)
        named = req.pop("slug", None)          # a request may name its own folder
        data = atlas(a.bin, req, a.ensemble)
        slug = named or slug_of(req, data)
        folder = a.out / slug
        forms_dir = folder / "forms"
        forms_dir.mkdir(parents=True, exist_ok=True)
        log(f"{slug}: stage {data['stage']}, {len(data['species'])} species, {len(data['forms'])} forms")
        meshed = {}
        species = {s["id"]: s for s in data["species"]}
        judges = {f["id"]: {"environment": home(data, species[f["representative"]]), "plan": species[f["representative"]]}
                  for f in data["forms"]}
        # Bodies the ensemble also gives and no species has: a model and a picture for the row of variants.
        extra = [v for v in data.get("variantForms", []) if v.get("vector")]
        for v in extra:
            v["key"] = v["topology"]
            judges[v["id"]] = {"environment": home(data, v), "plan": v["plan"]}
        if not a.no_mesh:
            with cf.ThreadPoolExecutor(max(1, a.jobs)) as pool:
                futs = {pool.submit(mesh, a.bin, f, forms_dir, a.budget, log, judges[f["id"]]): f["id"] for f in data["forms"] + extra if f.get("vector")}
                for fut in cf.as_completed(futs):
                    meshed[futs[fut]] = fut.result()
            jobs = [(forms_dir / f"{fid}.glb", forms_dir / f"{fid}.png", sky_of(data)) for fid, m in sorted(meshed.items()) if m]
            render(a.out, jobs, a.three)
        for f in data["forms"] + extra:
            m = meshed.get(f["id"])
            f["mesher"] = m
            f["glb"] = f"forms/{f['id']}.glb" if m else None
            f["png"] = f"forms/{f['id']}.png" if m and (forms_dir / f"{f['id']}.png").exists() else None
            sidecar = forms_dir / f"{f['id']}.glb.json"
            if m and sidecar.exists():
                f["export"] = json.loads(sidecar.read_text(encoding="utf-8"))
        data["request"] = req
        (folder / "atlas.json").write_text(json.dumps(data, ensure_ascii=False), encoding="utf-8")
        (folder / "atlas.js").write_text("(window.ATLAS=window.ATLAS||{})[" + json.dumps(slug) + "]=" +
                                         json.dumps(data, ensure_ascii=False) + ";\n", encoding="utf-8")
        index.append({"slug": slug, "name": data["name"], "stage": data["stage"], "request": req})
        if not a.no_globe:
            globe(a.bin, a.out, folder, req, log)
        # The planet from orbit (globe/orbit.jpg and the maps of orbit.js), when the generator wrote it.
        if (folder / "globe" / "orbit.jpg").exists():
            index[-1]["globe"] = True
        if not a.no_globe and evolution(a.bin, folder, req, log):
            index[-1]["evolution"] = True
    # Planets already in the output folder stay in the index.
    known = {p["slug"] for p in index}
    old = a.out / "planets.js"
    if old.exists():
        m = re.search(r"=(\[.*\]);", old.read_text(encoding="utf-8"), re.S)
        if m:
            index = [p for p in json.loads(m.group(1)) if p["slug"] not in known and (a.out / p["slug"] / "atlas.js").exists()] + index
    (a.out / "planets.js").write_text("window.PLANETS=" + json.dumps(index, ensure_ascii=False) + ";\n", encoding="utf-8")
    shutil.copytree(HERE / "atlas" / "lang", a.out / "lang", dirs_exist_ok=True)
    for page in [HERE / "atlas" / "index.html", *sorted((HERE / "atlas").glob("*.js"))]:
        shutil.copy(page, a.out / page.name)
    shutil.copy(HERE / "atlas" / "milkyway.jpg", a.out)
    for models in ("plants", "sea", "ground", "heights", "macro", "fauna"):      # what orbit.js loads near the ground and under water
        shutil.copytree(HERE / "atlas" / models, a.out / models, dirs_exist_ok=True)
    log(f"wrote {a.out / 'index.html'}")


if __name__ == "__main__":
    main()
