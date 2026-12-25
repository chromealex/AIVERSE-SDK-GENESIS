"""Known places and disasters of the Earth (docs/places.md): fields, places, links, wrecks, measured depths and words in every language."""
import gzip
import json
import math
import re
import struct
from pathlib import Path

from craft_data import words

ROOT = Path(__file__).resolve().parents[1]
PLACES = ROOT / "examples/places"
NATURE = {"nature", "ancient", "deep"}   # not what happened there but what the place is: `what` in place of a date
KINDS = NATURE | {"ship", "sub", "air", "tech", "volcano", "seamount", "quake", "impact", "ice"}
DEEPS = {"mariana": "Challenger Deep", "tonga-trench": "Horizon Deep", "kuril-trench": "Kuril-Kamchatka Trench", "puerto-rico-trench": "Brownson Deep",
         "sandwich-trench": "Meteor Deep", "java-trench": "Java Trench", "molloy": "Molloy Deep"}
DATE = re.compile(r"-?\d{4,}(-\d{2}(-\d{2})?)?$")


def metres(a, b):
    """Between two places on the ground."""
    la, lb = math.radians(a["lat"]), math.radians(b["lat"])
    h = math.sin((lb - la) / 2) ** 2 + math.cos(la) * math.cos(lb) * math.sin(math.radians(b["lon"] - a["lon"]) / 2) ** 2
    return 2 * 6371000 * math.asin(math.sqrt(h))


def bounds(name):
    data = (PLACES / "models" / (name + ".glb")).read_bytes()
    magic, version, size = struct.unpack("<4sII", data[:12])
    assert magic == b"glTF" and version == 2 and size == len(data), name
    assert (PLACES / "models" / (name + ".webp")).exists(), name + ": python3 tools/places/wrecks.py --pictures " + name
    return len(data)


def check(p, seen, said):
    where = p["id"]
    assert re.fullmatch(r"[a-z0-9-]+", where) and where not in seen, where
    seen.add(where)
    assert p["kind"] in KINDS and p["rank"] in (0, 1, 2), where
    if p["kind"] in NATURE:
        assert 10 < len(p["what"]) < 60 and not {"date", "when", "dead"} & set(p), where
        assert (p.get("parts") or p.get("sights")) and 0 < p.get("heightM", 1) < 8900, where + ": nothing to look at"
        assert p["kind"] != "deep" or p.get("parts"), where
    else:
        assert DATE.match(p["date"]) and "what" not in p, where
        assert p.get("when") or re.match(r"1[5-9]|20", p["date"]), where + ": an old or loose date is said in words"
    assert p["name"] and 60 < len(p["text"]) < 260, where
    at = p["at"]
    assert -90 <= at["lat"] <= 90 and -180 <= at["lon"] <= 180 and at.get("errorKm", 1) > 0, where
    assert p["sources"] and all(s.startswith("https://") for s in p["sources"]), where
    dead = p.get("dead", [0])
    assert len(dead) < 3 and dead == sorted(dead), where
    assert p.get("parts") or p["seeKm"] > 0, where + ": how far the camera stops"
    for q in p.get("parts") or []:
        assert p["depthM"] > 0 and len(q["eye"]) == len(q["look"]) == 3 and q["eye"][1] > 1, where
        assert p.get("layer") or metres(at, q if "lat" in q else at) < 900, where + ": outside the level bed of sea.js"
        assert math.dist(q["eye"], q["look"]) < 160, where
        if "model" in q:   # without one a layer of its own draws the place
            whole, light = bounds(q["model"]), PLACES / "models/light" / (q["model"] + ".glb")
            assert light.exists() and light.stat().st_size < 1.5e6 and light.stat().st_size < whole, (where, q["model"], "python3 tools/places/light.py " + q["model"])
            assert gzip.decompress(light.read_bytes())[:4] == b"glTF" and 0 <= q.get("near", -1) < 1 and set(q.get("whole", {})) == {"eye", "look"}, (where, q["model"], "python3 tools/places/light.py " + q["model"])
        said.add(q.get("name", ""))
        for v in q.get("views") or []:      # what is looked at from close by on this part
            assert set(v) == {"name", "eye", "look"} and len(v["eye"]) == len(v["look"]) == 3 and v["eye"][1] > 1, (where, v["name"])
            assert 1 < math.dist(v["eye"], v["look"]) < 20, (where, v["name"], "in the dark nothing is seen from farther off")
            said.add(v["name"])
    assert len(p.get("parts") or []) < 2 or all(q.get("name") for q in p["parts"]), where
    for s in p.get("sights") or []:      # what is looked at from close by; the first one is where the way leads
        view = {"eye", "look"} if "eye" in s else {"depth", "look"} if "depth" in s else {"distance", "tilt"}
        assert {"name", "lat", "lon", "heading"} | view <= set(s) <= {"name", "text", "lat", "lon", "heading", "hour", "sun", "year"} | view, (where, s["name"])
        assert "text" not in s or 30 < len(s["text"]) < 220, (where, s["name"])
        assert -90 <= s["lat"] <= 90 and -180 <= s["lon"] <= 180 and 0 <= s["heading"] < 360, where
        assert "sun" not in s or abs(s["sun"][0]) < 23.5 and abs(s["sun"][1]) <= 180, where
        if "eye" in s:
            assert len(s["eye"]) == len(s["look"]) == 3 and s["eye"][1] > 0, where
        elif "depth" in s:
            assert 2 < s["depth"] < 11000 and -90 <= s["look"] <= 90, where
        else:
            assert 2 <= s["distance"] <= 2e6 and 0 <= s["tilt"] <= 89, where
        assert "errorKm" in at or metres(at, s) < 1.2e6, where + ": a sight on another side of the globe"
        said.update([s["name"], s.get("text", "")])
    said.update([p["name"], p["text"], p.get("when", ""), p.get("what", ""), (p.get("circle") or {}).get("name", ""), *(p.get("notes") or [])])


def main():
    data = json.loads((PLACES / "earth.json").read_text("utf-8"))
    assert data["body"] == "earth"
    seen, said = set(), set()
    for p in data["places"]:
        check(p, seen, said)
    points = {q[0]: q for q in json.loads((ROOT / "examples/atlas/heights/heights.json").read_text("utf-8"))["points"]}
    for id, name in DEEPS.items():   # the bed of the scene is as deep there as the card says
        p, q = next(p for p in data["places"] if p["id"] == id), points[name]
        assert p["depthM"] == p["parts"][0]["depthM"] == -q[3] and metres(p["at"], {"lat": q[1], "lon": q[2]}) < 300, id
    wrecks = [p for p in data["places"] if p.get("parts") and "layer" not in p]
    volcanoes = {v[0]: (float(v[1]), float(v[2])) for v in re.findall(r'\{\.id="([a-z0-9-]+)",\.lat=([-\d.]+),\.lon=([-\d.]+)', (ROOT / "examples/planet/Volcanoes.h").read_text("utf-8"))}
    for p in data["places"]:   # a card of a submarine volcano leads to one that is drawn
        if p["kind"] == "seamount":
            assert (p.get("layer") == "vents" or p["parts"] and all("model" in q for q in p["parts"])) and p["id"] in volcanoes, p["id"]
            lat, lon = volcanoes[p["id"]]
            assert metres(p["at"], {"lat": lat, "lon": lon}) < 3000, p["id"]
    assert {q["model"] for p in wrecks for q in p["parts"] if "model" in q} == {f.stem for f in (PLACES / "models").glob("*.glb")}, "a model nobody shows"
    code = (PLACES / "places.js").read_text("utf-8")
    said.update(t for t in re.findall(r'"([^"\n]*)"', code) if re.search("[а-яё]", t, re.I) and "${" not in t)
    for lang, have in words().items():
        lost = sorted(t for t in said if re.search("[а-яё]", t, re.I) and t not in have)
        assert not lost, (lang, len(lost), lost[:3])
    print(f"{len(seen)} places, {len(wrecks)} of them under water")


if __name__ == "__main__":
    main()
