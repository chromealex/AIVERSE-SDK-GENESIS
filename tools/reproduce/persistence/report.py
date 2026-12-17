"""Replay long-run patch experiments from the S6 and S7 archives."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import hashlib
import importlib.util
import io
import json
import math
from pathlib import Path
import subprocess


HERE = Path(__file__).resolve().parent
P = json.loads((HERE / "protocol.json").read_text(encoding="utf-8"))
DOCS = HERE.parents[2] / "docs"
DAYS = (1, 10, 30, 100, 365, 3650, 36500, 364635, 365000, 365001, 365010,
        365030, 365100, 365365, 401500, 547500, 730000)


def require(ok, message):
    if not ok:
        raise ValueError(message)


def controls():
    spec = importlib.util.spec_from_file_location("s7", HERE.parent / "production" / "report.py")
    s7 = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(s7)
    def get(folder, name):
        raw = (DOCS / folder / "scan.csv").read_text(encoding="utf-8")
        require(hashlib.sha256(raw.encode()).hexdigest() == P["inputs"][name + "_sha256_lf"],
                "source archive changed")
        return raw

    optical = get("absorption", "s6")
    # Reuse the full upstream schema checks and light transfer.
    production = s7.parse(get("production", "s7"), s7.read_light(optical))
    uv = {(r["source"], r["band"]): float(r["passed_w_m2"]) for r in csv.DictReader(io.StringIO(optical))
          if r["depth_m"] == "1" and r["column"] == "ozone300" and r["band"] in ("uva", "uvb")
          and r["step_nm"] == "0.25" and r["angles"] == "32"}
    data = {}
    for src in ("solar", "near", "miller"):
        half, steady = [production[src, "ozone300", 1, "resolved", 1, f, 10, 0] for f in (.5, 1)]
        data[src] = (half["photons_m2_s"], uv[src, "uva"], uv[src, "uvb"], half["standing_gc_m2"],
                     half["respiration_gc_m2_day"], half["gross_gc_m2_day"], steady["gross_gc_m2_day"])
    return data


def encode(data):
    return "".join(" ".join(map(str, v)) + "\n" for v in data.values())


HEADER = ("case steps_per_day day span_days par uva uvb s7_gross dic din dip algae detritus reducers "
          "small large born_small born_large died_small died_large cat_small cat_large turnovers_small "
          "turnovers_large extinct_small extinct_large damage_algae damage_small damage_large oxygen "
          "min_oxygen min_night min_last_day low_days mean_algae mean_small mean_large mean_oxygen "
          "fix_day respire_day recycle_day total_fix total_respire exchange error_c error_n error_p "
          "error_o2 recovery_algae recovery_small recovery_large").split()
MEANS = ("mean_algae", "mean_small", "mean_large", "mean_oxygen")
EXTRA = ("solar", "near", "miller", "steady", "single", "no_exchange", "shock")
RESOLUTIONS = (16, 32, 64)


def grid(extra):
    if extra:
        yield "solar_shield", 64
    for name in EXTRA if extra else P["scenarios"]:
        for steps in RESOLUTIONS if extra else P["time"]["steps_per_day"]:
            yield name, steps


def check_state(r, data, prev):
    name = r["case"]
    source = "solar" if name == "solar_shield" else name if name in data else "near"
    par, uva, uvb, _, _, gross, steady = data[source]
    initial = P["initial"]
    if name in ("shield", "solar_shield"):
        uva = uvb = 0.
    require([r[k] for k in ("par", "uva", "uvb", "s7_gross")] ==
            [par, uva, uvb, steady if name == "steady" else gross], "illumination drift")
    tol = P["checks"]["budget_abs_g"]

    def zero(x):
        require(abs(x) <= tol, "element, stock or flux budget")

    stocks = ("algae", "detritus", "reducers", "small", "large")
    require(min(r[k] for k in (*stocks, "dic", "din", "dip", "oxygen", "min_oxygen", *MEANS)) >= 0,
            "negative state")
    require(0 <= r["low_days"] <= r["span_days"] and
            r["min_oxygen"] <= r["min_last_day"] <= r["oxygen"] and
            (r["min_night"] == -1 if name == "steady" else r["min_oxygen"] <= r["min_night"]),
            "minimum or duration")
    require(r["min_oxygen"] < 5 or r["low_days"] == 0, "spurious low oxygen exposure")
    require(all(0 <= r["damage_" + k] <= 1 for k in ("algae", "small", "large")), "UV state")
    if uva == 0:
        require(not any(r["damage_" + k] for k in ("algae", "small", "large")), "shielded UV")
    if name == "no_exchange":
        zero(r["exchange"])
    initial_animals = list(initial["animal_gc"])
    if name in ("no_grazers", "single"):
        initial_animals[1] = 0
    if name == "no_grazers":
        initial_animals[0] = 0
    for stock, start in zip(("small", "large"), initial_animals):
        zero(start + r["born_"+stock] - r["died_"+stock] - r["cat_"+stock] - r[stock])
        extinct = r["extinct_"+stock]
        require((extinct == -1 and r[stock] > 0) or
                (0 <= extinct <= r["day"] and r[stock] == 0), "invalid disappearance")
        if not start:
            require(extinct == 0 and r["born_"+stock] == 0, "spontaneous colonization")
        for field in ("born_", "died_", "cat_", "turnovers_"):
            key = field + stock
            require(r[key] >= prev.get(key, 0), "decreasing cumulative flow")
    delta = (sum(r[k] for k in stocks) - sum(initial_animals) - initial["algae_gc"]
             - initial["detritus_gc"] - initial["reducers_gc"])
    dic, din, dip = initial["dissolved_g_cnp"]
    zero(r["dic"] - dic + delta)
    zero(r["din"] - din * (.1 if name == "low_n" else 1) + delta*16*14/(106*12))
    zero(r["dip"] - dip * (.1 if name == "low_p" else 1) + delta*31/(106*12))
    zero(r["oxygen"] - initial["oxygen_g"] - r["exchange"] - delta * 32/12)
    zero(r["total_fix"] - r["total_respire"] - delta)
    for k in ("error_c", "error_n", "error_p", "error_o2"):
        zero(r[k])
    for key in ("fix", "respire"):
        total = "total_" + key
        require(r[key+"_day"] >= 0, "negative metabolism")
        zero(r[total] - prev.get(total, 0) - r[key+"_day"] * r["span_days"])
    for group in ("algae", "small", "large"):
        t = r["recovery_" + group]
        if name != "shock" or r["day"] <= 365000:
            require(t == -1, "early recovery")
        else:
            require(t in (-1, -2) or 0 < t <= r["day"] - 365000, "recovery time")


def parse(raw, data, extra=False):
    reader = csv.reader(io.StringIO(raw))
    require(next(reader, []) == HEADER, "cycle schema")
    rows = {}
    for name, steps in grid(extra):
        prev = {}
        for day in DAYS:
            values = next(reader, [])
            require(len(values) == len(HEADER) and values[0] == name, "missing or extra case")
            r = {k: float(v) for k, v in zip(HEADER[1:], values[1:])}
            require(all(math.isfinite(x) for x in r.values()), "invalid sample")
            r["case"] = name
            require((r["steps_per_day"], r["day"], r["span_days"]) ==
                    (steps, day, day - prev.get("day", 0)), "wrong cycle window")
            check_state(r, data, prev)
            rows[name, steps, day] = prev = r
    require(next(reader, None) is None, "trailing cycle data")
    for (_, steps) in grid(extra):
        if ("shock", steps, 365000) in rows:
            before = rows["near", steps, 365000]
            pulse = rows["shock", steps, 365000]
            require(all(before[k] == pulse[k] for k in HEADER[1:]), "pre-pulse mismatch")
            after = rows["shock", steps, 365001]
            for group in ("algae", "small", "large"):
                require((after["recovery_" + group] == -2) == (before[group] == 0),
                        "absent at pulse")
    return rows


def refinement(rows):
    text = io.StringIO()
    write = csv.writer(text, lineterminator="\n").writerow
    write(["case", "coarse", "fine", *MEANS, "same_survivors", "within"])
    for name in P["scenarios"]:
        orders = (4, 8, *RESOLUTIONS) if name in EXTRA else (4, 8)
        for low, high in zip(orders, orders[1:]):
            a, b = [rows[name, steps, DAYS[-1]] for steps in (low, high)]
            error = [abs(a[k]-b[k])/max(P["checks"]["step_floor"], b[k]) for k in MEANS]
            same = all((a[k] > 0) == (b[k] > 0) for k in ("small", "large"))
            write([name, low, high, *error, int(same), int(same and max(error) <= P["checks"]["step_fraction"])])
    return text.getvalue()


def report(rows, convergence):
    put = []
    def record(*cells):
        put.append("| " + " | ".join(map(str, cells)) + " |")
    def header(*cells):
        put.append("")
        record(*cells)
        record(*["---"]*len(cells))
    def f(x):
        return f"{x:.5g}" if abs(x) > 1e-12 else "≈0" if x else "0"
    def fate(day):
        return "present" if day < 0 else "omitted" if not day else f(day/365)
    def recovery(day, scale=1):
        return "absent" if day == -2 else "not reached" if day < 0 else f(day/scale)
    put.extend(["# S8 · Daily light and long-run persistence", "",
                "[Methods](../persistence.md) · [Frozen grid](../../tools/reproduce/persistence/protocol.json) · "
                "[Original trajectories](scan.csv) · [Additional runs](refined.csv) · [Step comparisons](steps.csv)", "",
                "Each run covers **2,000 model years** of 365 local days. This is the chosen generation "
                "clock. Actual reproductive output is tracked separately. The samples are independent "
                "test patches at 1 m under an imposed 300 DU ozone column. These results cannot establish "
                "the habitability of a real planetary system.", "",
                "## Prespecified grid at eight steps per day", "",
                "Mean stocks cover the last 500 model years, in g C/m². The oxygen columns give the minimum "
                "over the full run and minimum during darkness, in mg/L. The last columns give the model "
                "year each grazer group fell below one animal equivalent per hectare."])
    header("Case", "Algae", "10 g", "100 g", "O₂ min", "Night min", "Days <5 mg/L", "10 g loss", "100 g loss")
    for name in P["scenarios"]:
        r = rows[name, 8, DAYS[-1]]
        spans = [rows[name, 8, day] for day in DAYS]
        low = min(a["min_night"] for a in spans)
        record(name, *(f(r[k]) for k in MEANS[:3]), f(min(a["min_oxygen"] for a in spans)),
               "no night" if low == -1 else f(low), f(sum(a["low_days"] for a in spans)),
               fate(r["extinct_small"]), fate(r["extinct_large"]))
    put.extend(["", "## Step sensitivity", "",
                "Relative changes use the finer mean with a floor of 0.001. The 5% screen applies to "
                "four long-run means and also requires matching survivor sets. Finer grids and the "
                "additional solar UV control were added after seeing the original results."])
    pairs = list(csv.DictReader(io.StringIO(convergence)))
    failures = [v["case"] for v in pairs if v["coarse"] == "4" and v["within"] == "0"]
    put.extend(["", "Cases outside the original step tolerance include " + ", ".join(failures) + ". "
                "The additional near-orbit calculations show how much the result changes with the time step."])
    header("Case", "4 → 8 change", "Mean at 16", "Mean at 32", "Mean at 64", "32 → 64 change", "Final screen")
    for name in failures:
        coarse, fine = [next(x for x in pairs if x["case"] == name and x["fine"] == str(n))
                        for n in (8,64)]
        record(name, f"{float(coarse['mean_small']):.2%}",
               *(f(rows[name,n,DAYS[-1]]["mean_small"]) for n in RESOLUTIONS),
               f"{float(fine['mean_small']):.2%}", "within" if int(fine["within"]) else "outside")
    put.extend(["", "Means and relative changes above refer to the 10 g group in g C/m². "
                "The final screen checks all four means and the survivor sets. It gives no error bound "
                "on disappearance or recovery times. The next table follows those times as the step shrinks."])
    header("Steps/day", "Near 10 g mean", "Solar 10 g loss (yr)", "Miller 10 g loss (yr)",
           "Algae recovery (days)", "10 g recovery (yr)", "100 g recovery (yr)")
    for nsteps in (4,8,*RESOLUTIONS):
        active, sun, miller, shock = [rows[name, nsteps, DAYS[-1]] for name in ("near","solar","miller","shock")]
        record(nsteps, f(active["mean_small"]), fate(sun["extinct_small"]), fate(miller["extinct_small"]),
               recovery(shock["recovery_algae"]), recovery(shock["recovery_small"],365),
               recovery(shock["recovery_large"],365))
    put.extend(["", "The pulse transfers 90% of algae and animal carbon to detritus immediately after "
                "year 1,000. Recovery means the first sampled return to 90% of that group's pre-pulse "
                "stock. The 100 g group was already absent.", "",
                "## Births and losses on the finer grid", "",
                "The next table uses 64 steps/day. Births and deaths are cumulative g C/m² allocated "
                "to offspring and lost by mortality. Turnover sums offspring carbon divided by parent "
                "carbon at each step. This is a replacement measure, independent of the model clock."])
    header("Case", "Group", "Born", "Died", "Tissue oxidized", "Turnovers", "Loss (yr)", "Final g C/m²")
    for name in (*EXTRA, "solar_shield"):
        r = rows[name,64,DAYS[-1]]
        for k in ("small","large"):
            record(name, k, *(f(r[t+"_"+k]) for t in ("born","died","cat","turnovers")),
                   fate(r["extinct_"+k]), f(r[k]))
    put.extend(["", "## First year and post-pulse states", "",
                "The first-year rows let us compare two solar runs at unchanged PAR, with and without "
                "the imposed UV response. The alternate solar run is a diagnostic. Damage is a dimensionless "
                "model variable. Oxygen is the minimum over the interval since the preceding sample."])
    header("Case", "Day", "Algae", "Detritus", "Reducers", "10 g", "100 g", "10 g damage", "O₂ min")
    for name, days in [("solar", DAYS[:5]), ("solar_shield", DAYS[:5]), ("near", DAYS[:5]),
                       ("shock", DAYS[8:15])]:
        for day in days:
            r = rows[name,64,day]
            record(name, day, *(f(r[k]) for k in ("algae","detritus","reducers","small","large",
                                                  "damage_small","min_oxygen")))
    put.extend(["", "The sunlight case in this experiment uses an ideal blackbody and an imposed "
                "unweighted UV response. It does not predict animal losses on Earth. The Miller "
                "calculation excludes the large unresolved shortwave input in S6. None of the runs "
                "simulates thermal balance, evolution, recolonization or individual genealogies."])
    return "\n".join(put) + "\n"


def reproduce(a, b, verify=True):
    data = controls()
    if verify:
        for binary in (a, b):
            subprocess.run([binary, "--verify"], check=True, capture_output=True)
    files, rows = {}, {}
    for mode, filename in (("--scan", "scan.csv"), ("--refine", "refined.csv")):
        def run(binary):
            return subprocess.check_output([binary, mode], input=encode(data),
                                           text=True, stderr=subprocess.PIPE)
        with ThreadPoolExecutor(max_workers=2) as pool:
            text, other = pool.map(run, (a, b))
        require(text == other, "numeric modes differ")
        files[filename] = text
        rows.update(parse(text, data, mode == "--refine"))
    files["steps.csv"] = refinement(rows)
    files["README.md"] = report(rows, files["steps.csv"])
    return files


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
    print("Both modes agree. Wrote patch trajectories, step comparisons and report.")


if __name__ == "__main__":
    main()
