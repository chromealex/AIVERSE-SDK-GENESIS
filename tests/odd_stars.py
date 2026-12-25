"""The stars unlike the Sun on the page (examples/site/suns.js): every word in every language, every number of every panel finite."""
import json
import re
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LOGIC = r"""
const fs = require("fs"), [page, star, data] = process.argv.slice(1);
globalThis.window = globalThis;
const T = (s, o = {}) => String(s).replace(/\{(\w+)\}/g, (_, k) => { if (o[k] == null) throw Error(s + ": no " + k); return o[k]; });
T.code = "ru"; T.locale = "ru"; T.n = (n, w) => n + " " + w; T.num = String;
const fmt = (n, d = 0) => (+n).toFixed(d), near2 = n => String(+(+n).toPrecision(2));
(0, eval)(fs.readFileSync(star, "utf8"));
const suns = require(page)({ T, fmt, near2 }), json = JSON.parse(fs.readFileSync(data)), seen = new Set();
for (const first of suns.stars(json)) for (const w of first.all) {
  if (seen.has(w.id)) throw Error("twice: " + w.id); seen.add(w.id);
  const got = []; suns.cells(w, (id, h, b, s) => got.push([id, h, b, s]));
  if (got.length < 6 || new Set(got.map(c => c[0])).size !== got.length) throw Error(w.id + ": panel");
  for (const c of got) if (/NaN|Infinity|undefined|null/.test(c.join(" "))) throw Error(w.id + ": " + c.join(" | "));
  const own = w.member.odd || {};        // two names side by side in the picture: each has its letter; one envelope is one for both
  if (own.mate != null && !/ [A-C]$/.test(w.title)) throw Error(w.id + ": no letter, " + w.title);
  if (own.fill && w.sun.bodies[own.mate].odd.fill !== own.fill) throw Error(w.id + ": envelope");
  if (!w.title || !w.type || !w.line || !w.caption) throw Error(w.id + ": words");
  if (process.env.SHOW) console.log(w.title, "/", w.type, "/", got.map(c => c.slice(1).join(": ")).join(" | "));
}
console.log(seen.size + " stars");
"""


def main():
    page = ROOT / "examples/site/suns.js"
    text = "".join(re.sub(r"(?m)//.*$", "", (page.parent / f).read_text(encoding="utf-8")) for f in ("suns.js", "nest.js", "lives.js"))
    keys = set(re.findall(r"'([^'\n]*[А-Яа-яё][^'\n]*)'", text))
    assert len(keys) > 60, len(keys)
    for code in ("en", "es", "pt", "fr", "de", "zh", "ja"):
        book = "".join((ROOT / f"examples/{f}/lang/{code}.js").read_text(encoding="utf-8") for f in ("atlas", "catalog"))
        lost = sorted(k for k in keys - {"день", "год"} if f'"{k}":' not in book)
        assert not lost, (code, lost)
    names = json.loads((ROOT / "examples/world/galaxies/galaxies.json").read_text(encoding="utf-8"))["names"]
    for q in json.loads((ROOT / "examples/world/suns.json").read_text(encoding="utf-8"))["suns"]:
        assert ("galaxy" in q) == (q["pc"] > 3e4) and q.get("galaxy", "m31") in names, q["id"]
    node = shutil.which("node")
    if not node:
        print("words checked; the rest needs node")
        return 77
    subprocess.run([node, "-e", LOGIC, str(page), str(ROOT / "examples/atlas/star.js"), str(ROOT / "examples/world/suns.json")], check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
