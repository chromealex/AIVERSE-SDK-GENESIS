#!/usr/bin/env python3
"""Table of a recording of view.pulse(): python3 pulse_table.py FILE.jsonl ... Milliseconds of the processor, means over the pictures;
page.idle, page.stood: ms before the picture in which the page had nothing to do or waited for the card; side.percent: share of the sides drawn.

`render` holds the passes drawn within it (shadows, opaque, blend); a layer.NAME is the sum of what that layer does in every pass."""
import json, sys

for path in sys.argv[1:]:
    rows = [json.loads(line) for line in open(path) if line.strip()]
    rows = [r for r in rows if "f" in r]
    if not rows:
        print(path, "is empty"); continue
    n, sums, peak = len(rows), {}, {}
    for r in rows:
        for k, v in r["s"].items():
            sums[k] = sums.get(k, 0) + v; peak[k] = max(peak.get(k, 0), v)
    ms = sorted(r["ms"] for r in rows); body = sum(r.get("body", 0) for r in rows) / n
    top = ("choose", "ask", "roof", "depth", "prepare", "grow", "submit", "render", "prisma", "trim")
    print(f"{path}: {n} pictures, {sum(ms)/n:.1f} ms from start to start, median {ms[n//2]:.1f}, 95 % {ms[int(n*.95)]:.1f}, longest {ms[-1]:.1f}")
    print(f"  scene on the processor {body:.1f} ms, of it outside every scope {body-sum(sums.get(k, 0) for k in top)/n:.1f}")
    for k, v in sorted(sums.items(), key=lambda kv: -kv[1]):
        if v / n >= .03: print(f"  {v/n:7.2f}  longest {peak[k]:6.1f}  {k}")
