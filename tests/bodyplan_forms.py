"""Planet body plans are valid Morphospace plans.

Runs `bodyplan<mode> --vectors` (six presets and seven far-from-Earth planets),
checks every plan's trait vector with morphospace.traits and builds its part
plan with morphospace.plan. The mesher is not involved.
"""
import json
import subprocess
import sys

import morphospace
from morphospace import traits


def main(binary):
    out = subprocess.run([binary, "--vectors"], check=True, stdout=subprocess.PIPE, timeout=600)
    rows = [json.loads(line) for line in out.stdout.decode().splitlines() if line.strip()]
    assert len(rows) == 13, len(rows)
    seen = set()
    for row in rows:
        for plan in row["plans"]:
            vector = traits.validate(plan["vector"])
            parts = morphospace.plan(vector, 7)["parts"]
            limbs = sum(1 for p in parts if p["role"] == "limb")
            # A flippered swimmer's limbs are paddles: drawn as fins, not walking limbs.
            walking = 0 if plan.get("form") == "flippered" else 2 * plan["legPairs"]
            assert limbs == walking, (plan["niche"], plan.get("form"), limbs, plan["legPairs"])
            seen.add(traits.canonical(plan["vector"]))
    assert len(seen) > 40, len(seen)
    print("body plan forms ok:", len(seen), "distinct vectors")


if __name__ == "__main__":
    main(sys.argv[1])
