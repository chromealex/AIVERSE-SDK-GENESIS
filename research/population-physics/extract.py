"""Extract only public, simulated schema 21 forcing. Check both packaged modes."""
import argparse
import csv
import io
import json
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "tests"))
from check_earth_ocean import audit

CASES = {"base": {}, "iceOff": {"iceFeedbackPermille": 0}, "exchangeOff": {"exchangePermille": 0}}


def extract(exe, args):
    data = json.loads(subprocess.check_output([exe, json.dumps(args), "--earth-ocean"]))
    audit(data)
    assert all(data["settings"][k] == v for k, v in args.items())
    k = args["sourceRegion"] - 1
    assert [r["tick"] for r in data["history"]] == list(range(513))
    rows = []
    for r in data["history"]:
        m, p = r["membranes"], r["processes"]
        a = r["marine"]["sources"][0]
        assert a["region"] == k + 1 and not r["aerobicJ"]
        assert m["workJ"] == p["usableJ"] - a["workSpentJ"]
        assert m["usefulJ"] + m["costJ"] == m["workJ"]
        budget = p["workJ"][k] - a["workSpentJ"]
        assert 0 <= budget <= m["workJ"]
        useful = budget * m["usefulJ"] / max(1, m["workJ"])
        assert 0 <= a["founderCarbonMmol"] <= a["transferredMmol"]
        rows.append([r["tick"], r["ecosystems"]["chemical"][k], r["planet"]["population"],
                     a["founderCarbonMmol"], a["transferredMmol"], p["remainingC"][k],
                     p["localWater"], budget, useful])
    assert sum(bool(row[4]) for row in rows) <= 1
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    buf = io.StringIO()
    w = csv.writer(buf, lineterminator="\n")
    w.writerow("case seed region tick local global_N founders_C transfer_C remaining_C water net_J potential_J".split())
    with (HERE.parent/"population-resolution/environment.csv").open() as f:
        control = {(r["scenario"], int(r["tick"])): r for r in csv.DictReader(f)}
    for seed in [42, 4, 1]:
        for site in [47, 53, 63]:
            for case, flags in CASES.items():
                request = dict(seed=seed, sourceRegion=site, interval=1, mapInterval=1, **flags)
                x, y = [extract(args.native.resolve()/f"specimens{mode}", request) for mode in (0, 1)]
                assert x == y
                for row in x:
                    if seed == 42 and site == 47:
                        old = control[case, row[0]]
                        assert row[1] == row[2] == int(old["observed"])
                        assert row[3:7] == [int(old[k]) for k in ("founder_C","transferred_C","remaining_C","water")]
                        assert row[7] == int(old["work_J"]) - int(old["copy_J"])
                    w.writerow([case, seed, site, *row])
                print(seed, site, case, "entry", next((r[0] for r in x if r[3]), "-"), flush=True)
    file = HERE/"forcing.csv"
    if args.write:
        file.write_bytes(buf.getvalue().encode())
    assert file.read_bytes() == buf.getvalue().encode()


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Enable assertions")
    main()
