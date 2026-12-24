"""Systems inside one another on the page (examples/site/nest.js): the levels of a system, and a map whose scale passes between them without a jump."""
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LOGIC = r"""
const fs = require("fs"), [page, nest, star, data] = process.argv.slice(1), assert = require("assert");
globalThis.window = globalThis;
const T = (s, o = {}) => String(s).replace(/\{(\w+)\}/g, (_, k) => o[k]); T.code = "ru"; T.locale = "ru"; T.n = (n, w) => n + " " + w; T.num = String;
const fmt = (n, d = 0) => (+n).toFixed(d), near2 = n => String(+(+n).toPrecision(2));
(0, eval)(fs.readFileSync(star, "utf8")); globalThis.GenesisStar = { ...GenesisStar, paint() {} };
const suns = require(page)({ T, fmt, near2 }).stars(JSON.parse(fs.readFileSync(data))), a = suns.find(w => w.id === "alpha-centauri-a"), g = a.guests[0], all = [];
const proxima = { id: g.id, kind: "star", title: "Проксима Центавра", short: "Проксима", starK: 2992, starR: .154, starM: .12, parent: a.id, au: g.au, ecc: g.e, periodDays: g.days, kids: [] };
for (const [id, au, days] of [["d", .02885, 5.12], ["b", .04848, 11.19]]) proxima.kids.push({ id, title: "Проксима " + id, kind: "planet", parent: g.id, au, periodDays: days, radiusKm: 7000 });
a.kids.push(proxima); (function walk(w) { all.push(w); (w.kids || []).forEach(walk); })(a);
let state = null, went = null, chosen = null; const up = w => all.find(x => x.id === w.parent), n = require(nest)({ T, fmt, near2, up, state: () => state, choose: w => { chosen = w; }, wide: (w, au) => { went = [w, au]; } });
const l = n.levels(proxima.kids[1]);
assert.deepEqual(l.map(x => n.label(x, l)), ["Все звёзды", "A и B", "A и S1", "Проксима и планеты"]);
assert.deepEqual(l.map(x => x.star.id), [a.id, a.id, a.id, g.id]);
for (let i = 1; i < l.length; i++) assert(l[i].au < l[i - 1].au);
assert(n.cell(a).s.includes("3") && n.cell(proxima.kids[0]) && !n.cell(suns.find(w => w.id === "vega")));
// The map on its way from the planets of Proxima out to the pair: every picture is close to the one before it, and it ends where the camera is.
const seen = [], words = new Set(), g2 = new Proxy({ measureText: s => ({ width: s.length * 6 }), fillText: s => { words.add(s); }, createRadialGradient: () => ({ addColorStop() {} }) }, { get: (o, k) => o[k] ?? (() => {}), set: (o, k, v) => { if (typeof v === "number") assert(Number.isFinite(v), String(k)); o[k] = v; return true; } });
const run = (w, au, t0) => { state = { body: w.id, au }; let last = null; for (let i = 0; i < 300; i++) { words.clear(); n.draw(g2, w, 380, 220, t0 + i / 30); const s = [...words].find(x => /а\. е\./.test(x)); if (last) { const k = parseFloat(s) / parseFloat(last); assert(k < 6 && k > 1 / 6, last + " to " + s); } last = s; } return [last, new Set(words)]; };
let [scale, names] = run(proxima, .05, 0); assert(parseFloat(scale) <= .05 && names.has("Проксима b") && !names.has("A"), scale + [...names]);
[scale, names] = run(proxima, 14000, 10); assert(parseFloat(scale) > 2000 && names.has("Альфа Центавра") && names.has("Проксима") && !names.has("B"), scale + [...names]);
[scale, names] = run(a, 39, 20); assert(parseFloat(scale) >= 5 && parseFloat(scale) < 30 && names.has("A") && names.has("B") && !names.has("Проксима"), scale + [...names]);
[scale, names] = run(proxima, .01, 30); assert(parseFloat(scale) <= .05 && names.has("Проксима b"), scale + [...names]);
// Two suns with a planet round both: the outermost level holds it.
const pair = { id: "one", kind: "star", title: "Один", starM: 1, kids: [] }; pair.kids.push({ id: "two", kind: "star", title: "Два", parent: "one", au: .12, starM: .8, kids: [] }, { id: "dust", kind: "planet", title: "Пыль", parent: "one", au: 1.07, radiusKm: 6000 }); all.push(pair, ...pair.kids);
const q = n.levels(pair); assert.deepEqual(q.map(x => n.label(x, q)), ["Вся система", "Один и Два"]); assert(q[0].au > 1.07 && q[1].au < 1);
console.log(l.length + " levels");
"""


def main():
    node = shutil.which("node")
    if not node:
        print("needs node")
        return 77
    paths = ("examples/site/suns.js", "examples/site/nest.js", "examples/atlas/star.js", "examples/world/suns.json")
    subprocess.run([node, "-e", LOGIC, *(str(ROOT / p) for p in paths)], check=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
