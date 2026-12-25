"""What the peoples of the invented planets have at a small body they take metal from: `mine` of a spaceport in systems.json.

    python3 tools/world/mines.py path/to/skymetal [--check]

Run it after tools/world/spaceports.py and when src/Skymetal.h, src/Choice.h or src/Phenomena.h change; --check says if that was forgotten. The year they begin is
counted from the first start of the people on the page, for the calendar of src/Choice.h is another one.
"""
import json
import subprocess
import sys

from nations import ALIEN


def main(exe, check):
    path = ALIEN / "systems.json"
    text = path.read_text(encoding="utf-8")
    told = {q.pop("name"): q for q in map(json.loads, subprocess.run([exe, "told"], capture_output=True, check=True, text=True).stdout.splitlines())}
    wrong = 0
    for p in [b for s in json.loads(text)["systems"] for q in s["planets"] for b in [q, *q.get("moons", [])]]:
        t, port = told.get(p["id"].split("-")[-1].capitalize()), p.get("spaceport")
        if not t or not port:
            continue
        new = {k: v for k, v in t.items() if k != "after"} | {"from": round(port["years"][0] + t["after"])}
        print(p["id"], new)
        if port.get("mine") == new:
            continue
        wrong += 1
        at = text.index('"spaceport":{', text.index(f'"id":"{p["id"]}",')) + len('"spaceport":')
        was, end = json.JSONDecoder().raw_decode(text, at)
        text = text[:at] + json.dumps({"mine": new, **{k: v for k, v in was.items() if k != "mine"}}, separators=(",", ":")) + text[end:]
    json.loads(text)
    if check:
        return wrong
    path.write_text(text, encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1], "--check" in sys.argv))
