"""Spacecraft on the bodies of the Solar System (docs/craft.md): fields, places, links, models and words in every language."""
import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CRAFT = ROOT / "examples/craft"
KINDS = {"lander", "rover", "helicopter", "balloon", "probe", "impactor", "sample", "orbiter", "flyby", "instrument", "stage"}
STATES = {"stands", "wreck", "gone", "unknown", "active", "left", "silent"}
DATE = re.compile(r"\d{4}(-\d{2}(-\d{2})?)?$")


def words():
    """What T() can say in each language."""
    book = {}
    for lang in sorted((ROOT / "examples/atlas/lang").glob("*.js")):
        text = lang.read_text(encoding="utf-8")
        book[lang.stem] = {json.loads(f'"{k}"') for k in re.findall(r'^\s*"((?:[^"\\]|\\.)*)":', text, re.M)}
    return book


def check(c, body, seen, said):
    where = f"{body}/{c['id']}"
    assert re.fullmatch(r"[a-z0-9-]+", c["id"]) and c["id"] not in seen, where
    seen.add(c["id"])
    assert c["name"]["ru"] and c["name"]["en"] and not re.search("[а-яё]", c["name"]["en"], re.I), where
    assert c["kind"] in KINDS and c["state"] in STATES, where
    assert DATE.match(c["launch"]) and DATE.match(c["arrival"]) and c["launch"] <= c["arrival"], where
    assert c.get("end", True) or c["state"] in ("active", "unknown"), where + ": the last day of contact, null for a craft at work, no key if unknown or it had no radio"
    assert c.get("end") is None or DATE.match(c["end"]), where
    assert c["found"] and c["fate"], where
    at = c.get("at")
    if at:
        assert -90 <= at["lat"] <= 90 and -180 <= at["lon"] <= 360 and at["errorKm"] >= 0, where
    if c.get("orbit"):
        o = c["orbit"]
        assert 0 <= o["periKm"] <= o["apoKm"] and 0 <= o["inc"] <= 180, where
    if c.get("pass"):
        assert c["pass"]["km"] > 0, where
    assert c["sources"] and all(s.startswith("https://") for s in c["sources"]), where
    look = c["model"] or c.get("live")     # no card shows a stand-in for a picture
    assert look and (CRAFT / "models" / (look + ".webp")).exists(), where + ": python3 tools/craft/build.py --pictures"
    for name in [c["model"], *(p["model"] for p in c.get("parts") or [])]:
        if name:
            data = (CRAFT / "models" / (name + ".glb")).read_bytes()
            magic, version, size = struct.unpack("<4sII", data[:12])
            assert magic == b"glTF" and version == 2 and size == len(data), name
            assert (CRAFT / "models" / (name + ".webp")).exists(), name + ": python3 tools/craft/build.py --pictures"
    if c.get("crater"):     # what is left of a crash has no size of its own
        k = c["crater"]
        assert c["state"] in ("wreck", "unknown") and k["longM"] >= k["wideM"] > k["deepM"] > 0 and c["viewM"] > 0 and c["modelNote"], where
    elif c["model"]:
        assert c["sizeM"] > 0, where
    said.update(re.split(r", | и ", c["country"]))
    said.update(c[k] for k in ("worked", "fate", "found", "modelNote") if c.get(k))
    said.update(p["name"] for p in c.get("parts") or [])


def main():
    index, seen, said = json.loads((CRAFT / "index.json").read_text("utf-8")), set(), set()
    bodies = {b["id"] for b in json.loads((ROOT / "examples/solar/bodies.json").read_text("utf-8"))["bodies"]}
    files = {p.stem for p in CRAFT.glob("*.json")} - {"index"}
    assert files == set(index) and files <= bodies, files ^ set(index)
    for body in sorted(files):
        data = json.loads((CRAFT / f"{body}.json").read_text("utf-8"))
        assert data["body"] == body and [c["id"] for c in data["craft"]] == index[body], body + ": python3 tools/craft/build.py --index"
        assert not any(c.get("path") for c in data["craft"]) or len(data["pole"]) == 2, body
        for c in data["craft"]:
            check(c, body, seen, said)
    code = (CRAFT / "craft.js").read_text("utf-8")
    said.update(t for t in re.findall(r'"([^"\n]*)"', code) if re.search("[а-яё]", t, re.I) and "${" not in t)
    for lang, have in words().items():
        lost = sorted(t for t in said if re.search("[а-яё]", t, re.I) and t not in have)
        assert not lost, (lang, len(lost), lost[:3])
    sys.path.insert(0, str(ROOT / "tools/craft"))
    from build import places
    text = (ROOT / "examples/atlas/sites.js").read_text("utf-8")
    assert json.loads(re.search(r"/\*places\*/(.*?)/\*end\*/", text)[1]) == places(), "sites.js: python3 tools/craft/build.py --index"
    from moon_craters import tracks
    assert (CRAFT / "moon.tracks.bin").read_bytes() == tracks()[0], "python3 tools/craft/moon_craters.py"
    print(f"{len(seen)} craft on {len(files)} bodies")


if __name__ == "__main__":
    main()
