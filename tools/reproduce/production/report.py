"""Reproduce the conditional S7 food and oxygen budgets from the pinned S6 archive."""
import argparse
import csv
import hashlib
import importlib.util
import io
import itertools
import json
import math
from pathlib import Path
import subprocess


HERE = Path(__file__).resolve().parent
P = json.loads((HERE / "protocol.json").read_text(encoding="utf-8"))
INPUT, GRID = P["input"], P["grid"]
ARCHIVE = HERE.parents[2] / INPUT["file"]
FIELDS = ("source column depth_m endpoint nutrient_scale light_fraction mass_g background_go2_m2_day "
          "photons_m2_s photon_limit_gc_m2_day standing_gc_m2 gross_gc_m2_day respiration_gc_m2_day "
          "net_gc_m2_day plant_go2_m2_day reserve_gc_m2_day sustainable_gc_m2 available_gc_m2_day "
          "food_gc_m2 ration_gc_day animal_go2_day food_limit_m2 oxygen_limit_m2 density_m2 "
          "eaten_gc_m2_day used_go2_m2_day balance_go2_m2_day end_go2_m2 deficit_go2_m2 vented_go2_m2").split()


def require(ok, message):
    if not ok:
        raise ValueError(message)


def close(x, y):
    return math.isclose(x, y, rel_tol=P["checks"]["relative"], abs_tol=P["checks"]["absolute"])


def patches():
    return itertools.product(INPUT["sources"], INPUT["columns"], INPUT["depths_m"])


def read_light(raw):
    # Reuse the S6 schema, source comparison and optical energy checks.
    spec = importlib.util.spec_from_file_location("s6_report", HERE.parent / "absorption" / "report.py")
    s6 = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(s6)
    require(hashlib.sha256(raw.encode()).hexdigest() == INPUT["sha256_lf"], "S6 archive changed")
    observations = s6.parse(raw)
    light = {}
    grid = INPUT["step_nm"], INPUT["angles"]
    for key in patches():
        row = observations[(grid, *key, INPUT["band"])]
        lo, hi = [row[name] for name in INPUT["endpoints"].values()]
        require(0 <= lo <= hi and math.isfinite(hi), "invalid S6 photon interval")
        light[key] = (lo, hi)
    return light


def encode(light):
    return "".join(f"{s} {c} {z} {lo} {hi}\n" for (s, c, z), (lo, hi) in light.items())


def check_budget(row):
    (_, _, _, _, _, _, mass, sink, photons, cap, stock, gross, respiration, net, oxygen, reserve,
     sustained, available, food, ration, cost, food_limit, oxygen_limit, density, eaten,
     used, balance, end, deficit, vented) = (row[k] for k in FIELDS)
    days = P["plants"]["replacement_days"]
    require(min(cap, stock, gross, respiration, reserve, sustained, available, food, food_limit,
                oxygen_limit, density, eaten, used, end, deficit, vented) >= 0, "negative stock or flux")
    require(close(cap, photons * 86400 * 12 / (8 * 6.02214076e23)) and gross <= cap
            and close(net, gross - respiration) and close(oxygen, net * 32/12), "plant budget")
    require(close(reserve, stock/days) and close(sustained, max(net, 0)*days)
            and close(available, max(net-reserve, 0)) and close(food, available*days),
            "replacement or food pool")
    require(close(cost, math.exp(-5.43) * mass**.8 * 24 * .032)
            and close(ration, cost * 12/32 / P["animals"]["assimilation_fraction"]),
            "animal maintenance units")
    a = P["animals"]
    duration, initial, floor = a["duration_days"], a["initial_g_o2_m2"], a["reserve_g_o2_m2"]
    require(close(food_limit, available/ration)
            and close(oxygen_limit, max(0, oxygen-sink+(initial-floor)/duration)/cost)
            and close(density, min(food_limit, oxygen_limit)), "maintenance ceiling")
    require(close(eaten, density*ration) and close(used, density*cost)
            and close(balance, oxygen-sink-used), "animal budget")
    remaining = initial + balance*duration
    require(close(end, max(0, min(initial, remaining))) and close(deficit, max(0, floor-remaining))
            and close(vented, max(0, remaining-initial)), "oxygen stock and residual")
    require(density == 0 or end >= floor - 1e-9, "reserve violation")


def parse(raw, light):
    reader = csv.reader(io.StringIO(raw))
    require(next(reader, []) == FIELDS, "unknown production schema")
    rows = {}
    for key in patches():
        for i, endpoint in enumerate(INPUT["endpoints"]):
            for nutrient, fraction, mass, sink in itertools.product(*GRID.values()):
                fields = next(reader, [])
                require(len(fields) == len(FIELDS), "missing or truncated observation")
                row = {k: v if k in ("source", "column", "endpoint") else float(v)
                       for k, v in zip(FIELDS, fields)}
                index = (*key, endpoint, nutrient, fraction, mass, sink)
                require(tuple(row[k] for k in FIELDS[:8]) == index, "wrong grid order or labels")
                require(all(math.isfinite(row[k]) for k in FIELDS[8:]), "non-finite output")
                require(row["photons_m2_s"] == light[key][i], "photon transfer mismatch")
                check_budget(row)
                rows[index] = row
    require(next(reader, None) is None and len(rows) == P["checks"]["expected_rows"], "extra data")
    for idx, row in rows.items():
        src, col, z, endpoint, nutrient, fraction, mass, sink = idx
        # The response is monotone in PAR and saturating. With equal daily
        # photons an uninterrupted flux cannot produce less than the pulsed one.
        for comparison in ((src, col, z, "upper", nutrient, fraction, mass, sink),
                           (src, col, z, endpoint, 1, fraction, mass, sink),
                           (src, col, z, endpoint, nutrient, 1, mass, sink),
                           (src, col, z, endpoint, nutrient, fraction, mass, 0)):
            for field in ("gross_gc_m2_day", "available_gc_m2_day", "density_m2"):
                require(row[field] <= rows[comparison][field] + 1e-10, "non-monotone sensitivity")
        if light[src, col, z][0] == light[src, col, z][1]:
            other = rows[src, col, z, "upper", nutrient, fraction, mass, sink]
            require(all(other[k] == row[k] for k in FIELDS[8:]), "transparent endpoint mismatch")
    return rows


def outcomes(rows):
    counts = dict(total=len(rows), positive_food=0, positive_oxygen=0, positive_tie=0,
                  zero=0, unresolved_lower=0, positive_upper=0, zero_despite_food=0)
    for key, row in rows.items():
        food, oxygen = row["food_limit_m2"], row["oxygen_limit_m2"]
        if row["density_m2"] > 0:
            limit = "tie" if close(food, oxygen) else "food" if food < oxygen else "oxygen"
            counts["positive_" + limit] += 1
        else:
            counts["zero"] += 1
            counts["zero_despite_food"] += food > 0
            upper = rows[(*key[:3], "upper", *key[4:])]
            if row["photons_m2_s"] < upper["photons_m2_s"]:
                counts["unresolved_lower"] += 1
                counts["positive_upper"] += upper["density_m2"] > 0
    return counts


def report(rows):
    lines = []
    put = lines.append

    def record(*cells):
        put("| " + " | ".join(map(str, cells)) + " |")

    def header(*cells):
        put("")
        record(*cells)
        record(*["---"] * len(cells))

    def case(src, col="ozone300", z=1, endpoint="resolved", nutrient=1, fraction=1, mass=10, sink=0):
        return rows[src, col, z, endpoint, nutrient, fraction, mass, sink]

    def value(x):
        return f"{x:.5g}"

    put("# S7 · From light to food and oxygen")
    put("")
    put("[Methods and sources](../production.md) · [Input light](../absorption/README.md) · "
        "[Protocol](../../tools/reproduce/production/protocol.json) · [All scenarios](scan.csv)")
    put("")
    put("These are **maintenance ceilings for hypothetical resting animals** in isolated test patches. "
        "Each depth receives the full S6 photon budget at that depth. Never add the rows or depths. "
        "The model assumes liquid water and ignores UV injury. At Miller 99.17% of power was outside "
        "the S6 transfer range. None of the counts establishes that these environments support life.")
    put("")
    put("## One metre with 300 DU of ozone alone")
    put("")
    put("Each pair has the same 400–700 nm photons per model day. Constant light and twice the "
        "intensity for half the day test photosynthetic saturation. These are imposed illumination "
        "schedules, independent of the planet's rotation. Nutrient capacity is 100%, body mass is "
        "10 g, and the background oxygen sink is zero.")
    header("Source", "Light hours", "PAR photons/m²/s (mean)", "Gross C", "Net C", "Food C", "Net O₂",
           "Food ceiling", "O₂ ceiling", "Joint ceiling")
    for src, f in itertools.product(INPUT["sources"], (1, .5)):
        r = case(src, fraction=f)
        record(src, int(24*f), *(value(r[k]) for k in
               ("photons_m2_s", "gross_gc_m2_day", "net_gc_m2_day", "available_gc_m2_day",
                "plant_go2_m2_day", "food_limit_m2", "oxygen_limit_m2", "density_m2")))
    put("")
    put("Daily flows are grams of C or O₂ per m². Ceilings are individuals per m². "
        "The initial plant stock is 1 g C/m², with daily replacement of 0.1 g C/m² reserved "
        "before allocating food. The next table converts the two flows to separate ten-day equivalents.")
    header("Source", "Replacement equivalent (g C/m²)", "Available food equivalent (g C/m²)",
           "O₂ used (g/m²/day)", "Final O₂ (g/m³)", "Vented (g O₂/m²/year)")
    for src in INPUT["sources"]:
        r = case(src)
        record(src, *(value(r[k]) for k in ("sustainable_gc_m2", "food_gc_m2", "used_go2_m2_day",
                                            "end_go2_m2", "vented_go2_m2")))
    put("")
    put("## Depth comparison")
    put("")
    put("Joint ceiling per m² with constant light and the same reference assumptions. "
        "A range propagates the two PAR endpoints. A zero lower limit under incomplete oxygen "
        "opacity does not establish darkness. Depth 0 means just beneath the water surface.")
    header("Source", "Gas column", *(f"{z} m" for z in INPUT["depths_m"]))
    for src, col in itertools.product(INPUT["sources"], INPUT["columns"]):
        def interval(depth):
            lo = case(src, col, depth)["density_m2"]
            hi = case(src, col, depth, "upper")["density_m2"]
            return value(lo) if lo == hi else f"{value(lo)}–{value(hi)}"
        record(src, col, *(interval(z) for z in INPUT["depths_m"]))
    put("")
    put("## Sensitivity at one metre on the near orbit")
    put("")
    put("Ozone alone at 300 DU. The last two columns give joint ceilings per m² for different "
        "resting masses. The food and oxygen columns give the individual limits for 10 g animals.")
    header("Capacity", "Light hours", "Sink (g O₂/m²/day)", "Food limit", "O₂ limit", "10 g", "100 g")
    for n, f, sink in itertools.product(GRID["nutrient_scale"], GRID["light_fraction"],
                                      GRID["background_g_o2_m2_day"]):
        a, b = [case("near", nutrient=n, fraction=f, mass=m, sink=sink) for m in GRID["animal_mass_g"]]
        record(f"{n:.0%}", int(24*f), sink, *map(value, (a["food_limit_m2"], a["oxygen_limit_m2"],
                                                       a["density_m2"], b["density_m2"])))
    put("")
    put("## Which resource sets the ceiling?")
    put("")
    c = outcomes(rows)
    put(f"Of {c['total']} rows, {c['positive_food']} have positive food-limited density, "
        f"{c['positive_oxygen']} have positive oxygen-limited density and {c['positive_tie']} "
        f"have a positive tie. Of {c['zero']} zero rows, {c['unresolved_lower']} represent the "
        f"lower light endpoint where the S6 data are incomplete. In {c['positive_upper']} of those "
        f"cases the upper endpoint supports a positive ceiling. In the other "
        f"{c['unresolved_lower']-c['positive_upper']} the ceiling remains zero at both endpoints.")
    put("")
    put(f"The remaining {c['zero_despite_food']} zero rows have food but cannot meet the oxygen "
        "reserve for 365 days. Under quarter capacity and half-day light the additional sediment "
        "demand alone exhausts the usable oxygen budget. The separate synthetic oxygen-limited "
        "control in [the animal tests](../../tools/reproduce/production/Animals.h) is outside the grid.")
    put("")
    put("Both endpoints are kept even when equal. Counts describe rows of a deliberately selected "
        "grid and cannot be interpreted as probabilities. The food ceiling assumes all available "
        "food is consumed at the specified assimilation efficiency. No population dynamics, growth, "
        "competition, diel oxygen minima or habitat suitability are inferred.")
    return "\n".join(lines) + "\n"


def reproduce(a, b, verify=True):
    light = read_light(ARCHIVE.read_text(encoding="utf-8"))

    def run(binary):
        if verify:
            subprocess.run([binary, "--verify"], check=True, capture_output=True)
        return subprocess.check_output([binary, "--scan"], input=encode(light),
                                       text=True, stderr=subprocess.PIPE)

    raw = run(a)
    require(raw == run(b), "numeric modes differ")
    rows = parse(raw, light)
    return {"scan.csv": raw, "README.md": report(rows)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode0", type=Path)
    parser.add_argument("mode1", type=Path)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    if args.out.exists():
        parser.error("Choose a new report directory")
    try:
        files = reproduce(args.mode0.resolve(), args.mode1.resolve())
        args.out.mkdir(parents=True)
        for name, data in files.items():
            (args.out / name).write_bytes(data.encode("utf-8"))
    except (OSError, subprocess.SubprocessError):
        parser.error("Cannot run native checks or write a new report")
    except ValueError as exc:
        parser.error(str(exc))
    print("Both modes agree. Wrote production budgets and report.")


if __name__ == "__main__":
    main()
