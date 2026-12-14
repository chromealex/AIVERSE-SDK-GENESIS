"""Cross-check an active --frozen run against the anonymous C23 journals."""
from collections import Counter
import json
import os
from pathlib import Path
from replay import AREA, git, need

JOURNAL = "817a032ae037895a2455183b1dc7fa4b282c65ad"


def evidence(row):
    p = row["proof"]
    return (p["sha256"],p["nodes"],p["depth"],p["reason"])


def compare(folder):
    expected = Counter()
    for name in ("formerOverlap","formerUnknown"):
        for line in git(JOURNAL,AREA+name+".jsonl").splitlines():
            r = json.loads(line)
            expected[(r["current"],*evidence(r))] += 1
    actual = Counter()
    for index in range(6):
        rows = json.loads((folder/f"{index}.forward").read_bytes())
        for row in rows:
            actual[(row["kind"],*evidence(row))] += 1
    print("C23 exact proofs",sum((actual & expected).values()),"/",sum(expected.values()))
    need(sum(expected.values())==109 and expected==actual,"journal mismatch")


if __name__=="__main__":
    root = Path(os.environ["BUILD_ROOT"])
    ref, = (p for p in root.glob("*/reference") if len(list(p.glob("*.forward")))==6)
    compare(ref)
