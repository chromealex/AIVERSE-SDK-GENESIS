"""Peoples of the invented planets, their whole history: some ten seconds of work for each, so the page gets it ready made.

    python3 tools/world/nations.py path/to/world_nation_told [--check]

examples/site/alien/systems.json -> examples/site/alien/nations.json, {id of a planet: nationTold() of examples/world/NationLand.h}. Run it again when the numbers of a planet
or src/Nation.h change; --check says if that was forgotten.
"""
import json
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from decimal import Decimal
from pathlib import Path

ALIEN = Path(__file__).resolve().parents[2] / "examples/site/alien"


def seen(numbers):
    """The numbers as the browser has them: JSON.parse() rounds a seed of twenty digits, and another seed is another people."""
    seed = numbers["seed"]
    return numbers if isinstance(seed, str) else {**numbers, "seed": int(Decimal(repr(float(seed))))}


def peoples(exe):
    planets = [b for s in json.loads((ALIEN / "systems.json").read_text(encoding="utf-8"))["systems"] for p in s["planets"] for b in [p, *p.get("moons", [])]]
    planets = [p for p in planets if p.get("numbers", {}).get("stage") == "animals"]

    def ask(p):
        r = subprocess.run([exe, str(len(p.get("moons", [])))], input=json.dumps(seen(p["numbers"]), ensure_ascii=False).encode(), capture_output=True, check=True)
        return json.loads(r.stdout or b"null") if r.stdout.strip() else None
    with ThreadPoolExecutor(3) as pool:
        return {p["id"]: h for p, h in zip(planets, pool.map(ask, planets)) if h}


def near(a, b, at=""):
    """Where two histories part; the last digits of a compiler are no difference."""
    if isinstance(a, dict) and isinstance(b, dict) and a.keys() == b.keys():
        return next((r for k in a if (r := near(a[k], b[k], f"{at}.{k}"))), None)
    if isinstance(a, list) and isinstance(b, list) and len(a) == len(b):
        return next((r for i in range(len(a)) if (r := near(a[i], b[i], f"{at}.{i}"))), None)
    number = isinstance(a, (int, float)) and isinstance(b, (int, float))
    return None if a == b or number and abs(a - b) <= max(.002, 1e-3 * max(abs(a), abs(b))) else f"{at}: {a} and {b}"


def main():
    now, file = peoples(sys.argv[1]), ALIEN / "nations.json"
    if "--check" not in sys.argv:
        file.write_text("{\n" + ",\n".join(f"{json.dumps(k)}:{json.dumps(v, ensure_ascii=False, separators=(',', ':'))}" for k, v in now.items()) + "\n}\n", encoding="utf-8")
    elif parted := near(json.loads(file.read_text(encoding="utf-8")), now):
        sys.exit(f"{file.name} is old, run tools/world/nations.py: {parted}")
    print({k: v.get("remakes") for k, v in now.items()})


if __name__ == "__main__":
    main()
