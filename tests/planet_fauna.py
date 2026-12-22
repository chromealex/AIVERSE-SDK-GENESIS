#!/usr/bin/env python3
"""Animals of the living planets: every species of examples/atlas/fauna.js has a body that is whole, and a name in every language."""
import json
import re
import struct
import sys
import zlib
from pathlib import Path

ATLAS = Path(__file__).resolve().parents[1] / "examples" / "atlas"
CLIPS = ({"walk", "idle", "graze", "lower"}, {"flap", "soar"})


def main():
    text = (ATLAS / "fauna.js").read_text(encoding="utf-8")
    who = text[text.index("const WHO = {"):text.index("/* ---------- shaders")]
    kinds = re.findall(r'\{ body: "([^"]+)", name: "([^"]+)"([^\n]*)\},?\n', who)
    facts = json.loads((ATLAS / "fauna" / "fauna.json").read_text(encoding="utf-8"))
    bad = []
    if len(kinds) != who.count("body:") or not kinds:
        bad.append("a line of WHO this test cannot read")
    if {b for b, _, _ in kinds} != set(facts):
        bad.append(f"WHO and fauna.json differ: {sorted({b for b, _, _ in kinds} ^ set(facts))}")
    earth = who[who.index('"Earth"'):who.index("],\n  \"")]
    for body, name, rest in kinds:
        f = facts.get(body)
        if not f:
            continue
        flies = "fly:" in rest
        if set(f["clips"]) != CLIPS[flies]:
            bad.append(f"{body}: clips {sorted(f['clips'])}")
        real = f'"{body}"' in earth
        if real != ("latin" in f) or real != ("lands:" in rest) or real == ("id" in f):
            bad.append(f"{body}: a real species has a Latin name and lands, a computed one the id of the model")
        data = zlib.decompress((ATLAS / "fauna" / f"{body}.bin").read_bytes())
        n, rows, bones, _ = struct.unpack_from("<4I", data)
        levels = [struct.unpack_from("<2I", data, 16 + 8 * i) for i in range(n)]
        size = 16 + 8 * n + sum(v * 28 + i * 2 + (-i * 2) % 4 for v, i in levels) + rows * bones * 24
        if n != 3 or size != len(data) or rows != sum(c[1] for c in f["clips"].values()) or max(v for v, _ in levels) > 65535:
            bad.append(f"{body}: broken file")
        if not levels[0][1] > levels[1][1] > levels[2][1]:
            bad.append(f"{body}: far copies are not lighter")
        if (ATLAS / "fauna" / f"{body}.webp").read_bytes()[8:12] != b"WEBP":
            bad.append(f"{body}: no picture")
    for lang in sorted((ATLAS / "lang").glob("*.js")):
        words = lang.read_text(encoding="utf-8")
        bad += [f"{lang.name}: no word for {name}" for name in sorted({k[1] for k in kinds}) if f'"{name}":' not in words]
    print("\n".join(bad) or f"{len(kinds)} species, all whole and named")
    return bool(bad)


if __name__ == "__main__":
    sys.exit(main())
