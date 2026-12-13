"""Audit two packaged bridges and check a separate, offline choice experiment."""
import argparse
import csv
import io
import json
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent


def audit(bridge):
    cases = [
        ("ocean", {}), ("ocean-no-ice", {"iceFeedbackPermille": 0}),
        ("ocean-no-exchange", {"exchangePermille": 0}),
        ("ocean-no-relay", {"transmissionPermille": 0}),
        ("legacy", {}), ("legacy-no-relay", {"transmissionPermille": 0}),
        ("legacy-no-challenge", {"challengePermille": 0}),
    ]
    baseline = None
    for name, changes in cases:
        ocean = name.startswith("ocean")
        request = dict(interval=1, **changes)
        if ocean:
            request.update(seed=42, sourceRegion=47, mapInterval=1)
        mode = "--earth-ocean" if ocean else "--intelligence"
        data = json.loads(subprocess.check_output([bridge, json.dumps(request), mode]))
        assert data["schema"] == (21 if ocean else 9)
        assert data["elementBalance"] and data["energyResidualJ"] == 0
        assert all(data["settings"][k] == v for k, v in request.items())
        rows = data["history"]
        assert [r["tick"] for r in rows] == list(range(513))
        if name == "ocean":
            baseline = rows
        elif name == "ocean-no-relay":
            assert rows == baseline
        e = data["events"]
        if ocean:
            assert all(not sum(r["strategyPpm"]) and not r["transferPlan"] for r in rows)
        if name == "legacy-no-relay":
            assert e["planning"] == 230 and e["cumulativeCulture"] == -1
        if name == "legacy":
            assert e["cumulativeCulture"] == 256
        # The bridge reports plans, not deliveries. Reprice the listed actions.
        costs = {1: 6, 2: 5, 3: 6, 6: 4, 7: 2, 8: 2, 9: 2}
        for r in rows:
            assert r["transferCost"] == sum(costs[a] for a in r["transferPlan"])
        live = [r["tick"] for r in rows if any(line["count"] for line in r["lines"])]
        yield dict(case=name, schema=data["schema"], first=min(live, default=-1),
                   last=max(live, default=-1), active=len(live), supportMax=max(r["support"] for r in rows),
                   learning=e["learning"], planning=e["planning"], culture=e["cumulativeCulture"],
                   plans=sum(bool(r["transferPlan"]) for r in rows),
                   inheritedFinal=rows[-1]["inherited"], pairFinal=rows[-1]["pairCost"],
                   transferFinal=rows[-1]["transferCost"])


def summarize(content):
    rows = list(csv.DictReader(io.StringIO(content.decode())))
    assert len(rows) == 360
    for signal in ("stable", "noise"):
        reference = {}
        for policy in ("reset", "blind", "relay", "retain"):
            group = [r for r in rows if r["signal"] == signal and r["policy"] == policy]
            by_seed = {}
            for r in group:
                seed = int(r["seed"])
                assert int(r["paidU"]) == (60 if policy == "blind" else 96) + int(r["taught"])
                assert int(r["earnedU"]) == 16 * int(r["hits"])
                assert int(r["netU"]) == int(r["earnedU"]) - int(r["paidU"])
                assert 128 + int(r["netU"]) == 16 * int(r["packets"]) + int(r["remainingU"])
                by_seed[seed] = by_seed.get(seed, 0) + int(r["netU"])
            assert set(by_seed) == {42, *range(1, 9)}
            if policy == "reset":
                reference = by_seed
            print(signal, policy, "hits", sum(int(r["hits"]) for r in group),
                  "netU", sum(by_seed.values()), "wins vs reset",
                  sum(v > reference[k] for k, v in by_seed.items()))


def verify(name, content, write):
    path = HERE / name
    if write:
        path.write_bytes(content)
    elif content != path.read_bytes():
        raise SystemExit(f"Mismatch in {name}")
    print(name, len(content.splitlines()) - 1, "rows")


def main():
    if not __debug__:
        raise SystemExit("Run without -O to enable checks")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build_root", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    root = args.build_root.resolve()
    runs = list(audit(root / "native/specimens0"))
    assert runs == list(audit(root / "native/specimens1"))
    buf = io.StringIO()
    writer = csv.DictWriter(buf, runs[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(runs)
    with tempfile.TemporaryDirectory(dir=root) as tmp:
        exe = Path(tmp) / "check"
        subprocess.run(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror", "-pedantic",
                        "check.cpp", "-o", exe], cwd=HERE, check=True)
        choices = subprocess.check_output([exe])
        assert choices == subprocess.check_output([exe])
    summarize(choices)
    verify("bridge.csv", buf.getvalue().encode(), args.write)
    verify("choices.csv", choices, args.write)


if __name__ == "__main__":
    main()
