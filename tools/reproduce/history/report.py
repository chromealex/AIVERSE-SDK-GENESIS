"""Run both native Solar System histories, then compare with withheld observations."""
import argparse
import csv
import io
import json
import math
from pathlib import Path
import subprocess


PROTOCOL = json.loads(Path(__file__).with_name("protocol.json").read_text(encoding="utf-8"))
WORLDS = {"solar": ("earth", "mars", "venus"), "ice": ("europa", "enceladus", "titan")}
EXTRA = ("trace", "slow_norm", "median_norm", "fast_norm")
SCENARIOS = {"solar": ("slow", "median", "fast", "sealed", "steam", "poor", "rich") + EXTRA,
             "ice": ("maintained", "damped", "no_tides")}
FIELDS = {
    "solar": "luminosity_solar bolometric_w_m2 xuv_w_m2 xuv_dose_j_m2 initial_water_kg "
             "water_kg lost_water_kg escaped_h_kg oxygen_left_kg hydrogen_fraction exhausted_myr radius_m",
    "ice": "eccentricity tidal_gw radiogenic_gw loss_gw ice_km liquid_km liquid_kg "
           "active_km unresolved_km base_k stored_j enhanced_ice_km enhanced_liquid_kg "
           "half_k_ice_km double_k_ice_km",
}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def parse(kind, text):
    reader = csv.DictReader(io.StringIO(text))
    fields = FIELDS[kind].split()
    require(reader.fieldnames == ["body", "scenario", "age_myr", *fields], f"{kind} schema")
    series = {(body, case): {} for body in WORLDS[kind] for case in SCENARIOS[kind]}
    for row in reader:
        key = row["body"], row["scenario"]
        require(key in series and None not in row and None not in row.values(), f"{kind} row")
        ages = series[key]
        age = float(row["age_myr"])
        require(math.isfinite(age) and age >= 0 and (not ages or age > max(ages)), f"{key} ages")
        values = {f: float(row[f]) for f in fields}
        require(all(math.isfinite(v) and v >= 0
                    for f, v in values.items()), f"{key} invalid quantity")
        ages[age] = values
    for key, ages in series.items():
        start, end = (100, 4570) if kind == "solar" else (0, 4500)
        require(ages and min(ages) == start and max(ages) == end and
                all(age in ages for age in PROTOCOL["ages_myr"]), f"{key} coverage")
        grid = range(start, end + 1, 10) if kind == "solar" else (0, 100, 500, 1000, 2000, 3000, 4000, 4500)
        require(list(ages) == list(grid), f"{key} missing sample")
        if kind == "solar":
            check_water(key, ages)
        else:
            check_ice(key, ages)
    return series


def check_water(key, ages):
    first = next(iter(ages.values()))
    require(first["xuv_dose_j_m2"] == 0 and first["lost_water_kg"] == 0 and
            first["initial_water_kg"] > 0 and first["radius_m"] > 0, f"{key} initial state")
    previous = first
    for age, v in ages.items():
        require(v["initial_water_kg"] == first["initial_water_kg"] and
                v["radius_m"] == first["radius_m"], f"{key} changing inputs")
        require(math.isclose(v["water_kg"] + v["lost_water_kg"], v["initial_water_kg"], rel_tol=1e-8)
                and math.isclose(v["oxygen_left_kg"] + v["escaped_h_kg"], v["lost_water_kg"],
                                 rel_tol=1e-8), f"{key} mass closure")
        require(v["water_kg"] <= previous["water_kg"] and
                v["lost_water_kg"] >= previous["lost_water_kg"] and
                v["xuv_dose_j_m2"] >= previous["xuv_dose_j_m2"], f"{key} nonmonotone")
        require(v["hydrogen_fraction"] <= 1 and v["exhausted_myr"] <= age and
                (v["exhausted_myr"] > 0) == (v["water_kg"] == 0),
                f"{key} exhaustion")
        previous = v


def check_ice(key, ages):
    active = next(iter(ages.values()))["active_km"]
    for v in ages.values():
        require(active > 0 and v["active_km"] == active and
                all(v[f] <= active for f in ("enhanced_ice_km", "half_k_ice_km", "double_k_ice_km")) and
                math.isclose(v["ice_km"] + v["liquid_km"], active, rel_tol=1e-8),
                f"{key} ice and melt depth")


def quantity(values, field):
    if field.endswith("_gel_m"):
        # Equivalent global water layer, not a local ocean depth.
        return values[field.removesuffix("_gel_m") + "_kg"] / (1000 * 4 * math.pi * values["radius_m"]**2)
    return values[field]


def compare(value, spec):
    if "reference" in spec:
        return "context"
    if "above" in spec:
        return "positive" if value > spec["above"] else "depleted"
    if value < spec["min"]:
        return "below"
    if "max" not in spec:
        return "at least"
    return "above" if value > spec["max"] else "within"


def comparisons(series):
    for spec in PROTOCOL["screens"] + PROTOCOL["context"]:
        for (body, case), rows in series.items():
            if body != spec["body"]:
                continue
            age = min(rows) if spec["field"].startswith("initial_") else max(rows)
            x = quantity(rows[age], spec["field"])
            yield (body, case, "follow-up" if case in EXTRA else "original", age, spec["field"], spec["unit"], format(x, ".12g"),
                   *(spec.get(k, "") for k in ("min", "max", "above", "reference")),
                   compare(x, spec), spec["meaning"], spec["source"])


def report(series):
    ages = PROTOCOL["ages_myr"]
    lines = ["# Solar System histories", "",
             "All scenarios share reporting ages in Myr. Solar age and each nominal moon age are distinct clocks.",
             "Solar forcing starts at 100 Myr. The final water budget is at 4570 Myr.",
             "An asterisk marks follow-up calculations proposed after the first seven solar cases.",
             "The moon models end at 4500 Myr. A liquid equivalent does not establish an ocean.", "",
             "See [solar.csv](solar.csv), [ice.csv](ice.csv) and [comparisons.csv](comparisons.csv) for the numerical series, units, estimates and sources.", "",
             "## Evolution across scenarios", ""]
    for kind, field, title in (("solar", "water_gel_m", "Remaining water, m global equivalent"),
                               ("ice", "ice_km", "Conductive ice, km")):
        lines += [f"### {title}", "",
                  "| Body | Scenario | " + " | ".join(f"{a} Myr" for a in ages) + " |",
                  "| --- | --- |" + " ---: |" * len(ages)]
        for body in WORLDS[kind]:
            for case in SCENARIOS[kind]:
                rows = series[body, case]
                values = " | ".join(f"{quantity(rows[a], field):.5g}" for a in ages)
                label = case + " \\*" if case in EXTRA else case
                lines.append(f"| {body} | {label} | {values} |")
        lines.append("")
    lines += ["### Forcing and cumulative exposure at Earth", "",
              "Each cell lists XUV irradiance in W/m² and accumulated dose in J/m² since 100 Myr.", "",
              "| Solar track | " + " | ".join(f"{a} Myr" for a in ages) + " |",
              "| --- |" + " ---: |" * len(ages)]
    for case in ("slow", "median", "fast", *EXTRA[1:]):
        rows = series["earth", case]
        values = " | ".join(f"{rows[a]['xuv_w_m2']:.4g} / {rows[a]['xuv_dose_j_m2']:.4g}" for a in ages)
        label = case + " \\*" if case in EXTRA else case
        lines.append(f"| {label} | {values} |")
    lines += ["", "### Heat balance and sensitivity at 4500 Myr", "",
              "Heating and losses in GW. Each sensitivity varies one parameter at a time.",
              "The last four columns give ice-equivalent depths in km within the modelled layer.", "",
              "| Body | Scenario | Tides | Decay | Loss | Base | 3× transport | ½ tidal factor | 2× tidal factor |",
              "| --- | --- |" + " ---: |" * 7]
    for body in WORLDS["ice"]:
        for case in SCENARIOS["ice"]:
            v = series[body, case][4500]
            fs = ("tidal_gw", "radiogenic_gw", "loss_gw", "ice_km",
                  "enhanced_ice_km", "half_k_ice_km", "double_k_ice_km")
            values = " | ".join(f"{v[f]:.5g}" for f in fs)
            lines.append(f"| {body} | {case} | {values} |")
    lines += ["", "## Present-day comparisons", "",
              "Original scenarios and follow-ups appear separately. Spans carry no probability weights.",
              "The tests use the CSV values before display rounding. Matching a floor is a necessary condition only.", "",
              "| Body | Reference | Model span | Scenarios by result |",
              "| --- | --- | ---: | --- |"]
    rows_to_show = [(s, False) for s in PROTOCOL["screens"]]
    rows_to_show.extend((s, True) for s in PROTOCOL["screens"] if s["body"] in WORLDS["solar"])
    for spec, follow_up in rows_to_show:
        body = spec["body"]
        vals = [(case, quantity(rows[max(rows)], spec["field"]))
                for (b, case), rows in series.items() if b == body and (case in EXTRA) == follow_up]
        outcomes = {}
        for case, x in vals:
            outcomes.setdefault(compare(x, spec), []).append(case)
        summary = " · ".join(f"{status} ({', '.join(cases)})" for status, cases in outcomes.items())
        vs = [x for _, x in vals]
        bound = (f"> {spec['above']}" if "above" in spec else
                 f"{spec['min']}–{spec['max']}" if "max" in spec else f"≥ {spec['min']:.5g}")
        reference = f"[{bound} {spec['unit']}]({spec['source']})"
        label = body + " \\*" if follow_up else body
        lines.append(f"| {label} | {reference} | {min(vs):.5g}–{max(vs):.5g} | {summary} |")
    lines += ["", *(f"- **{s['body']}**. {s['meaning']}." for s in PROTOCOL["screens"]),
              "", "The isotope and MAVEN estimates in the CSV are context only. They refer to different reservoirs, escape channels or epochs."]
    return "\n".join(lines) + "\n"


def reproduce(mode0, mode1):
    series, output = {}, {}
    for exe in (mode0, mode1):
        subprocess.run([exe, "--verify"], check=True)
    for kind in WORLDS:
        a, b = [subprocess.check_output([exe, "--" + kind]) for exe in (mode0, mode1)]
        require(a == b, f"{kind} differs between numeric modes")
        text = a.decode("ascii").replace("\r\n", "\n")
        series.update(parse(kind, text))
        output[kind + ".csv"] = text
    csvfile = io.StringIO()
    writer = csv.writer(csvfile, lineterminator="\n")
    writer.writerow("body scenario series age_myr field unit value min max above reference result meaning source".split())
    writer.writerows(comparisons(series))
    output["comparisons.csv"] = csvfile.getvalue()
    output["README.md"] = report(series)
    return output


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode0", type=Path)
    parser.add_argument("mode1", type=Path)
    parser.add_argument("--out", type=Path, required=True, help="new directory for the four report files")
    args = parser.parse_args()
    if args.out.exists() or args.out.is_symlink():
        parser.error("Choose a new report directory")
    output = reproduce(args.mode0.resolve(), args.mode1.resolve())
    args.out.mkdir(parents=True, exist_ok=False)
    for name, text in output.items():
        (args.out / name).write_bytes(text.encode("utf-8"))
    print("Both modes agree. Wrote the histories, comparisons and scenario tables.")


if __name__ == "__main__":
    try:
        main()
    except OSError as exc:
        raise SystemExit(f"Report I/O failed (errno {exc.errno}). Check the binaries and output directory.") from None
    except subprocess.CalledProcessError as exc:
        raise SystemExit(f"Native history run failed (exit {exc.returncode}).") from None
    except ValueError as exc:
        raise SystemExit(f"Invalid history data. {exc}") from None
