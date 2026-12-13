"""Run every preregistered case. Default mode compares without modifying the tree."""
import argparse
import csv
import io
import json
from itertools import product
from math import sqrt, log2
from pathlib import Path
from statistics import median

from model import CASES, SEEDS, State, Dynamics, start


def graph_metrics(x, graph):
    active = {i for i, v in enumerate(x) if v >= 0.05}
    links = {(i, j) for i, j in graph if i in active and j in active}
    reach = links.copy()
    for k in active:
        reach.update({(i, j) for i in active for j in active
                      if (i, k) in reach and (k, j) in reach})
    return len(active), len(links), any((i, i) in reach for i in active)


def observe(state, graph, previous):
    n = len(state.cells)
    x = [r[1:] for r in state.cells]
    s = list(map(sum, x))
    mean = sum(s)/n
    active = [v >= 0.35 for v in s]
    runs = sum(v and not active[i-1] for i, v in enumerate(active))
    if state.case == "isolated":
        # Separate open segments in each region. Count only those with an exterior.
        runs = 0
        for half in (active[:n//2], active[n//2:]):
            if not all(half):
                runs += sum(v and (not i or not half[i-1]) for i, v in enumerate(half))
    contrast, memory, diversity = [], [], []
    for i, (v, a) in enumerate(zip(x, s)):
        if not a:
            continue
        p = [y/a for y in v]
        contrast.append(abs(sum(p[:2])-sum(p[2:])))
        diversity.append(-sum(y*log2(y) for y in p if y))
        if previous and active[i] and sum(previous[i]) >= 0.35:
            old = previous[i]
            memory.append(1-0.5*sum(abs(y-z/sum(old)) for y, z in zip(p, old)))
    def avg(vals):
        return sum(vals)/len(vals) if vals else None
    nodes, arcs, cycles = zip(*(graph_metrics(v, graph) for v in x))
    return dict(case=state.case, seed=state.seed, time=state.step//state.rate,
                bound=mean, contrast=avg(contrast), spread=sqrt(sum((a-mean)**2 for a in s)/n),
                cycle_fraction=avg(cycles), active_nodes=avg(nodes), active_edges=avg(arcs),
                diversity_bits=avg(diversity), memory=avg(memory), occupied=avg(active),
                patches=runs, signed=sum(sum(v[:2])-sum(v[2:]) for v in x)/n,
                work=state.work, heat=state.heat, upkeep=state.upkeep,
                cross=state.crossing, material_in=state.incoming, material_out=state.outgoing,
                exported_work=state.export, formed=state.formed, destroyed=state.destroyed)


def snapshot(state, record):
    return dict(time=record['time'], state=state.cells, cost=state.upkeep,
                carried_work=state.export, similarity=record['memory'],
                patches=record['patches'], crossing=state.crossing)


def run(case, seed, n=16, rate=8, save=False):
    state = start(case, seed, n, rate)
    dynamics = Dynamics(state)
    history, snapshots = [], []
    longest = [0]*n
    durations = [0]*n
    previous = None
    error = [0.]*3
    for t in range(65):
        if t:
            for _ in range(rate):
                residuals = dynamics.advance(state)
                error = [max(a, abs(b)) for a, b in zip(error, residuals)]
        if t == 31:
            state = State.load(state.dump())
            dynamics = Dynamics(state)
        record = observe(state, dynamics.graph, previous)
        history.append(record)
        previous = [r[1:] for r in state.cells]
        for i, x in enumerate(previous):
            durations[i] = durations[i]+1 if sum(x) >= 0.35 else 0
            longest[i] = max(longest[i], durations[i])
        if save:
            snapshots.append(snapshot(state, record))
    summary = dict(history[-1], n=n, rate=rate, max_samples=max(longest),
                   mass_error=error[0], energy_error=error[1], stock_error=error[2],
                   graph=" ".join(f"{i}>{j}" for i, j in dynamics.graph))
    return history, summary, snapshots


def format_value(x):
    return format(x, ".10g") if isinstance(x, float) else x


def table(rows):
    buf = io.StringIO()
    out = csv.DictWriter(buf, rows[0], lineterminator="\n")
    out.writeheader()
    for row in rows:
        out.writerow({k: format_value(v) for k, v in row.items()})
    return buf.getvalue()


def evaluate(base):
    answers = []
    for a, b, field in (("open", "cut", "bound"), ("open", "linear", "contrast"),
                        ("open", "random", "contrast"), ("gradient", "uniform", "spread"),
                        ("open", "porous", "spread"), ("open", "porous", "cross"),
                        ("open", "autonomous", "bound"), ("open", "throughflow", "bound"),
                        ("open", "off", "bound"), ("pulseA", "pulseB", "signed")):
        deltas = [base[a, seed][-1][field]-base[b, seed][-1][field] for seed in SEEDS]
        answers.append(dict(a=a, b=b, field=field, minimum=min(deltas), median=median(deltas),
                            maximum=max(deltas), positive=sum(v>0 for v in deltas),
                            zero=sum(v==0 for v in deltas), negative=sum(v<0 for v in deltas)))
    return answers


def simulate():
    base, summaries, sensitivity = {}, [], []
    packet = None
    for case, seed in product(CASES, SEEDS):
        export = (case, seed) == ("open", 42)
        rows, result, snapshots = run(case, seed, save=export)
        base[case, seed] = rows
        summaries.append(result)
        if export:
            packet = dict(schema="C5/1", case=case, seed=seed, n=16, rate=8,
                          graph=edges_as_list(result), regions=[[0, 8], [8, 16]],
                          origin="empty-bound", parent=None, transmission_bits=None,
                          evolvability=None, grant=None, history=snapshots)
    for seed in SEEDS:
        cache = {(16, 8): base["open", seed]}
        for key in [(16, 16), (16, 32), (8, 32), (32, 32)]:
            rows, summary, _ = run("open", seed, *key)
            cache[key] = rows
            summaries.append(summary)
        for a, b in (((16, 8), (16, 16)), ((16, 16), (16, 32)),
                     ((8, 32), (16, 32)), ((16, 32), (32, 32))):
            lo, hi = cache[a], cache[b]
            worst = max(abs(x['bound']-y['bound']) for x, y in zip(lo, hi))
            sensitivity.append(dict(seed=seed, n1=a[0], rate1=a[1], n2=b[0], rate2=b[1],
                                    final_delta=hi[-1]['bound']-lo[-1]['bound'],
                                    contrast_delta=hi[-1]['contrast']-lo[-1]['contrast'],
                                    max_delta=worst, within=int(worst <= 0.01)))
        for u, v in zip(base["exchange", seed], base["open", seed]):
            if dict(u, case="open") != v:
                raise ArithmeticError("exchange reference differs")
    yield "records.csv", table([r for rows in base.values() for r in rows])
    yield "summary.csv", table(summaries)
    yield "sensitivity.csv", table(sensitivity)
    yield "pairs.csv", table(evaluate(base))
    yield "example.json", json.dumps(packet, allow_nan=False, separators=(",", ":"))+"\n"


def edges_as_list(result):
    return [list(map(int, e.split(">"))) for e in result["graph"].split()]


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    for filename, body in simulate():
        path = Path(__file__).with_name(filename)
        if args.write:
            path.write_bytes(body.encode())
        elif path.read_bytes() != body.encode():
            raise SystemExit("replay mismatch in " + filename)
        print(filename, len(body.splitlines()), "lines")
