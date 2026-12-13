"""Check plugin counters against the 48 prebiotic histories at a34f0bc."""
import csv
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
FIELDS = dict(pathPairs="connected", overCapacityPairs="over", eligiblePairs="eligible",
              grossMoved="gross", netIn="netIn", moved="moved")


def check(bridge, ref):
    request = dict(seed=int(ref["seed"]), mobilityPermille=int(ref["mobilityPermille"]),
                   migrationPermille=600, interval=1)
    data = json.loads(subprocess.check_output([bridge, json.dumps(request), "--earth-prebiotic"]))
    assert data["schema"] == 19 and data["elementBalance"] and len(data["history"]) == 513
    assert all(data["settings"][k] == v for k, v in request.items())
    steps = [r["ecosystems"] for r in data["history"]]
    for r in steps:
        assert 0 <= r["eligiblePairs"] <= min(r["pathPairs"], r["overCapacityPairs"])
        assert r["moved"] == r["netIn"] <= r["grossMoved"]
        assert not r["grossMoved"] or r["eligiblePairs"]
    for k, col in FIELDS.items():
        assert sum(r[k] for r in steps) == int(ref[col]), (request, k)
    assert data["history"][-1]["planet"]["population"] == int(ref["final"])


if __name__ == "__main__":
    path = ROOT / "data/migration-48.csv"
    assert hashlib.sha256(path.read_bytes()).hexdigest() == (
        "e8b6b81144b31290eea810dd036831ffb77e837638b51527133463c9066fe3de")
    with path.open() as f:
        refs = list(csv.DictReader(f))
    assert {(int(r["seed"]), int(r["mobilityPermille"])) for r in refs} == {
        (s, m) for s in (42, *range(1, 16)) for m in (0, 500, 1000)} and len(refs) == 48
    with ThreadPoolExecutor(3) as pool:
        for mode in range(2):
            bridge = Path(sys.argv[1]).resolve() / f"specimens{mode}"
            list(pool.map(lambda ref: check(bridge, ref), refs))
            print(mode, "48 histories matched", {k: sum(int(r[v]) for r in refs)
                                                  for k, v in FIELDS.items()}, flush=True)
