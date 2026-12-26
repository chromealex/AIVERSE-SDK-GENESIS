"""Moons of invented planets: orbits and sizes by examples/site/forge/moons.js, climate and ground by the model (docs/invented-moons.md).

    python3 tools/world/moons.py --bin BUILD        # writes tools/world/invented_moons.json: the moons of the hypothetical planets of the atlas

alien.py asks here for the moons of its systems. A moon in the lists of the viewer: {id, name: {ru, en}, radiusKm, km, days, e, phase, color, kind, from, numbers};
numbers are what the page makes the ground from (examples/planet/Imagine.h).
"""
import argparse
import json
import math
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "tools/world/invented_moons.json"
G, EARTH_KG, EARTH_KM, DENSITY = 6.6743e-11, 5.9722e24, 6371.0, 3000          # the density of orbits.js


def invent(asks):
    run = subprocess.run(["node", str(ROOT / "tools/world/moons.mjs")], input=json.dumps(asks), capture_output=True, text=True, encoding="utf-8", check=True)
    return json.loads(run.stdout)


def globes(tool, asks):
    """What the model says of worlds with a surface: {id: numbers}."""
    with tempfile.NamedTemporaryFile("w", encoding="utf-8", suffix=".txt") as f:
        f.write("".join(json.dumps(a) + "\n" for a in asks))
        f.flush()
        run = subprocess.run([str(tool), "--numbers", f.name], capture_output=True, text=True, encoding="utf-8")
    if run.stderr:
        raise SystemExit(run.stderr)
    return json.loads("{" + ",".join(run.stdout.split("\n")[:-1]) + "}")


def whole_seed(name):
    """The seed that genesis_globe draws from a name, all its digits, as text."""
    s = 1
    for c in name.encode():
        s = s * 1099511628211 % 2 ** 64 ^ c
    return str(s)


def mass(km):
    return 4 / 3 * math.pi * (km * 1000) ** 3 * DENSITY / EARTH_KG


def month(planet, km, radius):
    return 2 * math.pi * math.sqrt((km * 1000) ** 3 / (G * EARTH_KG * (planet + mass(radius)))) / 86400


def grow(tool, planets):
    """planets: [{id, seed, star: the model's words for the star, light, planet: {m, r, a, e, day, locked?}}] -> {id: moons}"""
    asks = [{"star": {"m": p["star"]["starMassSun"], "k": p["star"]["starTemperatureK"], "r": math.sqrt(p["light"]) * (5772 / p["star"]["starTemperatureK"]) ** 2, "age": p["star"]["ageGyr"]}, "planet": p["planet"], "seed": p["seed"]} for p in planets]
    found, wanted = invent(asks), []
    for p, moons in zip(planets, found):
        for i, o in enumerate(moons):
            # The model takes no body lighter than a thousandth of the Earth; a smaller moon answers as one of that size, both hold no air.
            wanted.append({"id": f"{p['id']}-m{i + 1}", "exoplanet": {**p["star"], "semiMajorAU": p["planet"]["a"], "massEarth": max(.001, mass(o["r"])), "radiusEarth": max(.1, o["r"] / EARTH_KM), "waterOceans": o["water"], "volatilesPermille": o["air"], "rotationHours": round(24 * month(p["planet"]["m"], o["a"], o["r"]), 2)}})
    numbers, out = globes(tool, wanted), {}
    for p, moons in zip(planets, found):
        out[p["id"]] = []
        for i, o in enumerate(moons):
            id, days, tone = f"{p['id']}-m{i + 1}", month(p["planet"]["m"], o["a"], o["r"]), o["tone"]
            n = numbers[id]
            g = G * mass(o["r"]) * EARTH_KG / (o["r"] * 1000) ** 2 / 9.80665
            n.update(name=o["name"]["en"], radiusKm=o["r"], gravityG=round(g, 4), dayHours=round(days * 24, 2), tiltDeg=0, locked=False, plants={"canopy": None, "ground": None, "aquatic": None})
            n["make"]["env"][0] = round(g * 1000)
            n["ground"].update(tone)
            if o["kind"] in ("ice", "fresh", "dark"):           # frozen through: its water is the crust it stands on
                n["ground"]["kind"], n["sea"] = "ice", "none"
            elif n["sea"] == "ice":                             # under a haze the ice is ground with sand on it, not a frozen sea
                n["ground"]["kind"], n["sea"], n["make"]["env"][6] = "ice", "none", 0
            if o["kind"] in ("fresh", "sulphur"):               # what the tides melt or bury again and again has few craters; on ice ridges and rafts (Open.cpp, crustOf)
                n["craters"], n["make"]["ageGyr"] = .1, .3
            out[p["id"]].append({"id": id, "name": o["name"], "radiusKm": o["r"], "km": round(o["a"]), "days": round(days, 4), "e": o["e"], "phase": o["f"], "color": tone["soil"], "kind": o["kind"], "from": o["from"], "numbers": n})
    return out


def tell(moons):
    for id, l in moons.items():
        print(id + ":", ", ".join(f"{m['name']['ru']} {m['kind']} {m['radiusKm']} km at {m['km']} km, {m['days']} d, {m['numbers']['surfaceC']} C, {m['numbers']['pressurePa']} Pa" for m in l) or "none")


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--bin", type=Path, required=True)
    tool, asks = p.parse_args().bin / "genesis_globe", []
    for q in json.loads((ROOT / "examples/planets/atlas.json").read_text(encoding="utf-8"))["planets"]:
        x = {} if isinstance(q, str) else q["exoplanet"]
        if isinstance(q, str) or "planet" in x or "starLuminositySun" not in x:
            continue                                            # a planet that exists: nobody has seen moons of any
        star = {k: x[k] for k in ("starTemperatureK", "starMassSun", "starLuminositySun")} | {"ageGyr": x.get("ageGyr", 4.57)}
        asks.append({"id": q["slug"], "seed": SEEDS.get(q["slug"], q["slug"]), "star": star, "light": x["starLuminositySun"], "planet": {"m": x["massEarth"], "r": x["radiusEarth"], "a": x["semiMajorAU"], "e": x.get("eccentricity", 0), "day": x.get("rotationHours", 24)}})
    moons = grow(tool, asks)
    OUT.write_text("{\n" + ",\n".join(json.dumps(k) + ": " + json.dumps(v, ensure_ascii=False, separators=(",", ":")) for k, v in moons.items()) + "\n}\n", encoding="utf-8")
    tell(moons)


SEEDS = {}

if __name__ == "__main__":
    main()
