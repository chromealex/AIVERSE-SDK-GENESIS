"""Check the six-planet sample against both native world implementations."""
import copy
import json
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "examples"))
from six_planets import lineage, require, worlds


def reject(request, world, field, value):
    changed = copy.deepcopy(world)
    plan = next(p for p in changed["bodyPlans"] if p["niche"] == "grazer")
    plan[field] = value
    try:
        lineage(request, changed)
    except ValueError:
        return
    raise AssertionError(f"unverified {field}")


if __name__ == "__main__":
    zero, one = map(Path, sys.argv[1:])
    rows = worlds(zero)
    require(rows == worlds(one), "numeric modes disagree")
    require(len(rows) == 6 and len({r["slug"] for r in rows}) == 6, "six worlds required")
    require({r["plan"]["legPairs"] for r in rows} == {2, 3}, "expected four and six legs")
    expected = json.loads((ROOT / "docs/fauna/six-planets.json").read_text(encoding="utf-8"))
    require(rows == expected, "world plans changed since filming")
    request = rows[0]["request"]
    world = json.loads(subprocess.check_output([zero, json.dumps(request), "--world"]))
    reject(request, world, "origin", "cheapest")
    reject(request, world, "ancestry", [0, rows[0]["plan"]["line"]])
    print("Six planets, same Evolution branch, matching native modes and recorded plans.")
