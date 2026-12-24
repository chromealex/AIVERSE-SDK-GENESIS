"""The panel of local time (examples/atlas/daytime.js): its words in every language and its sums against known skies.

    python3 tests/daytime.py
"""
import json
import re
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PAGE = ROOT / "examples/atlas/daytime.js"
SUMS = """
globalThis.window = globalThis; globalThis.document = { querySelector: () => null };
const D = require(process.argv[1]), near = (a, b, e, what) => { if (!(Math.abs(a - b) <= e)) { console.error(what, a, b); process.exit(1); } };
// Noon is under the star, an hour is 15 degrees, and the slider and the clock agree both ways round.
near(D.hourAt(30, 30, 1), 12, 1e-9, "noon"); near(D.hourAt(45, 30, 1), 13, 1e-9, "east is later"); near(D.hourAt(45, 30, -1), 11, 1e-9, "east is earlier where the planet turns backwards");
for (const s of [1, -1]) for (const h of [0, 3.5, 12, 23.9]) near(D.hourAt(-170, D.sunAt(-170, h, s), s), h, 1e-9, "there and back");
// Geometric day: 12 h at the equator and at an equinox, 24 h and none beyond the polar circle, 8 h 27 min at 46 N in December.
near(D.light(0, 23.44), 12, 1e-6, "equator"); near(D.light(60, 0), 12, 1e-6, "equinox"); near(D.light(80, 23.44), 24, 0, "polar day"); near(D.light(80, -23.44), 0, 0, "polar night"); near(D.light(46, -23.44), 8.45, .03, "Alps, December");
// The way of the star in the picture: its height at noon, at rise and at midnight.
near(D.height(46, -23.44, 12), 20.56, 1e-6, "noon"); near(D.height(46, -23.44, 12 - 8.45 / 2), 0, .3, "rise"); near(D.height(0, 0, 0), -90, 1e-6, "midnight"); near(D.height(80, 23.44, 0), 13.44, 1e-6, "midnight sun");
// The Sun over the Earth: June solstice of 2000 (01:48 UTC), March equinox of 2024 (03:06 UTC), and the equation of time, +16.4 min on 3 November.
near(D.latOf(D.overEarth(Date.UTC(2000, 5, 21, 1, 48))), 23.44, .02, "solstice"); near(D.latOf(D.overEarth(Date.UTC(2024, 2, 20, 3, 6))), 0, .02, "equinox"); near(D.lonOf(D.overEarth(Date.UTC(2024, 10, 3, 12))), -4.11, .05, "equation of time");
for (const [w, s] of [[{ id: "venus" }, -1], [{ id: "titania", parent: "uranus" }, -1], [{ id: "mars" }, 1]]) near(D.sense(w), s, 0, w.id);
// Speeds: true time first, and at the fastest a day still lasts 20 seconds; the clock and the time left tell every second.
for (const [h, r] of [[24, "1,60,600,3600"], [5.34, "1,60,600"], [206, "1,600,3600,21600"], [708.7, "1,3600,21600,86400"], [undefined, "1,60,600,3600"]]) if (D.ratesOf(h).join() !== r) { console.error("speeds", h, D.ratesOf(h)); process.exit(1); }
// Round a planet with moons a day may last 4 seconds; over a star its nearest planet takes a second and a half or more: the Sun, TRAPPIST-1.
for (const [got, r] of [[D.ratesOf(24, 4), "1,600,3600,21600"], [D.ratesOf(9.9, 4), "1,60,600,3600"], [D.turnsOf(87.97), "1,86400,864000,2592000"], [D.turnsOf(1.51), "1,3600,21600,86400"], [D.turnsOf(.2), "1,60,600,3600"]]) if (got.join() !== r) { console.error("speeds of moons and planets", got, r); process.exit(1); }
for (const [a, b] of [[D.face(17 + 51 / 60 + 8 / 3600), "17:51:08"], [D.face(-1 / 3600), "23:59:59"], [D.face(24), "00:00:00"], [D.counted(1.3), "1 ч 18 мин 00 с"], [D.counted(59 / 3600), "0 мин 59 с"], [D.counted(171.21), "7 сут. 03:12:36"]]) if (a.replace(/\\u00a0/g, " ") !== b) { console.error(a, "is not", b); process.exit(1); }
// The year: June begins at 70 degrees of the star's way, December at 249; it is winter in the south while it is summer in the north.
near(D.monthOf(71), 5, 0, "June"); near(D.monthOf(69), 4, 0, "May"); near(D.monthOf(271), 11, 0, "December"); near(D.monthOf(281), 0, 0, "January"); near(D.monthOf(5), 2, 0, "March");
near(D.partOf(100, 50), 1, 0, "summer"); near(D.partOf(100, -50), 3, 0, "winter of the south"); near(D.partOf(359, 10), 3, 0, "the last of winter");
// Daylight for a flight: nothing is moved where the star is high; else it comes to 11 o'clock, and at a pole in its night to the summer, within the lean.
if (D.daylight(10, 20, { lat: 0, lon: 40 }, 25) !== null) process.exit(1);
{ const p = D.daylight(-22, -54, { lat: -3, lon: 126 }, 3.1); near(p.lat, -3, 0, "the season stays"); near(D.hourAt(-54, p.lon, 1), 11, 1e-9, "eleven"); if (p.night) process.exit(1); }
{ const p = D.daylight(76, 0, { lat: -8, lon: 0 }, 26.73); near(p.lat, 22, 1e-9, "summer"); near(p.high, 35.5, .2, "high enough"); if (!D.daylight(83, 0, { lat: -8, lon: 0 }, 26.73).night) process.exit(1); }
near(D.lonOf(D.dirOf(20, 135)), 135, 1e-9, "longitude"); near(D.latOf(D.dirOf(20, 135)), 20, 1e-9, "latitude");
"""

WHOLE = """
for (const f of process.argv.slice(1)) { let n = 0; global.GENESIS_LANG = d => { n += Object.keys(d).length; }; require("vm").runInThisContext(require("fs").readFileSync(f, "utf8"), f); if (!n) throw new Error(f + ": no words"); }
"""


def main():
    for page, at in (("site", "atlas/"), ("atlas", "")):                # the glass has to be there before the panels that stand on it
        text = (ROOT / "examples" / page / "index.html").read_text(encoding="utf-8")
        assert 0 < text.find(f'src="{at}glass.js"') < text.find(f'src="{at}daytime.js"'), page
    keys = set(re.findall(r"'([^'\n]*[А-Яа-яё][^'\n]*)'", PAGE.read_text(encoding="utf-8")))
    assert len(keys) > 30, len(keys)
    for lang in sorted((ROOT / "examples/atlas/lang").glob("*.js")):
        lines = re.findall(r'^("(?:[^"\\]|\\.)*"):("(?:[^"\\]|\\.)*")', lang.read_text(encoding="utf-8"), re.M)
        have = {json.loads(k): json.loads(v) for k, v in lines}
        assert not keys - set(have), (lang.name, sorted(keys - set(have))[:5])
        for k in keys:
            assert sorted(re.findall(r"\{\w+\}", k)) == sorted(re.findall(r"\{\w+\}", have[k])), (lang.name, k)
    node = shutil.which("node")
    if not node:
        print("words checked; the sums need node")
        return 77
    subprocess.run([node, "-e", SUMS, str(PAGE)], check=True)
    # A dictionary with a stray line (a merge, a missing comma) reads well above and leaves the page in Russian.
    subprocess.run([node, "-e", WHOLE, *map(str, sorted((ROOT / "examples").glob("*/lang/*.js")))], check=True)
    print(f"{len(keys)} texts in every language, the sums hold")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
