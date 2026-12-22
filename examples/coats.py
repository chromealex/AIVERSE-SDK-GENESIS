#!/usr/bin/env python3
"""Dresses the animals of the home page: atlas body + its coat on its own planet -> textured, walking GLB.

    python3 examples/coats.py --atlas atlas --bin build --gltfpack GLTFPACK

Reads the atlas written by examples/atlas.py and writes <planet>/coats/<form>.glb with coats.json beside them
(size, ground, walking speed). examples/site.py shows these bodies instead of the plain ones. The coat is the
reply of the method `coat` for the same planet, niche and biome (docs/coats.md), the body is `genesis_bake`.
Needs Pillow: pictures inside the models become WebP.
"""
import argparse
import io
import json
import os
import re
import struct
import subprocess
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
CLIPS = {"Walk", "Idle", "Flap", "Glide"}


def glb(data):
    n = struct.unpack_from("<I", data, 12)[0]
    return json.loads(data[20:20 + n]), data[28 + n:]


def pack(doc, body):
    text = json.dumps(doc, separators=(",", ":"), ensure_ascii=False).encode()
    text += b" " * (-len(text) % 4)
    body += b"\0" * (-len(body) % 4)
    return struct.pack("<4sIIII", b"glTF", 2, 28 + len(text) + len(body), len(text), 0x4E4F534A) + text + struct.pack("<II", len(body), 0x004E4942) + body


def trim(data):
    """Leaves the clips the page plays."""
    doc, body = glb(data)
    doc["animations"] = [a for a in doc.get("animations", []) if a.get("name") in CLIPS]
    return pack(doc, body)


def webp(data, quality):
    """PNG pictures inside a packed model become WebP; every other byte range is moved as it is."""
    doc, body = glb(data)
    pictures = {i["bufferView"]: i for i in doc.get("images", [])}
    normal = {doc["textures"][m["normalTexture"]["index"]]["source"] for m in doc.get("materials", []) if "normalTexture" in m}
    out = bytearray()
    for k, view in enumerate(doc["bufferViews"]):
        at = view.get("extensions", {}).get("EXT_meshopt_compression", view)
        if at.get("buffer", 0) != 0:
            continue
        piece = body[at.get("byteOffset", 0):at.get("byteOffset", 0) + at["byteLength"]]
        if k in pictures:
            f = io.BytesIO()
            Image.open(io.BytesIO(piece)).save(f, "WEBP", quality=90 if doc["images"].index(pictures[k]) in normal else quality, method=4)
            piece = f.getvalue()
            pictures[k]["mimeType"] = "image/webp"
        out += b"\0" * (-len(out) % 16)
        at["byteOffset"], at["byteLength"] = len(out), len(piece)
        out += piece
    for t in doc.get("textures", []):
        t["extensions"] = {"EXT_texture_webp": {"source": t.pop("source")}}
    if doc.get("textures"):
        for key in ("extensionsUsed", "extensionsRequired"):
            doc[key] = sorted({*doc.get(key, []), "EXT_texture_webp"})
    doc["buffers"][0]["byteLength"] = len(out)
    return pack(doc, bytes(out))


def bake(a, slug, data, species, form, name, tmp, fur):
    kind, zone = species["place"].split(" (")[0], species["place"]
    ask = {**data["request"], "niche": species["niche"], "biome": kind.replace(" ", "-"), "sex": "male"}
    if "north" in zone or "south" in zone:
        ask["hemisphere"] = 1 if "north" in zone else -1
    r = subprocess.run([str(a.bin / "genesis_exoplanet"), "--method", "coat", json.dumps(ask)], capture_output=True, text=True)
    if r.returncode or "error" in r.stdout[:60]:
        ask = {k: v for k, v in ask.items() if k not in ("biome", "hemisphere")}
        r = subprocess.run([str(a.bin / "genesis_exoplanet"), "--method", "coat", json.dumps(ask)], capture_output=True, text=True)
    if r.returncode or "error" in r.stdout[:60]:
        raise SystemExit(f"coat {slug} {name}: {r.stderr or r.stdout}")
    coat = tmp / f"{slug}-{name}.coat.json"
    coat.write_text(r.stdout, encoding="utf-8")
    vector, raw, packed = tmp / f"{slug}-{name}.json", tmp / f"{slug}-{name}.glb", tmp / f"{slug}-{name}-p.glb"
    vector.write_text(json.dumps(form["vector"]), encoding="utf-8")
    gravity = data["environment"]["gravityMilliG"] / 1000
    run = [str(a.bin / "genesis_bake"), str(vector), str(raw), "--coat", str(coat), "--blend", "--no-lods", "--gravity", f"{gravity:.3f}"]
    r = subprocess.run(run + (["--fur"] if fur else []), capture_output=True, text=True)
    if r.returncode:
        print(f"{slug} {name}: {r.stderr.strip()}")
        return None
    raw.write_bytes(trim(raw.read_bytes()))
    tool = ["node", a.gltfpack] if a.gltfpack.endswith(".js") else [a.gltfpack]
    r = subprocess.run([*tool, "-i", str(raw), "-o", str(packed), "-cc", "-kn", "-km", "-vtf"], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(f"gltfpack {name}: {r.stderr or r.stdout}")
    out = a.atlas / slug / "coats" / f"{name}.glb"
    out.parent.mkdir(exist_ok=True)
    out.write_bytes(webp(packed.read_bytes(), 82))
    side = json.loads((tmp / f"{slug}-{name}.glb.json").read_text(encoding="utf-8"))
    return slug, name, {"ground": round(side["ground"], 4), "speed": round(side.get("speed", 0), 3), "mb": round(out.stat().st_size / 1e6, 2),
                        "cover": json.loads(coat.read_text())["coat"]["texture"]["cover"]}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--atlas", type=Path, required=True)
    ap.add_argument("--bin", type=Path, default=Path("build"))
    ap.add_argument("--gltfpack", required=True, help="gltfpack program or its cli.js")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 2)
    a = ap.parse_args()
    # Which animals: the same choice as the page makes (examples/site.py).
    import importlib.util
    spec = importlib.util.spec_from_file_location("genesis_site", HERE / "site.py")
    page = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(page)
    jobs, tables = [], {}
    with tempfile.TemporaryDirectory() as t, ThreadPoolExecutor(a.jobs) as pool:
        for file in sorted(a.atlas.glob("*/atlas.json")):
            data, slug = json.loads(file.read_text(encoding="utf-8")), file.parent.name
            forms = {f["id"]: f for f in data["forms"]}
            for s in page.walkers(data):
                jobs.append(pool.submit(bake, a, slug, data, s, forms[s["mesh"]], s["mesh"], Path(t), False))
            if slug == page.SLIDER[0]:
                s = next(s for s in data["species"] if s["id"] == page.SLIDER[1])
                for body, form in page.slider_forms(data, s).items():
                    jobs.append(pool.submit(bake, a, slug, data, s, form, "slider-" + re.sub(r"\W+", "-", body), Path(t), True))
        for j in jobs:
            if j.result():
                slug, name, facts = j.result()
                tables.setdefault(slug, {})[name] = facts
                print(slug, name, facts)
    for slug, table in tables.items():
        (a.atlas / slug / "coats" / "coats.json").write_text(json.dumps(table, indent=1), encoding="utf-8")


if __name__ == "__main__":
    main()
