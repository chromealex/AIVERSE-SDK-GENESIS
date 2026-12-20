"""Package the single-threaded AIVERSE player for an ordinary static host."""
import argparse
import base64
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import runpy
import shutil

HERE = Path(__file__).resolve().parent
SDK = HERE.parents[2]
ENGINE = Path(os.environ["AIVERSE_ROOT"])
split_data = runpy.run_path(str(ENGINE / "tools/web/stage_static.py"))["split_data"]


def inspect(data):
    if re.search(rb"/(?:Users|Volumes|private|home|tmp|var|Library)/", data, re.I):
        raise SystemExit("Local path in a build artifact, fix compiler path maps first")


def asset(output, payload, suffix):
    digest = hashlib.sha256(payload)
    name = digest.hexdigest() + suffix
    (output / name).write_bytes(payload)
    return dict(path=name, integrity="sha256-" + base64.b64encode(digest.digest()).decode())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("dest", type=Path)
    parser.add_argument("--assets", type=Path)
    args = parser.parse_args()
    output = args.dest
    output.mkdir(parents=True, exist_ok=True)
    js, wasm, data = (args.build / ("lunar." + ext) for ext in ("js", "wasm", "data"))
    for source in (js, wasm, data):
        # Emscripten creates its standard virtual user directory on startup.
        content = source.read_bytes()
        if source == js:
            content = content.replace(b"/home" + b"/web_user", b"virtual-home")
        inspect(content)
    # The engine's multi-threaded shell requests isolation and reloads the
    # page. Keep its pack layout and Emscripten hooks for this single thread.
    manifest = split_data(data, output, 8 << 20)
    for part in manifest["parts"]:
        chunk = output / part["path"]
        compressed = gzip.compress(chunk.read_bytes(), compresslevel=9, mtime=0)
        if len(compressed) < part["length"]:
            part.update(asset(output, compressed, ".pack"))
            part["gzip"] = True
            chunk.unlink()
    manifest["script"] = asset(output, js.read_bytes(), ".js")
    manifest["wasm"] = asset(output, gzip.compress(wasm.read_bytes(), compresslevel=9, mtime=0), ".pack")
    manifest["wasm"]["gzip"] = True
    root = args.assets or args.build.parent / "lunar-web-assets"
    # Orbit details are separately cacheable. Do not feed them into the
    # startup archive or request them before the first interactive frame.
    manifest["orbit"] = []
    for y in range(4):
        for x in range(8):
            payload = (root / "orbit" / f"{x}_{y}.jpg").read_bytes()
            inspect(payload)
            if not payload.startswith(b"\xff\xd8") or not payload.endswith(b"\xff\xd9"):
                raise SystemExit(f"Invalid orbital tile {x},{y}")
            item = asset(output, payload, ".jpg")
            item.update(length=len(payload))
            manifest["orbit"].append(item)
    print("Orbit bytes", sum(item["length"] for item in manifest["orbit"]))
    manifest["surface"] = []
    for name in ("atlas.bin", "landing.glb", "landing.bin", "craft/lm.glb"):
        payload = (root/name).read_bytes()
        inspect(payload)
        item = asset(output, gzip.compress(payload, compresslevel=9, mtime=0), ".pack")
        item.update(name=name, gzip=True, length=len(payload))
        manifest["surface"].append(item)
    print("Surface bytes",sum((output / a["path"]).stat().st_size for a in manifest["surface"]))
    html = (HERE / "web/index.html").read_text().replace(
        "__LUNAR_ASSETS__", json.dumps(manifest, separators=(",", ":")))
    html = html.replace("__STRATA_WORKER__", (HERE / "web/strata.js").read_text())
    (output / "index.html").write_text(html)
    (output / ".nojekyll").touch()
    for source, name in [(SDK / "NOTICE", "NOTICE.txt"), (SDK / "LICENSE", "LICENSE.txt"),
                         (ENGINE / "LICENSE", "AIVERSE.txt"),
                         (args.build / "THIRD_PARTY_NOTICES.txt", "THIRD_PARTY_NOTICES.txt")]:
        inspect(source.read_bytes())
        shutil.copyfile(source, output / name)
    print("Startup bytes", len(html.encode()) + sum((output / a["path"]).stat().st_size
          for a in [manifest["script"], manifest["wasm"], *manifest["parts"]]))


if __name__ == "__main__":
    main()
