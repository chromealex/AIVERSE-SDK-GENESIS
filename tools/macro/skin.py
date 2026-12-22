#!/usr/bin/env python3
"""GLSL of the grains for C++: macroSkin() of examples/atlas/macro.js as examples/world/MacroSkin.inc, so that the site and the
engine's viewer draw one and the same snow and sand.   skin.py [--check]"""
import pathlib, re, sys
ROOT = pathlib.Path(__file__).resolve().parents[2]
js = (ROOT / "examples/atlas/macro.js").read_text(encoding="utf8")
start = js.index("// Broken surface between"); glsl = js[start:js.index("}`;\n", start) + 1]
layers = int(re.search(r"\bLAYERS = (\d+)", js)[1]); block = re.search(r"block:(\d+)", (ROOT / "examples/atlas/macro/engine.js").read_text(encoding="utf8"))[1]
glsl = glsl.replace("${LAYERS * 3}", str(layers * 3)).replace("${LAYERS}", str(layers)).replace("${root.GenesisMacroEngine.block}", block)
if "${" in glsl: sys.exit("skin.py: an unknown insert in macro.js")
parts, part = [], ""
for line in glsl.split("\n"):     # MSVC takes at most 16 KB in one literal
    if len(part) + len(line) > 12000: parts.append(part); part = ""
    part += line + "\n"
text = "// Written by tools/macro/skin.py from examples/atlas/macro.js. Do not edit.\n" + "\n".join(f'R"glsl({p})glsl"' for p in parts + [part]) + "\n"
out = ROOT / "examples/world/MacroSkin.inc"
if "--check" in sys.argv:
    if not out.exists() or out.read_text(encoding="utf8") != text: sys.exit("MacroSkin.inc is out of date: run tools/macro/skin.py")
else: out.write_text(text, encoding="utf8")
