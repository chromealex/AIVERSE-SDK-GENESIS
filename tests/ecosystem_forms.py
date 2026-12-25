"""Evolved ecosystem bodies are valid Morphospace plans.

Runs `ecosystem<mode> --forms` (four planets, 12288 windows each), checks
every population-mean trait vector with morphospace.traits and builds its
part plan with morphospace.plan. The mesher is not involved.
"""
import json
import subprocess
import sys

import morphospace
from morphospace import traits


def main(binary):
    out = subprocess.run([binary, "--forms"], check=True, stdout=subprocess.PIPE, timeout=600)
    rows = [json.loads(line) for line in out.stdout.decode().splitlines() if line.strip()]
    assert len(rows) == 4, rows
    plans = {}
    for row in rows:
        form = row["form"]
        vector, seed = form["vector"], int(form["seed"])
        traits.validate(vector)
        parts = morphospace.plan(vector, seed)["parts"]
        assert parts, row
        plans[(row["gravity_mg"], row["hazard"])] = (vector, parts)
        print(row["gravity_mg"], row["hazard"], form["genes"], vector["cover"],
              len(vector["appendages"]), "parts", len(parts))
    # A hazardous world evolves an armoured cover the safe world does not.
    assert plans[(1000, 8)][0]["cover"] in ("shell", "scales"), plans[(1000, 8)][0]["cover"]
    assert plans[(1000, 0)][0]["cover"] not in ("shell", "scales")
    assert len({traits.canonical(v) for v, _ in plans.values()}) == 4
    print("ecosystem forms ok")


if __name__ == "__main__":
    main(sys.argv[1])
