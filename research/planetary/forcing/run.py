"""Regenerate SI diagnostics or check the committed tables, optionally using schema 21."""
import argparse
import csv
import io
import json
import os
from pathlib import Path
import subprocess

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
BUILD = Path(os.environ["BUILD_ROOT"]).resolve() / "radiation"
if ROOT == BUILD or ROOT in BUILD.parents:
    raise ValueError("Set BUILD_ROOT outside the repository")
BUILD.mkdir(parents=True, exist_ok=True)
exe = BUILD / "forcing_check"
args = argparse.ArgumentParser()
args.add_argument("--bridge", type=Path)
args.add_argument("--write", action="store_true")
opts = args.parse_args()
subprocess.run(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror", "-O2", "-Isrc",
                "research/planetary/forcing/check.cpp", "-o", exe], cwd=ROOT, check=True)


def evaluate(op, data):
    text = "".join(op + " " + " ".join(map(str, row)) + "\n" for row in data)
    lines = subprocess.check_output([exe], input=text, text=True).splitlines()
    if len(lines) != len(data):
        raise ValueError("Incomplete diagnostic output")
    return [line.split(",") for line in lines]


def table(name, header, rows):
    f = io.StringIO()
    w = csv.writer(f, lineterminator="\n")
    w.writerow(header.split())
    w.writerows(rows)
    file = HERE / (name + ".csv")
    if opts.write:
        file.write_text(f.getvalue(), encoding="utf-8")
    elif file.read_text(encoding="utf-8") != f.getvalue():
        raise ValueError(f"{name} mismatch")
    print(name, len(rows), "rows")


def profiles(file):
    return {p["id"]: p for p in json.loads((ROOT / "data" / file).read_text())}


systems = {**profiles("solar.json"), **profiles("exoplanets.json")}
cases = []
for name, albedo, olr in [("earth", .294, 240.2), ("venus", .77, 153), ("mars", .25, 111.7),
                          ("trappist-1e", 0, None)]:
    p = systems[name]
    cases.append((name, p["luminositySolar"], p["orbitAU"],
                  0 if p["eccentricity"] is None else p["eccentricity"], albedo, olr))
results = evaluate("orbit", [row[1:5] for row in cases])
table("worlds", "world L_solar a_AU e bond incoming_W_m2 reflected_W_m2 absorbed_W_m2 "
      "effective_K observed_OLR_W_m2 absorbed_minus_observed_OLR_W_m2",
      [[*row[:5], *values, row[5], None if row[5] is None else f"{float(values[2])-row[5]:.6f}"]
       for row, values in zip(cases, results)])
if abs(float(results[-1][3])-systems["trappist-1e"]["equilibriumK"]) > 2.4:
    raise ValueError("TRAPPIST reference mismatch")

ages = [[.2], [4.54*54/512], [4.54*55/512], [1.04], [2.04], [3.84], [4.54]]
table("star", "age_Gyr L_solar XUV_at_au_W_m2 Lyman_alpha_at_au_W_m2 wind_loss_relative",
      [[*row, *out] for row, out in zip(ages, evaluate("sun", ages))])
for name, header, rows in [
    ("carbon", "initial_ppm final_ppm mean_N2O_ppb RF_W_m2",
     [(280, x, n) for x in (180, 420, 560, 2000) for n in (270, 525)]),
    ("spectrum", "star_K short_albedo long_albedo short_fraction bond",
     [(T, .6, .2) for T in (5772, systems["trappist-1e"]["stellarTemperatureK"])]),
    ("patch", "latitude_deg sidereal_deg tilt_deg peri_deg anomaly_deg TOA_W_m2",
     [(65, theta, tilt, peri, 90-peri) for theta in (90, 270)
      for tilt in (0, 23.44) for peri in (90, 270)])]:
    table(name, header, [[*row, *out] for row, out in zip(rows, evaluate(name, rows))])

wind = [(n, v, f) for n, v in [(4.7, 400), (1.4, 750)] for f in (0, .04, .05)]
table("wind", "protons_cm3 speed_km_s alpha_per_proton ram_nPa",
      [[*row, *out] for row, out in zip(wind, evaluate("wind", wind))])

# Ribas et al. Tables 4 and 6. Keep the 4.56 Gyr solar reference at its
# published age, flagging the 0.02 Gyr difference with the SDK clock.
analogues = [(.30, .30, .1293, .0422), (.65, .65, .0511, .0293),
             (1.60, 1.60, .0160, None), (4.56, 4.54, .00464, .00619)]
models = evaluate("sun", [[row[1]] for row in analogues])
table("analogues", "reference_Gyr SDK_Gyr ref_XUV_W_m2 ref_Lya_W_m2 fit_XUV_W_m2 fit_Lya_W_m2",
      [[*row, out[1], out[2]] for row, out in zip(analogues, models)])

# Fixed instantaneous solstice geometry over a short six-hour window.
# Sidereal angle starts at 90 degrees (local noon). No orbital phase advance.
spin = [(peri, hours, elapsed) for peri in (90, 270) for hours in (12, 24, 48)
        for elapsed in (0, 6)]
patches = [(65, 90+360*elapsed/hours, 23.44, peri, 90-peri)
           for peri, hours, elapsed in spin]
table("spin", "peri_deg rotation_h elapsed_h TOA_W_m2",
      [[*row, *out] for row, out in zip(spin, evaluate("patch", patches))])

if opts.bridge:
    rows = []
    for feedback in (0, 500, 1000):
        inputs = dict(seed=42, sourceRegion=47, interval=1, mapInterval=1,
                      iceFeedbackPermille=feedback)
        output = json.loads(subprocess.check_output([opts.bridge, json.dumps(inputs), "--earth-ocean"]))
        history = output["history"]
        if output["schema"] != 21 or [h["tick"] for h in history] != list(range(513)):
            raise ValueError("Requires a complete schema 21 run")
        if any(output["settings"][k] != v for k, v in inputs.items()):
            raise ValueError("Bridge did not apply the requested inputs")
        if not output["elementBalance"] or output["energyResidualJ"] or output["sinkResidualMilliJ"]:
            raise ValueError("Schema 21 chemical budget mismatch")
        steps = history[1:]
        stock = [[h["marine"]["openingAirMmol"]] for h in steps]
        mix = [float(row[0]) for row in evaluate("mix", stock)]
        rad = evaluate("orbit", [[h["planet"]["fluxPermille"]/1000, 1, 0,
                                  h["planet"]["albedoUsed"]/1000] for h in steps])
        for h, amount, ppm, flux in zip(steps, stock, mix, rad):
            p = h["planet"]
            sea = h["marine"]
            if sea["airMmol"] + sea["aqueousMmol"] != h["co2Mmol"]:
                raise ValueError("Inorganic carbon mismatch")
            # In short-event mode geological dimming rounds to zero.
            absorbed = p["fluxPermille"] * (1000-p["albedoUsed"]) // 1000
            if absorbed != p["absorbedPermille"]:
                raise ValueError("Mismatch in SDK absorbed energy accounting")
            if h["tick"] in (54, 55, 512):
                rows.append([feedback, h["tick"], *amount, ppm, p["pressurePa"],
                             p["greenhouseMilliK"]/1000, p["albedoUsed"]/1000,
                             flux[2], flux[3], p["emissionMilliK"]/1000,
                             sum(180 <= x <= 2000 for x in mix)])
    table("schema21", "feedback_permille tick opening_CO2_mmol virtual_ppm pressure_Pa "
          "SDK_greenhouse_K albedo_used absorbed_SI_W_m2 effective_SI_K SDK_emission_K "
          "steps_in_CO2_range_of_512", rows)
else:
    print("Schema 21 replay skipped. Supply --bridge to reproduce schema21.csv.")
