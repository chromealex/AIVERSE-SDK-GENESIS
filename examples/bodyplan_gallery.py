"""Contact sheet of a planet's body plans: one row per planet, one column per niche.

For every request (default: the six presets) this calls the `bodyplan` method through
``specimens<mode> REQUEST --bodyplan``, turns every viable plan's ``morphospace/1``
vector into Morphospace parts (``morphospace.plan``: centre lines and elliptic
sections, no mesher), sweeps each part into a smooth tube in three.js and renders a
3/4 view in headless Chromium (Node Playwright). The sheet is ``bodyplans.png`` in the
output folder, with ``bodyplans.json`` holding the plans.

Assumptions and limits: this is a preview of the plan, not the production mesh. Parts
overlap instead of being joined, so joints look like clay; covers are plain colours.
Each creature is scaled to fill its cell and its real body length is printed below it.
three.js is not vendored: pass ``--three DIR`` (an unpacked three@0.160 package, e.g.
``npm install three@0.160.0 --prefix SCRATCH`` then ``SCRATCH/node_modules/three``).

    python3 examples/bodyplan_gallery.py "$BUILD_ROOT/native/specimens0" OUT --three DIR
    python3 examples/bodyplan_gallery.py BIN OUT --three DIR --request '{"gravityMilliG":600}' --request '{"temperatureC":35}'
"""
import argparse
import base64
import functools
import http.server
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import threading

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import morphospace  # noqa: E402

PRESETS = ["earth", "superEarth", "ocean", "redStar", "locked", "alteredAir"]
NICHES = ["grazer", "predator", "flyer", "crawler", "swimmer"]
NICHE_RU = {"grazer": "травоядное", "predator": "хищник", "flyer": "летун",
            "crawler": "мелкий ползун", "swimmer": "пловец"}
COVER_RU = {"fur": "мех", "feathers": "перья", "scales": "чешуя", "skin": "голая кожа",
            "chitin": "хитин", "shell": "панцирь"}
WORLD_RU = {"earth": "Земля", "superEarth": "Суперземля 2 g", "ocean": "Океан 97 %",
            "redStar": "Красная звезда", "locked": "Синхронное вращение", "alteredAir": "Другая атмосфера"}

PAGE = r"""<!doctype html><html><body style="margin:0;background:#fff">
<script type="importmap">{"imports":{"three":"./three/build/three.module.js"}}</script>
<script type="module">
import * as THREE from 'three';
const W=%(w)d, H=%(h)d;
const renderer=new THREE.WebGLRenderer({antialias:true,preserveDrawingBuffer:true});
renderer.setSize(W,H); renderer.setPixelRatio(1);
renderer.shadowMap.enabled=true;
document.body.appendChild(renderer.domElement);
function frame(t){const up=Math.abs(t.y)>.95?new THREE.Vector3(1,0,0):new THREE.Vector3(0,1,0);
  const a=new THREE.Vector3().crossVectors(t,up).normalize(); const b=new THREE.Vector3().crossVectors(a,t).normalize(); return [a,b];}
function tube(part){
  const pts=part.points.map(p=>new THREE.Vector3(p[0],p[1],p[2])), n=pts.length, seg=18;
  const pos=[], idx=[];
  for(let i=0;i<n;i++){
    const t=new THREE.Vector3().subVectors(pts[Math.min(i+1,n-1)],pts[Math.max(i-1,0)]).normalize();
    const [a,b]=frame(t); const [rx,ry]=part.radii[i];
    for(let j=0;j<seg;j++){const u=2*Math.PI*j/seg;
      const p=pts[i].clone().addScaledVector(a,Math.cos(u)*rx).addScaledVector(b,Math.sin(u)*ry); pos.push(p.x,p.y,p.z);}
  }
  for(let i=0;i<n-1;i++)for(let j=0;j<seg;j++){const a=i*seg+j,b=i*seg+(j+1)%%seg,c=a+seg,d=b+seg; idx.push(a,c,b,b,c,d);}
  // Caps: a vertex at each end.
  const s=pos.length/3; pos.push(pts[0].x,pts[0].y,pts[0].z); const e=s+1; pos.push(pts[n-1].x,pts[n-1].y,pts[n-1].z);
  for(let j=0;j<seg;j++){idx.push(s,j,(j+1)%%seg); idx.push(e,(n-1)*seg+(j+1)%%seg,(n-1)*seg+j);}
  const g=new THREE.BufferGeometry(); g.setAttribute('position',new THREE.Float32BufferAttribute(pos,3)); g.setIndex(idx); g.computeVertexNormals();
  const c=part.color; const rough={fur:.95,feathers:.85,scales:.55,skin:.7,chitin:.35,shell:.45}[part.cover]??.7;
  const m=new THREE.MeshStandardMaterial({color:new THREE.Color(c[0],c[1],c[2]),roughness:part.role==='sensor'?.2:rough,metalness:0,side:THREE.DoubleSide});
  const mesh=new THREE.Mesh(g,m); mesh.castShadow=true; return mesh;
}
window.renderCreature=(parts,flying,swimming)=>{
  const scene=new THREE.Scene(); scene.background=new THREE.Color(swimming?0xdbe9f2:0xf4f1ea);
  const group=new THREE.Group(); for(const p of parts) group.add(tube(p)); scene.add(group);
  const box=new THREE.Box3().setFromObject(group), size=box.getSize(new THREE.Vector3()), c=box.getCenter(new THREE.Vector3());
  const r=Math.max(size.x,size.y,size.z);
  const ground=new THREE.Mesh(new THREE.PlaneGeometry(r*8,r*8),new THREE.ShadowMaterial({opacity:.18}));
  ground.rotation.x=-Math.PI/2; ground.position.y=box.min.y-(flying?r*.25:0); ground.receiveShadow=true; if(!swimming) scene.add(ground);
  scene.add(new THREE.HemisphereLight(0xffffff,0x8a7f70,1.6));
  const sun=new THREE.DirectionalLight(0xffffff,2.2); sun.position.set(c.x+r*1.5,c.y+r*3,c.z+r*2); sun.target.position.copy(c);
  sun.castShadow=true; const sc=sun.shadow.camera; sc.left=sc.bottom=-r*2; sc.right=sc.top=r*2; sc.far=r*12; sun.shadow.mapSize.set(1024,1024);
  scene.add(sun); scene.add(sun.target);
  const cam=new THREE.PerspectiveCamera(28,W/H,r*.05,r*40);
  // Animal axis is +Z (head). Look from the left-front, slightly above.
  const dir=new THREE.Vector3(1.0,.42,.75).normalize();
  cam.position.copy(c).addScaledVector(dir,r*2.55); cam.lookAt(c);
  renderer.render(scene,cam);
  const url=renderer.domElement.toDataURL('image/png');
  group.traverse(o=>{if(o.geometry)o.geometry.dispose(); if(o.material)o.material.dispose();});
  return url;
};
window.ready=true;
</script></body></html>"""

DRIVER = r"""
const {chromium} = require('playwright');
const fs = require('fs');
(async () => {
  const job = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
  const browser = await chromium.launch({args: ['--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist']});
  const page = await browser.newPage({viewport: {width: job.w, height: job.h}, deviceScaleFactor: 1});
  const logs = [];
  page.on('console', m => logs.push(m.text())); page.on('pageerror', e => logs.push('pageerror: ' + e.message));
  await page.goto(job.page);
  try { await page.waitForFunction(() => window.ready === true, null, {timeout: 60000}); }
  catch (e) { console.error(logs.join('\n')); throw e; }
  const out = [];
  for (const c of job.creatures) out.push(await page.evaluate(([p,f,s]) => window.renderCreature(p,f,s), [c.parts, c.flying, c.swimming]));
  fs.writeFileSync(job.out, JSON.stringify(out));
  await browser.close();
})().catch(e => { console.error(e); process.exit(1); });
"""


def require(ok, why):
    if not ok:
        raise SystemExit(why)


def plans(binary, request):
    out = subprocess.run([binary, request, "--bodyplan"], check=True, stdout=subprocess.PIPE).stdout
    doc = json.loads(out)
    require(doc["experiment"] == "bodyplan" and doc["schema"] == 1, "Expected GENESIS bodyplan schema 1")
    return doc["plans"]


def parts(vector, seed=7):
    out = []
    for p in morphospace.plan(vector, seed)["parts"]:
        out.append({"points": p["points"], "radii": p["radii"], "color": p["color"][:3],
                    "cover": p.get("cover", "skin"), "role": p["role"]})
    return out


def size_text(mm):
    return f"{mm/1000:.2f} м" if mm >= 1000 else f"{mm/10:.1f} см" if mm >= 20 else f"{mm} мм"


def legs_text(p):
    if p["niche"] == "swimmer":
        return "плавники" if p["finPairs"] else "10 ножек"
    t = f"{2*p['legPairs']} ног"
    if p["wingPairs"]:
        t += ", " + ("2 крыла" if p["wingPairs"] == 1 else "4 крыла")
    return t


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("binary")
    ap.add_argument("out", type=Path)
    ap.add_argument("--three", type=Path, default=os.environ.get("GENESIS_THREE"))
    ap.add_argument("--request", action="append", help="bodyplan request JSON; default the six presets")
    ap.add_argument("--label", action="append", help="row label for each --request")
    ap.add_argument("--cell", type=int, default=300)
    a = ap.parse_args()
    require(a.three and (Path(a.three) / "build/three.module.js").exists(), "Pass --three DIR (three@0.160 package)")
    requests = a.request or [json.dumps({"preset": p}) for p in PRESETS]
    labels = a.label or ([WORLD_RU[p] for p in PRESETS] if not a.request else requests)
    require(len(labels) == len(requests), "One --label per --request")
    rows = [plans(a.binary, r) for r in requests]
    a.out.mkdir(parents=True, exist_ok=True)
    (a.out / "bodyplans.json").write_text(json.dumps([{"request": json.loads(r), "plans": p} for r, p in zip(requests, rows)],
                                                     ensure_ascii=False, indent=1))
    creatures = []
    for row in rows:
        for p in row:
            if p["viable"]:
                creatures.append({"parts": parts(p["vector"]), "flying": p["niche"] == "flyer",
                                  "swimming": p["niche"] == "swimmer"})
    cell = a.cell
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        shutil.copytree(a.three, tmp / "three", dirs_exist_ok=True)
        (tmp / "index.html").write_text(PAGE % {"w": cell, "h": cell})
        (tmp / "driver.js").write_text(DRIVER)
        handler = functools.partial(http.server.SimpleHTTPRequestHandler, directory=str(tmp))
        handler.log_message = lambda *x: None
        server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler)
        threading.Thread(target=server.serve_forever, daemon=True).start()
        job = {"page": f"http://127.0.0.1:{server.server_address[1]}/index.html", "w": cell, "h": cell,
               "creatures": creatures, "out": str(tmp / "out.json")}
        (tmp / "job.json").write_text(json.dumps(job))
        env = dict(os.environ)
        try:
            root = subprocess.run(["npm", "root", "-g"], stdout=subprocess.PIPE, text=True).stdout.strip()
            env["NODE_PATH"] = os.pathsep.join(x for x in (env.get("NODE_PATH"), root) if x)
        except OSError:
            pass
        subprocess.run(["node", str(tmp / "driver.js"), str(tmp / "job.json")], check=True, env=env)
        server.shutdown()
        urls = json.loads((tmp / "out.json").read_text())
    images = [Image.open(__import__("io").BytesIO(base64.b64decode(u.split(",", 1)[1]))).convert("RGB") for u in urls]

    font = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
    bold = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
    f_small = ImageFont.truetype(font, 13) if Path(font).exists() else ImageFont.load_default()
    f_head = ImageFont.truetype(bold, 16) if Path(bold).exists() else f_small
    side, top, text = 170, 34, 54
    sheet = Image.new("RGB", (side + cell * len(NICHES), top + (cell + text) * len(rows)), "white")
    d = ImageDraw.Draw(sheet)
    for k, n in enumerate(NICHES):
        d.text((side + k * cell + 10, 9), NICHE_RU[n], fill="black", font=f_head)
    it = iter(images)
    for r, row in enumerate(rows):
        y = top + r * (cell + text)
        for i, line in enumerate(labels[r].split("\n")):
            d.text((10, y + cell // 2 - 10 + 18 * i), line, fill="black", font=f_head)
        for k, p in enumerate(row):
            x = side + k * cell
            if p["viable"]:
                sheet.paste(next(it), (x, y))
            else:
                d.rectangle([x, y, x + cell - 1, y + cell - 1], fill="#eeeeee")
                d.text((x + 20, y + cell // 2), "нишы нет на этой планете" if p["niche"] != "flyer" else "полёт невозможен",
                       fill="#777", font=f_small)
            warm = "теплокровн." if p["thermo"] == "endotherm" else "холоднокровн."
            d.text((x + 8, y + cell + 4), f"{size_text(p['lengthMm'])} · {legs_text(p)}", fill="black", font=f_small)
            d.text((x + 8, y + cell + 22), f"{COVER_RU[p['cover']]} · {warm}" + (" · рога" if p["hornMm"] else ""),
                   fill="#444", font=f_small)
            d.line([x, y, x, y + cell + text], fill="#dddddd")
        d.line([0, y - 1, sheet.width, y - 1], fill="#dddddd")
    sheet.save(a.out / "bodyplans.png")
    print(a.out / "bodyplans.png")


if __name__ == "__main__":
    main()
