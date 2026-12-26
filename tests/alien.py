"""«Неземная жизнь» (docs/alien-systems.md): every invented planet has its numbers, its bodies and pictures, and its words in every language."""
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ALIEN = ROOT / "examples" / "site" / "alien"


def main():
    text = (ALIEN / "alien.js").read_text(encoding="utf-8")
    life = {planet: re.findall(r"\['([\w.:-]+)', '([^']+)'", part) for planet, part in re.findall(r"^  '(life-\w+)': (.*?\]\](?: \}|,\n))", text, re.M | re.S)}
    systems = json.loads((ALIEN / "systems.json").read_text(encoding="utf-8"))["systems"]
    nations = json.loads((ALIEN / "nations.json").read_text(encoding="utf-8"))      # peoples whose history the model tells
    homes = json.loads((ALIEN / "places.json").read_text(encoding="utf-8"))
    fauna = json.loads((ROOT / "examples/world/fauna.json").read_text(encoding="utf-8"))["planets"]
    invented = json.loads((ROOT / "tools/world/invented_moons.json").read_text(encoding="utf-8"))
    moons = [(p["radiusEarth"], p["numbers"]["gravityG"] * p["radiusEarth"] ** 2 if "numbers" in p else p["gas"]["massEarth"], p["id"], m) for s in systems for p in s["planets"] for m in p.get("moons", [])]
    ids = [p["id"] for s in systems for p in s["planets"]] + [s["star"]["id"] for s in systems] + [m["id"] for *_, m in moons]
    assert len(set(ids)) == len(ids) and all(i.startswith("life-") for i in ids), "ids"
    assert len(life) == len(systems) == 16, (len(life), len(systems))
    if shutil.which("node"):            # the page makes every moon before it opens the tab: one that fails takes all systems from the wheel
        make = ("globalThis.window = globalThis; const fs = require('fs'), T = s => s; T.num = String; T.code = 'ru'; window.GenesisLang = { T }; const [code, data] = process.argv.slice(1).map(f => fs.readFileSync(f, 'utf8')); (0, eval)(code);"
                "for (const s of JSON.parse(data).systems) for (const p of s.planets) for (const m of p.moons || []) { const w = GenesisInvented.world(m, p, 'life'); if (!/fill%3D%22(rgb|%23)/.test(w.thumb)) throw m.id; }")
        assert subprocess.run(["node", "-e", make, ROOT / "examples/site/invented.js", ALIEN / "systems.json"]).returncode == 0, "moons for the wheel"
    forms = set()
    for s in systems:
        living = [p for p in s["planets"] if p["id"] in life]
        living += [m for p in s["planets"] for m in p.get("moons", []) if m["id"] in life]
        assert len(living) == 1, s["star"]["id"]
        p = living[0]
        if "skytown" in p:              # nobody but people: a city in the air of a giant (examples/world/Skytown.h), and the page leads to its places
            town, air = p["skytown"], p["gas"]["breath"]
            stops = re.search(r"const TOWN = \[([^\]]+)\]", (ROOT / "examples/world/world.js").read_text(encoding="utf-8")).group(1).replace("'", "").split(", ")
            assert air == {"bar": 1.3, "kelvin": 288} and .8 < p["gas"]["gravityG"] < 1.2 and -5000 < town["heightM"] < 0 and abs(town["lat"]) < 30 and "у настоящих газовых планет нет" in text, p["id"]
            assert len(life[p["id"]]) == 8 and all(f.startswith("town.") and f[5:] in stops for f, _ in life[p["id"]]), life[p["id"]]
            assert all((ALIEN / "pictures" / f"{f}.webp").stat().st_size < 120000 for f, _ in life[p["id"]]) and (ALIEN / "pictures" / f"{p['id']}.webp").stat().st_size < 40000
            continue
        m, here = p["numbers"], fauna.get(p["id"])
        if "tides" in p:                # one ocean without land that is the life itself (examples/world/Orthea.h): its places are pictures and buttons, not animals
            way = (ROOT / "examples/world/world.js").read_text(encoding="utf-8")
            stops = re.findall(r"'(\w+)'", re.search(r"const TIDE = \[(.*?)\]", way).group(1))
            assert m["climate"] == "temperate" and m["sea"] == "water" and 0 < m["surfaceC"] < 50 and not any(m["plants"].values()) and not p.get("moons"), p["id"]
            assert [f"tide:{s}" for s in stops[1:]] == [f for f, _ in life[p["id"]]] and "придумали мы, в природе такое неизвестно" in text, stops
            for file, _ in life[p["id"]]:
                assert (ALIEN / "pictures" / f"{file.replace(':', '-')}.webp").stat().st_size < 120000, file
            assert (ALIEN / "pictures" / f"{p['id']}.webp").stat().st_size < 40000, p["id"]
            a, b = s["star"], s["star"]["companions"][0]
            assert a["around"] == "main" and abs((b["days"] / 365.25) ** 2 * (a["massSun"] + b["massSun"]) / b["au"] ** 3 - 1) < .01 and p["au"] < .2 * b["au"], "the orbits stand"
            continue
        if "ridger" in p:               # one giant in a sea of sand (examples/planet/Ridger.h): the page says its length and speed as the scene has them
            way = (ROOT / "examples/planet/Ridger.h").read_text(encoding="utf-8")
            long, pace = (float(re.search(rf"\b{k}=([\d.]+)", way).group(1)) for k in ("kLong", "kSpeed"))
            assert m["climate"] == "dry" and m["sea"] == "none" and m["make"]["sandSea"] > .5 and 0 < m["surfaceC"] < 50 and m["gravityG"] < .5, p["id"]
            assert f"'Гребнеход', {long:.0f}," in text and f"{pace * 3.6:.0f} километра в час" in text and "Его придумали мы" in text and "world.ridger(" in text and len(p["ridger"]["places"]) >= 6
            assert (ALIEN / "pictures/ridger.webp").stat().st_size < 120000 and (ALIEN / "pictures" / f"{p['id']}.webp").stat().st_size < 40000
            continue
        if "icefall" in m:              # a world under snow: its station, its halls and its beasts are ours (src/FilmBeasts.h, iven), the climate is the model's
            beasts = (ROOT / "src/FilmBeasts.h").read_text(encoding="utf-8")
            assert m["climate"] == "frozen" and m["surfaceC"] < -20 and m["cast"] == "iven" and p["animals"] and p["station"] and len(p["halls"]) == 3 and p["rings"]["inner"] > 1.2, p["id"]
            assert "Снегопады, озеро, станцию и зверей придумали мы." in text and all(f'k.beast("{n}","' in beasts for _, n in life[p["id"]]), p["id"]
            for file, _ in life[p["id"]]:
                assert len(homes[file]) >= 3 and all(abs(a) <= 90 and abs(o) <= 180 and 2 < d < 500 for a, o, d, _ in homes[file]), file
                assert (ALIEN / "pictures" / f"{file.replace(':', '-')}.webp").stat().st_size < 120000, file
            assert (ALIEN / "pictures" / f"{p['id']}.webp").stat().st_size < 40000, p["id"]
            continue
        if "dawn" in p:                 # nobody lives there: a dawn that comes as a wall (tools/world/orthros.py, examples/planet/DawnFront.h), and the page says its height and speeds as the scene has them
            speed = 2 * 3.14159265 * m["radiusKm"] / m["dayHours"]
            assert m["stage"] != "animals" and p["dawn"]["tallM"] > 1000 and m["razors"]["tallM"] > 100 and not here and f"'Рассвет', {p['dawn']['tallM']}," in text, p["id"]
            assert 650 < speed < 700 and abs(speed * .1736 - 120) < 1 and "почти 700 километров в час, на 80-й широте 120" in text and f"за {m['dayHours']} часа" in text and "Стену огня придумали мы" in text, speed
            shelter = p["refuge"]        # the gate stands in the middle of the level ground the numbers of the planet lay for it
            assert (shelter["lat"], shelter["lon"]) == (m["razors"]["lat"], m["razors"]["lon"]) and m["razors"]["flatM"] > 60 and "'Убежище', 21," in text and "'Внутри', 92," in text, p["id"]
            assert all((ALIEN / f"pictures/{f}.webp").stat().st_size < 120000 for f in ("refuge", "hall"))
            assert (ALIEN / "pictures/dawn.webp").stat().st_size < 120000 and (ALIEN / "pictures" / f"{p['id']}.webp").stat().st_size < 40000
            continue
        if "melt" in m.get("vistas", ""):    # rivers of molten rock (examples/planet/Melt.h): no water, and the page says that its dwellers are made up
            assert m["climate"] == "dry" and m["sea"] == "none" and m["stage"] == "none" and m["heatMw"] == 2500 and p["camp"]["yard"] > 50, p["id"]
            assert "обоих жителей придумали мы" in text and "2,5 ватта" in text and len(re.findall(r"^      \['[^']+', \[-?[\d.]+, -?[\d.]+, \d+, \d+, \d+(?:, [\d.]+)?\], '", text, re.M)) == 4
        # Water stays liquid under this air, and the model itself allows animals there.
        else:
            assert m["stage"] == "animals" and 0 < m["surfaceC"] < 50 and m["pressurePa"] > 5e4, p["id"]
        if not here:                    # all who live there are made from the numbers (src/Bestiary.h), a people of the woods first
            assert p.get("animals") is True and (m.get("folk") or m.get("small") or p["id"] in nations) and m["plants"]["canopy"] and life[p["id"]][0][0] == f"gen:{p['id']}:0", p["id"]
            for file, _ in life[p["id"]]:
                assert (ALIEN / "pictures" / f"{file.replace(':', '-')}.webp").stat().st_size < 120000, file
            assert (ALIEN / "pictures" / f"{p['id']}.webp").stat().st_size < 40000, p["id"]
        else:
            assert here["invented"] and not here["real"], p["id"]
            assert {(k["file"], k["name"]) for k in here["kinds"]} == set(life[p["id"]]), p["id"]
            assert (ALIEN / "pictures" / f"{p['id']}.webp").stat().st_size < 40000, p["id"]
            for file, _ in life[p["id"]]:
                assert file not in forms, file
                forms.add(file)
                # A press has somewhere to go at once, and not to one place alone.
                assert len(homes[file]) >= 4 and all(abs(a) <= 70 and abs(o) <= 180 and 4 < d < 120 and 60 < t < 90 for a, o, d, t in homes[file]), file
                for end in (".glb.gz", ".webp", ".n.webp", ".m.webp"):
                    assert (ROOT / "examples/world/animals" / (file + end)).exists(), file + end
                assert (ALIEN / "pictures" / f"{file}.webp").stat().st_size < 120000, file
        # Those made from the numbers too: without a known place a press stays silent for as long as the scene searches (tools/world/alien_places.js).
        made = [f for f in homes if f.startswith(f"gen:{p['id']}:")]
        assert (len(made) >= 10 or m["stage"] == "none") and all(homes[f] and 2 < d < 500 and 60 < t < 90 for f in made for *_, d, t in homes[f]), (p["id"], len(made))
        for q in s["planets"]:
            assert ("numbers" in q) != ("gas" in q), q["id"]
            # Kepler's third law holds for every orbit.
            assert abs((q["days"] / 365.25) ** 2 * s["star"]["massSun"] / q["au"] ** 3 - 1) < .01, q["id"]
    # Moons (docs/invented-moons.md): numbers for the ground of each, its own name, an orbit outside the planet that obeys Kepler, a month as long as its day.
    kinds = set(re.findall(r"(\w+): '", (ROOT / "examples/site/invented.js").read_text(encoding="utf-8").split("const KIND", 1)[1].split("};", 1)[0]))
    assert len(moons) > 20 and len({m["name"]["ru"] for *_, m in moons}) == len(moons), "names of moons"
    for radius, mass, host, m in moons:
        n, month = m["numbers"], 2 * 3.14159265 * ((m["km"] * 1000) ** 3 / (6.6743e-11 * 5.9722e24 * mass)) ** .5 / 86400
        assert (m["id"].startswith(host + "-m") or m["id"] in life) and m["km"] * (1 - m["e"]) > 1.8 * radius * 6371 and abs(m["days"] / month - 1) < .02, (m["id"], m["days"], month)
        assert n["radiusKm"] == m["radiusKm"] and abs(n["dayHours"] / 24 / m["days"] - 1) < .01 and len(n["make"]["env"]) == 14 and m["kind"] in kinds, m["id"]
    assert len(invented) == 2 and all(invented.values()), "moons of the hypothetical planets"
    page = "\n" + (ROOT / "examples/site/invented.js").read_text(encoding="utf-8")
    said = {k for k in re.findall(r"'([^'\n]*)'", re.sub(r"(?m)^ *//[^\n]*| //[^\n]*", "", text + page)) if re.search("[А-Яа-яЁё]", k)} | {"Неземная жизнь", "выведено моделью", "смоделировано"}
    # Names of the kinds the numbers give, and why each is so (examples/world/Made.h).
    said |= set(re.findall(r'"([^"\\\n]*[А-Яа-яЁё][^"\\\n]*)"', (ROOT / "examples/world/Made.h").read_text(encoding="utf-8")))
    said |= set(re.findall(r'"([^"\\\n]*[А-Яа-яЁё][^"\\\n]*)"', (ROOT / "src/Waters.h").read_text(encoding="utf-8")))      # and of those in the water
    builds = re.findall(r'^#include "(.+)"', (ROOT / "src/Builds.h").read_text(encoding="utf-8"), re.M)      # bodies with files of their own
    assert builds, "src/Builds.h names no bodies"
    for build in (ROOT / "src" / name for name in builds):
        said |= set(re.findall(r'"([^"\\\n]*[А-Яа-яЁё][^"\\\n]*)"', build.read_text(encoding="utf-8")))
    assert len(said) > 150, len(said)
    for lang in sorted((ROOT / "examples/atlas/lang").glob("*.js")):
        have = set(re.findall(r'^"((?:[^"\\]|\\.)*)":', lang.read_text(encoding="utf-8"), re.M))
        assert not said - have, f"{lang.name} has no words for {sorted(said - have)}"
    print(len(systems), "systems,", len(moons), "moons,", len(forms), "bodies,", len(said), "words")


if __name__ == "__main__":
    sys.exit(main())
