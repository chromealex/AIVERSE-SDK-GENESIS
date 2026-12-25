"""The button of the weather (examples/atlas/weather.js): what stands on it for a sky, what it calls the choices, its words in every language, and that the pages have it.

    python3 tests/weather.py
"""
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EX = ROOT / "examples"
SUMS = """
globalThis.window = globalThis; globalThis.document = { querySelector: () => null };
const W = require(process.argv[1]); let bad = 0; const is = (a, b, what) => { if (a !== b) { bad = 1; console.error(what + ": " + a + ", not " + b); } };
const sky = o => ({ kind: "water", chosen: null, fall: 0, mmH: 0, snow: 0, storm: 0, fog: 0, dust: 0, wind: 4, temperatureC: 12, cover: 0, choices: [], ...o });
is(W.kind(sky({})), "clear", "an empty sky"); is(W.kind(sky({ cover: .8 })), "cloudy", "clouds"); is(W.kind(sky({ cover: 1, fall: .4, mmH: 3 })), "rain", "rain"); is(W.kind(sky({ cover: 1, fall: .4, snow: 1 })), "snow", "snow");
is(W.kind(sky({ cover: 1, fall: 1, storm: .9 })), "storm", "a storm"); is(W.kind(sky({ fog: .8 })), "fog", "fog"); is(W.kind(sky({ kind: "dust", dust: .9 })), "dust", "dust"); is(W.kind(sky({ cover: 1, storm: 1, tornado: { km: 1.5 } })), "tornado", "a tornado"); is(W.kind(sky({ chosen: "hurricane", cover: 0 })), "hurricane", "in the eye of a hurricane");
is(W.choice(sky({}), "fall")[0], "rain", "warm"); is(W.choice(sky({ temperatureC: -6 }), "fall")[0], "snow", "cold"); is(W.choice(sky({ kind: "methane", temperatureC: -179 }), "fall")[1], "Метановый дождь", "Titan");
is(W.say(sky({ cover: 1, fall: .4, mmH: 3.14, wind: 7.6 })), "Дождь, 3.1 мм/ч, ветер 8 м/с", "words"); is(W.say(sky({})), "Ясно, ветер 4 м/с", "words of a clear day");
const venus = sky({ kind: "acid", cover: 1, fall: .3, layer: { of: "acid", km: 47.5, endKm: 31 } }); is(W.kind(venus), "rain", "acid"); is(W.say(venus), "Кислотный дождь, до земли не доходит", "Venus"); is(W.say(sky({ kind: "ammonia", fall: .6, mmH: 13, cover: 1, layer: { of: "ammonia", km: 3, endKm: 0 } })), "Аммиачный дождь, 13 мм/ч, ветер 4 м/с", "ammonia"); is(W.say(sky({ kind: "carbonDioxide", fall: .6, snow: 1, cover: 1, layer: { of: "carbonDioxide", km: 12, endKm: 4, frozen: true } })), "Снег из углекислоты, до земли не доходит", "dry ice");
for (const c of ["clear", "cloudy", "fall", "storm", "fog", "dust", "tornado", "hurricane"]) { const [i, n] = W.choice(sky({}), c); if (!W.ICONS[i] || !n) { bad = 1; console.error("no picture or name of " + c); } }
process.exit(bad);
"""
bad = []


def check(ok, what):
    if not ok:
        bad.append(what)


text = (EX / "atlas/weather.js").read_text(encoding="utf-8")
for page, src in (("site/index.html", "atlas/"), ("atlas/index.html", "")):
    t = (EX / page).read_text(encoding="utf-8")
    check(t.count(f'src="{src}weather.js"') == 1 and t.index(f'src="{src}lamp.js"') < t.index(f'src="{src}weather.js"'), f"{page}: weather.js must come once, after lamp.js")
check('"weather"' in (EX / "site.py").read_text(encoding="utf-8").split("PARTS =", 1)[1].split("\n", 1)[0], "site.py does not take weather.js along")
code = "\n".join(line.split("//")[0] if line.lstrip().startswith("//") else line for line in text.splitlines())
words = set(re.findall(r"'([^'\n]*[А-Яа-яё][^'\n]*)'", code))
check(len(words) == 21, f"words of the button: {sorted(words)}")
for lang in sorted((EX / "atlas/lang").glob("*.js")):
    t = lang.read_text(encoding="utf-8")
    for w in words:
        check(f'"{w}":' in t, f"{lang.name}: no «{w}»")
if shutil.which("node"):
    r = subprocess.run(["node", "-e", SUMS, str(EX / "atlas/weather.js")], capture_output=True, text=True)
    check(r.returncode == 0, r.stderr.strip())
print("\n".join(bad) if bad else f"weather.js: the sky on the button is the one overhead, {len(words)} words in every language")
sys.exit(bool(bad))
