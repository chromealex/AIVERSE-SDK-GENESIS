"""«Планеты из фильмов» (docs/film-planets.md): every place has its numbers, its picture and its words in every language; orbits obey Kepler."""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FILMS = ROOT / "examples" / "site" / "films"


def main():
    text = (FILMS / "films.js").read_text(encoding="utf-8")
    places = set(re.findall(r"^  '(film-[\w-]+)': \{ name: '[^']+', sub:", text, re.M))
    systems = json.loads((FILMS / "systems.json").read_text(encoding="utf-8"))["systems"]
    ids = [p["id"] for s in systems for p in s["planets"]] + [s["star"]["id"] for s in systems]
    assert len(set(ids)) == len(ids) and set(ids) == places, (ids, places)
    planets = {p["id"]: p for s in systems for p in s["planets"]}
    for s in systems:
        for q in s["planets"]:
            assert abs((q["days"] / 365.25) ** 2 * s["star"]["massSun"] / q["au"] ** 3 - 1) < .01, q["id"]
            # The closest stable orbit of a hole that does not spin is at 6 GM/c2, and the gas ends well inside the first one.
            assert q["au"] * (1 - q["e"]) * 1.495978707e11 / (1476.625 * s["star"]["massSun"]) > 1.5 * s["star"]["hole"]["outer"], q["id"]
    for i in ids:
        assert 1000 < (FILMS / "pictures" / f"{i}.webp").stat().st_size < 60000, i
    # What the film gives: waves of 4,000 feet every hour over a sea without land, 130 % and 80 % of the Earth's gravity, 67 hours of day and of night.
    miller, mann, edmunds = (planets[f"film-{k}"] for k in ("miller", "mann", "edmunds"))
    assert miller["surge"]["heightM"] == 1200 and miller["surge"]["hours"] == 1 and miller["numbers"]["sea"] == "water" and miller["dayHours"] == 0
    assert abs(miller["numbers"]["gravityG"] - 1.3) < .02 and abs(mann["numbers"]["gravityG"] - .8) < .02
    assert mann["dayHours"] == 134 and mann["numbers"]["climate"] == "frozen" and mann["numbers"]["surfaceC"] < -40
    assert edmunds["numbers"]["climate"] == "temperate" and 5 < edmunds["numbers"]["surfaceC"] < 30
    # The speed told on the page: a wave an hour, so many round the planet.
    speed = 2 * 3.14159265 * miller["radiusEarth"] * 6371 / miller["surge"]["ridges"] / miller["surge"]["hours"]
    assert abs(speed - 440) < 10 and "440 километров в час" in text, speed
    said = {k for k in re.findall(r"'([^'\n]*)'", re.sub(r"(?m)//[^\n]*$", "", text)) if re.search("[А-Яа-яЁё]", k)} | {"Планеты из фильмов"}
    assert len(said) > 30, len(said)
    for lang in sorted((ROOT / "examples/atlas/lang").glob("*.js")):
        have = set(re.findall(r'^"((?:[^"\\]|\\.)*)":', lang.read_text(encoding="utf-8"), re.M))
        assert not said - have, f"{lang.name} has no words for {sorted(said - have)}"
    print(len(systems), "systems,", len(ids), "places,", len(said), "words")


if __name__ == "__main__":
    sys.exit(main())
