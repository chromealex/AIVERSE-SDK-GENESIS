"""Paired terminal differences. Use the seed pair as the sampling unit."""
import csv
from collections import defaultdict
from pathlib import Path
from statistics import mean, stdev

pairs = defaultdict(dict)
for r in csv.DictReader(Path(__file__).with_name("labels.csv").open()):
    n = int(r["N"])
    assert sum(int(r[f"g{i}"]) for i in range(8)) == n
    pairs[r["trial"], int(r["seed"])][int(r["side"])] = (int(r["g7"])/n, int(r["g3"])/n)
diff = {}
for trial in sorted({k for k, seed in pairs}):
    samples = [pairs[trial, seed] for seed in range(1, 129)]
    diff[trial] = [p[0][0]-p[1][0] for p in samples]
    print(trial, "chain A, chain B, square B, delta chain, MCSE",
          *(round(mean(p[k][i] for p in samples), 4) for k, i in [(0, 0), (1, 0), (1, 1)]),
          round(mean(diff[trial]), 4), round(stdev(diff[trial])/128**.5, 4))
assert all(d == 0 for d in diff["single"])
for other in ("contact", "uniform", "small"):
    delta = [a-b for a, b in zip(diff["split"], diff[other])]
    print("split minus", other, round(mean(delta), 4), "MCSE", round(stdev(delta)/128**.5, 4))
