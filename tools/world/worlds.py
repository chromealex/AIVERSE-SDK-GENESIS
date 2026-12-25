#!/usr/bin/env python3
"""Numbers of every rocky planet of the catalogue for the viewer, which makes the planet itself (examples/planet/Imagine.h).

    python3 tools/world/worlds.py --bin BUILD [NAME]...        # BUILD holds genesis_globe; with names prints those alone

Reads examples/catalog/archive.csv, asks the model as examples/catalog.py does and writes examples/world/worlds.json:
address of the planet -> its globe.json without what the maps decide, and `make`, the generator's input. About 10 minutes on four cores.
"""
import argparse
import concurrent.futures as cf
import csv
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "examples"))
import catalog  # noqa: E402


def part(tool, asks):
    with tempfile.NamedTemporaryFile("w", encoding="utf-8", suffix=".txt") as f:
        f.write("".join(json.dumps(q) + "\n" for q in asks))
        f.flush()
        run = subprocess.run([tool, "--numbers", f.name], capture_output=True, text=True, encoding="utf-8")
    return run.stdout.splitlines(), run.stderr.splitlines()


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--bin", type=Path, required=True)
    p.add_argument("names", nargs="*")
    a = p.parse_args()
    table = json.loads((ROOT / "examples/catalog/planets.json").read_text(encoding="utf-8"))["columns"]
    solid = {n for n, s in zip(table["name"], table["surface"]) if s in (1, 2)}      # 0: an envelope, -1: outside the model
    asks = []
    with open(ROOT / "examples/catalog/archive.csv", newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    for r in rows:
        q = catalog.request(r)[0] if r["name"] in solid and (not a.names or r["name"] in a.names) else None
        if q:
            asks.append({"id": catalog.slug(r["name"]), **(q if "planet" in q else {"exoplanet": q})})
    n = os.cpu_count() or 2
    with cf.ThreadPoolExecutor(n) as pool:
        done = list(pool.map(lambda k: part(str(a.bin / "genesis_globe"), asks[k::n * 4]), range(n * 4)))
    lines = sorted(line for out, _ in done for line in out)
    for why in [w for _, err in done for w in err][:20]:
        print(why, file=sys.stderr)
    body = "{\n" + ",\n".join(lines) + "\n}\n"
    json.loads(body)
    if a.names:
        print(body, end="")
    else:
        (ROOT / "examples/world/worlds.json").write_text(body, encoding="utf-8")
        subprocess.run(["node", str(ROOT / "tools/world/showers.mjs")], check=True)      # what falls from their air
        subprocess.run(["node", str(ROOT / "tools/world/melts.mjs")], check=True)        # seas of molten rock
        print(f"{len(lines)} planets of {len(asks)}, {len(body) / 1e6:.1f} MB")


if __name__ == "__main__":
    main()
