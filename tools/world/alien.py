#!/usr/bin/env python3
"""The invented systems with life for the site (examples/site/alien, docs/alien-systems.md): stars, orbits, planets as numbers.

    python3 tools/world/alien.py --bin BUILD        # BUILD holds genesis_globe; writes examples/site/alien/systems.json

Stars and planets are invented; the climate, the air, the sea and the relief are what the model makes of them. Of its
plants the kinds and their places stay, the colour of the ground cover and of the leaves is given here.
Their moons follow from the planets by the laws of examples/site/forge/moons.js (moons.py, docs/invented-moons.md).
"""
import argparse
import json
import math
from pathlib import Path

import moons
import orthros

ROOT = Path(__file__).resolve().parents[2]
SUN, EARTH = 1.32712440018e20, 1.495978707e11


def star(id, name, kelvin, mass, radius, light, age, ra, dec, pc):
    return {"id": id, "name": name, "kelvin": kelvin, "massSun": mass, "radiusSun": radius, "light": light, "age": age, "ra": ra, "dec": dec, "pc": pc}


def alive(id, name, au, mass, radius, day, tilt, cover, soil, sand, colour, bright, cloud=None, **air):
    # bright: how light the disc is from afar, for the exposure; cloud: share of the sky, else by the model's rain.
    return {"bright": bright, "cloud": cloud, "id": id, "name": name, "au": au, "mass": mass, "radius": radius, "day": day, "tilt": tilt, "cover": cover, "soil": soil, "sand": sand, "color": colour, "air": air}


def wooded(id, name, km, phase, mass, radius, tilt, leaf, bright, rain, vistas, **air):
    """A moon with life of its own, kept as the model makes it: its woods stand. leaf: colour of the leaves, folk: a people of the woods (src/Bestiary.h)."""
    return {"id": id, "name": name, "km": km, "phase": phase, "mass": mass, "radius": radius, "tilt": tilt, "leaf": leaf, "bright": bright, "rain": rain, "vistas": vistas, "air": air}


def molten(id, name, km, phase, mass, radius, soil, rock_, sand, colour, bright, heat, camp, **air):
    """A moon whose rock is kept molten by the tides of its giant (examples/planet/Melt.h). heat: what comes up through its ground, mW/m2; Io gives 2500. camp: where the smelter stands (examples/world/SmelterForm.h)."""
    return {"id": id, "name": name, "km": km, "phase": phase, "mass": mass, "radius": radius, "bright": bright, "air": air,
            "melt": {"soil": soil, "rock": rock_, "sand": sand, "color": colour, "heat": heat, "camp": camp}}


def sandy(id, name, au, mass, radius, day, tilt, soil, rock_, sand, colour, bright, share, ridger, **air):
    """A dry world under one sea of sand (share of its face). ridger: rings of open sand where the giant swims (examples/planet/Ridger.h, tests/Ridger.cpp looks at the ground there)."""
    return {"id": id, "name": name, "au": au, "mass": mass, "radius": radius, "color": colour, "air": air, "dunes": {"day": day, "tilt": tilt, "soil": soil, "rock": rock_, "sand": sand, "bright": bright, "share": share, "ridger": ridger}}


def snowy(id, name, au, mass, radius, day, tilt, bright, ring, places, **air):
    """A world under snow (docs/alien-systems.md, «Ивень»). Its snowfall and colours are chosen, not computed: the model knows only that water is ice there. places: what stands where."""
    return {"id": id, "name": name, "au": au, "mass": mass, "radius": radius, "color": "#c9d6e2", "air": air, "snow": {"day": day, "tilt": tilt, "bright": bright, "ring": ring, **places}}


def tidal(id, name, au, mass, radius, day, tilt, colour, bright, **air):
    """No land at all: one ocean that lives, drawn by examples/world/OrtheaLayer.h (docs/living-ocean.md). It has no moon, whose tides would tear its figures."""
    return {"id": id, "name": name, "au": au, "mass": mass, "radius": radius, "color": colour, "air": air, "tides": {"day": day, "tilt": tilt, "bright": bright}}


def kindly(id, name, au, mass, radius, day, tilt, seed, colour, bright, **air):
    """A world like ours: its meadows and woods stay as the model makes them. seed: of the land, chosen among those whose people come from it as on Earth (src/Nation.h, Craft::Built)."""
    return {"id": id, "name": name, "au": au, "mass": mass, "radius": radius, "color": colour, "air": air, "kept": {"day": day, "tilt": tilt, "seed": seed, "bright": bright}}


def rock(id, name, au, mass, radius, colour, **air):
    return {"id": id, "name": name, "au": au, "mass": mass, "radius": radius, "color": colour, "air": air}


def hung(id, name, au, mass, radius, colour, hours, breath, town):
    """A giant with a layer one can breathe in, which nature does not make, and a city that hangs there (docs/eola.md). breath: bar and K at the city's height."""
    return {**gas(id, name, au, mass, radius, colour), "hours": hours, "breath": breath, "town": town}


def gas(id, name, au, mass, radius, colour):
    return {"id": id, "name": name, "au": au, "mass": mass, "radius": radius, "color": colour, "gas": True}


# Where the ridger of Zyb lives: latitude and longitude of the middle of each ring; the button leads to the first.
RINGS = [[-27.018, 43.775], [-16.399, 32.584], [-26.455, -16.28], [-22.758, -23.775], [-3.057, -141.117], [0.253, -6.546], [-13.317, -123.049], [-10.308, -67.406], [-22.5, -179.264], [-24.872, 15.49]]

# The smelter of Okalina: on the bank inside a bend of its river, below the two falls. turn: which way its boom looks; yard: metres of level rock round it.
SMELTER = {"lat": -42.290894, "lon": -128.48172, "turn": 180, "yard": 96}

SYSTEMS = [
    (star("life-aera-star", "Aera's star", 4900, .78, .81, .34, 6, 262, 31, 410), [
        rock("life-aera-b", "Aera b", .21, .4, .77, "#9a7058"),
        alive("life-aera", "Aera", .63, .3, .72, 31, 18, (.115, .050, .105), (.180, .114, .090), (.276, .204, .150), "#b58fa6", .22, pressurePa=220000, oxygenPpm=220000, carbonDioxidePpm=1500, oceanPermille=450),
        gas("life-aera-d", "Aera d", 1.9, 60, 8.6, "#d8b48c"), gas("life-aera-e", "Aera e", 4.6, 14, 3.9, "#86a9c4")]),
    (star("life-nox-star", "Nox's star", 3100, .16, .19, None, 9, 118, -44, 92), [
        rock("life-nox-b", "Nox b", .028, .8, .94, "#8a5a46"),
        alive("life-nox", "Nox", .055, 1.3, 1.08, None, 0, (.017, .011, .020), (.162, .078, .051), (.252, .150, .096), "#6e4a44", .18, cloud=.35, oxygenPpm=180000, pressurePa=130000, carbonDioxidePpm=2000, oceanPermille=500),
        rock("life-nox-d", "Nox d", .098, 2.1, 1.24, "#b9b2ac")]),
    (star("life-grava-star", "Grava's star", 5400, .93, .9, .68, 6, 35, 12, 650), [
        gas("life-grava-b", "Grava b", .11, 9, 2.9, "#a9b7c8"),
        alive("life-grava", "Grava", .87, 7.5, 1.68, 15, 26, (.170, .095, .020), (.138, .096, .078), (.240, .180, .126), "#a48a56", .24, pressurePa=300000, oxygenPpm=120000, carbonDioxidePpm=700, oceanPermille=600),
        rock("life-grava-d", "Grava d", 1.7, .2, .62, "#a08c7c"), gas("life-grava-e", "Grava e", 5.8, 420, 12.4, "#d9c09c")]),
    (star("life-lethe-star", "Lethe's star", 5200, .88, .85, .55, 4, 201, 63, 530), [
        rock("life-lethe-b", "Lethe b", .34, .9, .97, "#c0a070"),
        alive("life-lethe", "Lethe", .8, .12, .6, 40, 12, (.020, .120, .105), (.198, .174, .150), (.330, .300, .252), "#7fa9a4", .24, pressurePa=90000, oxygenPpm=350000, carbonDioxidePpm=1000, oceanPermille=500),
        gas("life-lethe-d", "Lethe d", 2.6, 95, 9.4, "#cfb79a")]),
    (star("life-vihor-star", "Vihor's star", 5600, .96, .93, .85, 5, 309, -18, 770), [
        alive("life-vihor", "Vihor", .92, .5, .82, 19, 31, (.200, .055, .030), (.216, .102, .051), (.372, .222, .114), "#c58a58", .24, pressurePa=80000, oxygenPpm=200000, carbonDioxidePpm=400, oceanPermille=80),
        rock("life-vihor-c", "Vihor c", 1.5, .06, .41, "#9d8a7e"), gas("life-vihor-d", "Vihor d", 3.4, 210, 12.1, "#e0b98e"), gas("life-vihor-e", "Vihor e", 8.9, 19, 4.4, "#7fa3cf")]),
    (star("life-verna-star", "Verna's star", 5720, .98, .97, .945, 4.7, 143, 41, 410), [
        rock("life-verna-b", "Verna b", .44, .4, .75, "#a58f7a"),
        kindly("life-verna", "Verna", 1.0, .80, .94, 22, 19, 1574, "#5f86a8", .30, pressurePa=102000, oxygenPpm=214000, carbonDioxidePpm=420, oceanPermille=640),
        rock("life-verna-d", "Verna d", 1.7, .15, .55, "#b07a58"), gas("life-verna-e", "Verna e", 4.6, 260, 11.6, "#d6c3a0"), gas("life-verna-f", "Verna f", 9.8, 40, 6.2, "#b9c4c6")]),
    (star("life-quartz-star", "Quartz's star", 6900, 1.4, 1.48, 4.5, 2.6, 77, 5, 1180), [
        gas("life-quartz-b", "Quartz b", .06, 300, 14.2, "#caa08a"),
        alive("life-quartz", "Quartz", 2.1, .7, .9, 22, 8, (.250, .075, .035), (.300, .270, .252), (.444, .420, .384), "#d8c4b4", .26, oxygenPpm=350000, magneticPermille=100, pressurePa=90000, carbonDioxidePpm=500, oceanPermille=480),
        rock("life-quartz-d", "Quartz d", 3.6, 1.8, 1.17, "#c9cdd2")]),
    (star("life-moros-star", "Moros's star", 5900, 1.05, 1.08, 1.27, 4.8, 148, 27, 340), [
        rock("life-moros-b", "Moros b", .34, 1.4, 1.1, "#a98a72"),
        {**gas("life-moros-c", "Moros c", 1.16, 210, 11.4, "#6fa3a8"), "living": wooded("life-moros", ("Морось", "Moros"), 1240000, 2.2, .42, .78, 11, (.012, .070, .046), .2, 2600, "towers,valley,loops,canyon",
            pressurePa=140000, oxygenPpm=215000, carbonDioxidePpm=3000, oceanPermille=520)},
        gas("life-moros-d", "Moros d", 4.1, 38, 6.2, "#b9a7cf")]),
    (star("life-krona-star", "Krona's star", 4850, .79, .76, .30, 6.4, 224, 48, 260), [
        rock("life-krona-b", "Krona b", .19, .7, .89, "#a3785c"),
        {**rock("life-krona", "Krona", .60, .47, .92, "#6f8f5a", pressurePa=170000, oxygenPpm=230000, carbonDioxidePpm=2500, oceanPermille=430), "day": 34, "tilt": 9, "bright": .2,
         "woods": {"leaf": (.030, .062, .018), "rain": 2300, "vistas": "towers,valley,canyon", "folk": True, "homes": True}},
        gas("life-krona-d", "Krona d", 1.8, 120, 10.6, "#c7b27f"), gas("life-krona-e", "Krona e", 5.2, 17, 4.1, "#7d9fc2")]),
    (star("life-tish-star", "Tish's star", 5200, .86, .82, .46, 5.6, 312, 34, 410), [
        gas("life-tish-b", "Tish b", .11, 95, 11.2, "#c99b7a"),
        {**rock("life-tish", "Tish", .725, .55, .93, "#8d8a4a", pressurePa=150000, oxygenPpm=225000, carbonDioxidePpm=2500, oceanPermille=380), "day": 27, "tilt": 6, "bright": .2,
         "woods": {"leaf": (.058, .060, .012), "rain": 1900, "vistas": "valley,loops,towers", "small": True}},
        rock("life-tish-d", "Tish d", 1.5, .2, .62, "#a7988a"), gas("life-tish-e", "Tish e", 3.6, 64, 8.3, "#8fb0b8")]),
    (star("life-zyb-star", "Zyb's star", 5350, .9, .87, .56, 7, 283, -37, 290), [
        rock("life-zyb-b", "Zyb b", .27, .5, .82, "#8f6f5c"),
        sandy("life-zyb", "Zyb", .78, .16, .66, 27, 14, (.300, .150, .078), (.150, .098, .070), (.500, .292, .150), "#c98e58", .28, .72, RINGS, pressurePa=110000, oxygenPpm=190000, carbonDioxidePpm=30000, oceanPermille=2),
        gas("life-zyb-d", "Zyb d", 2.3, 80, 9.1, "#cdb48f"), gas("life-zyb-e", "Zyb e", 6.4, 16, 4.0, "#86a4bd")]),
    (star("life-iven-star", "Iven's star", 5600, .97, .95, .9, 5, 171, 57, 360), [
        rock("life-iven-b", "Iven b", .41, 1.1, 1.03, "#a08a78"),
        snowy("life-iven", "Iven", 1.25, .7, .91, 29, 21, .5, {"inner": 1.62, "outer": 2.35, "depth": .9, "seed": 11, "tint": [226, 236, 246]},
              {"icefall": [-45.369772, -159.527756, 152, 430], "station": {"lat": -45.3655, "lon": -159.5312, "turn": 62}, "halls": [-45.36951, -159.527954, 152]}, pressurePa=90000, oxygenPpm=205000, carbonDioxidePpm=400, oceanPermille=350),
        gas("life-iven-d", "Iven d", 3.1, 48, 7.4, "#a9bfd0"), gas("life-iven-e", "Iven e", 7.7, 21, 4.6, "#7f9cc0")]),
    (star("life-eola-star", "Eola's star", 5450, .92, .89, .63, 5, 318, 24, 340), [
        rock("life-eola-b", "Eola b", .31, .7, .9, "#94735f"),
        hung("life-eola", "Eola", .80, 95, 9.7, "#b9b4b6", 19, {"bar": 1.3, "kelvin": 288}, {"lat": 5, "lon": -60, "turn": 0, "heightM": -2150}),
        gas("life-eola-d", "Eola d", 3.9, 18, 4.3, "#7fa3b8")]),
    (star("life-okalina-star", "Okalina's star", 6100, 1.12, 1.42, None, 3.2, 252, -21, 470), [
        rock("life-okalina-b", "Okalina b", .41, 1.1, 1.03, "#8d6a58"),
        {**gas("life-okalina-c", "Okalina c", 1.42, 318, 11.2, "#c08a62"), "living": molten("life-okalina", ("Окалина", "Okalina"), 377808, 1.1, .0371, .3296,
            (.030, .027, .026), (.034, .031, .030), (.052, .044, .040), "#3a2622", .16, 2500, SMELTER, pressurePa=12000, oxygenPpm=0, carbonDioxidePpm=60000, oceanPermille=0)},
        gas("life-okalina-d", "Okalina d", 5.1, 22, 4.6, "#a9b6c4")]),
    (star("life-orthros-star", "Orthros's star", orthros.STAR["kelvin"], orthros.STAR["mass"], orthros.STAR["radius"], orthros.STAR["light"], orthros.STAR["age"], 14, 22, 380), [
        {**rock("life-orthros", "Orthros", orthros.AU, orthros.MASS, orthros.RADIUS, "#4a3830", **orthros.AIR), "day": orthros.DAY, "scorched": True},
        rock("life-orthros-c", "Orthros c", .52, 1.6, 1.14, "#a08672"), gas("life-orthros-d", "Orthros d", 1.7, 140, 11.0, "#c9a57e")]),
    # Two stars: the planet goes round the amber one, the white one stands twelve times farther off and gives it a second kind of day.
    ({**star("life-orthea-star", "Orthea's star", 4700, .74, .71, .222, 5.2, 188, 52, 320), "around": "main", "companions": [
        {"id": "life-orthea-white", "name": "Orthea's white star", "kelvin": 6600, "radiusSun": 1.55, "massSun": 1.35, "au": 5.6, "e": .04, "phase": 2.05, "apsis": .4, "tilt": 9}]}, [
        tidal("life-orthea", "Orthea", .47, 1.05, 1.02, 29, 7, "#6f8f78", .24, pressurePa=120000, oxygenPpm=20000, carbonDioxidePpm=10000, oceanPermille=1000)]),
]


# The great whirlpool of Moros: over the deepest bed of its sea, turned by the tides of the giant. Invented; its shape and the depth of the pit are those of docs/sea.md (examples/planet/Vortices.h).
# coreM: half of the width of the throat; speedMS: the fastest water, at its edge.
WHIRLS = {"life-moros": {"lat": 36, "lon": 30, "coreM": 700, "speedMS": 52, "sense": 1, "heading": 20}}


def settle(n, world, leaf, rain, vistas, **who):
    """Wet woods as the model makes them, and who lives there: folk, a people of the woods; homes, their villages in the crowns of giant trees; small, the leaf-eared folk and their nest trees (src/Bestiary.h)."""
    if n["climate"] != "temperate" or n["sea"] != "water" or n["stage"] != "animals" or not n["plants"]["canopy"]:
        raise SystemExit(f"{world['id']}: {n['climate']}, {n['sea']}, {n['stage']}: no woods there")
    n.update(tiltDeg=world["tilt"], locked=False, rainMm=rain, vistas=vistas, **who)
    n["make"]["env"][7], n["make"]["env"][10] = rain, world["tilt"] * 10
    n["plants"]["canopy"].update(cover=.86, heightM=36, crownM=12.5, leafColor=leaf)
    n["plants"]["ground"].update(leafColor=[round(v * 1.15, 4) for v in leaf])


def melt(n, world):
    """Rivers of molten rock under a sky of ash; the seed is one whose land was looked at (examples/world/melts_stills.cpp lists its falls)."""
    if n["climate"] != "dry" or n["sea"] != "none":
        raise SystemExit(f"{world['id']}: {n['climate']}, {n['sea']}: no dry rock there")
    m = world["melt"]
    n.update(seed="1138", craters=0, tiltDeg=0, vistas="melt,cone", heatMw=m["heat"], plants={"canopy": None, "ground": None, "aquatic": None})
    n["ground"].update({k: m[k] for k in ("soil", "rock", "sand")})
    n["air"].update(miePermille=2700, mieTint=[1000, 610, 280], dustPermille=300, hazeMicroPerM=55)      # ash of the volcanoes, not dust of the ground


# JavaScript keeps 53 bits of a number, so the page would build another planet than the checks. Of these planets the towns were looked at: Vihor keeps its seed as text, the
# other two carry the number that the page makes of it.
PAGE_SEED = {"life-vihor": {"seed": "11341461096369591362"}, "life-aera": {"seed": 1753362629165262000}, "life-lethe": {"seed": 4450912626212366000}}
# Where a people has settled a moon of its own planet by today (src/Lunar.h, docs/moon-bases.md). world_moonbase examples/site/alien/systems.json --tell life-vihor works a record out from its history.
BASES = {"life-vihor-m1": {"lat": 81.01359, "lon": -26.9613, "lit": 0.542, "iceFar": 5200, "iceWay": 1.634, "landed": 0.273, "night": 1116144, "cargo": 1300, "more": 92.61, "seed": 68169, "year": 35, "manner": 0, "people": 1171401802, "gravity": 0.9973, "farKm": 293700, "icy": 0, "wearer": "0 5 1.45 0.258 0.264 0.923 0.0296 0.331 0.19 0.0562 0 677 0 0 919 -9 0 1133 -20 0 1244 10 0 1322 44 72 638 -3 75 374 58 69 141 -73 75 27 26 133 1066 -15 180 829 -34 200 625 11 202 569 17 52 1392 31 0 638 -67 0 553 -145 0 416 -223 0 299 -315 0 260 -445"}, "life-lethe-m1": {"lat": -83.13283, "lon": 7.13115, "lit": 0.542, "iceFar": 1129, "iceWay": 2.4, "landed": 0.52, "night": 813330, "cargo": 10999, "more": 82.84, "seed": 62387, "year": 158, "manner": 2, "people": 3781068133, "gravity": 0.3207, "farKm": 147500, "icy": 0, "wearer": "2 4 2.76 0.413 0.173 0.724 0.0588 0.193 0.228 0.287 0 1518 0 0 1854 -17 0 2153 -39 0 2432 29 0 2556 83 105 1464 -6 111 859 110 100 465 -138 111 47 50 193 2060 -28 286 1595 -65 326 1198 23 329 1088 34 83 2680 91 0 1507 -138 0 1507 -138 0 1507 -138 0 1507 -138 0 1507 -138"}}
# How far the trees stay off the middle of a grove, metres: most of its radius in fauna.json, so that its ragged edge meets the wood.
GLADES = {"life-aera": 150, "life-nox": 120, "life-grava": 95, "life-lethe": 190, "life-vihor": 135, "life-quartz": 120}

# Which throw of the dice a planet's moons come from: those of the six worlds with life were chosen among a few, all of them follow the same laws.
THROW = {"life-aera": ".4", "life-lethe": ".8", "life-grava": ".8"}


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--bin", type=Path, required=True)
    tool = p.parse_args().bin / "genesis_globe"
    asks = []
    for s, planets in SYSTEMS:
        for q in planets:
            star_ = {"starTemperatureK": s["kelvin"], "starMassSun": s["massSun"], "ageGyr": s["age"], "semiMajorAU": q["au"], **({"starLuminositySun": s["light"]} if s["light"] else {"starRadiusSun": s["radiusSun"]})}
            if m := q.get("living"):
                asks.append({"id": m["id"], "exoplanet": {**star_, "massEarth": m["mass"], "radiusEarth": m["radius"], **m["air"]}})
            if q.get("gas"):
                continue
            x = {"starTemperatureK": s["kelvin"], "starMassSun": s["massSun"], "ageGyr": s["age"], "semiMajorAU": q["au"], "massEarth": q["mass"], "radiusEarth": q["radius"], **q["air"]}
            x.update({"starLuminositySun": s["light"]} if s["light"] else {"starRadiusSun": s["radiusSun"]})
            asks.append({"id": q["id"], "exoplanet": x})
    numbers, out, hosts = moons.globes(tool, asks), [], []
    for s, planets in SYSTEMS:
        light = s["light"] or s["radiusSun"] ** 2 * (s["kelvin"] / 5772) ** 4
        row = {"star": {k: s[k] for k in ("id", "name", "kelvin", "radiusSun", "massSun")}, "ra": s["ra"], "dec": s["dec"], "pc": s["pc"], "drawn": ["place", "orbit", "planet"], "planets": []}
        if "companions" in s:
            row["star"].update(around=s["around"], companions=[{**c, "days": round(365.25 * math.sqrt(c["au"] ** 3 / (s["massSun"] + c["massSun"])), 2)} for c in s["companions"]])
        for i, q in enumerate(planets):
            days = 2 * math.pi * math.sqrt((q["au"] * EARTH) ** 3 / (SUN * s["massSun"])) / 86400
            o = {"id": q["id"], "name": q["name"], "radiusEarth": q["radius"], "au": q["au"], "days": round(days, 4), "e": 0, "phase": round((.13 + i * .37) % 1, 3), "color": q["color"]}
            flux = light / q["au"] ** 2
            if q.get("gas"):
                near = days < 12
                o["gas"] = {"massEarth": q["mass"], "gravityG": round(q["mass"] / q["radius"] ** 2, 3), "fluxEarth": round(flux, 4), "teqK": round(278.6 * flux ** .25, 1), "locked": near, "hours": round(days * 24, 1) if near else q.get("hours", 11)}
                if "breath" in q:
                    o["gas"]["breath"], o["skytown"] = q["breath"], q["town"]
            else:
                n = numbers[q["id"]]
                n["name"] = q["name"]
                if "woods" in q:
                    settle(n, q, **q["woods"])
                    n["dayHours"], n["make"]["env"][11], o["bright"] = q["day"], q["day"], q["bright"]
                    o["animals"] = True      # the scene makes animals only for those in fauna.json and those that ask (world.js, settled())
                else:
                    model, n["plants"] = n["plants"], {"canopy": None, "ground": None, "aquatic": None}
                    grown = model["canopy"]
                if d := q.get("kept"):
                    n["plants"] = model
                    if n["climate"] != "temperate" or n["sea"] != "water" or n["stage"] != "animals" or not n["plants"]["canopy"]:
                        raise SystemExit(f"{q['id']}: {n['climate']}, {n['sea']}, {n['stage']}: not a world like ours")
                    n.update(dayHours=d["day"], tiltDeg=d["tilt"], locked=False, seed=d["seed"])
                    n["make"]["env"][10:12] = d["tilt"] * 10, d["day"]
                    o["bright"], o["animals"] = d["bright"], True
                if q.get("scorched"):
                    orthros.settle(n, o)
                if d := q.get("dunes"):
                    if n["climate"] != "dry" or n["sea"] != "none":
                        raise SystemExit(f"{q['id']}: {n['climate']}, {n['sea']}: no sea of sand there")
                    n.update(dayHours=d["day"], tiltDeg=d["tilt"], locked=False, vistas="buttes,canyon,hoodoos", craters=.1)
                    n["ground"].update({k: d[k] for k in ("soil", "rock", "sand")})
                    n["make"]["env"][10:12] = d["tilt"] * 10, d["day"]
                    n["make"]["sandSea"], o["bright"], o["ridger"] = d["share"], d["bright"], {"places": d["ridger"]}
                if d := q.get("snow"):
                    if n["climate"] != "frozen":
                        raise SystemExit(f"{q['id']}: {n['climate']}: no snow world")
                    n.update(dayHours=d["day"], tiltDeg=d["tilt"], locked=False, sea="none", rainMm=900, vistas="valley,canyon,towers", craters=.05, icefall=d["icefall"], cast="iven", seed="2457497159838220490")      # the ground on which its places were chosen; a string: the page would round the number, and get another ground
                    n["ground"].update(soil=[.80, .84, .88], rock=[.100, .125, .155], sand=[.80, .84, .88])
                    n["make"]["env"][6:8], n["make"]["env"][10:12] = [0, 900], [d["tilt"] * 10, d["day"]]
                    n["air"].update(rayleighPermille=650, dustPermille=0, miePermille=440, hazeMicroPerM=60, mieTint=[1000, 1000, 1000])      # no dust under snow, fine ice in the air is white; with all of its blue scattering the white ground turned yellow from orbit
                    o.update(bright=d["bright"], rings=d["ring"], station=d["station"], halls=d["halls"], animals=True)
                if d := q.get("tides"):
                    if n["climate"] != "temperate" or n["sea"] != "water":
                        raise SystemExit(f"{q['id']}: {n['climate']}, {n['sea']}: no open ocean there")
                    n.update(dayHours=d["day"], tiltDeg=d["tilt"], locked=False)
                    n["make"]["env"][10:12] = d["tilt"] * 10, d["day"]
                    n["stage"] = "none"      # what the model would let live in water is not there: this liquid is the life itself
                    o["bright"], o["tides"] = d["bright"], True
                if "cover" in q:
                    if n["climate"] != "temperate" or n["sea"] != "water":
                        raise SystemExit(f"{q['id']}: {n['climate']}, {n['sea']}: no place for what lives there")
                    if q["day"]:
                        n["dayHours"], n["tiltDeg"] = q["day"], q["tilt"]
                        n["make"]["env"][10:12] = q["tilt"] * 10, q["day"]
                    if q["cloud"]:
                        n["make"]["cloud"] = q["cloud"]
                    o["bright"] = q["bright"]
                    n["ground"].update(soil=q["soil"], sand=q["sand"])
                    n["plants"]["ground"] = {"habit": "mat", "leaf": "none", "stem": "none", "heightM": .02, "crownM": 1, "cover": 1, "leafColor": q["cover"], "stemColor": q["cover"]}
                    # The woods and the plants of open land are those of the model, all over its land (examples/planet/Herbs.h); their colour is that of the cover. They leave the groves of fauna.json open.
                    if not grown:
                        raise SystemExit(f"{q['id']}: the model lets no trees grow there")
                    n["plants"].update(canopy={**grown, "leafColor": q["cover"]}, generated=True, glade=GLADES[q["id"]])
                n.update(PAGE_SEED.get(q["id"], {}))
                o["numbers"] = n
            row["planets"].append(o)
            day = q.get("day") or (o["gas"]["hours"] if "gas" in o else 24)
            if "tides" in q:
                continue
            hosts.append({"id": q["id"], "seed": q["id"] + THROW.get(q["id"], ""), "light": light, "star": {"starTemperatureK": s["kelvin"], "starMassSun": s["massSun"], "ageGyr": s["age"], "starLuminositySun": round(light, 6)},
                          "planet": {"m": q["mass"], "r": q["radius"], "a": q["au"], "e": 0, "day": day, "locked": o["gas"]["locked"] if "gas" in o else numbers[q["id"]]["locked"]}})
        out.append(row)
    found = moons.grow(tool, sorted(hosts, key=lambda h: h["id"].startswith("life-verna")))      # named last: no two moons share a name, and the older ones keep theirs
    for r in out:
        for q in r["planets"]:
            if found.get(q["id"]):
                q["moons"] = found[q["id"]]
                for m in q["moons"]:
                    if m["id"] in BASES:
                        m["moonbase"] = BASES[m["id"]]
    for s, planets in SYSTEMS:
        for q in planets:
            if m := q.get("living"):
                host = next(p for r in out for p in r["planets"] if p["id"] == q["id"])
                n, days = numbers[m["id"]], 2 * math.pi * math.sqrt((m["km"] * 1000) ** 3 / (moons.G * moons.EARTH_KG * (q["mass"] + m["mass"]))) / 86400
                if "melt" in m:
                    melt(n, m)
                else:
                    settle(n, m, m["leaf"], m["rain"], m["vistas"], folk=True)      # rain: the model takes no account of the warm sea under the giant's tides
                n.update(name=m["name"][1], dayHours=round(days * 24, 1))      # the tides hold one side to the giant
                n["make"]["env"][11] = round(days * 24)
                # Those of its neighbours that would come near it are not there.
                host["moons"] = [{"id": m["id"], "name": {"ru": m["name"][0], "en": m["name"][1]}, "radiusKm": round(m["radius"] * 6371), "km": m["km"], "days": round(days, 4), "e": 0, "phase": m["phase"], "color": m["melt"]["color"] if "melt" in m else m["leaf"], "bright": m["bright"], "kind": "rock" if "melt" in m else "sea", "from": "disc", "living": True, **({"camp": m["melt"]["camp"]} if "melt" in m else {"animals": True}), **({"vortex": WHIRLS[m["id"]]} if m["id"] in WHIRLS else {}), "numbers": n}] + [o for o in host.get("moons", []) if not .7 < o["km"] / m["km"] < 1.45]
                n["radiusKm"] = host["moons"][0]["radiusKm"]
                print(f"{m['id']}: {n['climate']} {n['surfaceC']} C, {n['pressurePa'] / 1e5:.3g} bar, {n['gravityG']} g, sea {n['sea']}, {days:.2f} days")
    lines = ",\n".join(json.dumps(r, ensure_ascii=False, separators=(",", ":")) for r in out)
    (ROOT / "examples/site/alien/systems.json").write_text('{"systems":[\n' + lines + "\n]}\n", encoding="utf-8")
    for r in out:
        for q in r["planets"]:
            if n := q.get("numbers"):
                print(f"{q['id']}: {n['climate']} {n['surfaceC']} C, {n['pressurePa'] / 1e5:.3g} bar, {n['gravityG']} g, sea {n['sea']}, {q['days']} days")
    moons.tell(found)


if __name__ == "__main__":
    main()
