"""«Планеты из фильмов» (docs/film-planets.md): every place has its numbers, its picture and its words in every language; orbits obey Kepler."""
import json
import math
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FILMS = ROOT / "examples" / "site" / "films"


def main():
    text = (FILMS / "films.js").read_text(encoding="utf-8")
    places = set(re.findall(r"^  '(film-[\w-]+)': \{ name: '[^']+', sub:", text, re.M))
    systems = json.loads((FILMS / "systems.json").read_text(encoding="utf-8"))["systems"]
    moons = {m["id"]: (m, p) for s in systems for p in s["planets"] for m in p.get("moons", [])}
    ids = [p["id"] for s in systems for p in s["planets"]] + list(moons) + [s["star"]["id"] for s in systems] + [m["id"] for s in systems for m in s["star"].get("companions", [])]      # every sun one sees can be flown to
    assert len(set(ids)) == len(ids) and set(ids) == places, (ids, places)
    planets = {p["id"]: p for s in systems for p in s["planets"]}
    for s in systems:
        # The planets go round the common point of a close pair; with `around: main` round the first star alone.
        pair = [] if s["star"].get("around") == "main" else [m for m in s["star"].get("companions", []) if "host" not in m]
        mass = s["star"]["massSun"] + sum(m["massSun"] for m in pair)
        for q in s["planets"]:
            assert abs((q["days"] / 365.25) ** 2 * mass / q["au"] ** 3 - 1) < .01, q["id"]
            for m in pair:  # the nearest orbit that stands: Holman & Wiegert 1999, eq. 3
                e, mu = m["e"], m["massSun"] / mass
                edge = m["au"] * (1.60 + 5.10 * e - 2.22 * e * e + 4.12 * mu - 4.27 * e * mu - 5.09 * mu * mu + 4.61 * e * e * mu * mu)
                assert q["au"] * (1 - q["e"]) > 1.2 * edge, (q["id"], edge)
            # The closest stable orbit of a hole that does not spin is at 6 GM/c2, and the gas ends well inside the first one.
            if "hole" in s["star"]:
                assert q["au"] * (1 - q["e"]) * 1.495978707e11 / (1476.625 * s["star"]["massSun"]) > 1.5 * s["star"]["hole"]["outer"], q["id"]
    for i in ids:
        assert 1000 < (FILMS / "pictures" / f"{i}.webp").stat().st_size < 60000, i
    # The small square pictures of the wheel: every body has one but a star, which the page paints itself.
    for i in set(ids) - {m["id"] for s in systems if "hole" not in s["star"] for m in [s["star"], *s["star"].get("companions", [])]}:
        assert 1000 < (FILMS / "pictures" / f"{i}-face.webp").stat().st_size < 20000, i
    # What the film gives: waves of 4,000 feet every hour over a sea without land, 130 % and 80 % of the Earth's gravity, 67 hours of day and of night.
    miller, mann, edmunds = (planets[f"film-{k}"] for k in ("miller", "mann", "edmunds"))
    assert miller["surge"]["heightM"] == 1200 and miller["surge"]["hours"] == 1 and miller["numbers"]["sea"] == "water" and miller["dayHours"] == 0
    assert miller["numbers"]["shallowM"] == .5 and miller["numbers"]["deepM"] == 30      # both told on the page
    spring = re.search(r"kSprings\[\]\{\{([-\d.]+),([-\d.]+)\}", (ROOT / "examples/planet/Shoals.h").read_text(encoding="utf-8"))
    assert f"lat: {spring[1]} - 7 / 122300, lon: {spring[2]}," in text      # the button dives to the first spring
    assert abs(miller["numbers"]["gravityG"] - 1.3) < .02 and abs(mann["numbers"]["gravityG"] - .8) < .02
    assert mann["dayHours"] == 134 and mann["numbers"]["climate"] == "frozen" and mann["numbers"]["surfaceC"] < -40
    assert edmunds["numbers"]["climate"] == "temperate" and 5 < edmunds["numbers"]["surfaceC"] < 30
    # The camp on Edmunds: world_verdure looks at the ground there. The page tells the rain of the numbers; a stage for every year of its slider.
    assert set(edmunds["camp"]) == {"lat", "lon", "turn", "kind", "place"} and f"'{edmunds['numbers']['rainMm']} мм'" in text
    ends = [int(n) for n in re.findall(r"\[(\d+), '", re.search(r"const STAGES = (.*)", text).group(1))]
    assert ends == sorted(ends) and ends[-1] > int(re.search(r'type="range" min="0" max="(\d+)"', text).group(1)), ends
    # Tatooine: 23 hours, 304 days, two suns, no water; what the page tells of the pair is what stands in the numbers.
    dune, tatoo = planets["film-tatooine"], next(s["star"] for s in systems if s["star"]["id"] == "film-tatoo-1")
    other = tatoo["companions"][0]
    assert dune["days"] == 304 and dune["dayHours"] == 23 and dune["numbers"]["climate"] == "dry" and dune["numbers"]["sea"] == "none"
    assert abs(dune["numbers"]["surfaceC"] - 15) < 1 and round(other["days"]) == 11 and round(other["au"] * 149.6) == 18 and round(other["kelvin"] - 273, -2) == 4700
    # The speed told on the page: a wave an hour, so many round the planet.
    # The Death Star: 160 km across, over the clouds of its giant and far below the moon; the page tells the sizes Station.h draws.
    # Pandora: gravity, pressure and carbon dioxide of the film's guide; no beasts by the model, those of the film in their place; the giant covers the star at every noon, 18 degrees wide.
    sys.path.insert(0, str(ROOT / "tools/world"))
    import film_pandora
    moon, giant = moons["film-pandora"]
    n, told = moon["numbers"], film_pandora.follows()
    assert n["cast"] == "pandora" and "Животные взяты из фильма" in text and n["glow"] > 0 and n["stage"] == "plants" and abs(n["gravityG"] - .8) < .01 and n["pressurePa"] == 111000 and n["make"]["env"][8] == 180000, n
    assert told["eclipse_each_day"] and abs(told["eclipse_h"] - 2.3) < .05 and abs(told["giant_moons"] - 35) < .5 and 20 < told["tide_m"] < 30 and abs(moon["days"] * 24 - told["day_h"]) < .01, told
    assert all(k in text for k in ("2,3 часа", "в 35 раз шире Луны", "до 25 м", "18 %"))
    station, giant = moons["film-death-star"]
    assert station["station"] and station["radiusKm"] == 80 and giant["radiusEarth"] * 6371 * 2 < station["km"] < moons["film-yavin-4"][0]["km"] / 2
    # The warship keeps within the reach of the station's own pull, clear of its walls, and the page tells the length destroyer.bin has.
    ship, _ = moons["film-star-destroyer"]
    reach = station["km"] * (4 / 3 * math.pi * 80000 ** 3 * 1000 / (3 * 600 * 5.972e24)) ** (1 / 3)
    assert ship["ship"] and ship["round"] == "film-death-star" and 1.5 * station["radiusKm"] < ship["km"] < reach and abs(ship["days"] * 24 - 14) < .2 and "'2,6 км'" in text and "14 часов" in text, (ship, reach)
    # A body is as large as its map: with three kilometres between the two all of Yavin 4 stood dry above its sea.
    for q in list(planets.values()) + [m for m, _ in moons.values()]:
        if "numbers" in q:
            assert abs(q["numbers"]["radiusKm"] - q.get("radiusKm", q.get("radiusEarth", 0) * 6371)) < .05, q["id"]
    for m, p in moons.values():
        assert abs((m["days"] * 86400) ** 2 * (3.986004e14 * (p["gas"]["massEarth"] if "gas" in p else p["massEarth"]) if "round" not in m else 6.6743e-11 * 4 / 3 * math.pi * 80000 ** 3 * 1000) / (4 * 3.14159265 ** 2 * (m["km"] * 1000) ** 3) - 1) < .01, m["id"]
    form = (ROOT / "examples/world/Station.h").read_text(encoding="utf-8")
    half, narrow, dish = (float(re.search(rf"\b{k}=([\d.]+)", form).group(1)) for k in ("half", "narrow", "dish"))
    assert half * 2 == 1400 and narrow * 2 == 75 and abs(2 * 80 * math.sin(math.radians(dish)) - 47) < 1 and all(k in text for k in ("1,4 км шириной", "75 м шириной", "'47 км'"))
    speed = 2 * 3.14159265 * miller["radiusEarth"] * 6371 / miller["surge"]["ridges"] / miller["surge"]["hours"]
    assert abs(speed - 440) < 10 and "440 километров в час" in text, speed
    # The planet of three suns: at the date of the system its neighbour stands right before the near sun, and the far pair on the other side of the sky.
    row = next(s for s in systems if s["star"]["id"] == "film-m6-117-star")
    sun, desert, near = row["star"], planets["film-m6-117"], planets["film-m6-117-giant"]
    spot = lambda q: q["phase"] + q.get("apsis", 0)
    assert abs(spot(desert) - spot(near)) < 1e-6 and near["rings"]["outer"] > near["rings"]["inner"] > 1
    discs = near["radiusEarth"] * 6371 / (desert["au"] - near["au"]) / (sun["radiusSun"] * 695700 / desert["au"])
    assert .9 < discs < 1.1, discs
    b, c = sun["companions"]
    assert b["id"] == "film-m6-117-b" and c["host"] == b["id"]
    assert abs((c["days"] / 365.25) ** 2 * (b["massSun"] + c["massSun"]) / c["au"] ** 3 - 1) < .01
    assert abs((b["days"] / 365.25) ** 2 * (b["massSun"] + c["massSun"] + sun["massSun"]) / b["au"] ** 3 - 1) < .01
    # Closer than 18 % of the way the neighbour throws the planet out (tools/world/three_suns.py).
    assert 1 - near["au"] / desert["au"] > .18 and desert["numbers"]["sea"] == "none", desert["numbers"]["sea"]
    # Whose beasts live where (src/FilmBeasts.h); nobody on Edmunds, and the page says why.
    casts = {i: p["numbers"].get("cast") for i, p in {**planets, "film-yavin-4": moons["film-yavin-4"][0]}.items() if "numbers" in p}
    assert casts == {"film-miller": None, "film-mann": None, "film-edmunds": None, "film-yavin-4": "yavin", "film-tatooine": "tatooine", "film-m6-117": "three-suns", "film-arrakis": "arrakis"} and "Животных здесь нет: своих растений" in text, casts
    # Arrakis: the page tells its year, the size and distance of its star and how large the moons look; ours is 0.52 degrees wide.
    sands, canopus = planets["film-arrakis"], next(s["star"] for s in systems if s["star"]["id"] == "film-canopus")
    assert abs(sands["days"] / 365.25 - 394) < 1 and "394 земных года" in text and round(sands["au"]) == 115 and round(canopus["radiusSun"]) == 73
    assert abs(canopus["radiusSun"] ** 2 * (canopus["kelvin"] / 5772) ** 4 / 16000 - 1) < .05
    assert sands["numbers"]["climate"] == "dry" and sands["numbers"]["sea"] == "none" and sands["tiltDeg"] == 3 and sands["numbers"]["make"]["sandSea"] == .76
    first, second = (math.degrees(2 * moons[f"film-arrakis-moon-{i}"][0]["radiusKm"] / moons[f"film-arrakis-moon-{i}"][0]["km"]) for i in (1, 2))
    assert .52 < first < .62 and second < .7 * first and abs(moons["film-arrakis-moon-1"][0]["days"] / moons["film-arrakis-moon-2"][0]["days"] - 2) < .05
    # The worm in its sand is the novel's, the model ours: the page tells the length and the speed of planet/SandWorm.h, and the button asks the scene for it.
    way = (ROOT / "examples/planet/SandWorm.h").read_text(encoding="utf-8")
    long, pace = (float(re.search(rf"\b{k}=([\d.]+)", way).group(1)) for k in ("kLong", "kSpeed"))
    assert f"'{long:.0f} м в длину'" in text and f"{pace * 3.6:.0f} километров в час" in text and "Песчаный червь взят из романа" in text and "world.sandworm(" in text and len(sands["sandworm"]["places"]) >= 6
    # A place can be taken off the site by one line, and the station says whose work it is not.
    assert re.search(r"^const AWAY = \[[^\]]*\];$", text, re.M) and "не связана с Lucasfilm и Disney" in text
    said = {k for k in re.findall(r"'([^'\n]*)'", re.sub(r"(?m)//[^\n]*$", "", text)) if re.search("[А-Яа-яЁё]", k)} | {"Планеты из фильмов"}
    said |= set(re.findall(r'"([^"\\\n]*[А-Яа-яЁё][^"\\\n]*)"', "".join((ROOT / "src" / f).read_text(encoding="utf-8") for f in ("Pandora.h", "FilmBeasts.h"))))      # the beasts of the films
    assert len(said) > 30, len(said)
    for lang in sorted((ROOT / "examples/atlas/lang").glob("*.js")):
        have = set(re.findall(r'^"((?:[^"\\]|\\.)*)":', lang.read_text(encoding="utf-8"), re.M))
        assert not said - have, f"{lang.name} has no words for {sorted(said - have)}"
    print(len(systems), "systems,", len(ids), "places,", len(said), "words")


if __name__ == "__main__":
    sys.exit(main())
