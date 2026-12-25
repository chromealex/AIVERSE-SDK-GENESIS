"""Check the six-planet sample against both native world implementations."""
import copy
import json
import math
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "examples"))
from six_planets import SHOT, lineage, measure_walk, require, tracked_model, worlds


def reject(request, world, field, value):
    changed = copy.deepcopy(world)
    plan = next(p for p in changed["bodyPlans"] if p["niche"] == "grazer")
    plan[field] = value
    try:
        lineage(request, changed)
    except ValueError:
        return
    raise AssertionError(f"unverified {field}")


def check_motion():
    # One 12-frame gait sampled twice per frame. An advancing clock and
    # translating body must not mask a frozen leg, a rigid pose or aliasing.
    def sample(period=12, frozen=None, rigid=False, missing=False, root=True, skating=False, flat=False):
        events = []
        for n in range(SHOT+1):
            time = (n % period) / 30
            body = n*.48/period if root else 0
            if n == SHOT:  # last draw after the recording request
                body += 10
            rows = [f"wild-track 68 native 0 cpu Walk {time} {body} 0 0.5 320"]
            for i in range(6 - int(missing)):
                phase = (n/period + (0 if rigid or i%2 else .5)) % 1
                z = 0 if i == frozen else .48*(abs(phase-.5)-.25)
                y = 0 if flat else max(0, -.05*math.sin(2*math.pi*phase))
                world = body if skating else body+z
                rows.append(f"wild-limb {i} 0 {y} {z} 0 {y} {world}")
            events.extend(rows*2)
        return measure_walk(events, dict(cycle=period/30, legNodes=list(range(6))), .45)

    cadence, travel, swing = sample()
    require(abs(cadence-12) < .01 and 10 < travel < 11 and swing > .23, "incorrect gait measurement")
    tracks = [[None]*6 + [(i % 12)/30] for i in range(SHOT)]
    models = [dict(cycle=.38), dict(cycle=.4)]
    require(tracked_model(tracks, models) == models[1], "used a neighbouring animal's cycle")
    for args in (dict(period=4), dict(frozen=5), dict(rigid=True), dict(missing=True), dict(root=False),
                 dict(skating=True), dict(flat=True)):
        try:
            sample(**args)
        except ValueError:
            continue
        raise AssertionError(f"unverified motion {args}")


if __name__ == "__main__":
    check_motion()
    zero, one = map(Path, sys.argv[1:])
    rows = worlds(zero)
    require(rows == worlds(one), "numeric modes disagree")
    require(len(rows) == 6 and len({r["slug"] for r in rows}) == 6, "six worlds required")
    require({r["plan"]["legPairs"] for r in rows} == {2, 3}, "expected four and six legs")
    expected = json.loads((ROOT / "docs/fauna/six-planets-plans.json").read_text(encoding="utf-8"))
    require(rows == expected, "world plans changed: rerun examples/six_planets.py or update docs/fauna/six-planets-plans.json")
    request = rows[0]["request"]
    world = json.loads(subprocess.check_output([zero, json.dumps(request), "--world"]))
    reject(request, world, "origin", "cheapest")
    reject(request, world, "ancestry", [0, rows[0]["plan"]["line"]])
    print("Six planets, same Evolution branch, matching native modes and recorded plans.")
