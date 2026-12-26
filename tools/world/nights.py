"""How light the nights of the invented planets are: `make.night` of their numbers in systems.json, thousandths of our own on the mean of a month (src/Senses.h).

    python3 tools/world/nights.py [--check]

Run it after tools/world/alien.py, when moons change; --check says if that was forgotten. A moon has the planet it goes round in its sky, and the other moons no nearer than
their ways round it come; each gives light as moonlight() of src/Senses.h has it.
"""
import json
import sys

from nations import ALIEN


def pale(color):
    """Share of the light a ground of this colour sends back; hex colours are for the eye, lists are not."""
    return sum((int(color[i:i + 2], 16) / 255) ** 2.2 for i in (1, 3, 5)) / 3 if isinstance(color, str) else sum(color) / 3


def light(radius, km, color, sun):
    return (radius / km / (1737.4 / 384400)) ** 2 * pale(color) / .12 * sun


def night(body, others):
    sun = body["numbers"]["star"]["fluxEarth"]
    return round(1000 * (.033 + .967 * sum(light(r, km, c, sun) for r, km, c in others)))


def nights(planet):
    moons = planet.get("moons", [])
    if "numbers" in planet:
        yield planet, night(planet, [(m["radiusKm"], m["km"], m["color"]) for m in moons])
    for m in moons:
        if "numbers" in m:
            yield m, night(m, [(planet["radiusEarth"] * 6371, m["km"], planet["color"])] + [(o["radiusKm"], max(o["km"], m["km"]), o["color"]) for o in moons if o is not m])


def main(check):
    path = ALIEN / "systems.json"
    text, wrong = path.read_text(encoding="utf-8"), 0
    for p in [q for s in json.loads(text)["systems"] for q in s["planets"]]:
        for body, value in nights(p):
            make = body["numbers"].get("make")
            if not make or "env" not in make:
                continue
            if body["numbers"].get("stage") == "animals":
                print(body["id"], value)
            if make.get("night") == value:
                continue
            wrong += 1
            at = text.index('"make":{', text.index(f'"id":"{body["id"]}",')) + len('"make":')
            was, end = json.JSONDecoder().raw_decode(text, at)
            assert was == make, body["id"]
            text = text[:at] + ('{"night":%d,' % value) + (text[at + 1:end] if "night" not in was else json.dumps({k: v for k, v in was.items() if k != "night"}, separators=(",", ":"))[1:]) + text[end:]
    json.loads(text)
    if check:
        return wrong
    path.write_text(text, encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main("--check" in sys.argv))
