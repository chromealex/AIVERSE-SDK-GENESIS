"""Audit the recorded and counterfactual multicellularity thresholds in both numeric modes."""
import argparse
import csv
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "examples"))
from multicell_limits import DESTINATION, LIMITS, advance, audit, limits, records, replay, snapshot, trials


def controls():
    assert advance(0, 0, 1000) == (25, 0)
    assert advance(1000, 1000, 0) == (930, 1000)
    assert advance(340, 20, 340) == (340, 19)
    for support in range(341, 360):
        assert advance(support, 20, support) == (support, 20)
    assert advance(360, 20, 360) == (360, 21)
    assert advance(0, 1, 0) == (0, 0)
    assert replay([(1000,) * 6] * 512)["firstThreshold"] == 42
    for i, key in enumerate(LIMITS):
        values = [1000] * 6
        values[i] = 359
        assert replay([values] * 512)["peakOrganization"] == 0
        assert replay([values] * 512, (key,))["firstThreshold"] == 42
    for v in [(0, 1000), (1000, 0)]:
        assert replay([v + (1000,) * 4] * 512, LIMITS)["peakSupport"] == 0
    # Nonzero support under controlled inputs, including a work split with a remainder.
    row = dict(tick=1, lines=[dict(count=n) for n in (400, 900, 0, 0)], liquidPermille=[750],
               membranes=dict(workJ=101, usefulJ=50), aerobicJ=40,
               planet=dict(pressurePa=100000), oxygenPpm=50000,
               multicellularity=dict(sharesPpm=[0, 123, 999877], supportPermille=999),
               development=dict(rolesPpm=[0] + [250000] * 4, organsPermille=[800, 200],
                                budgetPermille=700, spentPermille=100, supportPermille=400))
    prev = dict(inheritance=dict(cooperationPermille=1000), development=row["development"])
    assert limits(row, prev, dict(organizationPermille=1000)) == (1000, 750, 1, 500, 999, 400)


def corrupt(data):
    last = data["history"][-1]
    for owner, key in ((last, "support"), (last, "organization"), (data["events"], "multicellular"),
                       (last["multicellularity"], "firstColony"), (last["development"], "supportPermille")):
        owner[key] += 1
        try:
            audit(data)
        except ValueError:
            pass
        else:
            raise AssertionError(f"Undetected discrepancy in {key}")
        finally:
            owner[key] -= 1


def check(bridge):
    result = []
    for schema, cfg in trials():
        data = snapshot(bridge, schema, cfg)
        group = list(records(data))
        baseline = group[0]
        assert baseline["omitted"] == "none"
        assert baseline["firstThreshold"] == data["events"]["multicellular"]
        assert len({r["omitted"] for r in group}) == len(group) == 2 ** len(LIMITS)
        if not cfg:
            corrupt(data)
        if schema == 20 and not cfg:
            assert baseline["firstLife"] == -1 and all(r["firstThreshold"] == -1 for r in group)
        if schema == 20 and cfg.get("sourceRegion") == 47:
            assert baseline["firstColonyShare"] == 88 and baseline["firstColony"] == 356
            assert baseline["firstDifferentiatedShare"] == 211 and baseline["firstDifferentiation"] == -1
            assert baseline["peakDifferentiatedPpm"] == 28413 and baseline["peakCapacity"] == 0
            successful = [r for r in group if r["firstThreshold"] >= 0]
            assert successful[0]["omitted"] == "work+oxygen+differentiation+development"
            assert successful[0]["firstThreshold"] == 463
        if schema == 21 and cfg == {"sourceRegion": 47}:
            assert baseline["firstLife"] == 52 and baseline["occupiedWetSteps"] == 3
            assert baseline["firstColonyShare"] == 53 and baseline["firstColony"] == -1
            assert baseline["firstDifferentiatedShare"] == -1
            assert all(r["firstThreshold"] == -1 for r in group)
        result.extend({key: str(value) for key, value in r.items()} for r in group)
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    native = parser.parse_args().native
    controls()
    with DESTINATION.open(encoding="utf-8", newline="") as stream:
        expected = list(csv.DictReader(stream))
    for mode in (0, 1):
        assert check(native / f"specimens{mode}") == expected
    print(len(expected), "multicellularity diagnostics matched in both numeric modes")
