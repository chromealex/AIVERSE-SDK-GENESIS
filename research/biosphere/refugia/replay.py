"""Passive ocean routes and one-factor controls for the schema 21 bridge."""
import argparse
import csv
import io
import json
from pathlib import Path
import subprocess

HERE = Path(__file__).resolve().parent
SITE = 46  # zero based
CASES = {"base": {}, "noIce": {"iceFeedbackPermille": 0},
         "noExchange": {"exchangePermille": 0}}


def check(condition, message):
    if not condition:
        raise ValueError(message)


def run(bridge, request):
    data = json.loads(subprocess.check_output([bridge, json.dumps(request), "--earth-ocean"]))
    check(data["schema"] == 21 and data["elementBalance"] and
          not data["energyResidualJ"] and not data["sinkResidualMilliJ"], "schema or balance")
    check(all(data["settings"][k] == v for k, v in request.items()), "settings")
    rows = data["history"]
    check([r["tick"] for r in rows] == list(range(513)), "time")
    for r in rows:
        sea, p = r["marine"], r["processes"]
        check(sea["airMmol"] + sea["aqueousMmol"] == r["co2Mmol"], "carbon partition")
        check(sum(p["workJ"]) == p["usableJ"] and
              p["usableJ"] - r["prebiotic"]["workSpentJ"] + r["aerobicJ"] ==
              r["membranes"]["workJ"], "work partition")
        check(sea["sources"][0]["region"] == 47 and len(sea["sources"]) == 1, "origin")
    return data["settings"], rows


def frame(r):
    sea, p = r["marine"], r["processes"]
    lines = r["continents"]["map"].splitlines()
    check(len(lines) == 32 and all(len(s) == 64 and set(s) <= {"#", "."} for s in lines), "map")
    columns = [int(s.replace("#", "0").replace(".", "1"), 2) for s in lines]
    wet = supplied = 0
    for i, mask in enumerate(columns):
        k = i + 32
        water = r["regional"]["oceanLiquidPermille"][i] * sea["activity"][k] // 1000 if mask else 0
        local = p["workJ"][k]
        if k == SITE:
            check(water == p["localWater"], "source water")
            local -= sea["sources"][0]["workSpentJ"]
        check(local >= 0, "source work")
        if water:
            wet |= 1 << i
            if local and r["spatialChemistry"]["phosphorusPermille"][k]:
                supplied |= 1 << i
    return wet, supplied, *columns


def first(rows, predicate):
    return next((r["tick"] for r in rows if predicate(r)), -1)


def summarize(driver, case, seed, rows, blocked):
    alive = [r["tick"] for r in rows if r["planet"]["population"]]
    start, end = (alive[0], alive[-1]) if alive else (-1, -1)
    if seed == 42:
        check((start, end) == {"base": (52, 63), "noIce": (64, 105),
                               "noExchange": (56, 56)}[case], "reference")
    check(not any(r["planet"]["population"] for r in blocked), "transfer control")
    check(all(r["planet"]["population"] == sum(r["ecosystems"]["chemical"])
              for r in rows), "other guild present")
    check(all(not r["foodWeb"]["eatenBasalMilli"] and not r["foodWeb"]["eatenHerbivoreMilli"]
              for r in rows), "feeding")
    dry = wetAgain = suppliedAgain = stopWet = stopSupplied = oceanDry = onLoss = -1
    if alive:
        check(alive == list(range(start, end + 1)) and end < 512, "unexpected recovery or persistence")
        check(rows[-1]["marine"]["sources"][0]["firstPopulation"] == start, "origin time")
        frames = [frame(r) for r in rows[start:]]
        payload = "".join(" ".join(map(str, f)) + "\n" for f in frames)
        stdout = subprocess.check_output([driver], text=True, input=payload)
        sizes = [tuple(map(int, s.split())) for s in stdout.splitlines()]
        check(len(sizes) == len(frames) and all(0 <= b <= a <= 32 for a, b in sizes), "route counts")
        stopWet, stopSupplied = (next((t for t, pair in enumerate(sizes, start) if not pair[k]), -1)
                                 for k in (0, 1))
        onLoss = sizes[end+1-start][1]
        oceanDry = next((t for t, f in enumerate(frames, start) if not f[0]), -1)
        dry = first(rows[start:], lambda r: not r["processes"]["localWater"])
        if dry >= 0:
            wetAgain = first(rows[dry+1:], lambda r: r["processes"]["localWater"])
        suppliedAgain = next((t for t, f in enumerate(frames, start)
                              if t > end and f[1] & (1 << (SITE-32))), -1)
    out = dict(case=case, seed=seed, first=start, last=end, firstDry=dry, rewet=wetAgain,
               suppliedAfterLoss=suppliedAgain, oceanDry=oceanDry, stopWet=stopWet,
               stopSupplied=stopSupplied, reachableAtLoss=onLoss,
               netIn=sum(r["ecosystems"]["moved"] for r in rows),
               outside=sum(r["planet"]["population"] - r["ecosystems"]["chemical"][SITE] for r in rows),
               collapses=rows[-1]["planet"]["collapses"], extinctions=rows[-1]["planet"]["extinctions"],
               peakLivingMmol=max(sum(r["biomass"]["livingMmol"]) for r in rows))
    for label, get in (("airMmol", lambda r: r["marine"]["airMmol"]),
                       ("h2Mmol", lambda r: r["h2Mmol"]),
                       ("temperatureMilliK", lambda r: r["temperatureMilliK"]),
                       ("oxygenPpm", lambda r: r["oxygenPpm"])):
        delta = [get(a)-get(b) for a, b in zip(rows, blocked)]
        out["peakAbs_"+label] = max(map(abs, delta))
        out["final_"+label] = delta[-1]
    return out


def experiment(native, driver, case, seed):
    request = dict(seed=seed, sourceRegion=47, interval=1, mapInterval=1, **CASES[case])
    cfg, rows = run(native, request)
    for field in ("migrationPermille", "feedingPermille", "transferToLife"):
        other, control = run(native, {**request, field: 0})
        check({k for k in cfg if cfg[k] != other[k]} == {field}, "multiple factors")
        if field == "migrationPermille":
            check(rows == control, "migration control differs")
        elif field == "feedingPermille":
            check(all({k: v for k, v in r.items() if k != "foodWeb"} == c
                      for r, c in zip(rows, control)), "feeding control differs")
        else:
            return summarize(driver, case, seed, rows, control)
        del control


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("driver", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    buf = io.StringIO()
    for case in CASES:
        for seed in (42, *range(1, 9)):
            result = experiment(args.bridge.resolve(), args.driver.resolve(), case, seed)
            if not buf.tell():
                writer = csv.DictWriter(buf, result, lineterminator="\n")
                writer.writeheader()
            writer.writerow(result)
            if seed == 42:
                print(result, flush=True)
    data = buf.getvalue().encode()
    target = HERE / "routes.csv"
    if args.write:
        target.write_bytes(data)
    else:
        check(target.read_bytes() == data, "CSV mismatch")
    print("27 scenarios, 81 paired controls, all checks passed")


if __name__ == "__main__":
    main()
