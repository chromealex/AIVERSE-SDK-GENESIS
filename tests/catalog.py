"""The planet catalogue (examples/catalog): the page's data agrees with the archive's table and every text is translated."""
import csv
import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent.parent / "examples" / "catalog"
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE.parent))
import catalog  # noqa: E402

doc = json.loads((HERE / "planets.json").read_text(encoding="utf-8"))
col = doc["columns"]
with open(HERE / "archive.csv", newline="", encoding="utf-8") as f:
    rows = list(csv.DictReader(f))
assert doc["count"] == len(rows) == len({catalog.slug(r["name"]) for r in rows}) > 6400
assert all(len(v) == len(rows) for v in col.values()) and col["name"] == [r["name"] for r in rows]
assert set(doc["atlas"]) <= {catalog.slug(n) for n in col["name"]}
for i, r in enumerate(rows):
    for key, mark in (("radius", "r"), ("mass", "m"), ("period", "p"), ("au", "a")):
        value = col[key][i]
        if r[key] and mark not in r["est"]:            # a measured number is shown as it was published
            assert mark not in col["est"][i] and abs(value - float(r[key])) <= 1e-3 * float(r[key]), (r["name"], key)
        elif value is not None:                        # a number nobody measured says so
            assert mark in col["est"][i], (r["name"], key)
    if col["ground"][i] is not None and col["model"][i]:   # an end of the model's search is not a climate
        assert col["ground"][i] > col["model"][i] * .97 or col["ground"][i] >= 2490, (r["name"], col["ground"][i], col["model"][i])

# view.js fills the block of the engine's shader by hand: the same vectors in the same order
glsl = re.search(r"uniform U0 \{ vec4 (.*?); \}", (HERE.parent / "world" / "Look.h").read_text(encoding="utf-8")).group(1).split(",")
view = (HERE / "view.js").read_text(encoding="utf-8")
sent = re.search(r"opt\.sun\|\|S,(.*?)\]\.forEach", view).group(1)
assert [n[1:].lower() for n in glsl[4:]] == re.findall(r"o\.(\w+)", sent) and f"SIZE={4 * len(glsl)}" in view and "getContext('webgl" not in view

page = (HERE / "index.html").read_text(encoding="utf-8")
used = {re.sub(r"\s+", " ", t).strip() for t in re.findall(r">([^<>]*[а-яё][^<>]*)<", page)}
used |= set(re.findall(r'(?:aria-label|placeholder|content)="([^"]*[а-яё][^"]*)"', page))
used |= {t for t in re.findall(r"'([^'\n]*[а-яё][^'\n]*)'", (HERE / "catalog.js").read_text(encoding="utf-8"))}
used -= {"экзопланет", "экзопланеты"}
for code in ("en", "es", "pt", "fr", "de", "zh", "ja"):
    known = set()
    for f in (HERE / "lang" / f"{code}.js", HERE.parent / "atlas" / "lang" / f"{code}.js"):
        known |= set(re.findall(r'^"((?:[^"\\]|\\.)*)":', f.read_text(encoding="utf-8"), re.M))
    missing = {t for t in used if t not in known and "#" + t not in known}
    assert not missing, (code, sorted(missing))
print(f"catalogue: {len(rows)} planets, {len(used)} texts in 8 languages")
