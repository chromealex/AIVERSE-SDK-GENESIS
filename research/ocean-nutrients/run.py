"""Reproduce the registered comparisons from the research directory."""
import argparse
import csv
import io
import json
from math import fsum
from pathlib import Path
import subprocess

import audit
from lab import compare_lab
import model
from scenarios import CASES, simulate, water

FIELDS = ["phosphateUmolKg", "silicateUmolKg"]


def pair(s):
    return [s[k] for k in FIELDS]


def convergence():
    for method in ("opening", "uniform"):
        def solve(n):
            return pair(simulate("modern", n, method == "uniform")["sample"])
        ref = solve(1024)
        for n in (1, 4, 16, 64, 256, 1024):
            p, si = solve(n)
            error = max(abs(p-ref[0]), abs(si-ref[1]))
            yield [method, n, p, si, error, error < .01 if n == 256 else ""]


def mesh():
    # c(x)=1+x, f(x)=x/2, M=1 kg. Integral c f dx = 5/12 umol.
    last = None
    for n in (4, 8, 16, 32, 64):
        env = dict(phase="liquid", kg=1/n, tempC=15, sp=35., dbar=0)
        cells = {"deep": dict(box={"P.aq": 0.}, env=env | {"kg": 1.})}
        edges = []
        for i in range(n):
            x = (i+.5)/n
            cells[i] = dict(box={"P.aq": (1+x)*1e-6/n}, env=env)
            edges.append((i, "deep", x/(2*n)))
        out, _ = model.transport(cells, edges, ["P.aq"])
        amount = out["deep"]["box"]["P.aq"] * 1e6
        err = abs(amount - 5/12)
        yield [n, amount, err, last/err if last else ""]
        last = err


def mix(results):
    names = ["competition", "modern", "subglacial", "volcanic"]
    cells = {k: dict(box=results[k]["final"], env=results[k]["schedule"][-1]["env"]) for k in names}
    edges = [(k, names[(i+1) % 4], 100.) for i, k in enumerate(names)]
    keys = model.mobile(cells["modern"]["box"])
    out, _ = model.transport(cells, edges, keys)
    for key in keys:
        a, b = [fsum(v["box"][key] for v in group.values()) for group in (cells, out)]
        if abs(a-b) > 1e-11 * max(1, a):
            raise ArithmeticError(key)
    for a, b, kg in edges:
        for key in ("P.aq", "Si.aq"):
            src, dst = (cells[k]["env"]["reservoir"] for k in (a, b))
            old, incoming = (cells[k]["box"][key]*1000 for k in (b, a))
            now = out[b]["box"][key]*1000
            error = now - (.9*old + .1*incoming)
            if abs(error) > 1e-11:
                raise ArithmeticError(key)
            yield [src, dst, kg, key, old, incoming, now, error]


def compare(modern):
    with open("observations/bands.csv") as f:
        bands = list(csv.DictReader(f))
    for label, values in (("year1", modern), ("riverOnly", [2.8e10*19000/1.37e15, 6.2e12*8000/1.37e15])):
        for field, value in zip(FIELDS, values):
            errors = [value - float(b[field]) for b in bands]
            mae = fsum(map(abs, errors))/len(errors)
            for b, err in zip(bands, errors):
                yield [label, field, b["band"], b["n"], b[field], value, err, mae,
                       abs(err) <= .25*float(b[field])]


def sensitivity():
    for key in ("geology.P.molM3", "geology.Si.molM3", "geology.runoffMyr",
                "geology.ventSiYr", "minerals.feRate"):
        for scale in (.5, 2):
            yield [key, scale, *pair(simulate("modern", sensitivity=(key, scale))["sample"])]


def native(root, results):
    rows, batches = [], []
    for mode in ("0", "1"):
        s = results["modern"]["sample"]
        args = dict(taUmolKg=2300, dicUmolKg=2100, salinity=s["salinity"], temperatureC=s["temperatureC"])
        patches = {"modeled": s["oceanAlkalinity"], "zero": dict.fromkeys(FIELDS, 0.)}
        for omitted in ("P.aq", "Si.aq"):
            box = results["modern"]["final"].copy()
            del box[omitted]
            sample = model.sample(box, results["modern"]["schedule"][0]["env"], 1.)
            patches["missing_" + omitted] = sample["oceanAlkalinity"]
        for label, patch in patches.items():
            cmd = [root/"native"/("specimens"+mode), json.dumps(args | patch), "--ocean-alkalinity"]
            reply = json.loads(subprocess.check_output(cmd))
            charge = reply["residualUmolKg"]
            carbon = fsum(reply[k + "UmolKg"] for k in ("co2", "bicarbonate", "carbonate")) - 2100
            if (not reply["valid"] or reply["schema"] != 25 or
                    reply["nutrientsSupplied"] != (label in ("zero", "modeled")) or
                    max(abs(charge), abs(carbon)) >= 1e-8):
                raise ArithmeticError("SDK contract")
            rows.append([mode, label, bool(patch), reply["phTotal"], reply["phSws"], charge, carbon, ""])
        line = "2300 2100 35 15 " + " ".join(map(str, pair(s))) + "\n"
        data = subprocess.check_output([root/("samples"+mode)], input=line, text=True)
        batches.append(data)
        rows[-4][-1] = float(data.splitlines()[2].split()[0]) - rows[-4][3]
        if abs(rows[-4][-1]) > 1e-12:
            raise ArithmeticError("batch mismatch")
    if batches[0] != batches[1] or [r[1:] for r in rows[:4]] != [r[1:] for r in rows[4:]]:
        raise ArithmeticError("numeric modes disagree")
    return rows


def plot(rows):
    parts = ['<svg xmlns="http://www.w3.org/2000/svg" width="840" height="355" viewBox="0 0 840 355">',
             '<rect width="840" height="355" fill="#f7fafb"/>',
             '<g font-family="sans-serif" font-size="15" fill="#123046">',
             '<text x="24" y="33" font-size="19">A13.5 section means and C4 controls · µmol/kg solution</text>']
    for i, (name, scale) in enumerate((("Phosphate", 2), ("Silicate", 50))):
        x = i*410+24
        parts.append(f'<text x="{x}" y="77" font-weight="bold">{name}</text>')
        values = [float(rows[j][4]) for j in (2*i, 2*i+1)] + [rows[j][5] for j in (2*i, 4+2*i)]
        for j, (label, v) in enumerate(zip(("0–100 dbar", "≥1000 dbar", "Year 1", "River only"), values)):
            y = 116+48*j
            color = "#127b78" if j < 2 else "#b46118"
            parts += [f'<text x="{x}" y="{y}">{label}</text>',
                      f'<rect x="{x+108}" y="{y-15}" width="{196*v/scale:.3f}" height="18" fill="{color}"/>',
                      f'<text x="{x+310}" y="{y}">{v:.3f}</text>']
    parts.append('<text x="24" y="320">Green · observed bottle means. Brown · single-box predictions at both depths.</text></g></svg>')
    return "\n".join(parts)+"\n"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("build", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()

    def save(name, data):
        path = Path(name)
        if args.write:
            path.write_text(data, encoding="utf-8")
        if path.read_text(encoding="utf-8") != data:
            raise ValueError("recorded result mismatch " + name)

    def table(name, header, rows):
        buf = io.StringIO()
        writer = csv.writer(buf, lineterminator="\n")
        writer.writerow(header.split())
        writer.writerows(rows)
        save(name+".csv", buf.getvalue())

    results = {name: simulate(name) for name in CASES}
    audit.check(results)
    save("results.json", json.dumps(results, sort_keys=True, indent=2, allow_nan=False)+"\n")
    table("scenarios", "case phase liquidKg phosphateUmolKg silicateUmolKg maxAbsResidualMol grantedMolC warnings",
          ([k, v["sample"]["phase"], v["sample"]["liquidSolutionKg"], *pair(v["sample"]),
            max(map(abs, v["residual"].values())), fsum(v["grantedMolC"].values()),
            "|".join(v["sample"]["reasons"])] for k, v in results.items()))
    table("time", "river steps phosphateUmolKg silicateUmolKg maxErrorUmolKg meets256", convergence())
    table("mesh", "cells exportedUmol errorUmol ratio", mesh())
    table("transport", "source target kg stock oldUmolKg incomingUmolKg newUmolKg errorUmolKg", mix(results))
    table("water", "C3row initialMg finalMg phosphateUmolKg silicateUmolKg maxErrorUmolKg", water())
    table("sensitivity", "input factor phosphateUmolKg silicateUmolKg", sensitivity())
    table("sdk", "mode test supplied phTotal phSws chargeResidualUmolKg DICResidualUmolKg batchMinusPluginPH", native(args.build, results))
    baseline = pair(results["modern"]["sample"])
    table("lab_replay", "pair n bias mae rmse improved tied worse",
          compare_lab(args.build, baseline, pair(simulate("modern", 256, True)["sample"])))
    rows = list(compare(baseline))
    table("errors", "model field band n observed predicted error maeBoth within25pct", rows)
    save("comparison.svg", plot(rows))
    print("C4 replay completed:", len(results), "cases")


if __name__ == "__main__":
    main()
