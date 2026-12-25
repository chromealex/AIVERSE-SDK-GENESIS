"""Planet plant plans are valid Morphospace plans.

Runs `plantplan<mode> --vectors` (six presets and eight far-from-Earth planets),
checks every plan's plant trait vector with morphospace.traits and builds its
part plan with morphospace.plan. The mesher is not involved.
"""
import json
import subprocess
import sys

import morphospace
from morphospace import traits


def main(binary):
    out = subprocess.run([binary, "--vectors"], check=True, stdout=subprocess.PIPE, timeout=600)
    rows = [json.loads(line) for line in out.stdout.decode().splitlines() if line.strip()]
    assert len(rows) == 16, len(rows)
    seen, forms = set(), set()
    for row in rows:
        for plan in row["plans"]:
            vector = traits.validate(plan["vector"])
            parts = morphospace.plan(vector, 7)["parts"]
            assert any(p["role"] == "stem" for p in parts), plan["layer"]
            if plan["leaves"]:
                assert any(p["role"] in ("leaf", "leaflet") for p in parts), (plan["layer"], plan["habit"])
            seen.add(traits.canonical(plan["vector"]))
            forms.add((plan["habit"], plan["stem"], plan["leaf"]))
    assert len(seen) > 40, len(seen)
    assert len(forms) >= 8, sorted(forms)
    # Nitrogen-starved ground (argon-rich sky): snap traps when mild, pitchers when hot.
    assert {("rosette", "herbaceous", "trap"), ("rosette", "herbaceous", "pitcher")} <= forms, sorted(forms)
    print("plant plan forms ok:", len(seen), "distinct vectors,", len(forms), "growth forms")


if __name__ == "__main__":
    main(sys.argv[1])
