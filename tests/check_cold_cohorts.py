"""Replay local boundaries through the independent, non-authoritative C2 budget."""
import argparse
import csv
import io
from pathlib import Path
import sys
from check_coupled_ocean import invoke, check

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "docs/cold-cohorts.csv"
sys.path.insert(0, str(ROOT/"research/population-physics"))
from grid import Boundary, trajectory


def boundaries(bridge, ice, cold):
    cfg = dict(seed=42, sourceRegion=47, iceFeedbackPermille=ice, interval=1, mapInterval=1,
               coldChemistry=cold, coldWork=cold, coldExchange=cold)
    data = invoke(bridge, "earth-cold-ocean", **cfg)
    out = []
    for r in data["history"]:
        p = r["processes"]
        a = r["marine"]["sources"][0]
        check(a["region"] == 47 and not r["aerobicJ"], "unsupported boundary")
        m = r["membranes"]
        after = p["usableJ"]-a["workSpentJ"]
        local = p["workJ"][46]-a["workSpentJ"]
        check(m["workJ"] == after == m["usefulJ"]+m["costJ"] and 0 <= local <= after,
              "allocation")
        out.append(Boundary(r["tick"], r["ecosystems"]["chemical"][46],
                            a["founderCarbonMmol"], a["transferredMmol"], p["remainingC"][46],
                            p["localWater"]/1000, local*m["usefulJ"]/max(1, after)))
    check(sum(bool(r.transfer) for r in out) == 1 and len(out) == 513, "transfer count")
    return out


def run(build):
    table = []
    for ice in (0, 1000):
        for cold in (0, 1):
            rows = boundaries(build/"specimens0", ice, cold)
            check(rows == boundaries(build/"specimens1", ice, cold), "numeric modes")
            entry = next(r.tick for r in rows if r.founders)
            first = next(r.tick for r in rows if r.tick > entry and not r.original)
            for scale in (1, 10, 100, 1000):
                for steps in (16, 64):
                    states = list(trajectory(rows, scale, steps))
                    zero = next((r.tick for r,s,*_ in states if s.live == 0), None)
                    table.append(dict(ice=ice, cold=cold, cohort_mmolC=4/scale, substeps=steps,
                                      founders=entry, sdkFirstZero=first, budgetFirstZero=zero,
                                      finalLive_mmolC=format(states[-1][1].live, ".10g")))
    return table


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    saved = run(args.build.resolve())
    buf = io.StringIO()
    writer = csv.DictWriter(buf, saved[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(saved)
    if args.write:
        OUT.write_bytes(buf.getvalue().encode())
    else:
        check(OUT.read_bytes() == buf.getvalue().encode(), "stored results")
    print("C2 local budget, four boundaries, 32 trajectories")
