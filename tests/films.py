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
    ids = [p["id"] for s in systems for p in s["planets"]] + list(moons) + [s["star"]["id"] for s in systems]
    assert len(set(ids)) == len(ids) and set(ids) == places, (ids, places)
    planets = {p["id"]: p for s in systems for p in s["planets"]}
    for s in systems:
        for q in s["planets"]:
            assert abs((q["days"] / 365.25) ** 2 * s["star"]["massSun"] / q["au"] ** 3 - 1) < .01, q["id"]
            # The closest stable orbit of a hole that does not spin is at 6 GM/c2, and the gas ends well inside the first one.
            if "hole" in s["star"]:
                assert q["au"] * (1 - q["e"]) * 1.495978707e11 / (1476.625 * s["star"]["massSun"]) > 1.5 * s["star"]["hole"]["outer"], q["id"]
    for i in ids:
        assert 1000 < (FILMS / "pictures" / f"{i}.webp").stat().st_size < 60000, i
    # The small square pictures of the wheel: every body has one but a star, which the page paints itself.
    for i in set(ids) - {s["star"]["id"] for s in systems if "hole" not in s["star"]}:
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
    # The speed told on the page: a wave an hour, so many round the planet.
    # The Death Star: 160 km across, over the clouds of its giant and far below the moon; the page tells the sizes Station.h draws.
    station, giant = moons["film-death-star"]
    assert station["station"] and station["radiusKm"] == 80 and giant["radiusEarth"] * 6371 * 2 < station["km"] < moons["film-yavin-4"][0]["km"] / 2
    for m, p in moons.values():
        assert abs((m["days"] * 86400) ** 2 * 3.986004e14 * (p["gas"]["massEarth"] if "gas" in p else p["massEarth"]) / (4 * 3.14159265 ** 2 * (m["km"] * 1000) ** 3) - 1) < .01, m["id"]
    form = (ROOT / "examples/world/Station.h").read_text(encoding="utf-8")
    half, narrow, dish = (float(re.search(rf"\b{k}=([\d.]+)", form).group(1)) for k in ("half", "narrow", "dish"))
    assert half * 2 == 1400 and narrow * 2 == 75 and abs(2 * 80 * math.sin(math.radians(dish)) - 43) < 1 and all(k in text for k in ("1,4 км шириной", "75 м шириной", "'43 км'"))
    speed = 2 * 3.14159265 * miller["radiusEarth"] * 6371 / miller["surge"]["ridges"] / miller["surge"]["hours"]
    assert abs(speed - 440) < 10 and "440 километров в час" in text, speed
    # Arrakis: the page tells its year, the size and distance of its star and how large the moons look; ours is 0.52 degrees wide.
    sands, canopus = planets["film-arrakis"], next(s["star"] for s in systems if s["star"]["id"] == "film-canopus")
    assert abs(sands["days"] / 365.25 - 394) < 1 and "394 земных года" in text and round(sands["au"]) == 115 and round(canopus["radiusSun"]) == 73
    assert abs(canopus["radiusSun"] ** 2 * (canopus["kelvin"] / 5772) ** 4 / 16000 - 1) < .05
    assert sands["numbers"]["climate"] == "dry" and sands["numbers"]["sea"] == "none" and sands["tiltDeg"] == 3 and sands["numbers"]["make"]["sandSea"] == .76
    first, second = (math.degrees(2 * moons[f"film-arrakis-moon-{i}"][0]["radiusKm"] / moons[f"film-arrakis-moon-{i}"][0]["km"]) for i in (1, 2))
    assert .52 < first < .62 and second < .7 * first and abs(moons["film-arrakis-moon-1"][0]["days"] / moons["film-arrakis-moon-2"][0]["days"] - 2) < .05
    # A place can be taken off the site by one line, and the station says whose work it is not.
    assert re.search(r"^const AWAY = \[[^\]]*\];$", text, re.M) and "не связана с Lucasfilm и Disney" in text
    said = {k for k in re.findall(r"'([^'\n]*)'", re.sub(r"(?m)//[^\n]*$", "", text)) if re.search("[А-Яа-яЁё]", k)} | {"Планеты из фильмов"}
    assert len(said) > 30, len(said)
    for lang in sorted((ROOT / "examples/atlas/lang").glob("*.js")):
        have = set(re.findall(r'^"((?:[^"\\]|\\.)*)":', lang.read_text(encoding="utf-8"), re.M))
        assert not said - have, f"{lang.name} has no words for {sorted(said - have)}"
    print(len(systems), "systems,", len(ids), "places,", len(said), "words")


if __name__ == "__main__":
    sys.exit(main())
