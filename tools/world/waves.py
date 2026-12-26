"""How the peoples of the invented planets spread over the galaxy: examples/site/alien/waves.json and a file of places for each, for alien/wave.js.

    python3 tools/world/waves.py path/to/world_diaspora_told [--check]

Run it when src/Starflight.h, src/Diaspora.h, src/Choice.h, src/Thrust.h, src/StarWork.h, src/Farship.h, src/Shipform.h or the numbers of ChoicePeople.h change; --check says if that was forgotten.
"""
import json
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ALIEN = Path(__file__).resolve().parents[2] / "examples/site/alien"
# Who they are, when they can go and with what engines the tool works out by the general model of a people: names of examples/world/ChoicePeople.h.
FOLK = {"life-vihor": "Vihor", "life-aera": "Aera", "life-lethe": "Lethe"}


def main(exe, check):
    systems = json.loads((ALIEN / "systems.json").read_text(encoding="utf-8"))["systems"]
    asked = [(p, s) for s in systems for p in s["planets"] if p["id"] in FOLK]
    with tempfile.TemporaryDirectory() as tmp:
        def ask(q):
            p, s = q
            file = Path(tmp) / (p["id"] + ".bin")
            r = subprocess.run([exe, str(file), FOLK[p["id"]], *map(str, (s["ra"], s["dec"], s["pc"], p["spaceport"]["tall"], p["spaceport"]["craft"]))], capture_output=True, check=True)
            return p["id"], json.loads(r.stdout), file.read_bytes()
        with ThreadPoolExecutor(3) as pool:
            told = list(pool.map(ask, asked))
    words = json.dumps({k: v for k, v, _ in told}, ensure_ascii=False, indent=1) + "\n"
    # A row of numbers on one line, or the forms would take a line for each of them.
    words = re.sub(r"\[\s+([-\d.e+,\s]+?)\s+\]", lambda m: "[" + re.sub(r"\s+", "", m[1]) + "]", words)
    files = {ALIEN / "waves.json": words.encode(), **{ALIEN / "waves" / (k + ".bin"): b for k, _, b in told}}
    if check:
        # Another compiler may round a place otherwise; what is said has to agree to a hundredth.
        was = json.loads((ALIEN / "waves.json").read_text(encoding="utf-8"))
        bad = [k for k, v, b in told if k not in was or any(abs(was[k][n] - v[n]) > .01 * abs(v[n]) for n in ("places", "last", "half", "hopLy", "wait")) or any(abs(was[k].get("ship", {}).get(n, 0) - v["ship"][n]) > .01 * abs(v["ship"][n]) for n in ("heads", "aged", "tonnes", "fuel", "ringKm")) or any(abs(a - b) > .02 for n in ("seen", "heat") for a, b in zip(was[k]["light"][n], v["light"][n])) or len((ALIEN / "waves" / (k + ".bin")).read_bytes()) != len(b)]
        print("run tools/world/waves.py: " + ", ".join(bad) if bad else "waves: all is well")
        return bool(bad)
    (ALIEN / "waves").mkdir(exist_ok=True)
    for f, b in files.items():
        f.write_bytes(b)
        print(f.name, len(b))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1], "--check" in sys.argv))
