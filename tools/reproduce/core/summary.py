"""Summarise the S22 archive: rock interiors, torque coverage and closing cases.

Usage: python3 -B summary.py <folder with interior.csv and torque.csv>
Writes summary.csv, coverage.csv and closing.csv into the same folder.
"""
import csv
import sys
from pathlib import Path

TEXT = ("body", "status", "thinner", "thicker", "chain", "scenario")
CENTRAL = {"europa": ("io-europa-ganymede", "central"),
           "enceladus": ("enceladus-dione", "merged_central")}
BEST = {"europa": ("io-europa-ganymede", "plus2sigma"),
        "enceladus": ("enceladus-dione", "both_2sigma")}
CHAIN = {"europa": "io-europa-ganymede", "enceladus": "enceladus-dione"}


def load(path):
    rows = list(csv.DictReader(path.read_text(encoding="utf-8").splitlines()))
    for r in rows:
        for k, v in r.items():
            if k not in TEXT:
                r[k] = float(v)
    return rows


def fmt(x):
    return f"{x:.6g}"


def write(path, header, rows):
    lines = [",".join(header)] + [",".join(fmt(v) if isinstance(v, float) else str(v) for v in r) for r in rows]
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def tables(folder):
    interior = load(folder / "interior.csv")
    torque = {(r["chain"], r["scenario"]): r["excess_gw"] for r in load(folder / "torque.csv")}
    # Tidal power the orbit must supply: ice and rock, plus any basal shortfall.
    need = lambda r: r["ice_gw"] + r["rock_gw"] + max(0., r["missing_gw"])
    within = lambda r, which: need(r) <= torque[which[r["body"]]]

    summary = []
    groups = {}
    for r in interior:
        groups.setdefault((r["body"], r["rock_mu"], r["rock_eta"]), []).append(r)
    for (body, mu, eta), rows in groups.items():
        valid = [r for r in rows if r["valid"]]
        cond = [r for r in valid if r["screen_nu"] == 1]
        closed = [r for r in cond if r["missing_gw"] <= 0]
        summary.append([body, mu, eta, len(rows), len(valid), len(cond),
                        min(r["rock_gw"] for r in valid), max(r["rock_gw"] for r in valid),
                        min(r["missing_gw"] for r in cond), max(r["missing_gw"] for r in cond),
                        len(closed), sum(within(r, CENTRAL) for r in closed),
                        sum(within(r, BEST) for r in closed)])
    write(folder / "summary.csv",
          ["body", "rock_mu", "rock_eta", "cases", "valid", "conductive", "rock_gw_min", "rock_gw_max",
           "missing_gw_min", "missing_gw_max", "closed", "closed_central_torque", "closed_best_torque"],
          summary)

    rigid = [r for r in interior if r["rock_mu"] == 0 and r["valid"] and r["screen_nu"] == 1]
    coverage = []
    for (chain, scenario), excess in torque.items():
        for body in ("europa", "enceladus"):
            if CHAIN[body] != chain:
                continue
            rows = [r for r in rigid if r["body"] == body]
            coverage.append([body, scenario, excess, len(rows), sum(need(r) <= excess for r in rows)])
    write(folder / "coverage.csv", ["body", "scenario", "excess_gw", "rigid_conductive", "covered"], coverage)

    closing = []
    key = lambda r: tuple(r[k] for k in ("body", "km", "salt", "section", "eta"))
    for base in rigid:
        options = [r for r in interior if key(r) == key(base) and r["rock_mu"] > 0 and r["valid"]
                   and r["screen_nu"] == 1 and r["missing_gw"] <= 0]
        least = min(options, key=lambda r: r["rock_gw"], default=None)
        closing.append([*key(base), base["missing_gw"], len(options),
                        least["rock_mu"] if least else 0., least["rock_eta"] if least else 0.,
                        least["rock_gw"] if least else 0., need(least) if least else 0.,
                        int(bool(least) and within(least, CENTRAL)), int(bool(least) and within(least, BEST))])
    write(folder / "closing.csv",
          ["body", "km", "salt", "section", "eta", "rigid_missing_gw", "closing_rocks", "least_rock_mu",
           "least_rock_eta", "least_rock_gw", "least_need_gw", "least_central_torque", "least_best_torque"],
          closing)


if __name__ == "__main__":
    tables(Path(sys.argv[1]))
