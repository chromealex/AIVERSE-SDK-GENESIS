#!/usr/bin/env python3
"""The Blender kit of genesis_wild (tools/blender, examples/scene/kit): every thing Craft.h draws is in
kit.glb in three levels, each lighter than the one before, on known surfaces, and every map is there."""
import json, re, struct, sys
from pathlib import Path

root = Path(sys.argv[1])
kit, craft = root/"examples/scene/kit", (root/"examples/scene/Craft.h").read_text(encoding="utf-8")
data = (kit/"kit.glb").read_bytes()
magic, version, length = struct.unpack("<4sII", data[:12])
assert magic == b"glTF" and version == 2 and length == len(data)
doc = json.loads(data[20:20+struct.unpack("<I", data[12:16])[0]])
names = {m["name"]: m for m in doc["meshes"]}
strings = lambda pattern: re.findall(r'"(\w[\w-]*)"', re.search(pattern, craft, re.S).group(1))
surfaces = strings(r"surfaceName\[surfaces\]=\{(.*?)\};")
things = strings(r"n\[int\(Thing::count\)\]=\{(.*?)\};") + ["coralBranching", "coralBrain"]
covers = strings(r"Known k\[\]=\{(.*?)\};")
assert len(surfaces) == 10 and len(things) == 26 and len(covers) == 8, (surfaces, things, covers)

triangles = lambda mesh: sum(doc["accessors"][p["indices"]]["count"]//3 for p in mesh["primitives"])
for thing in things:
    variants = 0
    while f"{thing}.{variants}.0" in names:
        counts = [triangles(names[f"{thing}.{variants}.{level}"]) for level in range(3)]
        assert 20000 > counts[0] > counts[1] > counts[2] > 0 or thing == "coralBranching" and counts[0] > counts[1] > counts[2] > 0, (thing, counts)
        variants += 1
    assert variants, f"{thing} is not in kit.glb"
for m in doc["materials"]:
    assert m["name"].split("*")[0] in surfaces, m["name"]
for name in surfaces+covers:
    for kind in ("colour", "normal", "orm"):
        head = (kit/f"{name}_{kind}.jpg").read_bytes()[:3]
        assert head == b"\xff\xd8\xff", (name, kind)
# Trees (Trees.h): the kinds Terra.h asks for, bark and leaves, three levels; leaves in cards of four corners.
data = (kit/"trees.glb").read_bytes()
trees = json.loads(data[20:20+struct.unpack("<I", data[12:16])[0]])
grown = {m["name"]: m for m in trees["meshes"]}
kinds = set(re.findall(r'"(\w+)"', re.search(r"const std::string kind=(.*?);", (root/"examples/scene/Terra.h").read_text(encoding="utf-8")).group(1)))
assert kinds == {name.split(".")[0] for name in grown}, kinds
for name in {n.rsplit(".", 1)[0] for n in grown}:
    counts = []
    for level in range(3):
        parts = {trees["materials"][p["material"]]["name"].split("*")[0]: p for p in grown[f"{name}.{level}"]["primitives"]}
        assert {"leaves"} <= set(parts) <= {"bark", "leaves"}, (name, level)
        assert trees["accessors"][parts["leaves"]["attributes"]["POSITION"]]["count"] % 4 == 0
        counts.append(sum(trees["accessors"][p["indices"]]["count"]//3 for p in parts.values()))
    assert 9000 > counts[0] > 1.5*counts[1] > 3*counts[2] > 0, (name, counts)
assert (kit/"trees_leaves.png").read_bytes()[:4] == b"\x89PNG" and (kit/"trees_relief.jpg").read_bytes()[:3] == b"\xff\xd8\xff"
print(f"{len(grown)//3} trees, {len(names)} meshes, {len(things)} things, {len(surfaces)} surfaces, {len(covers)} covers")
