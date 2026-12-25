"""Verify the frozen S5 Kerr grid and report all controls, including failures."""
import argparse
import csv
import io
import json
import math
from pathlib import Path
import subprocess


P = json.loads(Path(__file__).with_name("protocol.json").read_text(encoding="utf-8"))
C = P["comparisons"]
FIELDS = ("spin_deficit r kind mass_solar horizon isco roche_radius gravity_m_s2 stable tide_safe "
          "dt_dtau period_far_s tides_m_s2 far_years_per_local_hour local_years_per_far_gyr "
          "mean_w_m2 incident_w_m2 black_k albedo30_k uv_w_m2 par_photons_m2_s hot_k "
          "sky_fraction short_w_m2").split()
SKY = FIELDS[15:]


def require(ok, message):
    if not ok:
        raise ValueError(message)


def radii():
    for i in range(97):
        yield "log", 1 + 9 * 10 ** (-i / 16)
    for j in range(40, 96):
        yield "near", 1 + j * 1e-5
    yield "isco", None
    yield "inner", C["miller"]["r"]
    yield "ship", C["ship"]["r"]


def check(row, first):
    r, d = row["r"], row["spin_deficit"]
    close = math.isclose
    require(close(row["horizon"], 1 + math.sqrt(d * (2 - d)), rel_tol=1e-13)
            and row["horizon"] < row["isco"] <= 6.000000001, "horizon or ISCO")
    require(row["stable"] == (r > row["isco"]), "stability flag")
    require(row["roche_radius"] > 0 and row["gravity_m_s2"] > 0, "Earth parameters")
    if r < row["isco"]:
        require(not row["tide_safe"] and not any(k in row for k in FIELDS[10:]), "sub-ISCO data")
        return
    require(all(k in row for k in FIELDS[10:]), "incomplete orbit")
    require(row["tide_safe"] == (row["stable"] and row["tides_m_s2"] < row["gravity_m_s2"]),
            "tidal screen")
    ratio = row["mass_solar"] / first["mass_solar"]
    require(close(row["period_far_s"], ratio * first["period_far_s"])
            and close(row["tides_m_s2"] * ratio**2, first["tides_m_s2"])
            and row["dt_dtau"] == first["dt_dtau"]
            and all(row[k] == first[k] for k in SKY), "mass scaling")
    dt = row["dt_dtau"]
    require(dt > 1 and close(row["far_years_per_local_hour"] * 8766, dt)
            and close(row["local_years_per_far_gyr"] * dt, 1e9), "clock conversion")
    mean = row["mean_w_m2"]
    require(mean > 0 and close(4 * mean, row["incident_w_m2"])
            and close(5.670374419e-8 * row["black_k"]**4, mean)
            and close(5.670374419e-8 * row["albedo30_k"]**4, .7 * mean), "energy balance")
    # Each counted visible photon carries at least hc / 700 nm.
    visible_min = row["par_photons_m2_s"] * 6.62607015e-34 * 299792458 / 700e-9
    require(0 < row["sky_fraction"] <= 1 and row["hot_k"] >= row["black_k"]
            and visible_min + row["uv_w_m2"] + row["short_w_m2"] <= mean * 1.000001,
            "spectrum exceeds energy budget")


def parse(raw):
    reader = csv.reader(io.StringIO(raw))
    require(next(reader, []) == FIELDS, "unknown scan header")
    rows = []
    for d in P["spin_deficit"]:
        for kind, r in radii():
            for i, mass in enumerate(P["mass_solar"]):
                fields = next(reader, [])
                require(len(fields) == len(FIELDS) and fields[2] == kind, "missing or extra grid point")
                row = {k: float(v) for k, v in zip(FIELDS, fields) if k != "kind" and v}
                require(all(math.isfinite(x) and x >= 0 for x in row.values())
                        and all(k in row for k in FIELDS[:10] if k != "kind"), "invalid grid value")
                row["kind"] = kind
                radius = r if r is not None else row["isco"]
                require(row["spin_deficit"] == d and row["mass_solar"] == mass
                        and math.isclose(row["r"], radius, rel_tol=1e-14), "grid mismatch")
                if i == 0:
                    first = row
                check(row, first)
                rows.append(row)
    require(next(reader, None) is None, "trailing rows")
    return rows


def screen(row):
    return bool(row["tide_safe"] and 589 <= row["incident_w_m2"] <= 2611)


def controls(rows):
    sample = {(r["spin_deficit"], r["kind"]): r for r in rows if r["mass_solar"] == 1e8}
    table = io.StringIO()
    write = csv.writer(table, lineterminator="\n").writerow
    write(["case", "quantity", "computed", "reference", "relative_error", "tolerance", "within"])

    def compare(name, field, value, ref, tol):
        rel = abs(value / ref - 1)
        write([name, field, value, ref, rel, tol, int(rel <= tol)])

    for label, point in zip(("A", "B", "C"), C["bakala_at_isco"]):
        row = sample[point["deficit"], "isco"]
        compare(label, "isco_minus_one", row["r"] - 1, point["r"] - 1, C["radius_minus_one_rtol"])
        compare(label, "incident_w_m2", row["incident_w_m2"], point["incident_w_m2"], C["flux_rtol"])
    m = C["miller"]
    inner = sample[m["deficit"], "inner"]
    ship = sample[C["ship"]["deficit"], "ship"]
    compare("Miller", "incident_w_m2", inner["incident_w_m2"], m["incident_w_m2"], C["flux_rtol"])
    compare("Miller", "far_years_per_local_hour", inner["far_years_per_local_hour"],
            m["far_julian_years_per_local_hour"], C["miller_clock_rtol"])
    # The paper's approximate tidal radius in gravitational units scales as M^(-2/3).
    compare("Bakala", "mass_solar_at_roche_radius_one", inner["mass_solar"] * inner["roche_radius"]**1.5,
            C["tidal_mass_solar"], C["tidal_mass_rtol"])
    return table.getvalue(), inner, ship


def report(rows, table, inner, ship):
    def states(r):
        return [
            f"{r['r']:.9f}", f"{r['dt_dtau']:.6g}", f"{r['far_years_per_local_hour']:.6g}",
            f"{r['local_years_per_far_gyr']:.6g}", f"{r['tides_m_s2']/r['gravity_m_s2']:.4g}",
            f"{r['incident_w_m2']:.6g}", f"{r['black_k']:.4g}", f"{r['albedo30_k']:.4g}",
        ]

    lines = []
    put = lines.append

    def record(*columns):
        put("| " + " | ".join(map(str, columns)) + " |")

    def header(*columns):
        put("")
        record(*columns)
        record(*(["---"] * len(columns)))

    put("# S5 · Kerr survey")
    put("")
    put("[Methods and sources](../kerr.md) · [Frozen grid](../../tools/reproduce/kerr/protocol.json) · "
        "[All samples](scan.csv) · [Reference checks](comparisons.csv)")
    put("")
    put("## Two clocks")
    put("")
    put("Circular orbits about a 10⁸ M☉ hole with 1 − a* = 1.3 × 10⁻¹⁴. "
        "The Boyer–Lindquist coordinate r is in GM/c². It does not measure local distance. "
        "The ship is a separate clock. Tides and temperatures in both rows refer to an Earth analogue.")
    header("Orbit", "r", "dt/dτ", "Far yr / local h", "Local yr / far Gyr",
           "Stretch / g", "Φ (W/m²)", "T₀ (K)", "T₀.₃ (K)")
    record("Miller", *states(inner))
    record("Ship", *states(ship))
    put("")
    put("One hour at Miller corresponds to "
        f"{inner['far_years_per_local_hour']:.3f} Julian years at infinity or "
        f"{inner['dt_dtau']/ship['dt_dtau']/8766:.3f} years on the control orbit. "
        "The billion-year columns extrapolate fixed rates. They predict neither orbit lifetimes nor transit times.")
    put("")
    put("## Published controls")
    put("")
    put("A, B and C use the computed marginally stable orbits at the three published spin deficits. "
        "The radius comparison uses r − 1. The tidal mass comparison uses the paper's approximate radius.")
    header("Case", "Quantity", "Model", "Reference", "Error", "Limit", "Within")
    for item in csv.DictReader(io.StringIO(table)):
        record(item["case"], item["quantity"], f"{float(item['computed']):.6g}",
               f"{float(item['reference']):.6g}", f"{float(item['relative_error']):.2%}",
               f"{float(item['tolerance']):.0%}", "yes" if int(item["within"]) else "no")
    put("")
    put("## Radius scan")
    put("")
    put(f"{len(rows):,} samples include sub-ISCO positions with blank output and the marginal ISCO. "
        "The stable count is per mass. The next column counts stable samples within the paper's incident "
        "flux bracket 589–2611 W/m². The final four columns also require stretching below surface gravity.")
    header("1 − a*", "ISCO", "Stable", "In bracket", *(f"{mass:g} M☉" for mass in P["mass_solar"]))
    for d in P["spin_deficit"]:
        samples = [r for r in rows if r["spin_deficit"] == d]
        stable = [r for r in samples if r["stable"] and r["mass_solar"] == 1e8]
        record(f"{d:g}", f"{samples[0]['isco']:.9f}", len(stable),
               sum(589 <= r["incident_w_m2"] <= 2611 for r in stable),
               *(sum(screen(r) for r in samples if r["mass_solar"] == m) for m in P["mass_solar"]))
    put("")
    hits = [r for r in rows if screen(r)]
    put(f"**{len(hits)} samples pass the three screens.** The grid is nonuniform. "
        "Counts are neither probabilities nor continuous boundaries.")
    header("Mass (M☉)", "1 − a*", "Smallest sampled r", "Largest sampled r",
           "T₀ span (K)", "Local yr / far Gyr")
    for m in P["mass_solar"]:
        for d in P["spin_deficit"]:
            chosen = [r for r in hits if r["mass_solar"] == m and r["spin_deficit"] == d]
            if chosen:
                def span(key):
                    values = [r[key] for r in chosen]
                    return f"{min(values):.5g}–{max(values):.5g}"
                record(f"{m:g}", f"{d:g}", f"{min(r['r'] for r in chosen):.9f}",
                       f"{max(r['r'] for r in chosen):.9f}", span("black_k"), span("local_years_per_far_gyr"))
    put("")
    put("## Spectrum above the atmosphere")
    put("")
    put("Surface means, before reflection or attenuation. Φ is four times the surface mean. "
        "The photon count alone says nothing about usable light at the ground.")
    header("Orbit", "Φ/4 (W/m²)", "<100 nm (W/m²)", "100–400 nm (W/m²)",
           "400–700 nm (photons/m²/s)", "Peak sky T (K)")
    for name, row in [("Miller", inner), ("Ship", ship)] + [
            (label, next(r for r in rows if r["kind"] == "isco" and r["spin_deficit"] == point["deficit"]))
            for label, point in zip("ABC", C["bakala_at_isco"])]:
        record(name, *(f"{row[k]:.5g}" for k in ("mean_w_m2", "short_w_m2", "uv_w_m2",
                                                  "par_photons_m2_s", "hot_k")))
    put("")
    put("No accretion emission, stellar background, atmosphere, internal heat, fluid disruption, "
        "evolution or biology is modeled. These diagnostics cannot establish habitability.")
    return "\n".join(lines) + "\n"


def reproduce(a, b, verify=True):
    def run(binary):
        if verify:
            subprocess.run([binary, "--verify"], check=True, capture_output=True)
        return subprocess.check_output([binary, "--scan"], text=True, stderr=subprocess.PIPE)

    raw = run(a)
    require(raw == run(b), "numeric modes differ")
    rows = parse(raw)
    table, inner, ship = controls(rows)
    return {"scan.csv": raw, "comparisons.csv": table, "README.md": report(rows, table, inner, ship)}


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
    print("Both modes agree. Wrote the scan, comparisons and report.")


if __name__ == "__main__":
    main()
