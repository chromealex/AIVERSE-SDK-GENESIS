#!/usr/bin/env python3
"""Planets of films for the site (examples/site/films, docs/film-planets.md): the system of the black hole of "Interstellar", the giant of "Star Wars" with its moon and the Death Star, and its desert under two suns.

    python3 tools/world/films.py --bin BUILD        # BUILD holds genesis_globe; writes examples/site/films/systems.json

What the film says stands in SAID beside every planet. The climate, the air, the sea and the relief are what the model makes of it under a light
like the Sun's; the orbits are drawn, because our black hole does not spin and planets cannot come as near to it as in the film.
"""
import argparse
import json
import math
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
METRE, AU, SUN = 1476.625, 1.495978707e11, 1.32712440018e20       # GM/c2 of the Sun, m

# mass: of the black hole, Suns. outer: of its gas, GM/c2. kelvin: its hottest ring, as in James et al. 2015 (10.1088/0264-9381/32/6/065001). even: the film took the difference between the two sides of the gas away, here a quarter of it stays. leans: degrees from the gas to the orbits.
# spin: 1.3e-14 short of the greatest one, so that an hour at the last steady orbit is seven years (Thorne, "The Science of Interstellar"; Kerr.h, CTest world_fall). The pictures of the film were made for .6.
SPIN = 1 - 1.3e-14
HOLE = {"id": "film-gargantua", "name": "Gargantua", "massSun": 1e8, "kelvin": 5200, "hole": {"outer": 20, "kelvin": 4500, "even": .75, "leans": 4, "crowd": .03, "spin": {"a": SPIN, "kind": "film"}}}
PLACE = {"ra": 303, "dec": -17, "pc": 3.07e9, "turn": 0}                     # ten billion light years; the place in the sky is ours; turn: so that the galaxies about us are not behind it

# at: GM/c2 from the middle; light: against the Earth's, for the climate only
PLANETS = [
    {"id": "film-miller", "name": "Miller", "at": 40, "e": 0, "phase": .8, "mass": 1.57, "radius": 1.1, "light": .9, "day": 0, "tilt": 0, "color": "#5d7078", "bright": .2, "cloud": .34,
     "surge": {"heightM": 1200, "hours": 1, "ridges": 99}, "clock": "steady", "air": {"pressurePa": 110000, "oxygenPpm": 0, "carbonDioxidePpm": 2500, "oceanPermille": 1000}},
    {"id": "film-mann", "name": "Mann", "at": 250, "e": .3, "phase": 2.1, "mass": .52, "radius": .806, "light": .42, "day": 134, "tilt": 9, "color": "#c3ccd2", "bright": .45, "cloud": .5,
     "vistas": "horn,valley", "soil": [.56, .66, .75], "sand": [.40, .48, .56], "rock": [.115, .125, .145], "haze": [860, 940, 1000], "air": {"pressurePa": 80000, "oxygenPpm": 0, "carbonDioxidePpm": 400, "oceanPermille": 300}},
    {"id": "film-edmunds", "name": "Edmunds", "at": 400, "e": .02, "phase": 4.4, "mass": .8, "radius": .94, "light": .95, "day": 27, "tilt": 14, "color": "#b08a66", "bright": .26, "cloud": .12,
     "vistas": "canyon,loops,buttes,hoodoos", "soil": [.255, .162, .102], "sand": [.402, .287, .190], "air": {"pressurePa": 95000, "oxygenPpm": 205000, "carbonDioxidePpm": 500, "oceanPermille": 15}},
]

# "Star Wars": the battle station goes round a red giant planet, whose fourth moon it is about to fire at. 160 km across is what the reference books agree on;
# the giant and the moon have their sizes from there too. Star, mass and orbits are ours.
YAVIN = {"star": {"id": "film-yavin-star", "name": "Yavin's star", "kelvin": 5200, "radiusSun": .9, "massSun": .9}, "ra": 95, "dec": 38, "pc": 1.5e7}
GIANT = {"id": "film-yavin", "name": "Yavin", "radiusEarth": 15.56, "au": .75, "e": .02, "phase": 1.1, "dayHours": 14, "tiltDeg": 6, "color": "#c0603a", "tint": [1.22, .62, .40]}
GIANT_MASS = 600                        # Earths
MOONS = [
    {"id": "film-yavin-4", "name": "Yavin 4", "radiusKm": 5100, "km": 1500000, "phase": .9, "mass": .5, "light": 1.0, "color": [.05, .09, .04], "bright": .2, "rain": 2400, "air": {"pressurePa": 125000, "oxygenPpm": 200000, "carbonDioxidePpm": 700, "oceanPermille": 620}},
    {"id": "film-death-star", "name": "Death Star", "radiusKm": 80, "km": 420000, "phase": 5.2, "station": True, "turn": 230, "color": [.2, .2, .2]},
]


# "Star Wars" again: a desert that goes round a close pair of stars, 23 hours in a day and 304 days in a year by the reference books. The film shows a white-yellow sun
# and a redder one; what they are and how far apart is ours, so that the year comes out and the orbit stands (Holman & Wiegert 1999, 10.1086/300695).
TATOO = {"star": {"id": "film-tatoo-1", "name": "Tatoo I", "kelvin": 5650, "radiusSun": .975, "massSun": .98,
                  "companions": [{"id": "film-tatoo-2", "name": "Tatoo II", "kelvin": 4950, "radiusSun": .78, "massSun": .8, "au": .12, "e": .05, "phase": 2.3, "apsis": .7, "tilt": 0}]}, "ra": 118, "dec": 24, "pc": 1.3e7}
TATOOINE = {"id": "film-tatooine", "name": "Tatooine", "year": 304, "e": .02, "phase": .6, "mass": .8, "radius": .93, "day": 23, "tilt": 12, "color": "#c79a68", "bright": .3, "cloud": .05,
            "vistas": "dunes,playa,canyon,buttes,hoodoos",
            "clear": {"miePermille": 750, "hazeMicroPerM": 78, "dustPermille": 400, "mieTint": [1000, 800, 620]},  # a calm day: the model gives the dust of a year with its storms
            "soil": [.43, .275, .155], "sand": [.56, .385, .225], "rock": [.33, .205, .125],
            "air": {"pressurePa": 90000, "oxygenPpm": 205000, "carbonDioxidePpm": 3000, "oceanPermille": 2}}


def shines(s):
    return s["radiusSun"] ** 2 * (s["kelvin"] / 5772) ** 4


def stable(m1, m2, au, e):
    """The nearest orbit round both stars that stands, au (Holman & Wiegert 1999, eq. 3)."""
    mu = m2 / (m1 + m2)
    return au * (1.60 + 5.10 * e - 2.22 * e * e + 4.12 * mu - 4.27 * e * mu - 5.09 * mu * mu + 4.61 * e * e * mu * mu)


def two_suns():
    """Where the desert stands and the light it gets there, for the climate: that of both suns on the average, as if of one star of their mean colour."""
    a, b = TATOO["star"], TATOO["star"]["companions"][0]
    mass, light = a["massSun"] + b["massSun"], shines(a) + shines(b)
    au = ((TATOOINE["year"] / 365.25) ** 2 * mass) ** (1 / 3)
    return au, light / au ** 2, (shines(a) * a["kelvin"] + shines(b) * b["kelvin"]) / light, stable(a["massSun"], b["massSun"], b["au"], b["e"])


def tatooine(numbers):
    au, light, _, edge = two_suns()
    q, n, pair = TATOOINE, numbers[TATOOINE["id"]], TATOO["star"]["companions"][0]
    pair["days"] = round(365.25 * math.sqrt(pair["au"] ** 3 / (TATOO["star"]["massSun"] + pair["massSun"])), 4)
    n["name"], n["plants"], n["locked"], n["dayHours"], n["tiltDeg"], n["vistas"] = q["name"], {"canopy": None, "ground": None, "aquatic": None}, False, q["day"], q["tilt"], q["vistas"]
    n["make"]["env"][10:12] = q["tilt"] * 10, q["day"]
    n["make"]["cloud"] = q["cloud"]
    n["air"].update(q["clear"])
    n["ground"].update({k: q[k] for k in ("soil", "sand", "rock")})
    print(f"{q['id']}: {n['climate']} {n['surfaceC']} C, {n['gravityG']} g, sea {n['sea']}, {q['year']} days, {au:.4f} au, light {light:.3f}, stable from {edge:.3f} au, suns round each other in {pair['days']} days")
    p = {"id": q["id"], "name": q["name"], "radiusEarth": q["radius"], "au": round(au, 4), "days": q["year"], "e": q["e"], "phase": q["phase"], "dayHours": q["day"], "tiltDeg": q["tilt"], "color": q["color"], "bright": q["bright"], "numbers": n}
    return {**TATOO, "cinema": True, "drawn": ["place", "orbit", "planet"], "planets": [p]}


def yavin(numbers):
    s = YAVIN["star"]
    sun = s["radiusSun"] ** 2 * (s["kelvin"] / 5772) ** 4
    row = {**YAVIN, "drawn": ["place", "orbit", "planet"], "planets": []}
    p = {**GIANT, "days": round(365.25 * math.sqrt(GIANT["au"] ** 3 / s["massSun"]), 4), "gas": {"massEarth": GIANT_MASS, "gravityG": round(GIANT_MASS / GIANT["radiusEarth"] ** 2, 2), "fluxEarth": round(sun / GIANT["au"] ** 2, 3), "teqK": 262, "locked": False, "hours": GIANT["dayHours"], "estimated": ["mass"]}, "moons": []}
    for m in MOONS:
        days = 2 * math.pi * math.sqrt((m["km"] * 1000) ** 3 / (3.986004e14 * GIANT_MASS)) / 86400
        o = {**{k: m[k] for k in ("id", "name", "radiusKm", "km", "phase", "color")}, "e": 0, "days": round(days, 4)}
        if "air" in m:
            o["bright"] = m["bright"]
            n = numbers[m["id"]]
            n["name"], n["locked"], n["dayHours"], n["tiltDeg"] = m["name"], False, round(days * 24, 1), GIANT["tiltDeg"]
            n["make"]["env"][10:12] = GIANT["tiltDeg"] * 10, round(days * 24)
            n["rainMm"] = n["make"]["env"][7] = m["rain"]           # jungle, as the film shows it: the model alone gives half of this
            o["numbers"] = n
            print(f"{m['id']}: {n['climate']} {n['surfaceC']} C, {n['gravityG']} g, sea {n['sea']}, {o['days']} days")
        else:
            o["station"], o["turn"] = True, m["turn"]
        p["moons"].append(o)
    row["planets"].append(p)
    return row


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--bin", type=Path, required=True)
    tool = p.parse_args().bin / "genesis_globe"
    asks = [{"id": q["id"], "exoplanet": {"starTemperatureK": 5700, "starMassSun": 1, "ageGyr": 4.5, "semiMajorAU": round(q["light"] ** -.5, 4), "starLuminositySun": 1, "massEarth": q["mass"], "radiusEarth": q["radius"], **q["air"]}} for q in PLANETS + [{**m, "radius": m["radiusKm"] / 6371} for m in MOONS if "air" in m]]
    au, light, kelvin, _ = two_suns()
    asks.append({"id": TATOOINE["id"], "exoplanet": {"starTemperatureK": round(kelvin), "starMassSun": 1, "ageGyr": 4.5, "semiMajorAU": round(light ** -.5, 4), "starLuminositySun": 1, "massEarth": TATOOINE["mass"], "radiusEarth": TATOOINE["radius"], **TATOOINE["air"]}})
    with tempfile.NamedTemporaryFile("w", encoding="utf-8", suffix=".txt") as f:
        f.write("".join(json.dumps(a) + "\n" for a in asks))
        f.flush()
        run = subprocess.run([str(tool), "--numbers", f.name], capture_output=True, text=True, encoding="utf-8")
    if run.stderr:
        raise SystemExit(run.stderr)
    numbers = json.loads("{" + ",".join(run.stdout.split("\n")[:-1]) + "}")
    row = {"star": HOLE, **PLACE, "drawn": ["place", "orbit", "planet"], "planets": []}
    for q in PLANETS:
        a = q["at"] * METRE * HOLE["massSun"]
        n = numbers[q["id"]]
        # No film shows anything that grows there.
        n["name"], n["plants"], n["locked"] = q["name"], {"canopy": None, "ground": None, "aquatic": None}, q["day"] == 0
        if q["day"]:
            n["dayHours"], n["tiltDeg"] = q["day"], q["tilt"]
            n["make"]["env"][10:12] = q["tilt"] * 10, q["day"]
        n["make"]["cloud"] = q["cloud"]
        if "soil" in q:
            n["ground"].update({k: q[k] for k in ("soil", "sand", "rock") if k in q})
        if "haze" in q:            # frozen gas in the air, not dust of the ground
            n["air"]["mieTint"] = q["haze"]
        if "vistas" in q:
            n["vistas"] = q["vistas"]
        o = {"id": q["id"], "name": q["name"], "radiusEarth": q["radius"], "au": round(a / AU, 4), "days": round(2 * math.pi * math.sqrt(a ** 3 / (SUN * HOLE["massSun"])) / 86400, 4), "e": q["e"], "phase": q["phase"], "dayHours": q["day"], "tiltDeg": q["tilt"], "color": q["color"], "bright": q["bright"]}
        if "surge" in q:
            o["surge"] = q["surge"]
        if "clock" in q:            # the clocks beside the planet (examples/world/fall.js) go as on the last steady orbit of the hole, where the film has it; it is drawn farther out
            o["clock"] = q["clock"]
        row["planets"].append({**o, "numbers": n})
        print(f"{q['id']}: {n['climate']} {n['surfaceC']} C, {n['pressurePa'] / 1e5:.3g} bar, {n['gravityG']} g, sea {n['sea']}, {o['days']} days, {o['au']} au")
    (ROOT / "examples/site/films/systems.json").write_text('{"systems":[\n' + ",\n".join(json.dumps(r, ensure_ascii=False, separators=(",", ":")) for r in (row, yavin(numbers), tatooine(numbers))) + "\n]}\n", encoding="utf-8")


if __name__ == "__main__":
    main()
