"""Reproduce the S6 absorption budgets using the Python standard library."""
import argparse
import csv
import io
import itertools
import json
import math
from pathlib import Path
import subprocess


HERE = Path(__file__).resolve().parent
P = json.loads((HERE / "protocol.json").read_text(encoding="utf-8"))
CHECK = P["checks"]
COLS = P["columns"]
BANDS = P["bands_nm"]
DEPTHS = P["water_depth_m"]
SOURCES = P["sources"]
GRID = ((1, 32), (.5, 32), (.25, 16), (.25, 32))
FINE = GRID[-1]
PARTS = ("incoming gas unresolved_air reflected water unresolved_water passed surface "
         "surface_upper passed_upper").split()
LABELS = "source column oxygen_m2 ozone_du depth_m band step_nm angles".split()
WATTS = [p + "_w_m2" for p in PARTS]
PHOTONS = [p + "_photons_m2_s" for p in PARTS]


def require(ok, message):
    if not ok:
        raise ValueError(message)


def references():
    data = {"solar": {"mean_w_m2": SOURCES["solar"]["incident_w_m2"] / 4}}
    # Use S5 global means and photons from the same clock, not the literature estimate.
    with (HERE.parents[2] / "docs" / "kerr" / "scan.csv").open(encoding="utf-8") as file:
        for row in csv.DictReader(file):
            for name in ("near", "miller"):
                point = SOURCES[name]
                if (float(row["r"]) == point["r"] and float(row["spin_deficit"]) == point["deficit"]
                        and float(row["mass_solar"]) == 1e9):
                    data[name] = {k: float(row[k]) for k in
                                  ("mean_w_m2", "uv_w_m2", "short_w_m2", "par_photons_m2_s")}
    require(data.keys() == SOURCES.keys(), "missing S5 controls")
    return data


def budget(values, previous, col, band, depth):
    incoming, gas, missing, reflected, water, gap, passed, surface, top, upper = values
    tol = CHECK["balance_relative"] * incoming
    require(all(math.isfinite(x) and 0 <= x <= incoming + tol for x in values), "invalid budget")
    require(abs(sum(values[1:7]) - incoming) <= tol, "total balance")
    require(abs(surface + gas + missing - incoming) <= tol and abs(surface + missing - top) <= tol,
            "atmospheric balance")
    require(abs(sum(values[3:7]) - surface) <= tol and passed <= upper + tol
            and upper <= top + tol and upper <= passed + missing + gap + tol, "water balance")
    if band in ("short", "long"):
        require(missing == incoming and upper == incoming, "unsupported wavelengths")
    elif col == "bare":
        require(gas == missing == 0 and surface == incoming, "bare control")
    if not depth:
        require(water == gap == 0, "interface cannot absorb liquid path")
    else:
        require(all(previous[i] == values[i] for i in [0, 1, 2, 3, 7, 8])
                and passed <= previous[6] + tol and upper <= previous[9] + tol
                and water + tol >= previous[4], "inconsistent depth series")


def parse(raw):
    reader = csv.reader(io.StringIO(raw))
    require(next(reader, []) == LABELS + WATTS + PHOTONS, "unexpected header")
    rows = {}
    refs = references()
    for grid, source, col in itertools.product(GRID, SOURCES, COLS):
        previous = {}
        for depth, band in itertools.product(DEPTHS, BANDS):
            line = next(reader, [])
            require(len(line) == len(LABELS + WATTS + PHOTONS), "missing or truncated observation")
            require((line[0], line[1], line[5]) == (source, col, band)
                    and [float(line[i]) for i in (2, 3, 4, 6, 7)] == [*COLS[col], depth, *grid],
                    "unexpected source, column, band or resolution")
            values = line[len(LABELS):]
            if band != "par":
                require(not any(values[len(PARTS):]), "photons outside PAR")
                values = values[:len(PARTS)]
            state = list(map(float, values))
            for i in range(0, len(state), len(PARTS)):
                window = slice(i, i + len(PARTS))
                budget(state[window], previous.get(band, [])[window], col, band, depth)
            if band == "par":
                for energy, count in zip(state, state[len(PARTS):]):
                    # Very weak absorption can lose digits in the difference of two close fluxes.
                    tol = CHECK["balance_relative"] * state[0]
                    hc = 6.62607015e-34 * 299792458
                    require(count*hc/700e-9 - tol <= energy <= count*hc/400e-9 + tol,
                            "PAR energy per photon")
            previous[band] = state
            key = grid, source, col, depth, band
            rows[key] = dict(zip(WATTS + PHOTONS, state))
            require(state[0] == rows[grid, source, "bare", 0, band]["incoming_w_m2"],
                    "changing incident spectrum")
        power = {b: previous[b][0] for b in BANDS}
        actual = {"mean_w_m2": sum(power.values()), "short_w_m2": power["short"],
                  "uv_w_m2": sum(power[b] for b in ("uvc", "uvb", "uva")),
                  "par_photons_m2_s": previous["par"][len(PARTS)]}
        for key, ref in refs[source].items():
            require(math.isclose(actual[key], ref, rel_tol=CHECK["source_relative"]), "source drift")
    require(next(reader, None) is None, "trailing observations")
    return rows


def convergence(rows):
    text = io.StringIO()
    write = csv.writer(text, lineterminator="\n").writerow
    write(["source", "column", "band", "test", "max_fraction", "limit", "within", "field", "depth_m"])
    for src, col, band in itertools.product(SOURCES, COLS, BANDS):
        for label, coarse, fine in (("spectral", GRID[1], FINE), ("angular", GRID[2], FINE),
                                    ("initial", GRID[0], GRID[1])):
            changes = []
            for depth in DEPTHS:
                a, b = [rows[g, src, col, depth, band] for g in (coarse, fine)]
                for field in b:
                    denom = b[PHOTONS[0] if field in PHOTONS else WATTS[0]]
                    changes.append((abs(b[field] - a[field])/denom if denom else 0., field, depth))
            delta, field, depth = max(changes)
            tol = CHECK[label + "_max_fraction"] if label != "initial" else None
            write([src, col, band, label, delta, tol, int(delta <= tol) if tol else None, field, depth])
    return text.getvalue()


def report(rows, convergence_csv):
    lines = []
    put = lines.append

    def record(*cells):
        put("| " + " | ".join(map(str, cells)) + " |")

    def header(*cells):
        put("")
        record(*cells)
        record(*["---"] * len(cells))

    def fmt(x):
        return f"{x:.5g}"

    def uv(src, col, field, depth=0):
        return sum(rows[FINE, src, col, depth, band][field + "_w_m2"] for band in ("uvc", "uvb", "uva"))

    def par(src, col, field, depth=0):
        return rows[FINE, src, col, depth, "par"][field + "_photons_m2_s"]

    put("# S6 · Absorption through gas and water")
    put("")
    put("[Methods and sources](../absorption.md) · [Protocol](../../tools/reproduce/absorption/protocol.json) · "
        "[All resolutions](scan.csv) · [Convergence](convergence.csv)")
    put("")
    put("The solar control is a 5772 K black body. Near and Miller use the S5 Kerr sky at "
        "r = 1.00057 and 1.0000379, respectively. All inputs are global surface means.")
    header("Source", "Total W/m²", "<100 nm", "UV 100–400", "PAR 400–700", ">700 nm",
           "Outside model (%)", "PAR photons/m²/s")
    for src in SOURCES:
        q = {b: rows[FINE, src, "bare", 0, b]["incoming_w_m2"] for b in BANDS}
        total = sum(q.values())
        record(src, *map(fmt, [total, q["short"], uv(src, "bare", "incoming"), q["par"], q["long"],
                               100 * (q["short"] + q["long"]) / total, par(src, "bare", "incoming")]))
    put("")
    put("All wavelengths outside 100–700 nm remain unresolved. In particular, the shortwave component "
        "dominates at Miller. These results cannot give a complete underwater heat or radiation budget.")
    put("")
    put("## UV energy through one metre of pure water")
    put("")
    put("All columns are in W/m². The first six numerical columns sum to incident UV. Gas is the "
        "known absorption or its lower bound. Air gap and water gap retain the remaining energy where "
        "opacity is unknown. The final column also allows the missing gas opacity to be zero.")
    header("Source", "Column", "Gas", "Air gap", "Reflected", "Water", "Water gap", "At 1 m", "Upper at 1 m")
    for src, col in itertools.product(SOURCES, COLS):
        record(src, col, *(fmt(uv(src, col, k, 1)) for k in PARTS[1:7] + ["passed_upper"]))
    put("")
    put("## UV at the water surface")
    put("")
    put("These are upper bounds in W/m² on the air side, using the known absorbers. "
        "No atmosphere is assumed for bare. The ozone-only columns cover UVB and UVA fully.")
    header("Source", "Column", "100–280 nm", "280–315 nm", "315–400 nm", "Total resolved", "Total upper")
    for src, col in itertools.product(SOURCES, COLS):
        record(src, col, *(fmt(rows[FINE, src, col, 0, b]["surface_upper_w_m2"])
                           for b in ("uvc", "uvb", "uva")),
               fmt(uv(src, col, "surface")), fmt(uv(src, col, "surface_upper")))
    put("")
    put("## UV by depth")
    put("")
    put("Direct 100–400 nm power in W/m² below the interface. A range spans resolved and maximum "
        "transfer. A ≤ sign means the resolved term is negligible relative to the upper bound. "
        "Rounded endpoints can coincide after water absorbs the uncertain short wavelengths.")
    header("Source", "Column", *(f"{depth} m" for depth in DEPTHS))
    for src, col in itertools.product(SOURCES, COLS):
        def interval(depth):
            lo = uv(src, col, "passed", depth)
            hi = uv(src, col, "passed_upper", depth)
            if lo < 1e-8 * hi:
                return "≤ " + fmt(hi)
            return fmt(hi) if fmt(lo) == fmt(hi) else fmt(lo) + "–" + fmt(hi)
        record(src, col, *(interval(z) for z in DEPTHS))
    put("")
    put("## Visible photon flux by depth")
    put("")
    put("400–700 nm photons/(m² s). Surface is just above the interface, 0 m just below. "
        "A ≤ sign gives the upper limit where data are missing. The resolved part alone can be "
        "zero even if some photons could arrive.")
    header("Source", "Column", "Surface", *(f"{depth} m" for depth in DEPTHS))
    for src, col in itertools.product(SOURCES, COLS):
        def bound(field, depth):
            low = par(src, col, field, depth)
            high = par(src, col, field + "_upper", depth)
            return ("≤ " if high > low else "") + fmt(high)
        record(src, col, bound("surface", 0), *(bound("passed", d) for d in DEPTHS))
    put("")
    put("## Numerical checks")
    put("")
    put("Each difference uses the incident energy in its own band or incident PAR photon "
        "number as denominator. The first comparison is diagnostic only.")
    h = list(csv.DictReader(io.StringIO(convergence_csv)))
    header("Refinement", "Max fraction", "Limit", "Outside limit", "Largest change")
    for tag, name in (("initial", "1 → 0.5 nm"), ("spectral", "0.5 → 0.25 nm"),
                      ("angular", "16 → 32 nodes")):
        subset = [r for r in h if r["test"] == tag]
        peak = max(subset, key=lambda x: float(x["max_fraction"]))
        record(name, fmt(float(peak["max_fraction"])), peak["limit"] or "—",
               sum(x["within"] == "0" for x in subset) if peak["limit"] else "—",
               " / ".join(peak[k] for k in ("source", "column", "band", "field")))
    put("")
    put("These checks address numerical integration only. The gas columns, optical data, "
        "temperature and flat water surface are prescribed. No scattering, climate response, "
        "chemical evolution or biological dose is inferred.")
    return "\n".join(lines) + "\n"


def reproduce(a, b, verify=True):
    def run(binary):
        if verify:
            subprocess.run([binary, "--verify"], check=True, capture_output=True)
        return subprocess.check_output([binary, "--scan"], text=True, stderr=subprocess.PIPE)

    raw = run(a)
    require(raw == run(b), "numeric modes differ")
    rows = parse(raw)
    table = convergence(rows)
    return {"scan.csv": raw, "convergence.csv": table, "README.md": report(rows, table)}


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
    print("Both modes agree. Wrote absorption budgets, convergence and report.")


if __name__ == "__main__":
    main()
