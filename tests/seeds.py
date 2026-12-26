"""A page reads every planet's seed as it is written: JSON.parse() keeps 53 bits of a number, and another seed is another planet.

    python3 tests/seeds.py [genesis_globe]      # what is told of a planet by the tool as well
    python3 tests/seeds.py --fix                # long seeds that stand as numbers become text, with the digits a page made of them (after a merge)
"""
import json
import re
import subprocess
import sys
import tempfile
from decimal import Decimal
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
# Planets people have seen keep the seed they were seen with. Vihor is the one that has all its digits.
SEEN = {"life-aera": "1753362629165262000", "life-lethe": "4450912626212366000", "life-vihor": "11341461096369591362", "film-edmunds": "9765867813867672000"}
SEED = re.compile(r'("seed":\s*)(\d+)(?![\d.])')


def page(n):
    """The digits JavaScript writes for a whole number it has read."""
    return str(int(Decimal(repr(float(n)))))


def lists():
    for folder in ("examples/site", "examples/world", "tools/world"):
        yield from sorted((ROOT / folder).rglob("*.json"))


def bodies(o):
    if isinstance(o, dict):
        if isinstance(o.get("numbers"), dict) and "id" in o:
            yield o["id"], o["numbers"].get("seed")
        for v in o.values():
            yield from bodies(v)
    elif isinstance(o, list):
        for v in o:
            yield from bodies(v)


def main():
    if sys.argv[1:] == ["--fix"]:
        for f in lists():
            text = f.read_text(encoding="utf-8")
            new = SEED.sub(lambda m: f'{m[1]}"{page(m[2])}"' if int(m[2]) > 2 ** 53 else m[0], text)
            if new != text:
                f.write_text(new, encoding="utf-8")
                print(f.relative_to(ROOT))
        return
    seeds = 0
    for f in lists():
        text = f.read_text(encoding="utf-8")
        long = [m[2] for m in SEED.finditer(text) if int(m[2]) > 2 ** 53]
        assert not long, f"{f.relative_to(ROOT)}: {len(long)} long seeds stand as numbers, a page rounds them; python3 tests/seeds.py --fix"
        seeds += len(re.findall(r'"seed":\s*"\d+"', text))
    assert seeds > 1900, seeds
    seen = {i: str(s) for n in ("alien", "films") for i, s in bodies(json.loads((ROOT / f"examples/site/{n}/systems.json").read_text(encoding="utf-8")))}
    for i, s in SEEN.items():
        assert seen[i] == s, f"{i} is another planet than people have seen: seed {seen[i]}, not {s}"
    if sys.argv[1:]:
        with tempfile.TemporaryDirectory() as d:
            asks = Path(d) / "asks.txt"
            asks.write_text(json.dumps({"id": "55-cnc-b-b", "exoplanet": {"massEarth": 1, "radiusEarth": 1, "semiMajorAU": 1, "starTemperatureK": 5772, "starMassSun": 1}}) + "\n", encoding="utf-8")
            out = subprocess.run([sys.argv[1], "--numbers", str(asks)], capture_output=True, text=True, encoding="utf-8")
        told = json.loads("{" + out.stdout.strip().rstrip(",") + "}")["55-cnc-b-b"]["seed"]
        kept = json.loads((ROOT / "examples/world/worlds.json").read_text(encoding="utf-8"))["55-cnc-b-b"]["seed"]
        assert told == kept, (told, kept)
    print(seeds, "seeds a page reads as they are written")


if __name__ == "__main__":
    main()
