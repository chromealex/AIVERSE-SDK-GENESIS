"""How the peoples of the invented planets spread over the galaxy: examples/site/alien/waves.json and a file of places for each, for alien/wave.js.

    python3 tools/world/waves.py path/to/world_diaspora_told [--check]

Run it when src/Starflight.h, src/Diaspora.h or the numbers below change; --check says if that was forgotten.
"""
import json
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ALIEN = Path(__file__).resolve().parents[2] / "examples/site/alien"
# From src/Choice.h, the general model of a people (docs/choice.md), of the year in which it can first send ten thousand to another star:
# kg, years of life, births a year when well off (births * (1 - calms)), enough W a head, urge, W of the whole people then, the most it ever has.
FOLK = {
    "life-vihor": (33.3, 65.7, .0062, 6.06e4, .00129, 6.6e15, 1.9e25),
    "life-aera": (117.1, 75.3, .0054, 1.56e5, .00121, 9.0e15, 8.3e24),
    "life-lethe": (120.9, 74.4, .0055, 1.59e5, .00132, 6.9e15, 4.3e24),
}


def main(exe, check):
    systems = json.loads((ALIEN / "systems.json").read_text(encoding="utf-8"))["systems"]
    asked = [(p, s) for s in systems for p in s["planets"] if p["id"] in FOLK]
    with tempfile.TemporaryDirectory() as tmp:
        def ask(q):
            p, s = q
            star = s["star"]
            light = star["radiusSun"] ** 2 * (star["kelvin"] / 5772) ** 4
            file = Path(tmp) / (p["id"] + ".bin")
            args = [s["ra"], s["dec"], s["pc"], *FOLK[p["id"]], light, star["massSun"]]
            r = subprocess.run([exe, str(file), *map(repr, args)], capture_output=True, check=True)
            return p["id"], json.loads(r.stdout), file.read_bytes()
        with ThreadPoolExecutor(3) as pool:
            told = list(pool.map(ask, asked))
    words = json.dumps({k: v for k, v, _ in told}, ensure_ascii=False, indent=1) + "\n"
    files = {ALIEN / "waves.json": words.encode(), **{ALIEN / "waves" / (k + ".bin"): b for k, _, b in told}}
    if check:
        # Another compiler may round a place otherwise; what is said has to agree to a hundredth.
        was = json.loads((ALIEN / "waves.json").read_text(encoding="utf-8"))
        bad = [k for k, v, b in told if k not in was or any(abs(was[k][n] - v[n]) > .01 * abs(v[n]) for n in ("places", "last", "half", "hopLy", "wait")) or len((ALIEN / "waves" / (k + ".bin")).read_bytes()) != len(b)]
        print("run tools/world/waves.py: " + ", ".join(bad) if bad else "waves: all is well")
        return bool(bad)
    (ALIEN / "waves").mkdir(exist_ok=True)
    for f, b in files.items():
        f.write_bytes(b)
        print(f.name, len(b))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1], "--check" in sys.argv))
