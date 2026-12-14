"""C++ runtime plan parity: byte-identical canonical plan JSON for every reference
and for random trait vectors. Usage: morph_parity.py <morph binary> [random count]."""
import json
import random
import subprocess
import sys
import tempfile
from pathlib import Path

import morphospace as m
from morphospace import traits


def cxx(binary, vector, seed):
    with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False) as f:
        json.dump(vector, f)
    proc = subprocess.run([binary, "plan", f.name, str(seed)], capture_output=True, text=True)
    Path(f.name).unlink()
    return proc.returncode, proc.stdout.strip(), proc.stderr.strip()


def python(vector, seed):
    try:
        return json.dumps(m.plan(vector, seed), sort_keys=True, separators=(",", ":"), allow_nan=False)
    except ValueError as exc:
        return None


def rand_vector(rng):
    v = {"version": traits.VERSION, "plant": rng.choice([0.0, 0.0, 1.0, rng.random()])}
    for name, rule in traits.FIELDS.items():
        if name in ("version", "plant", "appendages") or rng.random() < .4:
            continue
        v[name] = sample(rng, rule)
    if v["plant"] < 1 and rng.random() < .8:
        items = []
        for _ in range(rng.randint(0, 4)):
            a = {"kind": rng.choice(traits.APPENDAGE["properties"]["kind"]["enum"])}
            for name, rule in traits.APPENDAGE["properties"].items():
                if name != "kind" and rng.random() < .6:
                    a[name] = sample(rng, rule)
            items.append(a)
        v["appendages"] = items
    # Keep generated plans small enough to compare quickly.
    for key, cap in (("segments", 24), ("orders", 3), ("branches", 6), ("leaves", 12),
                     ("leafDivisions", 4), ("axes", 4), ("ribs", 6), ("sensors", 6)):
        if key in v:
            v[key] = min(v[key], cap)
    return v


def sample(rng, rule):
    kind = rule["type"]
    if kind == "string":
        return rng.choice(rule["enum"])
    if kind == "array":
        return [round(rng.random(), 3) for _ in range(3)]
    lo, hi = rule["minimum"], rule["maximum"]
    if kind == "integer":
        return rng.randint(lo, min(hi, lo + 12))
    hi = min(hi, max(lo * 50, 2.0))
    return lo + (hi - lo) * rng.random()


def main():
    binary = sys.argv[1]
    count = int(sys.argv[2]) if len(sys.argv) > 2 else 200
    failures = 0
    cases = [(m.read(p), seed) for p in sorted((Path(m.__file__).parent / "references").glob("*.json"))
             for seed in (42, 43, 0, 4294967295)]
    cases += [(m.read(p), seed) for p in sorted((Path(m.__file__).parent / "forms").glob("*.json"))
              for seed in (42, 7)]
    rng = random.Random(20261214)
    cases += [(rand_vector(rng), rng.randrange(2**32)) for _ in range(count)]
    # Plants with carnivorous organs, and animals with membranes and plates.
    rng = random.Random(20261215)
    for _ in range(count // 2):
        v = rand_vector(rng)
        v["leaves"] = max(v.get("leaves", 0), 1) if v["plant"] > 0 else v.get("leaves", 0)
        organs = ("trap", "pitcher") if v["plant"] > 0 else ("membrane", "plate")
        for _ in range(rng.randint(1, 2)):
            a = {"kind": rng.choice(organs)}
            for name, rule in traits.APPENDAGE["properties"].items():
                if name != "kind" and rng.random() < .6:
                    a[name] = sample(rng, rule)
            v.setdefault("appendages", []).append(a)
        cases.append((v, rng.randrange(2**32)))
    for vector, seed in cases:
        expected = python(vector, seed)
        code, out, err = cxx(binary, vector, seed)
        ok = out == expected if expected is not None else code != 0
        if not ok:
            failures += 1
            if failures <= 5:
                print("MISMATCH", json.dumps(vector)[:300], seed, err[:200])
                if expected and out:
                    i = next((k for k, (a, b) in enumerate(zip(out, expected)) if a != b), min(len(out), len(expected)))
                    print("  py :", expected[max(0, i-80):i+80])
                    print("  c++:", out[max(0, i-80):i+80])
    print(f"plan parity: {len(cases)-failures}/{len(cases)} identical")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
