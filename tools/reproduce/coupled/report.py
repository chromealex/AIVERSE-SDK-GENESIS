"""Run, verify and compare S4 histories. Standard library only."""
import argparse
import csv
import hashlib
import io
import json
import math
from pathlib import Path
import subprocess


HERE = Path(__file__).resolve().parent
REFERENCE = HERE.parents[2] / "docs" / "system-history"
PROTOCOL = json.loads((HERE / "protocol.json").read_text(encoding="utf-8"))
EARLY, ORBIT = PROTOCOL["solar"], PROTOCOL["orbit"]
FIELDS = {
    "early": "star_mass_solar orbit_au luminosity_solar bolometric_w_m2 xuv_w_m2 xuv_dose_j_m2 "
             "initial_water_kg water_kg lost_water_kg escaped_h_kg oxygen_left_kg radius_m "
             "trap_pressure_pa trap_temperature_k trap_h2o_fraction hydrogen_fraction "
             "photolysis_h_kg_s escape_h_kg_s",
    "orbit": "a_e_km e_e a_d_km e_d mean_motion_ratio heat_gw heat_j work_j orbital_change_j "
             "impulse_nms momentum_change_nms saturn_k2_q",
    "ice": "tidal_gw radio_gw core_flux_gw surface_gw core_k core_radius_km water_km base_mpa "
           "ice_km deep_ice_km liquid_km liquid_kg nu eta_pa_s stored_j",
}
SENSITIVITY = ("salt", "ammonia", "stiff", "conductive")
CASES = {
    "early": {b: EARLY["scenarios"] for b in EARLY["bodies"]},
    "orbit": {"enceladus": ("locked", "free", "weak", "strong")},
    "ice": {"europa": ("forced", *SENSITIVITY), "enceladus": ("locked", "free", *SENSITIVITY),
            "titan": ("forced", *SENSITIVITY)},
}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def original_screens():
    content = (HERE.parent / "history" / "protocol.json").read_text(encoding="utf-8")
    require(hashlib.sha256(content.encode()).hexdigest() == PROTOCOL["previous_protocol_sha256_lf"],
            "original protocol changed")
    return json.loads(content)["screens"]


def check_early(name, series):
    first = next(iter(series.values()))
    require(first["xuv_dose_j_m2"] == 0 and first["lost_water_kg"] == 0 and
            first["initial_water_kg"] > 0 and first["radius_m"] > 0, "early initial state")
    prev = first
    for v in series.values():
        require(v["initial_water_kg"] == first["initial_water_kg"] and
                v["water_kg"] <= prev["water_kg"] and v["lost_water_kg"] >= prev["lost_water_kg"]
                and v["xuv_dose_j_m2"] >= prev["xuv_dose_j_m2"], "early monotonicity")
        total = v["escaped_h_kg"] + v["oxygen_left_kg"]
        require(math.isclose(v["water_kg"] + total, first["initial_water_kg"], rel_tol=1e-8)
                and abs(total-v["lost_water_kg"]) <= 1e-8*first["initial_water_kg"],
                "early mass closure")
        require(v["trap_h2o_fraction"] <= 1 and v["hydrogen_fraction"] <= 1, "early fraction")
        prev = v


def check_orbit(name, series):
    previous = series[0]
    for age, v in series.items():
        require(v["a_e_km"] > 0 and v["a_d_km"] > v["a_e_km"] and v["e_e"] < 1 and v["e_d"] < 1,
                "orbit geometry")
        n_ratio = (v["a_d_km"] / v["a_e_km"]) ** 1.5
        require(math.isclose(n_ratio, v["mean_motion_ratio"], rel_tol=1e-10), "Kepler ratio")
        require(name == "free" or abs(n_ratio-2) < 1e-10, "lost 2:1")
        work, heat, impulse = v["work_j"], v["heat_j"], v["impulse_nms"]
        if age == 0:
            require(work == heat == impulse == 0, "orbit initial accumulators")
        else:
            require(work > previous["work_j"] and heat >= previous["heat_j"] and
                    impulse > previous["impulse_nms"], "orbit transfer")
            require(abs(v["orbital_change_j"]+heat-work) <=
                    ORBIT["max_relative_energy_residual"]*(work+heat), "orbit work")
            require(abs(v["momentum_change_nms"]-impulse) <=
                    ORBIT["max_relative_angular_momentum_residual"]*impulse, "orbit momentum")
        previous = v


def check_ice(name, series):
    for v in series.values():
        thickness = v["ice_km"] + v["deep_ice_km"] + v["liquid_km"]
        require(v["water_km"] > 0 and math.isclose(thickness, v["water_km"], rel_tol=1e-8),
                "ice geometry")


def parse(kind, text):
    reader = csv.DictReader(io.StringIO(text))
    fields = FIELDS[kind].split()
    require(reader.fieldnames == ["body", "scenario", "age_myr", *fields], f"{kind} schema")
    series = {(body, case): {} for body, cases in CASES[kind].items() for case in cases}
    for row in reader:
        key = row["body"], row["scenario"]
        require(key in series and None not in row and None not in row.values(), f"{kind} bad row")
        ages = series[key]
        age = float(row["age_myr"])
        require(math.isfinite(age) and (not ages or age > max(ages)), f"{kind} time order")
        values = {f: float(row[f]) for f in fields}
        require(all(math.isfinite(v) and (v >= 0 or f in ("core_flux_gw", "stored_j"))
                    for f, v in values.items()), f"{kind} invalid quantity")
        ages[age] = values
    for (_, case), ages in series.items():
        if kind == "early":
            start = EARLY["late_start_myr" if case == "late" else "start_myr"]
            expected = range(start, EARLY["end_myr"]+1, 10)
        elif kind == "orbit":
            expected = range(ORBIT["duration_myr"]+1)
        else:
            expected = (0, 1, 10, 50, 100)
        require(list(ages) == list(expected), f"{kind} incomplete time grid")
        {"early": check_early, "orbit": check_orbit, "ice": check_ice}[kind](case, ages)
    return series


def link(data):
    for body in EARLY["bodies"]:
        primary = data["early"][body, "full"]
        for case in EARLY["scenarios"]:
            other = data["early"][body, case]
            for t, v in other.items():
                for field in ("star_mass_solar", "orbit_au", "initial_water_kg", "radius_m",
                              "luminosity_solar", "xuv_w_m2"):
                    require(v[field] == primary[t][field], "early controls differ in forcing")
    for case in CASES["ice"]["enceladus"]:
        for age, v in data["ice"]["enceladus", case].items():
            track = data["orbit"]["enceladus", "free" if case == "free" else "locked"]
            require(math.isclose(v["tidal_gw"], track[age]["heat_gw"], rel_tol=1e-8,
                                 abs_tol=1e-12), "orbit and ice power disagree")
    for kind in ("orbit", "ice"):
        require(data[kind]["enceladus", "locked"][0] == data[kind]["enceladus", "free"][0],
                f"{kind} mismatched control at present")


def quantity(row, field):
    if field == "water_gel_m":
        return row["water_kg"] / (1000*4*math.pi*row["radius_m"]**2)
    return row[field]


def compare(value, spec):
    if "above" in spec:
        return "positive" if value > spec["above"] else "depleted"
    if value < spec["min"]:
        return "below"
    if "max" not in spec:
        return "at least"
    return "above" if value > spec["max"] else "within"


def comparisons(data):
    other = PROTOCOL["additional"]
    thermal = dict(body=other["body"], field="ice_km", unit="km", source=other["source"],
                   min=other["min_km"], max=other["max_km"])
    for spec in original_screens() + [thermal]:
        b, f = spec["body"], spec["field"]
        kind = "early" if b in EARLY["bodies"] else "ice"
        epoch = EARLY["end_myr"] if kind == "early" else PROTOCOL["interior"]["epoch_myr"]
        for case in CASES[kind][b]:
            v = quantity(data[kind][b, case][epoch], f)
            yield (b, case, epoch, f, spec["unit"], format(v, ".12g"), spec.get("min", ""),
                   spec.get("max", ""), spec.get("above", ""), compare(v, spec), spec["source"])


def results(data):
    rows = list(comparisons(data))
    stream = io.StringIO()
    writer = csv.writer(stream, lineterminator="\n")
    writer.writerow("body scenario age_myr field unit value min max above result source".split())
    writer.writerows(rows)
    return stream.getvalue()
def baseline(file, scenario, field):
    with (REFERENCE / file).open(encoding="utf-8", newline="") as src:
        return {r["body"]: float(r[field]) for r in csv.DictReader(src) if r["scenario"] == scenario}


def report(data):
    early, orbit, ice = (data[key] for key in FIELDS)
    end = EARLY["end_myr"]
    lines = ["# Coupled histories", "",
             "The planetary scenarios end at stellar age 4570 Myr. For the moons, t = 0 represents",
             "present-like conditions after thermal initialization. Positive times are projections.",
             "Only t = 0 enters the moon comparisons. No observational target is assigned to m_earth.", "",
             "## Water loss at 4570 Myr", "",
             "Every entry gives the percentage of initial water lost. The first column uses the",
             "archived S1 median at 100–4570 Myr. Late and full start at 100 and 10 Myr respectively.",
             "Both disabled-process controls start at 10 Myr. All planets here use the same nominal",
             "nitrogen background, including the Mars and Venus analogues.", "",
             "| Body | S1 median (%) | Late (%) | Full (%) | No trap (%) | No photon limit (%) |",
             "| --- | ---: | ---: | ---: | ---: | ---: |"]
    prior = baseline("solar.csv", "median", "water_kg")
    initial = baseline("solar.csv", "median", "initial_water_kg")
    for body in CASES["early"]:
        old = f"{100*(1-prior[body]/initial[body]):.6g}" if body in prior else "—"
        values = [early[body, case][end] for case in ("late", "full", "no_trap", "no_photo_limit")]
        pct = " | ".join(f"{100*v['lost_water_kg']/v['initial_water_kg']:.6g}" for v in values)
        lines.append(f"| {body} | {old} | {pct} |")
    lines += ["", "### Exposure and nominal water supply", "",
              "Each row uses the full case. Doses run from 10 Myr. The mixing ratio refers to the model cold trap.", "",
              "| Body | Dose by 100 Myr (J/m²) | Dose by 4570 Myr (J/m²) | Early share (%) | H₂O at 4570 Myr (ppmv) |",
              "| --- | ---: | ---: | ---: | ---: |"]
    for body in CASES["early"]:
        first = early[body, "full"][100]["xuv_dose_j_m2"]
        v = early[body, "full"][end]
        total = v["xuv_dose_j_m2"]
        lines.append(f"| {body} | {first:.6g} | {total:.6g} | {100*first/total:.4g} | {1e6*v['trap_h2o_fraction']:.5g} |")
    context = PROTOCOL["context"]
    lines += ["", f"Earth's stratospheric entry estimate of [{context['reference_ppmv']} ppmv]({context['source']})",
              "is an order-of-magnitude comparison only. The model omits circulation and seasonal transport.", "",
              "## Orbital projection from t = 0 to +100 Myr", "",
              "Weak and strong vary the imposed torque on a locked pair. The free case omits resonant exchange.", "",
              "| Case | t (Myr) | Enceladus a (km) | Dione a (km) | Enceladus e | Dione e | nE/nD | Power (GW) | Heat (J) |",
              "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"]
    for (_, case), ages in orbit.items():
        for age in (0, 1, 10, 50, 100):
            row = ages[age]
            fs = ("a_e_km", "a_d_km", "e_e", "e_d", "mean_motion_ratio", "heat_gw", "heat_j")
            lines.append(f"| {case} | {age} | " + " | ".join(f"{row[f]:.7g}" for f in fs) + " |")
    lines += ["", "## Ice response", "",
              "The S2 reference held the present eccentricity fixed. The new columns give the solid upper",
              "layer today and after 100 Myr. Melt equivalent includes all pressures and does not establish",
              "connectivity. The two Enceladus controls begin in the same thermal state.", "",
              "| Moon | Case | S2 maintained (km) | Upper ice now (km) | Deep ice now (km) | Melt now (km) | Upper ice +100 (km) | Melt +100 (km) |",
              "| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |"]
    prior = baseline("ice.csv", "maintained", "ice_km")
    for (body, case), states in ice.items():
        a, b = states[0], states[100]
        vals = [prior[body], a["ice_km"], a["deep_ice_km"], a["liquid_km"], b["ice_km"], b["liquid_km"]]
        lines.append(f"| {body} | {case} | " + " | ".join(f"{x:.5g}" for x in vals) + " |")
    lines += ["", "## Comparison to observations", "",
              "The six earlier comparisons reuse known estimates. The additional Enceladus interval assumes",
              "conduction and a specific conversion from polar measurements to global mean thickness.",
              "The two estimates remain separate. A model above a minimum has met only that necessary condition.", "",
              "| Body | Reference | Scenarios grouped by outcome |",
              "| --- | --- | --- |"]
    grouped = {}
    for body, case, age, field, unit, value, low, high, strict, verdict, source in comparisons(data):
        bound = f"{low}–{high}" if high != "" else (f"> {strict}" if strict != "" else f"≥ {low}")
        ref = f"[{bound} {unit}]({source})"
        grouped.setdefault((body, ref), {}).setdefault(verdict, []).append(case)
    for (body, ref), statuses in grouped.items():
        text = " · ".join(f"{result} ({', '.join(cases)})" for result, cases in statuses.items())
        lines.append(f"| {body} | {ref} | {text} |")
    lines += ["", "Full tables include [atmospheric histories](early.csv), [orbital exchange](orbit.csv),",
              "[thermal histories](ice.csv) and [individual comparisons](comparisons.csv)."]
    return "\n".join(lines)+"\n"


def reproduce(a, b, verify=True):
    if verify:
        for exe in (a, b):
            subprocess.run([exe, "--verify"], check=True)
    data, outputs = {}, {}
    for kind in FIELDS:
        first, second = [subprocess.check_output([exe, "--" + kind]) for exe in (a, b)]
        require(first == second, f"{kind} differs between SDK builds")
        text = first.decode("ascii").replace("\r\n", "\n")
        data[kind] = parse(kind, text)
        outputs[kind + ".csv"] = text
    link(data)
    outputs["comparisons.csv"] = results(data)
    outputs["README.md"] = report(data)
    return outputs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode0", type=Path)
    parser.add_argument("mode1", type=Path)
    parser.add_argument("--out", type=Path, required=True, help="new directory for the report")
    args = parser.parse_args()
    if args.out.exists() or args.out.is_symlink():
        parser.error("Choose a new report directory")
    outputs = reproduce(args.mode0.resolve(), args.mode1.resolve())
    args.out.mkdir(parents=True, exist_ok=False)
    for name, text in outputs.items():
        (args.out / name).write_bytes(text.encode("utf-8"))
    print("Both SDK builds agree. Wrote the three histories, comparison data and summary.")


if __name__ == "__main__":
    try:
        main()
    except OSError as exc:
        raise SystemExit(f"Report I/O error (errno {exc.errno}). Check binaries and output directory.") from None
    except subprocess.CalledProcessError as exc:
        raise SystemExit(f"History run failed (exit {exc.returncode}).") from None
    except ValueError as exc:
        raise SystemExit(f"Invalid history data. {exc}") from None
