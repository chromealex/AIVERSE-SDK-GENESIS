"""Measure planted joints in a fixed close-up. Compare sampled and submitted poses."""
from math import hypot, isfinite
from pathlib import Path
import sys


def frames(path):
    records = []
    for line in Path(path).read_text().splitlines():
        if line.startswith("wild-track "):
            records.append((line.split()[1:], []))
        elif line.startswith("wild-foot "):
            records[-1][1].append(tuple(map(float, line.split()[1:])))
    unique = []
    for track, feet in records:
        if unique and track == unique[-1][0]:
            assert feet == unique[-1][1], "repeated draw changed the pose"
        else:
            unique.append((track, feet))
    assert len(unique) >= 90 and len({t[0] for t, _ in unique}) == 1
    assert all(t[2:5] == ["0", "cpu", "Walk"] for t, _ in unique)
    return unique


def check(log, baseline=None):
    rows = frames(log)
    if baseline:
        reference = frames(baseline)
        assert [r[0] for r in reference] == [r[0] for r in rows], "different trajectory or clip"
        assert not any(feet for _, feet in reference)
    slip = [0., 0.]
    error = [0., 0.]
    contacts = pairs = 0
    prev = {}
    for _, feet in rows:
        assert [f[0] for f in feet] == [0, 1, 2, 3]
        for foot, stance, weight, *coords in feet:
            assert weight == 1 and all(map(isfinite, coords))
            if not stance:
                prev.pop(foot, None)
                continue
            contacts += 1
            for i, index in enumerate((0, 3)):
                error[i] += abs(coords[index+2])
                if foot in prev:
                    slip[i] += hypot(coords[index]-prev[foot][index], coords[index+1]-prev[foot][index+1])
            pairs += int(foot in prev)
            prev[foot] = coords
    assert pairs >= 2*len(rows)
    print(f"{len(rows)} poses, {pairs} stance pairs, "
          f"slip {1000*slip[0]/pairs:.3f} -> {1000*slip[1]/pairs:.3f} mm/frame, "
          f"gap {1000*error[0]/contacts:.3f} -> {1000*error[1]/contacts:.3f} mm")
    assert slip[1] < .25*slip[0] and error[1]/contacts < .005


if __name__ == "__main__":
    check(*sys.argv[1:])
