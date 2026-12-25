"""The time slider of the atlas: examples/evolution.py on a coarse grid of ages, and its words in every language.

    python3 tests/evolution.py GENESIS_EXOPLANET GENESIS_GLOBE
"""
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "examples"))


def words():
    """Every Russian string of time.js has a line in each dictionary, and every event has its words."""
    page = (ROOT / "examples/atlas/time.js").read_text(encoding="utf-8")
    keys = set(re.findall(r"T\('((?:[^'\\]|\\.)*)'", page + "".join((ROOT / "examples/site" / f).read_text(encoding="utf-8") for f in ("epochs.js", "works.js"))))
    assert len(keys) > 100, len(keys)
    nation = ROOT / "src/Nation.h"      # the steps of the peoples, named on the scale of years
    if nation.exists():
        tables = re.findall(r"k(?:Steps|Life)\[\d\]\[kEras\]\{(.*?)\}\}\};", nation.read_text(encoding="utf-8"), re.S)
        said = set(re.findall(r'\{"([^"]+)","[^"]+"\}', "}".join(t + "}" for t in tables)))
        assert len(said) > 50, len(said)
        keys |= said
    for lang in sorted((ROOT / "examples/atlas/lang").glob("*.js")):
        have = set(json.loads(f'"{k}"') for k in re.findall(r'^"((?:[^"\\]|\\.)*)":', lang.read_text(encoding="utf-8"), re.M))
        assert not keys - have, (lang.name, sorted(keys - have)[:5])
    told = set(re.findall(r"^  (\w+):(?:e|\(\)|\(e,d\))=>", page, re.M))
    story = (ROOT / "examples/evolution.py").read_text(encoding="utf-8")
    said = set(re.findall(r'"id": "(\w+)"', story)) | set(re.findall(r'say\("(\w+)"', story)) | {"runaway", "frozen", "airless", "thaw", "climate", "swallowed", "tip"}
    assert said <= told, said - told


def main():
    words()
    try:
        import numpy as np
        from PIL import Image
        import drift
        import evolution as ev
    except ImportError as e:
        print(f"words checked; the generator needs numpy and Pillow: {e}")
        return 77
    # The red giant: both ends are Schroeder & Smith (2008), and it only grows between them.
    rise = [ev.giant(1 + (ev.TIP - 1) * i / 50)[0] for i in range(51)]
    assert abs(rise[0] - 1) < 1e-6 and abs(rise[-1] * 1.84 - 2730) < 1 and all(p < q for p, q in zip(rise, rise[1:]))
    exe, globe = map(Path, sys.argv[1:3])
    drift.EVERY = 180
    ev.STEP = 5.0                                   # a few ages instead of thirty
    with tempfile.TemporaryDirectory(prefix="evolution-") as tmp:
        tmp = Path(tmp)
        for name, stem in ((exe, "genesis_exoplanet"), (globe, "genesis_globe")):
            (tmp / f"{stem}{ev.EXE}").write_bytes(name.read_bytes())
            (tmp / f"{stem}{ev.EXE}").chmod(0o755)
        z = np.arange(-4096, 4096, 1, dtype=np.float32).reshape(64, 128)
        ev.write_heights(tmp / "h.bin", z)
        assert np.abs(ev.read_heights(tmp / "h.bin") - z).max() <= 4
        req = {"planet": "earth"}
        r = subprocess.run([str(tmp / f"genesis_globe{ev.EXE}"), json.dumps(req), str(tmp / "earth" / "globe"), "--width", "512"], capture_output=True, text=True)
        assert r.returncode == 0, r.stderr
        # An own planet at another age (examples/site/forge/past.js): heights drawn before keep the numbers its animals are made by, measured ones have none.
        for flag, own in (("--drawn", True), ("--relief", False)):
            r = subprocess.run([str(tmp / f"genesis_globe{ev.EXE}"), json.dumps(req), str(tmp / flag), "--width", "512", flag, str(tmp / "earth/globe/height.bin")], capture_output=True, text=True)
            g = json.loads((tmp / flag / "globe.json").read_text(encoding="utf-8")) if not r.returncode else {}
            assert ("make" in g) == own and g.get("relief") == ("drawn" if own else "measured"), (flag, r.stderr)
        assert ev.build(tmp, tmp / "earth", req, print)
        d = json.loads((tmp / "earth/evolution/evolution.json").read_text(encoding="utf-8"))
        F = d["frames"]
        assert Image.open(tmp / "earth/evolution/maps.jpg").size == (1024, 256 * d["maps"])
        assert all(p["t"] <= q["t"] for p, q in zip(F, F[1:])) and F[0]["t"] == 0 and F[-1]["t"] == d["endGyr"]
        assert all(p[0] < q[0] and p[1] < q[1] for p, q in zip(d["scale"], d["scale"][1:])) and d["scale"][-1] == [d["endGyr"], 1]
        assert all(0 <= f["map"] < d["maps"] and f["from"] in ("model", "rocks", "papers") for f in F)
        # What the model does not compute carries no numbers of air.
        assert all(f["o2"] is None and f["pressurePa"] is None for f in F if f["from"] == "papers")
        now = next(f for f in F if f["t"] == d["nowGyr"])
        assert now["surfaceC"] == 15 and abs(now["pressurePa"] - 101325) < 100 and now["sea"] == "water"
        assert [f["climate"] for f in F if f["t"] > d["nowGyr"] and f["from"] == "model"][-1] == "runaway"
        ids = [e["id"] for e in d["events"]]
        assert {"disc", "moon", "magma", "rain", "snowball1", "oxygen", "animals", "runaway", "giant", "swallowed"} <= set(ids)
        assert all(e.get("cite") for e in d["events"] if e["from"] in ("rocks",))
        # The plates: today nothing is turned, 180 Myr ago Brazil lay against Africa, and nothing changes its size.
        plates = json.loads((tmp / "earth/evolution/drift.json").read_text(encoding="utf-8"))
        turns, ages = np.array(plates["turns"]).reshape(len(plates["ages"]), plates["plates"], 4), plates["ages"]
        assert np.allclose(np.abs(np.linalg.norm(turns, axis=2)), 1, atol=1e-3) and ages == sorted(ages) and plates["cells"] == sorted(plates["cells"])
        today = min(range(len(ages)), key=lambda i: abs(ages[i] - plates["now"]))
        assert np.allclose(np.abs(turns[today, :, 3]), 1, atol=1e-4)
        rows = [p["id"] for p in json.loads((ROOT / "examples/planets/earth-plates.json").read_text(encoding="utf-8"))["plates"]]
        then = turns[min(range(len(ages)), key=lambda i: abs(ages[i] - plates["now"] + .18))]
        coast = [drift.spin(then[rows.index(i)], drift.point(np.float64(a), np.float64(b))) for i, a, b in ((201, -7.0, -35.0), (701, 3.0, 10.0))]
        assert np.degrees(np.arccos(coast[0] @ coast[1])) < 10
        assert Image.open(tmp / "earth/evolution/drift.jpg").size == (1536, 256 * len(plates["cells"]))
        assert {"columbia", "rodinia", "oldPangaea", "atlantic"} <= set(ids)
        # No plants on land before the rocks show them.
        assert all(f["trees"] == 0 for f in F if f["t"] < d["nowGyr"] - 0.471)
    print("ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
