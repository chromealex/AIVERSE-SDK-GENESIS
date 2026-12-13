"""Replay C before observing C5. Default mode reads and verifies the artifacts."""
import argparse
import csv
import io
from pathlib import Path
import sys
import unittest

from controls import controls, fmt
from observer import METHODS, contacts, inspect, segment
from charts import draw

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import baseline
import model


def table(rows):
    out = io.StringIO()
    w = csv.DictWriter(out, list(rows[0]), lineterminator="\n")
    w.writeheader()
    w.writerows(rows)
    return out.getvalue()


def replay(case, seed, ref):
    state = model.start(case, seed)
    dynamics = model.Dynamics(state)
    frames = {name: [] for name in METHODS}
    for t in range(65):
        if t:
            for _ in range(8):
                dynamics.advance(state)
        before = state.dump()
        cells = tuple(tuple(row[1:]) for row in state.cells)
        for method in METHODS:
            frames[method].append(segment(t, cells, method, case == "isolated"))
        if before != state.dump():
            raise AssertionError("diagnostic modified state")
        record = ref[case, seed, t]
        if len(frames["raw"][-1].arcs) != int(record["patches"]):
            raise AssertionError(("patches", case, seed, t))
        for field, measured in (("bound", sum(map(sum, cells))/16),
                                ("work", state.work), ("heat", state.heat)):
            if not abs(float(record[field])-measured) <= 1e-7:
                raise AssertionError((field, case, seed, t))
    return frames


def examine():
    with (baseline.BASE / "records.csv").open() as f:
        ref = {(r["case"], int(r["seed"]), int(r["time"])): r for r in csv.DictReader(f)}
    if len(ref) != 12870:
        raise AssertionError("expected the complete original matrix")
    summary, example = [], None
    for case in model.CASES:
        for seed in model.SEEDS:
            histories = replay(case, seed, ref)
            if case == "reset" and seed == 42:
                example = histories["raw"]
            for method, history in histories.items():
                changed = sum(len(a.arcs) != len(b.arcs)
                              for a, b in zip(history, histories["raw"]))
                summary.append(dict(case=case, seed=seed, method=method,
                                    disagree=changed, **inspect(history)))
    return summary, example


def sample(history):
    records = []
    for frame in history:
        if not frame.arcs:
            records.append(dict(time=frame.t, start=None, cells=None, mix=None, previous=None,
                                kind="filled" if frame.filled else "empty", support="none",
                                J=None, D=None))
        else:
            events = contacts(history[frame.t-1], frame) if frame.t else ()
            for a in frame.arcs:
                for e in [e for e in events if e.right == a.key] or [None]:
                    records.append(dict(time=frame.t, start=a.key, cells=" ".join(map(str, a.cells)),
                                        mix=" ".join(map(fmt, a.mix)), previous=e.left if e else None,
                                        kind=e.kind if e else "initial", support=e.support if e else "none",
                                        J=fmt(e.j) if e else None, D=fmt(e.d) if e else None))
    return records


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    scores, graph, fixtures = controls()
    suite = unittest.defaultTestLoader.discover(str(HERE), pattern="test_observer.py")
    if not unittest.TextTestRunner().run(suite).wasSuccessful():
        raise SystemExit(1)
    summary, example = examine()
    outputs = {"controls.csv": table(scores), "edges.csv": table(graph),
               "histories.csv": table(summary), "reset.csv": table(sample(example)),
               "events.svg": draw(fixtures, example)}
    for filename, contents in outputs.items():
        path = HERE / filename
        if args.write:
            path.write_bytes(contents.encode())
        elif path.read_bytes() != contents.encode():
            raise AssertionError(filename)
    print(f"C5 provenance: {len(scores)} fixture views, {len(summary)} histories by mask, "
          "12,870 original snapshots matched")


if __name__ == "__main__":
    main()
