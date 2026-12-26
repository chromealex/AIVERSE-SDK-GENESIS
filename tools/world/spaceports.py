"""Where the peoples of the invented planets start for space, with what, and how large their ships grow: `spaceport` of a planet in systems.json.

    python3 tools/world/spaceports.py path/to/world_spaceport_told [--check]

Run it after tools/world/alien.py, and when the numbers of a planet, src/Nation.h, src/Craftwork.h, src/Ascent.h, src/Shipwright.h, src/Outpost.h, src/Ferry.h, src/Thrust.h, src/Choice.h, src/Upways.h or src/Liner.h change; --check says if that was forgotten.
What a hand may set stays as it is: people, satellites, station, everyDays, first, fire; turn where no road of its own gives one.
"""
import json
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

from nations import ALIEN, near, seen

CRAFTS = ("cast", "grown", "spun", "frozen", "carved", "reef", "built")
# Grown by a long search, which another compiler may end in another place as good: made anew only with the rest, or when these are taken out by hand.
GROWN = ("form", "near", "home", "watch", "relay", "one", "ferry", "liner", "great")
HAND = {"turn": 90, "satellites": 24, "station": True, "moons": 1, "planets": 0, "everyDays": 5, "first": 2461391.1}


def main(exe, check):
    path = ALIEN / "systems.json"
    text = path.read_text(encoding="utf-8")
    planets = [b for s in json.loads(text)["systems"] for p in s["planets"] for b in [p, *p.get("moons", [])] if b.get("numbers", {}).get("stage") == "animals"]

    def ask(p):
        r = subprocess.run([exe, str(len(p.get("moons", []))), p["id"].split("-")[-1].capitalize() if p["id"].startswith("life-") else ""], input=json.dumps(seen(p["numbers"]), ensure_ascii=False).encode(), capture_output=True, check=True)
        return json.loads(r.stdout) if r.stdout.strip() else None
    with ThreadPoolExecutor(3) as pool:
        told = list(pool.map(ask, planets))
    wrong = 0
    for i, (p, t) in enumerate(zip(planets, told)):
        was = p.get("spaceport")
        if not t or not was and not t["way"]:
            continue
        if t["craft"] >= len(CRAFTS):           # a way that has no rockets of its own yet (examples/world/RocketForm.h)
            print(p["id"], "no rockets of this way yet")
            continue
        way = t.pop("way")
        t["craft"] = CRAFTS[t["craft"]]
        t["planets"] = int(t["years"][3] <= 0)  # by now one of theirs goes to other planets
        new = {**HAND, "people": i + 1, **(was or {}), **t}
        print(p["id"], {1: "tube", 3: "wings"}.get(t.get("road", {}).get("hold"), ("rocket", "thread", "river", "beam")[way]), new["lat"], new["lon"], new["tonnes"])
        if was and all(k in was for k in GROWN if k in new) and not near(*({k: v for k, v in o.items() if k not in GROWN} for o in (new, was))):
            continue
        wrong += 1
        said = '"spaceport":' + json.dumps(new, separators=(",", ":"))
        at = text.index(f'"id":"{p["id"]}",') + len(f'"id":"{p["id"]}",')
        if was:  # wherever it stood among the words of the planet
            old = text.index('"spaceport":', at)
            end = old + len('"spaceport":') + json.JSONDecoder().raw_decode(text[old + len('"spaceport":'):])[1]
            text = text[:old].rstrip(",") + text[end:] if text[end] == "}" else text[:old] + text[end + 1:]
        text = text[:at] + said + "," + text[at:]
    json.loads(text)
    if check:
        return wrong
    path.write_text(text, encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1], "--check" in sys.argv))
