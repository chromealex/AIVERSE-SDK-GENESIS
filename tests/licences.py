#!/usr/bin/env python3
"""The border between the SDK (Apache-2.0) and the site with its scene (noncommercial): LICENSE.map is whole, a new folder is
not taken for the SDK by oversight, and nothing of the SDK needs a file from beyond the border."""
import json, re, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CODE = {"bat", "c", "cjs", "cmake", "cpp", "cs", "css", "f90", "glsl", "h", "html", "inc", "inl", "js", "metal", "mjs", "ps1", "py", "sh", "swift"}
NAMES = {"Apache-2.0", "PolyForm-Noncommercial-1.0.0", "CC-BY-NC-4.0", "CC-BY-4.0", "none"}
PICTURES = {"bin", "gif", "glb", "jpeg", "jpg", "mp3", "mp4", "png", "svg", "usd", "wasm", "webp"}          # the media of docs/, its text is the SDK's
# Folders of examples/ and tools/ that belong to the SDK. A new one must be put here or into LICENSE.map.
SDK = {"examples/" + n for n in "flora game netplay scene terraformer tutorials".split()} | {"tools/" + n for n in "android bench package reproduce validation".split()}

rules = []
for line in (ROOT / "LICENSE.map").read_text(encoding="utf-8").splitlines():
    if line and line[0] != "#":
        path, names = line.split(None, 1); code, _, media = names.partition(" | media "); rules.append((path, code.strip(), media.strip() or code.strip()))


def licence(path):
    code = media = found = None
    for rule, a, b in rules:
        if rule == "*" or path == rule or rule.endswith("/") and path.startswith(rule): code, media, found = a, b, rule
    end = path.rsplit(".", 1)[-1].lower() if "." in path.rsplit("/", 1)[-1] else ""
    return (media if end in PICTURES else code) if found == "docs/" else code if end in CODE or path.endswith("CMakeLists.txt") else media


bad = []
git = subprocess.run(["git", "-C", str(ROOT), "ls-files", "-z"], capture_output=True)
files = [f for f in git.stdout.decode().split("\0") if f] if git.returncode == 0 else [p.relative_to(ROOT).as_posix() for d in "src studio templates examples tools docs brand".split() for p in (ROOT / d).rglob("*") if p.is_file()]
for rule, a, b in rules:
    if {a, b} - NAMES: bad.append(f"LICENSE.map: unknown licence in {rule}")
    if rule != "*" and not (ROOT / rule).exists(): bad.append(f"LICENSE.map: no {rule}")
known = {r[0].rstrip("/") for r in rules} | SDK
for f in files:
    p = f.split("/")
    if len(p) > 2 and p[0] in ("examples", "tools") and "/".join(p[:2]) not in known: bad.append(f"{p[0]}/{p[1]}: say in LICENSE.map or here which licence it has"); known.add("/".join(p[:2]))

closed = [f for f in files if licence(f) != "Apache-2.0"]; headers = {}
for f in closed:
    if f.endswith(".h"): headers.setdefault(f.rsplit("/", 1)[1], []).append(f)
sdk = [f for f in files if licence(f) == "Apache-2.0" and f.endswith((".h", ".cpp", ".py")) and f.startswith(("src/", "studio/", "templates/", "examples/"))]
own = {f.rsplit("/", 1)[-1] for f in sdk}; modules = {f[9:-3] for f in closed if re.fullmatch(r"examples/\w+\.py", f)}
for f in sdk:
    s = (ROOT / f).read_text(encoding="utf-8", errors="replace")
    for name in re.findall(r'^\s*#include\s+"([^"]+)"', s, flags=re.M):
        last = name.rsplit("/", 1)[-1]
        if not name.startswith(("engine/", "third_party/")) and last in headers and last not in own: bad.append(f"{f} needs {headers[last][0]}, which is not the SDK's")
    if f.endswith(".py"):
        for name in re.findall(r"^\s*(?:from|import)\s+(\w+)", s, flags=re.M):
            if name in modules: bad.append(f"{f} needs examples/{name}.py, which is not the SDK's")
plugin = json.loads((ROOT / "plugin.json").read_text(encoding="utf-8"))
if plugin["license"] != "Apache-2.0" or "LICENSE-APACHE.txt" not in plugin["notices"]: bad.append("plugin.json: the SDK is under Apache-2.0 and carries its text")
for name, start in (("LICENSE-APACHE.txt", "Apache License"), ("LICENSE-NONCOMMERCIAL.txt", "PolyForm Noncommercial License 1.0.0"), ("LICENSE-CC-BY-NC.txt", "Attribution-NonCommercial 4.0 International"), ("LICENSE-CC-BY.txt", "Attribution 4.0 International")):
    if start not in (ROOT / name).read_text(encoding="utf-8")[:300]: bad.append(f"{name}: not the text it should be")
if len(sys.argv) > 1: print(*(f"{licence(f)}\t{f}" for f in files), sep="\n")
if bad: sys.exit("\n".join(bad))
from collections import Counter
print(dict(Counter(map(licence, files))))
