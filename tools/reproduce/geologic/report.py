"""Run the S12 regional holdout and 1 kyr to 1 Myr extinction experiments."""
import argparse
from collections import defaultdict
import csv
import hashlib
import io
import json
import math
from pathlib import Path
import statistics as stats
import subprocess

from fit import HERE, DOCS, check, csv_text, read, simulate

P = json.loads((HERE/"protocol.json").read_text())
DURATIONS = ("short", "nominal", "long")
EXTRA = ["no_erosion", "no_transport"]


def rows(text):
    for r in csv.DictReader(io.StringIO(text)):
        check(None not in r and None not in r.values(), "incomplete record")
        out = {}
        for k, s in r.items():
            if k in ("system", "event", "duration", "variant", "split", "model"):
                out[k] = s
            else:
                x = float(s)
                check(math.isfinite(x), "nonfinite value")
                out[k] = x
        yield out


def reference():
    targets = {r["id"]:float(r["target"]) for r in read(DOCS/"regions/residuals.csv")
               if r["domain"] == "global_32" and r["alternative"] == "no_light"}
    pairs = {(r["event"],r["variant"],r["forced"]):int(r["alive"])
             for r in read(DOCS/"systems/solar.csv") if r["generation"] == "12"}
    return targets, {(e,v):(pairs[e,v,"0"]-pairs[e,v,"1"])/256
                     for e in P["events"] for v in ("full","fixed")}


def summarize(series):
    targets, _ = reference()
    grouped = defaultdict(list)
    for r in rows(series):
        event, duration, n, v = key = tuple(r[k] for k in ("event","duration","blocks","variant"))
        path = grouped[key+(r["forced"],r["seed"])]
        check(n in P["steps"] and r["block"] == len(path)*n/4 and
              r["elapsed_years"] == 1+(r["years"]-1)*r["block"]/n, "time or phase")
        light = .01 if event == "kpg" and r["forced"] and not path else 1
        check(r["light"] == light and (r["forced"] or r["forcing_k"] == 0), "forcing")
        check(0 <= r["alive"] <= (path[-1]["alive"] if path else 256) and r["alive"].is_integer()
              and 0 <= r["diversity"] <= .5 and 0 <= r["clipped_fraction"] <= 1, "stock range")
        budget = r["assimilated_c"] - r["adaptation_c"] - r["other_loss_c"] - r["biomass_c"] + r["initial_c"]
        check(abs(budget) <= 1e-10*max(1,r["assimilated_c"]) and
              min(r[k] for k in ("assimilated_c","adaptation_c","other_loss_c","biomass_c")) >= 0,
              "consumer budget")
        check(math.isclose(r["air_kg"]+r["lost_kg"], r["initial_kg"], rel_tol=1e-12)
              and (v != "no_erosion" or r["lost_kg"] == 0)
              and (v != "no_cost" or r["adaptation_c"] == 0)
              and r["max_heat_residual_w_m2"] < 1e-8, "forcing budget")
        path.append(r)
    check(len(grouped)==1160 and all(len(s)==5 for s in grouped.values()), "incomplete runs")
    records = []
    for e in P["events"]:
        for duration in DURATIONS:
            for n in P["steps"]:
                variants = (P["variants"]+(EXTRA if duration=="nominal" else [])) if n==64 else ["full","fixed"]
                for v in variants:
                    pair = [[grouped[e,duration,n,v,f,seed][-1] for seed in P["seeds"]] for f in (0,1)]
                    values = [(a["alive"]-b["alive"])/256 for a,b in zip(*pair)]
                    loss = stats.fmean(values)
                    records.append((e,duration,pair[0][0]["years"],n,v,targets[e],
                                    *(stats.fmean(r["alive"] for r in side) for side in pair),
                                    loss,min(values),max(values),loss-targets[e],
                                    *(stats.fmean(r["biomass_c"] for r in side) for side in pair),
                                    *(stats.fmean(r[k] for r in pair[1]) for k in
                                      ("adaptation_c","assimilated_c","diversity","clipped_fraction"))))
    return csv_text("event duration years blocks variant target control forced loss minimum maximum residual "
                    "baseline_c forced_c cost_c intake_c diversity clipped_fraction", records)


def reduction(files):
    table = list(rows(files["summary.csv"]))
    check(len(table)==145, "paired summaries")
    return {(r["event"],r["duration"],r["blocks"],r["variant"]): r for r in table}


def contrast(files, previous):
    current = reduction(files)
    before = reduction({"summary.csv":previous})
    return csv_text("event duration blocks variant early_loss final_loss difference",
                    [(*k, old["loss"], current[k]["loss"], current[k]["loss"]-old["loss"])
                     for k,old in before.items()])


def render(files):
    results = reduction(files)
    events = P["events"]
    targets, prior = reference()
    fit = next(rows(files["grid.csv"]))
    scores = list(rows(files["scores.csv"]))
    test = {r["model"]:r["mae_c"] for r in scores if r["split"]=="test"}
    verdict = "passed" if test["fitted"] < min(test["default"],test["median"]) else "missed"
    def score(v,d="nominal",n=64):
        return stats.fmean(abs(results[e,d,n,v]["residual"]) for e in events)
    def historical(v):
        return stats.fmean(abs(prior[e,v]-targets[e]) for e in events)
    verdict2 = "still has lower error" if score("fixed")<score("full") else "no longer has lower error"
    lines = ["# S12 · Geological crises on an evolving ocean","",
             "[Methods](../geologic.md) · [Climate and erosion](../geologic-climate.md) · "
             "[Consumers](../geologic-generations.md) · [Paired losses](summary.csv) · [Raw histories](series.csv)","",
             "## Held-out modern sea surface temperature","",
             f"Training selected transport {fit['transport']:.2f} and albedo {fit['albedo']:.2f}. "
             f"The five-band MAE comparison **{verdict}**. All errors are in °C. "
             "Bias is prediction minus observation. The S11 marine production MAE criterion remains missed.","",
             "| Split | Cells | Model | MAE | RMSE | Bias |","|---|---:|---|---:|---:|---:|"]
    for r in scores:
        lines.append(f"| {r['split']} | {int(r['n'])} | {r['model']} | {r['mae_c']:.3f} | "
                     f"{r['rmse_c']:.3f} | {r['bias_c']:+.3f} |")
    lines += ["","[All 35 training scores](grid.csv) · [Cell residuals](residuals.csv) · [Score table](scores.csv)","",
              "## Matched trials","",
              "Survivor counts are four-seed means out of 256 at the end of the source window. "
              "Loss is control minus forced survivors divided by 256. The range spans the four "
              "seeds. It does not account for uncertainty in geological conditions or model structure.","",
              "| Event | kyr | Control | Forced | Loss | Seed range | Fixed loss | Fossil fraction |",
              "|---|---:|---:|---:|---:|---:|---:|---:|"]
    for e in events:
        a,b = (results[e,"nominal",64,v] for v in ("full","fixed"))
        lines.append(f"| {e} | {a['years']/1000:.2f} | {a['control']:.2f} | {a['forced']:.2f} | "
                     f"{a['loss']:.4f} | {a['minimum']:.4f}–{a['maximum']:.4f} | {b['loss']:.4f} | {a['target']:.2f} |")
    lines += ["",f"At nominal durations the fixed model **{verdict2}**. "
              f"The S11 one-year MAEs were {historical('full'):.4f} with evolving traits and "
              f"{historical('fixed'):.4f} with fixed traits. The same historical targets were "
              "known before design. Synthetic lineages and fossil marine genera have different definitions.","",
              "### Mean absolute deviation across the five events","",
              "| Comparison | 1 kyr | Source duration | 1 Myr |","|---|---:|---:|---:|"]
    for v in P["variants"]+EXTRA:
        cells = [f"{score(v,d):.4f}" if v not in EXTRA or d=="nominal" else "—" for d in DURATIONS]
        lines.append(f"| {v} | " + " | ".join(cells)+" |")
    lines += ["",f"At nominal durations scaling the inheritance clock to 0.5×, 1× and 2× gave "
              f"MAEs of {score('slow'):.4f}, {score('full'):.4f} and {score('fast'):.4f}. "
              "The difference is small. Freezing all inherited change also removes mutation and drift. "
              "Its lower error does not establish that the evolving version adapts too quickly. "
              "All four seeds gave the same full-model loss for each of the five nominal runs. "
              "These equal endpoints do not rule out variation in traits, response at shorter durations, "
              "or uncertainty about the forcing and mechanisms."]
    shifts = [(abs(results[e,d,64,v]["loss"]-results[e,d,128,v]["loss"]),e,d,v)
              for e in events for d in DURATIONS for v in ("full","fixed")]
    peak,e,d,v = max(shifts)
    biggest = max(rows(files["drift.csv"]),key=lambda r:abs(r["difference"]))
    series = list(rows(files["series.csv"]))
    collapsed = sum(1 for r in series if r["block"]==r["blocks"] and not r["forced"] and not r["alive"])
    clipped = max(results[e,"nominal",64,"full"]["clipped_fraction"] for e in events)
    lines += ["","### Resolution and sensitivity","",
              f"{collapsed} of 580 matched background runs lost every lineage. "
              f"Across 30 full and fixed contrasts the largest mean loss shift from 64 to 128 "
              f"blocks was {peak:.5f} ({e}, {d}, {v}). "
              f"{sum(x[0]>.05 for x in shifts)} exceeded the 0.05 screen. "
              f"The [revised drift draw](drift.csv) changed 64- or 128-block losses by up to "
              f"{abs(biggest['difference']):.5f} ({biggest['event']}, {biggest['duration']}, {biggest['variant']}).","",
              f"Up to {100*clipped:.2f}% of the time-weighted area in a nominal full run "
              "used the endpoint of the 0–40 °C range for biology and oxygen solubility. "
              "The temperature comparison used the unclipped grid. "
              f"Maximum heat residual {max(r['max_heat_residual_w_m2'] for r in series):.2e} W/m². "
              f"Maximum carbon residual divided by max(1 g C, intake) "
              f"{max(abs(r['budget_error_c'])/max(1,r['assimilated_c']) for r in series):.2e}.","",
              "## One million years under a stationary wind","",
              "The area of a magnetic obstacle is a sensitivity test. A larger area intercepts "
              "more kinetic power at fixed efficiency. The calculation cannot infer net magnetic protection.","",
              "| Host | nPa | Efficiency | Field µT | Escape kg/s | Air lost % |","|---|---:|---:|---:|---:|---:|"]
    wind = list(rows(files["wind.csv"]))
    check(len(wind)==14, "wind probes")
    for r in wind:
        check(math.isclose(r["lost_kg"]+r["final_kg"],r["initial_kg"],rel_tol=1e-12)
              and (r["pressure_pa"]*r["efficiency"] or r["lost_kg"]==0), "wind budget")
        lines.append(f"| {r['system']} | {1e9*r['pressure_pa']:.3f} | {r['efficiency']:.4f} | "
                     f"{1e6*r['field_t']:.1f} | {r['actual_kg_s']:.4f} | "
                     f"{100*r['lost_kg']/r['initial_kg']:.6f} |")
    lines += ["","[Power and mass budgets](wind.csv)"]
    return "\n".join(lines)+"\n"


def reproduce(exes):
    files = simulate(exes)
    files["summary.csv"] = summarize(files["series.csv"])
    previous = (HERE/"first.csv").read_text()
    check(hashlib.sha256(previous.encode()).hexdigest() ==
          "62b66d1f23a8cd8814b3c6f05ec2ec7d4b7f188daf10bf45aed45b834b2eea5f", "early contrast")
    files["drift.csv"] = contrast(files, previous)
    files["README.md"] = render(files)
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binaries",type=Path,nargs=2)
    parser.add_argument("--out",type=Path,required=True)
    args = parser.parse_args()
    try:
        if args.out.exists():
            parser.error("Choose a fresh output directory")
        files = reproduce([p.resolve() for p in args.binaries])
        args.out.mkdir(parents=True)
        for name,value in files.items():
            (args.out/name).write_bytes(value.encode("utf-8"))
    except (OSError,ValueError,subprocess.SubprocessError) as error:
        parser.error(str(error) if isinstance(error,ValueError) else "Cannot replay study")
    print("Both numeric modes agree.")


if __name__ == "__main__":
    main()
