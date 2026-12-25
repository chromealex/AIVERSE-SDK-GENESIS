"""Follow the same Evolution founder into six environments in genesis_wild."""
import argparse
import json
import math
import os
from pathlib import Path
import re
from statistics import median
import subprocess


CASES = (
    ("earth", "Земные условия", "earth", {}, -72),
    ("super", "Сверхземля", "superEarth", {}, -85),
    ("red", "Красная звезда", "redStar", {}, -110),
    ("ice", "Холодный мир", "earth", dict(gravityMilliG=650, temperatureC=-7, oxygenPermille=230), -65),
    ("sun", "Жаркий мир", "earth", dict(gravityMilliG=900, temperatureC=37, oxygenPermille=240), -88),
    ("dense", "Гравитация 3 g", "earth", dict(gravityMilliG=3000, temperatureC=30, oxygenPermille=300), 86),
)
FPS, CAPTURE, START, SHOT = 30, 310, 40, 270
WIDTH, HEIGHT = 1280, 720


def require(ok, message):
    if not ok:
        raise ValueError(message)


def lineage(request, world):
    history = world["evolution"]
    require(history["seed"] == request["seed"] == 0 and history["epochs"] == 1024, "unexpected Evolution settings")
    plan = next(p for p in world["bodyPlans"] if p["niche"] == "grazer")
    creature = next(c for c in world["creatures"] if c["role"] == "grazer")
    require(plan["origin"] == "evolved" and plan["viable"] and creature["status"] == "living",
            "expected a living evolved grazer")
    require("atlas" not in world, "atlas would replace the evolved plan")
    require(plan["line"] == history["species"]["grazer"] == plan["ancestry"][-1], "wrong selected line")
    tree = {node["id"]: node for node in history["tree"]}
    require(len(tree) == len(history["tree"]), "duplicate line ID")
    chain = []
    parent = -1
    for number in plan["ancestry"]:
        node = tree[number]
        require(node["parent"] == parent and (not chain or node["born"] >= chain[-1]["born"]), "broken ancestry")
        chain.append({k: node[k] for k in ("id", "niche", "topology", "born")})
        parent = number
    require(chain[0] == dict(id=0, niche="swimmer", topology="endo/ectotherm/skin/0/0", born=0)
            and chain[-1]["niche"] == "grazer", "wrong founder or niche")
    fields = ("line", "legPairs", "cover", "massMg", "legMm", "thermo", "plates", "fatPermille")
    return dict(request=request, planet=world["planet"], ancestry=chain, plan={k: plan[k] for k in fields})


def worlds(bridge):
    rows = []
    for slug, title, preset, params, angle in CASES:
        request = dict(preset=preset, seed=0, creatures=[dict(role=r) for r in ("producer", "grazer", "predator")],
                       **params)
        raw = subprocess.check_output([bridge, json.dumps(request), "--world"], stderr=subprocess.DEVNULL)
        rows.append(dict(slug=slug, title=title, angle=angle, **lineage(request, json.loads(raw))))
    common = rows[0]["ancestry"][:2]
    require(len(common) == 2 and common[1]["niche"] == "crawler"
            and all(row["ancestry"][:2] == common for row in rows), "different starting branches")
    bodies = {tuple(v for k, v in row["plan"].items() if k != "line") for row in rows}
    require(len(bodies) == len(rows), "duplicate plans")
    return rows


def capture(wild, folder, row):
    # Disable inherited scene substitutions, external bodies, networking and custom cameras.
    env = {k: v for k, v in os.environ.items() if not k.startswith(("GENESIS_", "AIVERSE_"))}
    env.update(AIVERSE_BACKGROUND="1", AIVERSE_BENCH_UNCAPPED="1", GENESIS_QUALITY="medium",
               GENESIS_WILD_SCRIPT="grazer", GENESIS_WILD_REGIONAL="0", GENESIS_WILD_REALM="0", GENESIS_WILD_GOVERNOR="0",
               GENESIS_WILD_FIGURE="0", GENESIS_WILD_COMPUTE="cpu", GENESIS_WILD_ASYNC_LOAD="0",
               GENESIS_WILD_CLOSE="1", GENESIS_WILD_FOOT_LOG="1", GENESIS_WILD_ANGLE=str(row["angle"]), GENESIS_WILD_ALARM="0",
               GENESIS_SCENE_BAKER=str(wild.with_name("genesis_bake")), GENESIS_SCENE_CACHE=str(folder / "cache"),
               GENESIS_SCENE_RECORD=str(folder / row["slug"]), GENESIS_SCENE_RECORD_FRAMES=str(CAPTURE))
    if row["slug"] in ("sun", "dense"):
        # Keep the simulated habitat intact while exposing low, splayed feet.
        env["GENESIS_WILD_GRASS_BLADES"] = "340"
    (folder / row["slug"]).mkdir()
    result = subprocess.run([wild, json.dumps(row["request"], separators=(",", ":"))],
                            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, env=env)
    require(result.returncode == 0, row["slug"] + " capture failed")
    # Keep only model and tracking evidence. Renderer diagnostics can contain local paths.
    prefixes = ("genesis.world ", "wild bodies: ", "grazer mass=", "following grazer ",
                "wild-track ", "wild-limb ", "crowd body grazer ")
    with (folder / (row["slug"] + ".log")).open("x", encoding="utf-8") as log:
        for line in result.stdout.decode(errors="replace").splitlines():
            if line.startswith(prefixes):
                print(line, file=log)


def tracked_model(tracks, models):
    """Match the watched Walk when the camera also sees another herd."""
    if len(models) == 1:
        return models[0]
    # At a wrap the clock jumps back by a whole cycle, minus the elapsed
    # time. Estimate that elapsed time from the two neighbouring updates.
    times = []
    for track in tracks:
        value = float(track[6])
        if not times or value != times[-1]:
            times.append(value)
    wraps = [b-c + ((b-a)+(d-c))/2 for a, b, c, d in zip(times, times[1:], times[2:], times[3:])
             if a < b and b > c and c < d]
    require(len(wraps) >= 2, "insufficient walk cycles")
    period = median(wraps)
    matches = [m for m in models if max(times) <= m["cycle"] + 1e-5
               and math.isclose(period, m["cycle"], rel_tol=.01)]
    require(len(matches) == 1, "ambiguous grazer geometry")
    return matches[0]


def measure_walk(lines, baked, leg_length):
    """Measure the submitted pose, ignoring redraws while Metal copies a frame."""
    legs, period = len(baked["legNodes"]), baked["cycle"]
    require(legs in (4, 6) and period > 0 and leg_length > 0, "invalid walk metadata")
    samples = []
    for line in lines:
        if line.startswith("wild-track "):
            fields = line.split()
            require(fields[3:6] == ["0", "cpu", "Walk"], "expected close-up Walk")
            samples.append((tuple(map(float, fields[6:9])), {}))
        elif line.startswith("wild-limb "):
            _, index, *values = line.split()
            tips = samples[-1][1]
            foot = int(index)
            require(0 <= foot < legs and foot not in tips and len(values) == 6, "invalid limb sample")
            tips[foot] = tuple(map(float, values))
            require(all(map(math.isfinite, tips[foot])), "invalid limb position")
    frames = []
    for track, tips in samples:
        require(len(tips) == legs and all(map(math.isfinite, track)), "incomplete pose")
        if not frames or track != frames[-1][0]:
            frames.append((track, tips))
    # record() requests quit at the next update after the last PPM. Its
    # final draw is in the trace but never reaches the encoded clip.
    require(len(frames) > SHOT, "too few animated frames")
    frames = frames[-SHOT-1:-1]
    # The scene retimes Walk to the actual speed. Measure playback from the
    # logged clip phase including wraps, not from duration at nominal speed.
    advance = [((b[0][0]-a[0][0]) % period)/period for a, b in zip(frames, frames[1:])]
    cycles = sum(advance)
    travel = sum(math.dist(a[0][1:], b[0][1:]) for a, b in zip(frames, frames[1:]))
    require(cycles >= 2 and travel > leg_length, "root or walk clock stalled")
    require((SHOT-1)/cycles >= 6, "fewer than six displayed frames per walk cycle")
    # Native bodies face +Z. Subtract the collective motion to reject a
    # rigid skeleton that only rocks with its body or slides with its root.
    centres = [sum(t[2] for t in tips.values())/legs for _, tips in frames]
    spans = []
    for i in range(legs):
        foot = [tips[i] for _, tips in frames]
        z = [p[2] for p in foot]
        relative = [v-c for v, c in zip(z, centres)]
        swing = max(z)-min(z)
        require(swing > leg_length*.1 and max(relative)-min(relative) > leg_length*.1,
                f"limb {i} has too little forward motion")
        y = [p[1] for p in foot]
        lift = max(y)-min(y)
        require(lift > leg_length*.02, f"limb {i} does not lift")
        # A low tip is a proxy for stance in these clips, not a sole collision
        # test. In world space it should move much less than the walking body.
        low = min(y) + .05*lift
        shifts = [math.hypot(a[3]-b[3], a[5]-b[5]) for a, b in zip(foot, foot[1:])
                  if max(a[1], b[1]) <= low]
        require(len(shifts) >= 5 and median(shifts) < .25*travel/(SHOT-1),
                f"limb {i} has no stable support")
        spans.append(swing)
    return (SHOT-1)/cycles, travel, min(spans)


def validate_capture(folder, row):
    slug = row["slug"]
    require(len(list((folder / slug).glob("f*.ppm"))) == CAPTURE, slug + " frame count")
    lines = (folder / (slug + ".log")).read_text(errors="replace").splitlines()
    calls = [json.loads(s[len("genesis.world "):]) for s in lines if s.startswith("genesis.world ")]
    require(calls == [row["request"]], slug + " request mismatch")
    require("wild bodies: planetary plans" in lines, slug + " planet-wide bodies required")
    plan = row["plan"]
    mass = plan["massMg"] // 1000
    require(any(s.startswith(f"grazer mass={mass}g present=1 ") for s in lines), slug + " different species mass")
    faces = {int(m[1]) for s in lines if (m := re.match(r"crowd body grazer line \d+: (\d+) ", s))}
    require(faces, slug + " missing grazer body")
    # Match the full-detail triangle counts printed by Crowd to the local bake
    # metadata. Fail on missing matches, even for warm cache hits.
    seen = set()
    models = []
    for path in (folder / "cache").glob("*.glb.json"):
        baked = json.loads(path.read_text())
        if baked["faces"] not in faces:
            continue
        vector = json.loads(path.with_suffix("").with_suffix(".vector.json").read_text())
        legs = sum(a["count"] * 2 for a in vector["appendages"] if a["kind"] == "limb" and a["layout"] == "paired")
        require(legs == len(baked["legNodes"]) == 2*plan["legPairs"], slug + " limb count mismatch")
        if plan["cover"] == "plates":
            require(any(a["kind"] == "plate" and a["count"] == plan["plates"] for a in vector["appendages"]),
                    slug + " armour mismatch")
        else:
            require(vector["cover"] == plan["cover"], slug + " body covering mismatch")
        seen.add(baked["faces"])
        models.append(baked)
    require(seen == faces, slug + " missing bake")
    ids = {s.split()[-1] for s in lines if s.startswith("following grazer ")}
    tracks = [s.split() for s in lines if s.startswith("wild-track ")]
    require(len(ids) == 1 and len(tracks) >= SHOT and all(t[1] in ids and t[2] == "native" for t in tracks),
            slug + " missing native grazer")
    require(any("crowd body grazer " in s and "baked animation yes" in s for s in lines)
            and len({t[6] for t in tracks if t[5] != "none"}) > 15
            and len({tuple(t[7:9]) for t in tracks}) > 15, slug + " missing animated motion")
    watched = tracked_model(tracks, models)
    cadence, travel, swing = measure_walk(lines, watched, plan["legMm"]/1000)
    print(f"{slug} {cadence:.2f} frames/cycle, {travel:.2f} m root travel, {swing*1000:.1f} mm min foot swing")


def caption(row):
    from PIL import Image, ImageDraw, ImageFont

    p, e = row["plan"], row["planet"]
    layer = Image.new("RGBA", (WIDTH, HEIGHT))
    draw = ImageDraw.Draw(layer)
    dark, accent = (5, 16, 23), "#ffde7f"
    for y in range(165):
        draw.line((0, y, WIDTH, y), fill=(*dark, round(224 * (1 - (y / 165) ** 2))))
        draw.line((0, 719-y, WIDTH, 719-y), fill=(*dark, round(220 * (1-y/165) ** 1.4)))

    def label(x, y, txt, size, colour="white", bold=False, anchor="ls"):
        font = ImageFont.truetype("Arial Bold.ttf" if bold else "Arial.ttf", size)
        draw.text((x, y), txt, font=font, anchor=anchor, fill=colour)

    index = next(i+1 for i,c in enumerate(CASES) if c[0] == row["slug"])
    label(44, 45, f"GENESIS    /    {index:02}   ИЗ   06", 19, accent, True)
    label(42, 101, row["title"], 44, bold=True)
    stats = (("Тяготение", f"{e['gravityMilliG']/1000:g} g", e["gravityMilliG"]/3000),
             ("Температура", f"{e['temperatureC']} °C", (e["temperatureC"]+10)/50),
             ("Кислород", f"{e['oxygenPermille']/10:g} %", e["oxygenPermille"]/300),
             ("Красный свет", f"{e['redPermille']/10:g} %", e["redPermille"]/1000))
    for k, (title, value, fraction) in enumerate(stats):
        x = 570 + 172*k
        label(x, 41, title, 19, "#e5ebee")
        label(x, 78, value.replace(".", ","), 28, bold=True)
        draw.line((x, 99, x+140, 99), fill="#a0aaaf", width=3)
        thumb = x + round(140*fraction)
        draw.line((x, 99, thumb, 99), fill=accent, width=4)
        draw.ellipse((thumb-6, 93, thumb+6, 105), fill=accent)
    cover = {"skin":"голая кожа", "plates":"броня", "scales":"чешуя", "fur":"шерсть"}[p["cover"]]
    if p["fatPermille"]:
        cover += " и зимний жир"
    legs = {2:"4 ноги", 3:"6 ног"}[p["legPairs"]]
    thermal = {"endotherm":"теплокровность", "ectotherm":"холоднокровность"}[p["thermo"]]
    label(44, 639, f"ПЛАН ТЕЛА    /    ЛИНИЯ   {p['line']}", 18, accent, True)
    label(44, 680, f"{cover.capitalize()}   ·   {thermal}", 30, bold=True)
    label(1236, 639, "МАССА ВИДА    /    НОГИ", 18, accent, True, "rs")
    label(1236, 680, f"{p['massMg']/1e6:.0f} кг    /    {legs}", 30, "white", True, "rs")
    return layer


def frame(folder, row, n):
    from PIL import Image

    with Image.open(folder / row["slug"] / f"f{n:05d}.ppm") as im:
        require(im.size == (WIDTH, HEIGHT), "expected 720p")
        if row["slug"] == "dense":
            # The tracking camera has a two-metre minimum distance. Keep
            # this fixed 16:9 crop centred on the short grazer throughout.
            im = im.crop((240, 244, 1040, 694)).resize((WIDTH, HEIGHT), Image.Resampling.LANCZOS)
        return im.convert("RGB")


def grid(folder, rows, n, closing):
    from PIL import Image, ImageDraw, ImageFont

    sheet = Image.new("RGB", (WIDTH, HEIGHT), "#091820")
    draw = ImageDraw.Draw(sheet)

    def label(x, y, txt, size, colour="white", bold=False):
        font = ImageFont.truetype("Arial Bold.ttf" if bold else "Arial.ttf", size)
        draw.text((x, y), txt, font=font, anchor="ms", fill=colour)

    label(640, 42, "AIVERSE    /    GENESIS", 19, "#ffde7f", True)
    title = "Шесть планов тела травоядных" if closing else "Один предок, шесть миров"
    label(640, 102, title, 49, bold=True)
    for i, row in enumerate(rows):
        x, y = 26+414*(i%3), 135+260*(i//3)
        tile = frame(folder, row, n).resize((400, 225), Image.Resampling.BILINEAR)
        sheet.paste(tile, (x, y))
        p = row["plan"]
        caption = f"{p['massMg']/1e6:.0f} кг   /   {p['legMm']/10:.0f} см" if closing else row["title"]
        label(x+200, y+249, caption, 21, "white", True)
    born = rows[0]["ancestry"][1]["born"]
    note = ("Масса и длина ноги по плану вида. Масштаб кадров различается." if closing else
            f"Морской предок   →   первый выход на сушу в эпоху {born}   →   1 024 эпохи отбора")
    label(640, 695, note, 23, "#ffde7f")
    return sheet


def compose(folder, rows):
    args = ["ffmpeg", "-v", "error", "-f", "rawvideo", "-pixel_format", "rgb24", "-video_size", "1280x720",
            "-framerate", str(FPS), "-i", "-", "-an", "-map_metadata", "-1", "-c:v", "libx264",
            "-pix_fmt", "yuv420p", "-preset", "medium", "-crf", "24", "-maxrate", "3100k", "-bufsize", "6200k",
            "-movflags", "+faststart",
            "-y", str(folder / "six-planets.mp4")]
    with subprocess.Popen(args, stdin=subprocess.PIPE) as encoder:
        with encoder.stdin as stream:
            for n in range(4*FPS):
                stream.write(grid(folder, rows, START+n, False).tobytes())
            for row in rows:
                layer = caption(row)
                for n in range(START, CAPTURE):
                    im = frame(folder, row, n)
                    im.paste(layer, mask=layer)
                    stream.write(im.tobytes())
            for n in range(CAPTURE-5*FPS, CAPTURE):
                stream.write(grid(folder, rows, n, True).tobytes())
        require(encoder.wait() == 0, "encoding failed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path, help="specimens0 or specimens1")
    parser.add_argument("--wild", type=Path, help="genesis_wild beside genesis_bake")
    parser.add_argument("--output", type=Path, help="new directory for captures, manifest and film")
    parser.add_argument("--reuse", action="store_true", help="compose again from captures in output")
    args = parser.parse_args()
    rows = worlds(args.bridge.resolve())
    data = json.dumps(rows, ensure_ascii=False, indent=2) + "\n"
    if not args.output:
        print(data, end="")
        return
    folder = args.output.resolve()
    if not args.reuse:
        require(args.wild and args.wild.with_name("genesis_bake").is_file(), "provide wild and baker")
        folder.mkdir(parents=True)
    for row in rows:
        if not args.reuse:
            capture(args.wild.absolute(), folder, row)
        validate_capture(folder, row)
        print(row["slug"], row["plan"]["line"], "verified", flush=True)
    (folder / "six-planets.json").write_text(data, encoding="utf-8")
    compose(folder, rows)


if __name__ == "__main__":
    main()
