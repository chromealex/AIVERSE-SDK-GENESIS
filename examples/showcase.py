"""One page about one planet, from the catalogue to the living scene: data, climate, signs of water, the
planet without life, the chance of life as a range, the JWST spectrum, creatures with evidence labels and
frames of genesis_wild. Beside every conclusion the page says whether it is measured, computed or assumed.

    python3 examples/showcase.py --bin BUILD --out page --atlas-now atlas/toi-715-b --atlas-later atlas/toi-715-b-at-18-gyr --frames frames

* the planet is a saved `exoplanet` request (examples/planets/toi-715b.json, with the catalogue errors);
* --atlas-now and --atlas-later are folders written by examples/atlas.py for today and for `atAgeGyr` 18;
* --frames holds JPEG frames of genesis_wild: hero.jpg, now-1.jpg, now-2.jpg, later-1.jpg, later-2.jpg
  (GENESIS_SCENE_EXOPLANET=<request> genesis_wild; docs/showcase.md has the commands);
* the page is examples/showcase/index.html: every {{name}} is a number of the current model, so after a model
  change run the script again and read the text once more: the sentences are written for TOI-715 b.

Assumptions and limits: the planet's mass is not measured (an Earth-like rock is assumed), the chance of life is
always a range set by an assumption, and the creatures are hypotheses of the model, not predictions.
The page is in Russian.
"""
import argparse
import concurrent.futures as cf
import json
import math
import os
import re
import shutil
import subprocess
from pathlib import Path

HERE = Path(__file__).resolve().parent
EXE = ".exe" if os.name == "nt" else ""
OCEANS = [2, 4, 6, 8, 10, 12]


def num(x, digits=0):
    """Russian number: comma, thin space between thousands, a real minus."""
    s = f"{x:,.{digits}f}".replace(",", "\u202f").replace(".", ",")
    return s.replace("-", "\u2212")


def sig(x, n=2):
    """n significant digits without an exponent, for shares that span many orders."""
    if x == 0:
        return "0"
    digits = max(0, n - 1 - int(math.floor(math.log10(abs(x)))))
    s = num(x, digits)
    return s.rstrip("0").rstrip(",") if "," in s else s


def chance(p):
    """A chance in per cent: never 0 or 100."""
    return ">\u202f99" if p > .99 else "<\u202f0,1" if p < .001 else sig(100 * p, 1 if p < .01 else 2)


def celsius(k, sign=True):
    v = round(k - 273.15)
    return ("+" if v > 0 and sign else "") + num(v)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--planet", type=Path, default=HERE / "planets" / "toi-715b.json")
    ap.add_argument("--bin", type=Path, required=True, help="build directory with genesis_exoplanet")
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--atlas-now", type=Path, required=True)
    ap.add_argument("--atlas-later", type=Path, required=True)
    ap.add_argument("--frames", type=Path, required=True)
    ap.add_argument("--replies", type=Path, help="keep the model's replies here and reuse them (empty it after a model change)")
    ap.add_argument("--revision", default="", help="commit the numbers come from, printed on the page")
    a = ap.parse_args()
    planet = json.loads(a.planet.read_text(encoding="utf-8"))

    def ask(item):
        name, extra = item
        kept = a.replies / f"{name}.json" if a.replies else None
        if kept and kept.exists():
            return json.loads(kept.read_text(encoding="utf-8"))
        r = subprocess.run([str(a.bin / f"genesis_exoplanet{EXE}"), json.dumps({**planet, **extra})],
                           capture_output=True, text=True, encoding="utf-8")
        if r.returncode:
            raise SystemExit(f"{extra}: {r.stderr.strip()}")
        if kept:
            kept.parent.mkdir(parents=True, exist_ok=True)
            kept.write_text(r.stdout, encoding="utf-8")
        return json.loads(r.stdout)

    asks = {"base": {"uncertainty": 256, "odds": 128, "organisms": True}, "water": {"water": True},
            "lifeless": {"lifeless": True}, "spectrum": {"spectrum": {"bands": True}},
            "young": {"youngWaterLoss": True, "uncertainty": 128}, "later": {"atAgeGyr": 18, "odds": 64},
            **{f"ocean{w}": {"waterOceans": w, "youngWaterLoss": True} for w in OCEANS}}
    with cf.ThreadPoolExecutor(2) as pool:
        got = dict(zip(asks, pool.map(ask, asks.items())))

    base, d = got["base"], got["base"]["derived"]
    v = lambda k, r="base": got[r]["derived"][k]["value"]
    low, high = (lambda k: d[k]["low"]), (lambda k: d[k]["high"])
    water, twin, sp = got["water"]["water"], got["lifeless"]["lifeless"], got["spectrum"]["spectrum"]
    odds = {x["level"]: x for x in base["odds"]["levels"]}
    clear = {x["run"]: x for x in sp["views"] if not x["clouds"]}
    vs = [x["transits3"] for x in sp["livingAgainstLifeless"] if not x["clouds"]]
    spots = [x["transits3Spots"] for x in sp["livingAgainstLifeless"]]
    co2 = clear["living"]["gases"]["CO2"]
    per_km = sp["ppmPerScaleHeight"] / sp["scaleHeightKm"]
    year = 365.25 / planet["periodDays"]
    noise = sp["noisePpm"]
    band = min(range(len(noise)), key=lambda i: abs(sp["um"][i] - 4.6))
    mass = water["density"]["massFor"]
    day = water["dayside"]
    gas = twin["gases"]
    later = next(x for x in got["later"]["odds"]["levels"] if x["level"] == "animals")
    later_co2 = v("carbonDioxidePpm", "later") * v("pressurePa", "later") / 1e9
    t = {
        "star_t": num(planet["starTemperatureK"]), "star_m": num(planet["starMassSun"], 3), "star_r": num(planet["starRadiusSun"], 2),
        "star_l": num(planet["starLuminositySun"], 4), "age": num(planet["ageGyr"], 1), "distance": num(planet["distancePc"], 1),
        "ly": num(planet["distancePc"] * 3.2616), "radius": num(planet["radiusEarth"], 2), "period": num(planet["periodDays"], 1),
        "orbit": num(planet["semiMajorAU"], 3), "flux": num(100 * v("fluxEarth")), "flux_low": num(100 * low("fluxEarth")),
        "flux_high": num(100 * high("fluxEarth")), "mass": num(v("massEarth"), 1), "mass_low": num(low("massEarth"), 1),
        "mass_high": num(high("massEarth"), 1), "gravity": num(v("gravityG"), 1), "mean": celsius(v("surfaceK")),
        "mean_low": celsius(low("surfaceK")), "mean_high": celsius(high("surfaceK")), "warmest": celsius(v("warmestK")),
        "night": celsius(v("nightK")), "bar": num(v("pressurePa") / 1e5, 1), "bar_low": num(low("pressurePa") / 1e5, 1),
        "bar_high": num(high("pressurePa") / 1e5, 1), "co2": num(v("carbonDioxidePpm") / 1e4, 1), "greenhouse": num(v("greenhouseK")),
        "sea": num(v("oceanPermille") / 10), "red": num(v("redPermille") / 10),
        "lost": num(v("youngWaterLossOceans"), 1), "lost_low": num(low("youngWaterLossOceans"), 1),
        "lost_high": num(high("youngWaterLossOceans"), 1), "dry_t": celsius(v("surfaceK", "young")),
        "hidden": num(water["density"]["hiddenOceans"]), "wobble_need": num(water["density"]["wobbleErrorNeededMS"], 1),
        "rock_ppm": num(day["bareRock"]["eclipse15umPpm"]), "air_ppm": num(day["modelAir"]["eclipse15umPpm"]),
        "eclipse_err": num(day["errorPerEclipsePpm"]), "eclipses": num(day["eclipsesRockOrCarbonDioxide"]),
        "eclipse_years": num(day["yearsIfEveryEclipse"], 1), "vapour_ppm": num(water["vapour"]["clear"]["water"]["ppm"], 1),
        "false_low": num(water["starspots"]["falseWaterLowPpm"]), "false_high": num(water["starspots"]["falseWaterHighPpm"]),
        "twin_t": celsius(twin["twin"]["surfaceC"] + 273.15), "twin_low": celsius(twin["twin"]["surfaceLowC"] + 273.15),
        "twin_high": celsius(twin["twin"]["surfaceHighC"] + 273.15), "o2_dead": num(100 * gas["o2"]["high"], 1),
        "co_dead": num(100 * gas["co"]["low"], 1), "co_dead_high": num(100 * gas["co"]["high"]),
        "co_live": sig(100 * gas["co"]["living"], 1), "ch4_need": num(twin["pairs"]["methaneNeededTmolYr"]),
        "ch4_rock": num(twin["pairs"]["methaneFromRocksMaxTmolYr"]),
        "depth": num(sp["depthPpm"]), "co2_ppm": num(co2["ppm"]), "co2_transits": num(co2["transits3"]),
        "co2_years": num(co2["transits3"] / year), "tell_low": num(min(vs)), "tell_high": num(max(vs)),
        "tell_years": num(min(vs) / year), "tell_years_high": num(max(vs) / year), "band_noise": num(round(noise[band], -1)),
        "tell_ppm": num(max(abs(x["largestPpm"]) for x in sp["livingAgainstLifeless"])),
        "animals_age": num(v("animalsFromAgeGyr"), 1), "later_o2": num(v("oxygenPermille", "later") / 10, 1),
        "later_co2": num(later_co2, 1), "later_share": num(100 * later["conditions"]),
        "later_t": celsius(v("surfaceK", "later")), "revision": a.revision,
        "life_low": chance(odds["life"]["given"]["low"]), "life_high": chance(odds["life"]["given"]["high"]),
        "photo_low": chance(odds["photosynthesis"]["given"]["low"]), "photo_high": chance(odds["photosynthesis"]["given"]["high"]),
        "tell_spots": "больше 1000" if None in spots else num(max(spots)),
    }
    for key, name in (("rock", "earthLikeRock"), ("poor", "rockWithoutIron"), ("quarter", "quarterWater"), ("half", "halfWater")):
        t[f"{key}_m"], t[f"{key}_w"] = num(mass[name]["massEarth"], 1), num(mass[name]["starWobbleMS"], 1)
    # The sentences hold only while these do: a changed model must not leave a false page.
    facts = {
        "today: temperate, up to plants": base["verdict"]["climate"] == "temperate" and base["verdict"]["stage"] == "plants",
        "no sample is good for animals": odds["animals"]["conditions"] == 0,
        "dry in every sample with one ocean": got["young"]["uncertainty"]["climatePermille"] == {"dry": 1000},
        "temperate in every sample otherwise": base["uncertainty"]["climatePermille"] == {"temperate": 1000},
        "6 oceans are too few, 8 enough": got["ocean6"]["verdict"]["climate"] == "dry" and got["ocean8"]["verdict"]["climate"] == "temperate",
        "life differs by CO": all(abs(x["um"] - 4.6) < .1 for x in sp["livingAgainstLifeless"]),
        "methane with little CO is the sign": twin["pairs"]["methaneWithoutMonoxide"] and not twin["pairs"]["oxygenMethane"],
        "animals at 18 Gyr": got["later"]["verdict"]["stage"] == "animals",
        "in a part of the samples, near the CO2 limit": .1 < later["conditions"] < .9 and 4 < later_co2 < 5,
        "no sign of life and no CO2 with spots": None in spots and co2["transits3Spots"] is None,
    }
    if bad := [k for k, ok in facts.items() if not ok]:
        raise SystemExit("rewrite the page's text, no longer true: " + "; ".join(bad))

    def creatures(folder, want):
        data = json.loads((folder / "atlas.json").read_text(encoding="utf-8"))
        out = []
        for s in data["species"]:
            form = next((f for f in data["forms"] if f["id"] == s.get("mesh")), None)
            if s.get("kingdom") != want or not form or not form.get("png"):
                continue
            shutil.copy(folder / form["png"], a.out / (form["id"] + ".png"))
            shown = next((x for x in s.get("variants", []) if x["shown"]), {})
            out.append({"group": s["group"], "png": form["id"] + ".png", "heightMm": s.get("heightMm"), "lengthMm": s.get("lengthMm"),
                        "massMg": s.get("massMg"), "share": shown.get("share"), "chance": shown.get("chance"),
                        "traits": [{"trait": r["trait"], "level": r["evidence"]["level"], "share": r["evidence"].get("share"),
                                    "elsewhere": r["evidence"].get("elsewhere"), "verdict": r["evidence"].get("verdict")}
                                   for r in s["reasons"] if r.get("evidence")]})
        return out

    a.out.mkdir(parents=True, exist_ok=True)
    data = {
        "ocean": [[w, v("waterOceans", f"ocean{w}") if got[f"ocean{w}"]["verdict"]["climate"] != "dry" else 0] for w in OCEANS],
        "gases": [[k, gas[k]["living"], gas[k]["low"], gas[k]["high"]] for k in ("co2", "co", "ch4", "o2")],
        "um": sp["um"], "living": [round(h * per_km, 2) for h in clear["living"]["heightKm"]],
        "dead": [round(h * per_km, 2) for h in clear["nominal"]["heightKm"]],
        "now": creatures(a.atlas_now, "plant"), "later": creatures(a.atlas_later, "animal"),
    }
    for f in sorted(a.frames.glob("*.jpg")):
        shutil.copy(f, a.out / f.name)
    page = (HERE / "showcase" / "index.html").read_text(encoding="utf-8")
    page = page.replace("/*DATA*/null", json.dumps(data, ensure_ascii=False).replace("<", "\\u003c"))
    missing = sorted({k for k in re.findall(r"\{\{(\w+)\}\}", page) if k not in t})
    if missing:
        raise SystemExit(f"the page asks for unknown numbers: {missing}")
    page = re.sub(r"\{\{(\w+)\}\}", lambda m: t[m.group(1)], page)
    (a.out / "index.html").write_text(page, encoding="utf-8")
    (a.out / "numbers.json").write_text(json.dumps(t, ensure_ascii=False, indent=1), encoding="utf-8")
    print(f"wrote {a.out / 'index.html'}")


if __name__ == "__main__":
    main()
