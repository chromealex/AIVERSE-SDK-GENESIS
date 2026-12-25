"""Audit S18 patch histories without fitting ecological thresholds."""

from itertools import product
from math import isfinite

BODIES = ("earth", "snowball", "mars", "europa", "enceladus")
MODES = ("full", "no_innovation", "clones", "no_vent", "no_oxygen", "no_change",
         "oxygen_low", "oxygen_high", "fine")
YEARS = (0, 100, 101, 125, 150, 200, 400, 800, 1200)


def require(ok, label):
    if not ok:
        raise ValueError(f"ecology: {label}")


def index(rows):
    out = {}
    for row in rows:
        x = {k: float(v) for k, v in row.items() if k not in ("body", "variant")}
        require(all(isfinite(v) for v in x.values()), "nonfinite")
        key = (row["body"], row["variant"], x["seed"], x["year"])
        require(key not in out, "duplicate")
        out[key] = x
    require(set(out) == set(product(BODIES, MODES, range(1, 5), YEARS)), "incomplete design")
    return out


def audit(rows):
    data = index(rows)
    for (body, mode, seed, year), x in data.items():
        total = x["initial_c"] + x["intake_c"]
        used = sum(x[k] for k in ("stock_c", "removed_c", "split_loss_c", "respired_c", "unused_c"))
        require(abs(total-used) <= 1e-8*max(1., total) and x["error"] < 1e-8, "stock")
        require(x["vent_o2_rate"]*year+x["animal_o2"] <= year*x["oxygen_mg_l"]+1e-8,
                "oxygen")
        require(abs(x["donor_j_year"]*.15-40000*x["fixed_rate"]) < 1e-8 and
                x["donor_j_year"] <= .05*365*86400*x["geo_w_m2"]+1e-8 and
                x["intake_c"] <= year*(.28*x["export_c"]+.5*x["fixed_rate"])+1e-8,
                "source")
        require(0 <= x["chain"] <= x["filled"] <= x["descendants"] <= x["births"] <= 43 and
                x["active"] <= x["founders"]+x["descendants"], "occupancy")
        if not x["wet"]:
            require(total == x["births"] == x["founders"] == 0, "dry")
        if mode == "no_innovation":
            require(x["births"] == 0, "new donor")
        if mode == "no_change":
            require(x["removed_c"] == x["vacated"] == 0, "unremoved")
        elif year > 100:
            require(x["original_middle_c"] == 0, "reappearance")
        if mode in ("no_vent", "no_oxygen"):
            require(x["fixed_rate"] == 0, "unsupported energy")
        if mode == "no_oxygen":
            require(x["intake_c"] == 0, "unsupported feeding")
        if x["filled"]:
            require(x["vacated"] and 0 <= x["parent"] < x["line"] and x["line"] >= 4
                    and x["duration"] >= 50 and x["line_stock_c"] > 0 and x["share"] > .5
                    and x["prey_rate"] >= .1*x["reference_rate"] > 0, "replacement")
        if x["chain"]:
            require(x["old_chain"] and x["apex_c"] > 0 and
                    0 < x["to_apex_rate"] <= x["apex_rate"]+1e-12, "chain")
        if year:
            prev = data[body, mode, seed, YEARS[YEARS.index(year)-1]]
            require(x["founders"] <= prev["founders"] and x["births"] >= prev["births"],
                    "lineage order")


def report(rows):
    audit(rows)
    data = index(rows)
    lines = ["## Fate of a feeding role", "",
             "The patches receive hypothetical consumers only where liquid is present. "
             "Each count is a number of runs out of four seeds at year 1200. "
             "A vacated role requires prior use. Replacement requires 50 years of actual "
             "predation by a new descendant, and the final link requires sustained flow "
             "from that descendant to a surviving apex consumer.", "",
             "| Patch | Vacated | Descendants alive | Role filled | Apex link | Half-step role | No branching | No donor energy |",
             "|---|---:|---:|---:|---:|---:|---:|---:|"]
    changes = 0
    for body in BODIES:
        def count(mode, key):
            return sum(data[body, mode, s, 1200][key] > 0 for s in range(1, 5))
        values = [count("full", k) for k in ("vacated", "descendants", "filled", "chain")]
        values.extend(count(mode, "filled") for mode in ("fine", "no_innovation", "no_vent"))
        lines.append("| " + body + " | " + " | ".join(map(str, values)) + " |")
        for seed in range(1, 5):
            changes += data[body, "full", seed, 1200]["filled"] != data[body, "fine", seed, 1200]["filled"]
    lines += ["", f"Halving the step changes the number of qualifying lines in {changes}/20 paired runs. "
              "A missing aquatic habitat is outside the occupancy test. No row constitutes "
              "evidence of life. See [the feeding and descent criteria](../horizons-web.md)."]
    return "\n".join(lines)
