"""Cross the three historical source IDs and crustal mobility settings in schemas 20 and 21."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import hashlib
import io
import itertools
import json
from pathlib import Path
import subprocess

OUT = Path(__file__).resolve().parents[1] / "docs/paired-sites.csv"


def run(bridge, case):
    schema, seed, mobility, source = case
    request = dict(sourceRegion=source, seed=seed, mobilityPermille=mobility,
                   interval=1, mapInterval=64, migrationPermille=600)
    method = "--earth-ocean" if schema == 21 else "--earth-processes"
    data = json.loads(subprocess.check_output([bridge, json.dumps(request), method]))
    assert data["schema"] == schema and data["elementBalance"]
    assert all(data["settings"][k] == v for k, v in request.items())
    rows = data["history"]
    assert len(rows) == 513 and all(r["processes"]["source"] == source for r in rows[1:])
    maps = [r["continents"]["map"] for r in rows if r["tick"] % 64 == 0]
    ticks = [r["tick"] for r in rows if r["planet"]["population"] > 0]
    return dict(schema=schema, seed=seed, mobility=mobility, source=source,
                mapSHA256=hashlib.sha256("\n".join(maps).encode()).hexdigest(),
                first=ticks[0] if ticks else -1, active=len(ticks),
                wet=sum(r["processes"]["localWater"] > 0 for r in rows[1:]),
                gross=sum(r["ecosystems"]["grossMoved"] for r in rows),
                final=rows[-1]["planet"]["population"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    cases = itertools.product((20, 21), (42, *range(1, 16)), (0, 500, 1000), (47, 62, 63))
    with ThreadPoolExecutor(3) as pool:
        rows = list(pool.map(lambda c: run(args.bridge.resolve(), c), cases))
    maps = {}
    for r in rows:
        k = r["schema"], r["seed"], r["mobility"]
        assert maps.setdefault(k, r["mapSHA256"]) == r["mapSHA256"]
    buf = io.StringIO()
    w = csv.DictWriter(buf, rows[0], lineterminator="\n")
    w.writeheader()
    w.writerows(rows)
    if args.write:
        OUT.write_bytes(buf.getvalue().encode())
    elif OUT.read_bytes() != buf.getvalue().encode():
        raise SystemExit("Paired sites changed")
    print(len(rows), "histories,", len(maps), "matched triples, gross", sum(r["gross"] for r in rows))
    for k in itertools.product((20, 21), (0, 500, 1000), (47, 62, 63)):
        group = [r for r in rows if (r["schema"], r["mobility"], r["source"]) == k]
        print(k, sum(r["first"] >= 0 for r in group), sum(r["final"] > 0 for r in group))
