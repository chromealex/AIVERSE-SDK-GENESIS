#!/usr/bin/env python3
"""One star for the card and the 3D sky (examples/atlas/star.js): its colours are those of src/Sky.h, its glow is the same line in every shader, nobody keeps a colour of their own."""
import json, re, shutil, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EX = ROOT / "examples"
star = (EX / "atlas/star.js").read_text(encoding="utf-8")
bad = []


def check(ok, what):
    if not ok:
        bad.append(what)


# The table of the model and the table of the page.
native = re.search(r"StarRow,\d+> stars\{\{(.*?)\}\};", (ROOT / "src/Sky.h").read_text(encoding="utf-8"), re.S).group(1)
rows = [[int(x) for x in r] for r in re.findall(r"\{(\d+),\d+,\{(\d+),(\d+),(\d+)\}\}", native)]
page = json.loads(re.search(r"const TABLE=(\[\[.*?\]\]);", star, re.S).group(1))
check(rows and rows == page, f"the table of star colours differs from src/Sky.h:\n  {rows}\n  {page}")

# The glow: one line of GLSL, word for word.
halo = re.search(r"const HALO='(.*?)';", star).group(1)
for f in ("atlas/orbit.js", "solar/solar.js"):
    check(halo in (EX / f).read_text(encoding="utf-8"), f"{f}: the glow of the star is not the line of star.js")
for page_file, src in (("site/index.html", "atlas/star.js"), ("atlas/index.html", "star.js"), ("catalog/index.html", "../atlas/star.js")):
    t = (EX / page_file).read_text(encoding="utf-8")
    check(f'src="{src}"' in t and t.index("star.js") < min(t.find(s) % 10**9 for s in ("space.js", "view.js")), f"{page_file}: star.js must be loaded first")
for f in sorted((EX / "solar").glob("*/globe/globe.json")):
    check(json.loads(f.read_text())["star"]["color"] == [1, 1, 1], f"{f.parent.parent.name}: the Sun has a colour of its own")

if shutil.which("node"):
    sums = """
global.window={};eval(require('fs').readFileSync(process.argv[1],'utf8'));const S=window.GenesisStar,out=[];const ok=(c,w)=>{if(!c)out.push(w)};
ok(S.colour(5772).every(v=>Math.abs(v-1)<1e-9),'the Sun is not white');
ok(Math.abs(S.size(1,5772,1)-.00465)<1e-9,'the Sun from Earth');ok(Math.abs(S.size(.642,2900,1)-.01476)<1e-4,'Proxima from its planet b: '+S.size(.642,2900,1));
let was=9;for(const k of [1900,2566,2900,3459,4600,5772]){const c=S.colour(k),r=c[0]/c[2];ok(r<was,'cooler stars must be redder: '+k);was=r;}
const hot=S.colour(9000);ok(hot[2]===1&&hot[0]<1,'a hot star is blue');ok(S.colour().every((v,i)=>v===S.colour(5772)[i]),'no temperature: the Sun');
ok(S.halo(1)===1&&S.halo(9)===0&&S.halo(2)>S.halo(3),'the glow fades');console.log(JSON.stringify(out));"""
    r = subprocess.run(["node", "-e", sums, str(EX / "atlas/star.js")], capture_output=True, text=True)
    check(r.returncode == 0, r.stderr[-600:])
    bad += json.loads(r.stdout) if r.returncode == 0 else []

print("\n".join(bad) if bad else f"star.js: {len(page)} colours of src/Sky.h, one glow, one size")
sys.exit(bool(bad))
