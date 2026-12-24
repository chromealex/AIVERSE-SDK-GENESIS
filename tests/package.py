#!/usr/bin/env python3
"""The light SDK (tools/package, docs/package.md) is whole and clean: everything in it is under Apache-2.0, no file of it
needs one that stayed behind, no page has a dead link, it stays small, and packing twice gives the same bytes."""
import io, os, re, shutil, subprocess, sys, tempfile, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/package")); sys.dont_write_bytecode = True
import pack

if not (ROOT / ".git").exists(): print("no git checkout, nothing to pack from"); sys.exit(77)
engine = Path(sys.argv[1])
data, files = pack.pack()                            # stops by itself at a file that is not the SDK's
bad = [] if pack.pack()[0] == data else ["two packings differ"]
if len(data) > 5e6 or sum(map(len, files.values())) > 15e6: bad.append(f"too large: zip {len(data) / 1e6:.1f} MB")
with zipfile.ZipFile(io.BytesIO(data)) as z:
    if z.testzip() or len(z.namelist()) != len(files): bad.append("broken zip")
for f in files:
    if f.lower().rsplit(".", 1)[-1] in {"bin", "gif", "glb", "jpeg", "jpg", "mp3", "mp4", "png", "svg", "wasm", "webp"}: bad.append(f"{f}: a picture or a model")
for f in ("plugin.json", "LICENSE-APACHE.txt", "NOTICE", "PACKAGE.txt", "src/Kit.h", "templates/planet-game/Game.cpp"):
    if f not in files: bad.append(f"no {f}")

# Headers: beside the file, in src/, in examples/scene/ (the template looks there), or the engine's.
for f, body in files.items():
    if not f.endswith((".h", ".cpp")): continue
    for name in re.findall(r'^\s*#\s*include\s+"([^"]+)"', body.decode("utf-8"), flags=re.M):
        ours = [os.path.normpath(os.path.join(d, name)).replace(os.sep, "/") for d in (os.path.dirname(f), "src", "examples/scene", "examples/netplay", "")]
        theirs = [engine / d / name for d in ("", "libraries/include", "third_party/imgui", "third_party/meshoptimizer/src")]
        if not any(o in files for o in ours) and not any(t.is_file() for t in theirs): bad.append(f"{f} needs {name}")

# The build id packed into the zip is the one CMake counts for the same sources (saves, network sessions).
if shutil.which("cmake"):
    with tempfile.TemporaryDirectory() as tmp:
        top = Path(tmp)
        for f, body in files.items():
            if f.startswith(("src/", "cmake/")): (top / f).parent.mkdir(exist_ok=True); (top / f).write_bytes(body)
        script = top / "stamp.cmake"
        script.write_text(f'include("{top.as_posix()}/cmake/GenesisBuild.cmake")\ngenesis_build_stamp("{top.as_posix()}" "{top.as_posix()}/out")\n')
        subprocess.run(["cmake", "-P", str(script)], check=True, capture_output=True)
        if (top / "out/GenesisBuild.h").read_text() != files["src/GenesisPackage.h"].decode(): bad.append("the build id of the package is not CMake's")

for f, body in files.items():
    if not f.endswith(".md"): continue
    for target in re.findall(r"\]\(([^)\s]+)\)", body.decode("utf-8")):
        target = target.partition("#")[0]
        if not target or re.match(r"[a-z]+:", target): continue
        full = os.path.normpath(os.path.join(os.path.dirname(f), target)).replace(os.sep, "/")
        if full not in files and not any(g.startswith(full + "/") for g in files): bad.append(f"{f}: dead link {target}")
if bad: sys.exit("\n".join(bad))
print(f"{len(files)} files, {sum(map(len, files.values())) / 1e6:.1f} MB, zip {len(data) / 1e6:.1f} MB")
