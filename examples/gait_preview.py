"""Headless preview renders of animated, skinned GENESIS GLB creatures for eyeballing gaits.

For every GLB and clip this writes, into the output directory:

* ``<stem>_<clip>_sheet.png``: a contact sheet with evenly spaced frames of one cycle from
  an orthographic side view (camera on +Z, creature walks to the right, slightly elevated)
  plus one 3/4 frame and one top view (creature's right side at the bottom), both at T/4;
* ``<stem>_<clip>.gif`` (always) and ``<stem>_<clip>.mp4`` (when ffmpeg exists): two cycles
  at ``--fps`` from the side, over a ground grid (cycles shorter than ``--min-per-cycle``
  frames are sampled more densely and play in slow motion, noted in the overlay);
* ``<stem>_<clip>_feet.json``: per-frame world positions and contact flags of the feet,
  with a short summary (contact fraction, lift and worst horizontal drift during one stance
  per foot, with the animation frame range where it happens).

Assumptions and limits: the ground plane is the lowest vertex of the bind pose; feet are
leaf bones that rest within 12 % of the body height of the ground; a foot counts as in
contact when its bone is within ``--contact`` (fraction of body height) of the lowest
height that bone reaches during the clip (foot bones may sit above the sole, e.g. in a
hoof). Markers are drawn at sole level below the foot bone, green in contact, red lifted. For clips whose body bone translates over a
cycle (WalkRootMotion) every completed cycle shifts the model by that displacement so the
walk continues, and the camera follows the body bone. Slip of an in-place clip (Walk) is
measured against the median stance speed, i.e. as if the creature walked on a treadmill.

Rendering uses three.js (GLTFLoader + AnimationMixer, frames set with ``mixer.setTime``)
in headless Chromium through Node Playwright (``require('playwright')`` must resolve).
three.js is not vendored: pass ``--three DIR`` (or set ``GENESIS_THREE``) to an unpacked
three package, e.g. after ``npm install three@0.160.0 --prefix SCRATCH`` use
``--three SCRATCH/node_modules/three``. Without it the page loads three from unpkg.com.

    python3 examples/gait_preview.py deer.glb biped.glb --clip Walk --out previews --three DIR
"""
import argparse
import functools
import http.server
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import threading
import numpy as np
from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent
CDN = "https://unpkg.com/three@0.160.0"

DRIVER = r"""
const {chromium} = require('playwright');
const fs = require('fs');
(async () => {
  const job = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
  const browser = await chromium.launch({args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader',
                                                 '--ignore-gpu-blocklist']});
  const page = await browser.newPage({viewport: {width: job.w, height: job.h}, deviceScaleFactor: 1});
  const logs = [];
  page.on('console', m => logs.push(m.text()));
  page.on('pageerror', e => logs.push('pageerror: ' + e.message));
  await page.goto(job.page);
  try { await page.waitForFunction(() => window.ready === true, null, {timeout: 60000}); }
  catch (e) { console.error(logs.join('\n')); throw e; }
  const results = [];
  for (const it of job.items) {
    const info = await page.evaluate(([u, c]) => window.loadCreature(u, c), [it.url, it.clip]);
    const res = {info, frames: {}};
    results.push(res);
    if (!info.found) continue;
    const T = info.duration;
    const shots = [];
    for (let i = 0; i < job.sheet; i++) shots.push({key: 'sheet', i, n: job.sheet, t: i * T / job.sheet, view: 'side'});
    shots.push({key: 'q34', i: 0, n: 1, t: T * 0.25, view: 'q34'});
    shots.push({key: 'top', i: 0, n: 1, t: T * 0.25, view: 'top'});
    // Short cycles get at least job.minPerCycle frames per cycle, played back in slow motion.
    const per = Math.max(job.minPerCycle, Math.round(T * job.fps));
    const slow = per / (T * job.fps);
    const n = Math.max(2, Math.round(job.cycles * per));
    for (let i = 0; i < n; i++) shots.push({key: 'anim', i, n, t: i * job.cycles * T / n, view: 'side', slow});
    for (const s of shots) {
      const label = `${it.name}  clip ${it.clip}  cycle ${T.toFixed(3)} s\n` +
                    `${{q34: '3/4 view', top: 'top view'}[s.key] || s.key} frame ${s.i}/${s.n}  t ${s.t.toFixed(3)} s` +
                    (s.slow > 1.05 ? `  slow motion x${s.slow.toFixed(1)}` : '');
      const r = await page.evaluate(([t, v, l, e]) => window.renderFrame(t, v, l, e), [s.t, s.view, label, job.contact]);
      const file = `${it.frames}/${s.key}_${String(s.i).padStart(4, '0')}.png`;
      await page.screenshot({path: file});
      (res.frames[s.key] = res.frames[s.key] || []).push({file, ...r});
    }
  }
  fs.writeFileSync(job.result, JSON.stringify({results, logs}));
  await browser.close();
})().catch(e => { console.error(e); process.exit(1); });
"""


class Handler(http.server.SimpleHTTPRequestHandler):
    """Serves the page, three.js under /three/ and the GLBs under /glb/<index>.glb."""
    def __init__(self, *args, routes, **kwargs):
        self.routes = routes
        super().__init__(*args, directory=str(HERE), **kwargs)

    def translate_path(self, path):
        path = path.split("?", 1)[0]
        for prefix, target in self.routes.items():
            if path == prefix or (prefix.endswith("/") and path.startswith(prefix)):
                return str(Path(target) / path[len(prefix):]) if prefix.endswith("/") else str(target)
        return super().translate_path(path)

    def log_message(self, *args):
        pass


def serve(routes):
    handler = functools.partial(Handler, routes=routes)
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return server


def feet_summary(frames, rooted):
    """Per foot: contact fraction, lift and the worst horizontal drift over one stance run.

    Drift is measured in the world for root-motion clips and against the median stance
    speed (a treadmill) for in-place clips.
    """
    if not frames:
        return {}
    names = [f["name"] for f in frames[0]["feet"]]
    t = np.array([fr["t"] for fr in frames])
    p = np.array([[f["p"] for f in fr["feet"]] for fr in frames])  # frame, foot, xyz
    c = np.array([[f["contact"] for f in fr["feet"]] for fr in frames])
    both = c[1:] & c[:-1]
    v = np.diff(p[..., 0], axis=0) / np.diff(t)[:, None]
    belt = 0.0 if rooted or not both.any() else float(np.median(v[both]))
    out = {}
    for k, name in enumerate(names):
        x = p[:, k, 0] - belt * t
        worst, where = 0.0, None
        i = 0
        while i < len(t):
            if not c[i, k]:
                i += 1
                continue
            j = i
            while j + 1 < len(t) and c[j + 1, k]:
                j += 1
            drift = float(np.hypot(np.ptp(x[i:j + 1]), np.ptp(p[i:j + 1, k, 2])))
            if drift > worst:
                worst, where = drift, [i, j]
            i = j + 1
        out[name] = dict(contactFraction=round(float(c[:, k].mean()), 3),
                         maxStanceDriftMm=round(worst * 1e3, 1), driftFrames=where,
                         boneAboveGroundMm=round(float(p[:, k, 1].min() - frames[0]["ground"]) * 1e3, 1),
                         liftMm=round(float(np.ptp(p[:, k, 1])) * 1e3, 1))
    return dict(treadmillSpeed=round(belt, 4), feet=out)


def contact_sheet(paths, cols, path):
    tiles = [Image.open(p).convert("RGB") for p in paths]
    w, h = tiles[0].size
    rows = -(-len(tiles) // cols)
    sheet = Image.new("RGB", (cols * w + (cols - 1) * 4, rows * h + (rows - 1) * 4), (40, 44, 48))
    for i, tile in enumerate(tiles):
        sheet.paste(tile, ((i % cols) * (w + 4), (i // cols) * (h + 4)))
    sheet.save(path)


def gif(paths, fps, path):
    frames = [Image.open(p).convert("RGB").quantize(colors=128, method=Image.Quantize.MEDIANCUT) for p in paths]
    frames[0].save(path, save_all=True, append_images=frames[1:], duration=round(1000 / fps), loop=0, optimize=True)


def mp4(pattern, fps, path):
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-framerate", str(fps), "-i", pattern,
                    "-pix_fmt", "yuv420p", "-vf", "pad=ceil(iw/2)*2:ceil(ih/2)*2", str(path)], check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("glb", type=Path, nargs="+")
    parser.add_argument("--clip", action="append", help="Clip name, repeatable (default Walk)")
    parser.add_argument("--out", type=Path, default=Path("gait-previews"))
    parser.add_argument("--three", type=Path, default=os.environ.get("GENESIS_THREE"),
                        help="Unpacked three.js package directory (has build/ and examples/jsm/)")
    parser.add_argument("--fps", type=float, default=20)
    parser.add_argument("--cycles", type=float, default=2)
    parser.add_argument("--min-per-cycle", type=int, default=16,
                        help="Minimum animation frames per cycle; shorter cycles play in slow motion")
    parser.add_argument("--sheet", type=int, default=8, help="Side frames per cycle on the contact sheet")
    parser.add_argument("--size", default="640x420", help="Frame size WxH in pixels")
    parser.add_argument("--contact", type=float, default=0.005, help="Contact height, fraction of body height")
    parser.add_argument("--keep-frames", action="store_true")
    args = parser.parse_args()
    clips = args.clip or ["Walk"]
    w, h = map(int, args.size.lower().split("x"))
    args.out.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="gait-preview-"))
    routes = {f"/glb/{i}.glb": g.resolve() for i, g in enumerate(args.glb)}
    if args.three:
        three = args.three.resolve()
        if not (three / "build/three.module.js").exists():
            parser.error(f"{three} has no build/three.module.js")
        routes["/three/"] = three
    page_html = (HERE / "gait_preview.html").read_text()
    if not args.three:
        page_html = page_html.replace('"./three/', f'"{CDN}/')
    (work / "page.html").write_text(page_html)
    routes["/page.html"] = work / "page.html"
    server = serve(routes)
    items = []
    for i, g in enumerate(args.glb):
        for clip in clips:
            frames = work / f"{g.stem}_{clip}"
            frames.mkdir()
            items.append(dict(url=f"/glb/{i}.glb", name=g.name, stem=g.stem, clip=clip, frames=str(frames)))
    job = dict(page=f"http://127.0.0.1:{server.server_port}/page.html?w={w}&h={h}", w=w, h=h, items=items,
               sheet=args.sheet, fps=args.fps, minPerCycle=args.min_per_cycle, cycles=args.cycles, contact=args.contact,
               result=str(work / "result.json"))
    (work / "job.json").write_text(json.dumps(job))
    (work / "driver.js").write_text(DRIVER)
    try:
        subprocess.run(["node", str(work / "driver.js"), str(work / "job.json")], check=True, cwd=work)
    finally:
        server.shutdown()
    result = json.loads((work / "result.json").read_text())
    for line in result["logs"]:
        if "error" in line.lower():
            print("page:", line)
    for it, res in zip(items, result["results"]):
        info = res["info"]
        base = args.out / f'{it["stem"]}_{it["clip"]}'
        if not info["found"]:
            print(f'{it["name"]}: no clip {it["clip"]!r}; has {[c["name"] for c in info["clips"]]}')
            continue
        fr = res["frames"]
        contact_sheet([f["file"] for f in fr["sheet"] + fr["q34"] + fr["top"]], 4, f"{base}_sheet.png")
        anim = [f["file"] for f in fr["anim"]]
        gif(anim, args.fps, f"{base}.gif")
        made = [f"{base}_sheet.png", f"{base}.gif"]
        if shutil.which("ffmpeg"):
            mp4(str(Path(it["frames"]) / "anim_%04d.png"), args.fps, f"{base}.mp4")
            made.append(f"{base}.mp4")
        ground = info["bind"]["min"][1]
        for f in fr["anim"]:
            f["ground"] = ground
        summary = feet_summary(fr["anim"], rooted=any(abs(x) > 0 for x in info["cycleShift"]))
        report = dict(glb=it["name"], clip=it["clip"], duration=info["duration"], body=info["body"],
                      cycleShift=info["cycleShift"], bind=info["bind"], summary=summary,
                      frames=[dict(t=f["t"], feet=f["feet"], body=f["body"]) for f in fr["anim"]])
        Path(f"{base}_feet.json").write_text(json.dumps(report, indent=1))
        made.append(f"{base}_feet.json")
        print(f'{it["name"]} {it["clip"]} T={info["duration"]:.3f}s feet={len(info["feet"])}: ' + ", ".join(made))
        for name, s in summary.get("feet", {}).items():
            print(f"  {name}: {s}")
        if args.keep_frames:
            shutil.copytree(it["frames"], f"{base}_frames", dirs_exist_ok=True)
    shutil.rmtree(work)


if __name__ == "__main__":
    main()
