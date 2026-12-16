"""Check a recorded six-second genesis_wild shot (ROADMAP 4, 7, 9)."""
import argparse
import json
from itertools import groupby
from math import hypot
from pathlib import Path


def check(log, sidecar):
    # The standard recording advances at 30 Hz. A pending readback can cause
    # a duplicate draw with dt=0. Allow repeats but never substitute an animal.
    rows = [s.split() for s in log.splitlines() if s.startswith("wild-track ")]
    assert rows, "no skinned body submitted"
    assert len({r[1] for r in rows}) == 1, "camera switched animal"
    levels = [int(level) for level, _ in groupby(r[3] for r in rows)]
    assert levels == [0, 1, 2, 1, 0], levels
    stride_time = sidecar["cycle"]
    walked = set()
    distance = 0.0
    transitions = 0
    for i, row in enumerate(rows):
        _, _, source, lod, device, clip, time, x, z, speed, px = row
        assert source == "world", source
        assert device == ("cpu" if lod == "0" else "gpu"), row
        assert clip in ("Walk", "Idle") and float(px) > 0, row
        if not i:
            continue
        prev = rows[i-1]
        step = hypot(float(x)-float(prev[7]), float(z)-float(prev[8]))
        distance += step
        if prev[5] == clip == "Walk":
            delta = (float(time)-float(prev[6])) % stride_time
            assert delta <= 2/30 + 0.0001, (prev, row)
            if delta > 0 and step > 0 and float(speed) > 0:
                walked.add(int(lod))
            if prev[3] != lod:
                transitions += 1
    assert {0, 1, 2} <= walked, walked
    assert transitions > 0, "no change of mesh during a walk"
    print(f"{len(rows)} draws, levels {levels}, {transitions} changes during Walk, {distance:.2f} m")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("sidecar", type=Path)
    args = parser.parse_args()
    check(args.log.read_text(errors="replace"), json.loads(args.sidecar.read_text()))
