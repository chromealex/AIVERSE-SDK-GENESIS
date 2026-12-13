#!/usr/bin/env python3
"""Check one-at-a-time sensitivity of earthPrebiotic at two reference settings."""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import csv
import io
import json
from pathlib import Path
import subprocess


OUT = Path(__file__).resolve().parents[1] / "docs" / "prebiotic-inputs.csv"
SAMPLING = {"interval", "mapInterval", "generations"}
PROBE = dict(seed=8, orbitMilliAu=1100, pressurePa=90000, oxygenPpm=1000,
             temperatureC=5, alternatives=1, ammoniaPermille=1000, methanePermille=1000,
             rockPermille=500, reducedHydrogenMmol=1000, assemblySteps=4)


def run(bridge, request):
    p = subprocess.run([bridge, json.dumps(request), "--earth-prebiotic"], capture_output=True)
    if p.returncode:
        if p.returncode != 1 or p.stdout or not p.stderr:
            raise RuntimeError(f"Unexpected bridge exit {p.returncode}")
        return None, p.stderr.decode().strip()
    d = json.loads(p.stdout)
    assert d["schema"] == 19 and d["elementBalance"] and len(d["history"]) == 513
    assert not d["energyResidualJ"] and not d["sinkResidualMilliJ"]
    return d, ""


def screen(bridge, mobility):
    request = dict(mobilityPermille=mobility, interval=1, mapInterval=1)
    base, _ = run(bridge, request)
    cfg = base["settings"]
    assert SAMPLING <= cfg.keys()

    def compare(key):
        old = cfg[key]
        trial = PROBE.get(key, 1-old if old in (0, 1) else old//2)
        assert trial != old
        d, error = run(bridge, {**request, key: trial})
        row = dict(mobility=mobility, parameter=key, reference=old, probe=trial,
                   result="", firstDifference="", eventsChanged="", finalCount="", finalOxygen="")
        if d is None:
            row["result"] = "rejected"
            print("rejected", key, error[:100])
        else:
            assert d["settings"][key] == trial
            first = next((i for i, (a, b) in enumerate(zip(base["history"], d["history"], strict=True))
                          if a != b), None)
            end = d["history"][-1]
            row.update(result="same" if first is None else "changed",
                       firstDifference="" if first is None else first,
                       eventsChanged=int(base["events"] != d["events"]),
                       finalCount=end["planet"]["population"], finalOxygen=end["oxygenPpm"])
        return row

    with ThreadPoolExecutor(max_workers=3) as pool:
        rows = list(pool.map(compare, sorted(cfg.keys()-SAMPLING)))
    print(mobility, Counter(r["result"] for r in rows))
    return rows


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    records = [r for m in (1000, 500) for r in screen(args.bridge.resolve(), m)]
    buf = io.StringIO()
    writer = csv.DictWriter(buf, records[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(records)
    content = buf.getvalue().encode()
    if args.write:
        OUT.write_bytes(content)
    elif OUT.read_bytes() != content:
        raise SystemExit("Input sensitivity results differ")
