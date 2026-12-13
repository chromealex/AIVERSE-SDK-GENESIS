"""Check both coordinator replays and separate the terms in the climate recurrence."""
import argparse
import csv
import io
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "docs/radiation-population.csv"


def read(rel):
    with (ROOT / rel).open() as f:
        return list(csv.DictReader(f))


def check(ok, *args):
    if not ok:
        raise ValueError(args)


def run(bridge, schema, source, feedback, exchange=250):
    settings = dict(seed=42, sourceRegion=source, iceFeedbackPermille=feedback,
                    interval=1, mapInterval=1)
    if schema == 21:
        settings["exchangePermille"] = exchange
    method = "--earth-ocean" if schema == 21 else "--earth-processes"
    data = json.loads(subprocess.check_output([bridge, json.dumps(settings), method]))
    cfg = data["settings"]
    check(data["schema"] == schema and all(cfg[k] == v for k, v in settings.items()),
          schema, settings)
    check(cfg["temperatureC"] == 15 and cfg["shortEvents"] == 1, "boundary conditions")
    rows = data["history"]
    check(len(rows) == 513 and data["elementBalance"], "history or conservation")
    return rows


def terms(rows):
    # For 15 C the constant part of target is +150 mK. Reconstruct the
    # state from tick zero, carrying both terms through the same relaxation.
    emission = greenhouse = truncation = 0.
    previous = 0
    for tick, row in enumerate(rows):
        p = row["planet"]
        check(tick == row["tick"] and not p["temperatureClipped"], tick, "time or clipping")
        e, g = p["emissionMilliK"], p["greenhouseMilliK"]
        target = 150+e+g
        if not tick:
            emission, greenhouse = e, g
            current = target
        else:
            emission = (3*emission+e)/4
            greenhouse = (3*greenhouse+g)/4
            current = previous+int((target-previous)/4)  # C++ truncates toward zero
            truncation = .75*truncation + current-(3*previous+target)/4
        check(current == p["climateMilliK"], tick, "recurrence")
        check(abs(150+emission+greenhouse+truncation-current) < 1e-6, tick, "decomposition")
        previous = current
    return emission, greenhouse, truncation, rows[-1]["temperatureMilliK"]-previous


def reconcile(rows, name, environment, ice):
    for t, r in enumerate(rows):
        q = environment[name, t]
        band = r["regional"]["oceanMilliK"][14]
        check(int(q["temp_mK"]) == band and int(q["observed"]) == r["planet"]["population"],
              name, t, "demography")
        if t:
            check(int(q["water"]) == r["processes"]["localWater"], name, t, "liquid")
        if name != "exchangeOff":
            c = ice[1000 if name == "base" else 0, t]
            check(int(c["meanMilliK"]) == r["temperatureMilliK"] and
                  int(c["region47MilliK"]) == band and int(c["population"]) == int(q["observed"]),
                  name, t, "ice benchmark")


def run_matrix(bridge):
    env = {(r["scenario"], int(r["tick"])): r
           for r in read("research/population-resolution/environment.csv")}
    ice = {(int(r["feedbackPermille"]), int(r["tick"])): r
           for r in read("research/planetary/ice-albedo/history.csv")}
    toa = {r["case"]: r for r in read("research/radiative-benchmark/toa.csv")}
    ceres = next(r for r in read("research/radiative-benchmark/ceres.csv")
                 if r["edition"] == "4.0" and r["sky"] == "all")
    output = []
    for source in (0, 47):
        for f in (0, 500, 1000):
            a = run(bridge, 20, source, f)
            b = run(bridge, 21, source, f)
            if source == 47 and f != 500:
                reconcile(b, "base" if f else "iceOff", env, ice)
            for x, y in zip(a, b):
                check(x["continents"]["map"] == y["continents"]["map"], "unmatched map")
                check(all(x["planet"][k] == y["planet"][k] for k in ("fluxPermille", "pressurePa")),
                      "unmatched star or pressure")
            diffs = [(x-y)/1000 for x, y in zip(terms(a), terms(b))]
            left, right = a[-1], b[-1]
            check(left["processes"]["source"] == right["processes"]["source"] == (source or 63),
                  "source selection changed")
            delta = (left["temperatureMilliK"]-right["temperatureMilliK"])/1000
            check(abs(sum(diffs)-delta) < 1e-8, "endpoint mismatch")
            row = dict(sourceRequest=source, iceFeedbackPermille=f)
            for schema, last in ((20, left), (21, right)):
                p = last["planet"]
                check(p["fluxPermille"] == 1000 and p["absorbedPermille"] == 1000-p["albedoUsed"],
                      "incident flux")
                sw = float(ceres["SWdown"])*p["albedoUsed"]/1000
                row[f"source{schema}"] = last["processes"]["source"]
                row[f"reflected{schema}_Wm2"] = f"{sw:.2f}"
                row[f"bias{schema}_Wm2"] = f"{sw-float(ceres['SWup']):.2f}"
                row[f"temperature{schema}_K"] = f'{last["temperatureMilliK"]/1000:.3f}'
                if schema == 21 and source == 47:
                    check(abs(sw-float(toa[f"earthOcean_{f}"]["SWup"])) < 1e-8, "CERES replay")
            row["delta20minus21_K"] = f"{delta:.3f}"
            for key, d in zip(("emission_K", "greenhouse_K", "truncation_K", "otherHeat_K"), diffs):
                row[key] = f"{d:.8f}"
            output.append(row)
    reconcile(run(bridge, 21, 47, 1000, 0), "exchangeOff", env, ice)
    terminals = read("research/population-resolution/rounding/terminal.csv")
    summary = read("research/population-resolution/summary.csv")
    for name in ("base", "iceOff", "exchangeOff"):
        key = "baseline42" if name == "base" else name+"42"
        end = next(row for row in terminals if row["id"] == key and row["scale"] == "1")
        s = next(row for row in summary if row["scenario"] == name and row["scale"] == "1")
        tick = int(end["tick"])
        local = env[name, tick]
        check(tick == int(s["first_zero"]) and int(env[name, tick-1]["observed"]) == int(end["N"])
              and int(local["observed"]) == int(end["floorN"]) == 0, name, "first zero")
        check(int(local["water"]) == int(s["water"]) and int(local["capacity"]) == int(end["K"])
              and int(local["supplied_paths"]) == int(s["supplied_paths"]), name, "habitat")
        check(1000*int(end["N"]) + int(end["deltaMilli"]) == int(end["carryOut"]),
              name, "last fractional balance")
    return output


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("build", type=Path)
    p.add_argument("--write", action="store_true")
    args = p.parse_args()
    saved = run_matrix(args.build.resolve()/"specimens0")
    check(saved == run_matrix(args.build.resolve()/"specimens1"), "numeric modes")
    buf = io.StringIO()
    writer = csv.DictWriter(buf, saved[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(saved)
    if args.write:
        OUT.write_bytes(buf.getvalue().encode())
    else:
        check(OUT.read_bytes() == buf.getvalue().encode(), "stored results")
    print(buf.getvalue(), end="")
