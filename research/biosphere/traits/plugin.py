"""Read-only assay of existing schema 21, without the experimental header."""
import csv
import json
import subprocess
import sys


def run(seed, key):
    cfg = dict(seed=seed, sourceRegion=47, interval=1, mapInterval=1)
    if key != "baseline":
        cfg[key] = 0
    data = json.loads(subprocess.check_output([sys.argv[1], json.dumps(cfg), "--earth-ocean"]))
    assert data["schema"] == 21 and data["elementBalance"]
    assert all(data["settings"][k] == v for k, v in cfg.items())
    rows = data["history"]
    assert [r["tick"] for r in rows] == list(range(513))
    assert all(r["planet"]["population"] == sum(r["ecosystems"]["chemical"]) for r in rows)
    # This marker is scoped to the photo guild, absent in these samples.
    assert not any(r["isolation"]["occupied"] or r["isolation"]["fstDefined"] for r in rows)
    counts = [r["planet"]["population"] for r in rows]
    active = [r["tick"] for r in rows if r["planet"]["population"]]
    shares = [r["inheritance"]["sharesPpm"] for r in rows]
    assert all(sum(p) == 1000000 * bool(n) for p, n in zip(shares, counts))
    kinds = [sum(x > 0 for x in p) for p in shares]
    result = dict(seed=seed, zeroed=key, first=min(active, default=-1), last=max(active, default=-1),
                  active=len(active), peak=max(counts), peakProfiles=max(kinds),
                  moreProfilesThanCount=sum(k > n for k, n in zip(kinds, counts)),
                  peakCooperationPermille=max(r["inheritance"]["cooperationPermille"] for r in rows),
                  peakColonyPpm=max(r["multicellularity"]["sharesPpm"][1] for r in rows),
                  peakDivisionPpm=max(r["multicellularity"]["sharesPpm"][2] for r in rows),
                  peakSpentPermille=max(r["development"]["spentPermille"] for r in rows))
    return result, rows


writer = None
for seed in (42, 1, 2, 3):
    for key in ("baseline", "driftPermille", "variationPermille", "cooperationPermille",
                "iceFeedbackPermille", "exchangePermille"):
        result, rows = run(seed, key)
        if key == "baseline":
            baseline = rows
        result["changedCounts"] = sum(a["ecosystems"]["chemical"] != b["ecosystems"]["chemical"]
                                      for a, b in zip(rows, baseline))
        if key == "driftPermille":
            assert rows == baseline
        if key == "variationPermille":
            assert result["peakProfiles"] <= 1
        if writer is None:
            writer = csv.DictWriter(sys.stdout, fieldnames=result, lineterminator="\n")
            writer.writeheader()
        writer.writerow(result)
