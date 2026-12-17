"""Replay a two-patch S9 study from the checked S8 trajectory archive."""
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
ROOT = HERE.parents[2]
P = json.loads((HERE / "protocol.json").read_text(encoding="utf-8"))
A = json.loads((HERE / "addendum.json").read_text(encoding="utf-8"))
CASES = P["cases"] + A["cases"]
STEPS = P["steps"] + [16, 32, 64, 128]
DAYS = P["days"]
HEADER = "case,steps,day,ppm,air_oxygen_delta,feedback_k,max_abs_k,algae,detritus,reducers,oxygen,min_o2,small_l,small_r,large_l,large_r,extinct,isolated,migrated,returns,eaten,reward,enzyme,gross,respired,diet_s_l,diet_s_r,diet_l_l,diet_l_r,hypoxia_s,hypoxia_l,compat_s,compat_l,flow_s,flow_l,error_c,error_n,error_p,error_o,mean_algae,mean_detritus,mean_reducers,mean_small_l,mean_small_r,mean_large_l,mean_large_r".split(",")
STOCKS = "algae detritus reducers small_l small_r large_l large_r".split()
INPUTS = ("par uva uvb dic din dip algae detritus reducers small large "
          "damage_algae damage_small damage_large oxygen").split()


def require(ok, message):
    if not ok:
        raise ValueError(message)


def inputs(raw=None):
    if raw is None:
        raw = (ROOT / P["input"]).read_text(encoding="utf-8")
    require(hashlib.sha256(raw.encode()).hexdigest() == P["sha256_lf"], "S8 input changed")
    spec = importlib.util.spec_from_file_location("s8", HERE.parent / "persistence" / "report.py")
    s8 = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(s8)
    rows = s8.parse(raw, s8.controls())
    return {src: rows[src, P["s8_steps"], P["s8_day"]] for src in P["sources"]}


def encode(data):
    return "".join(src + " " + " ".join(str(data[src][k]) for k in INPUTS) + "\n"
                   for src in P["sources"])


def extinct(r):
    return tuple(int(r[size+"_l"] + r[size+"_r"] == 0) for size in ("small", "large"))


def validate(name, r, source):
    require(all(r[k] >= 0 for k in STOCKS + ["oxygen", "min_o2", "gross", "respired",
                "migrated", "eaten", "reward", "enzyme"]), "negative stock or flux")
    require(r["extinct"] == sum(extinct(r)) and r["isolated"] in (0, 1, 2), "bad founder count")
    require(abs(r["feedback_k"]) <= r["max_abs_k"] and r["min_o2"] <= r["oxygen"], "bad extrema")
    require(all(0 <= r[k] <= 1.000000001 for k in HEADER[25:35]), "bad trait or compatibility")
    for k in STOCKS:
        v = r["mean_"+k]
        require(v >= 0 if r["day"] == DAYS[-1] else v == -1, "wrong averaging window")
    tol = P["checks"]["mass_g_m2"]
    require(max(abs(r["error_"+k]) for k in "cnpo") < tol, "budget closure")
    organic = sum(r[k] for k in STOCKS[:3]) + .5*sum(r[k] for k in STOCKS[3:])
    initial = sum(source[k] for k in ("algae", "detritus", "reducers", "small", "large"))
    net = r["gross"] - r["respired"]
    require(abs(organic-initial-net) < tol, "organic stock balance")
    require(abs(r["oxygen"]-source["oxygen"]+r["air_oxygen_delta"]-net*32/12) < tol,
            "oxygen balance")
    require(abs(r["reward"]-2*r["enzyme"]) < tol, "symbiotic transfer")
    if name == "no_symbiosis":
        require(r["reward"] == r["enzyme"] == 0, "service control")
    if name == "algae_only":
        require(r["eaten"] == r["reward"] == 0, "diet control")
    if name == "fixed_air":
        require(r["ppm"] == 280 and r["max_abs_k"] == 0, "fixed-air control")
    if name == "no_migration":
        require(r["returns"] == r["migrated"] == 0, "isolated control")


def parse(raw, data, extra=False):
    reader = csv.reader(io.StringIO(raw))
    require(next(reader, []) == HEADER, "feedback schema")
    rows = {}
    for case in CASES:
        source = data[case] if case in data else data["solar"]
        for n in STEPS[2:] if extra else STEPS[:2]:
            previous = (0, 0)
            for day in DAYS:
                values = next(reader, [])
                require(len(values) == len(HEADER) and values[0] == case, "missing or extra case")
                r = dict(zip(HEADER[1:], map(float, values[1:])))
                require(all(math.isfinite(x) for x in r.values()), "invalid sample")
                require((r["steps"], r["day"]) == (n, day), "wrong sample order")
                validate(case, r, source)
                require(all(x <= y for x, y in zip(previous, extinct(r))), "global recolonization")
                previous = extinct(r)
                rows[case, n, day] = r
    require(next(reader, None) is None, "trailing feedback data")
    return rows


def refinement(rows):
    out = io.StringIO()
    write = csv.writer(out, lineterminator="\n").writerow
    write("case coarse fine peak_stock_error peak_mean_error same_founders same_isolation within".split())
    for name in CASES:
        for lo, hi in zip(STEPS, STEPS[1:]):
            a, b = [rows[name, n, DAYS[-1]] for n in (lo, hi)]
            err, mean = [max(abs(a[p+k]-b[p+k]) for k in STOCKS) for p in ("", "mean_")]
            same = extinct(a) == extinct(b)
            isolation = a["isolated"] == b["isolated"]
            write([name, lo, hi, err, mean, int(same), int(isolation),
                   int(same and isolation and err <= P["checks"]["final_stock_g_m2"])])
    return out.getvalue()


def scores(rows, n, event, flip):
    # For each exposure return losses among the two low-trait and
    # the two high-trait founder placements. Keep both controls visible.
    day = 3650 if event == "warm" else 365
    suffix = "_flip" if flip else ""
    pairs = []
    for names in (("control", "swapped"), (event, event+"_swap")):
        x = extinct(rows[names[0]+suffix, n, day])
        y = extinct(rows[names[1]+suffix, n, day])
        losses = (x[0]+y[1], x[1]+y[0])
        pairs.append(losses[::-1] if flip and event == "dark" else losses)
    (a,b), (c,d) = pairs
    return a, b, c, d, ((c-a)-(d-b))/2


def report(rows, convergence):
    r = ["# S9 · Two patches with a shared atmosphere", "",
         "[Methods and limits](../climate-feedback.md) · [Registered grid](scan.csv) · "
         "[Refinement](refined.csv) · [Step comparisons](steps.csv)", "",
         "## End-Permian and K–Pg selectivity screens", "",
         "Each count is a global loss out of two placements, one per body size. "
         "Low and high refer to initial hypoxia tolerance for warming and detritus use for darkness. "
         "Subtract the matched control loss in each class, then subtract high from low. "
         "The registered criterion requires a strictly positive difference. "
         "The diet reversal is a separate sensitivity run.", "",
         "| Exposure | Diet reversed | Steps/day | Control low | Control high | Event low | Event high | Difference | Sign matches |",
         "|---|---|---:|---:|---:|---:|---:|---:|---|"]
    for event in ("warm", "dark"):
        for flip in (False, True):
            for n in (4,8,128):
                a,b,c,d,delta = scores(rows, n, event, flip)
                r.append(f"| {event} | {flip} | {n} | {a} | {b} | {c} | {d} | {delta:+.2f} | {delta>0} |")
    r += ["", "Warming and reduced oxygen remove both founders at both placements. "
          "The positive registered difference comes entirely from unequal control losses. "
          "It reverses with diet. Neither class is lost by the end of the dark year. "
          "Neither comparison gives robust historical selectivity.", "",
          "## Final state, 128 steps per local day", "",
          "Carbon stocks in g C/m², averaged over the two patches. The mean is over the final ten years. "
          "Returns count local recolonizations. Isolation counts living founders meeting the reversible "
          "criterion at the end. Air temperature here excludes imposed warming.", "",
          "| Case | Lost | Isolation | Returns | Small | Large | Mean small | CO₂ ppm | Peak absolute ΔK |",
          "|---|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for case in CASES:
        f=rows[case,128,DAYS[-1]]
        small, large, mean = [.5*(f[k+"_l"]+f[k+"_r"]) for k in ("small","large","mean_small")]
        r.append(f"| {case} | {f['extinct']:.0f} | {f['isolated']:.0f} | {f['returns']:.0f} | "
                 f"{small:.6f} | {large:.6f} | {mean:.6f} | {f['ppm']:.5f} | {f['max_abs_k']:.7f} |")
    r += ["", "## Step sensitivity", "",
          "Absolute differences in g C/m² across the seven final stocks and their ten-year means. "
          "The mean is diagnostic. The original threshold of 0.01 applies to final stocks.", "",
          "| Steps | Final misses / 20 | Largest error | Largest mean error | Different founder sets |",
          "|---|---:|---:|---:|---:|"]
    records=list(csv.DictReader(io.StringIO(convergence)))
    for a,b in zip(STEPS,STEPS[1:]):
        sub=[v for v in records if int(v["coarse"])==a]
        misses=sum(v["within"]=="0" for v in sub)
        changes=sum(v["same_founders"]=="0" for v in sub)
        peak, avg = [max(float(v[k]) for v in sub) for k in ("peak_stock_error","peak_mean_error")]
        r.append(f"| {a} → {b} | {misses} | {peak:.6g} | {avg:.6g} | {changes} |")
    residual = max(abs(v["error_"+k]) for v in rows.values() for k in "cnpo")
    r += ["", f"Maximum absolute C, N, P or O₂ residual across {len(rows)} saved states "
          f"is {residual:.3g} g/m². Both SDK modes give identical local CSV files.", ""]
    return "\n".join(r)


def reproduce(a, b, verify=True, refine=True):
    data = inputs()
    if verify:
        for binary in (a, b):
            subprocess.run([binary, "--verify"], check=True, capture_output=True)
    files, rows = {}, {}
    for mode, filename in (("--scan", "scan.csv"), ("--refine", "refined.csv")):
        if mode == "--refine" and not refine:
            return files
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
    print("Both modes agree. Wrote trajectories, step comparisons and report.")


if __name__ == "__main__":
    main()
