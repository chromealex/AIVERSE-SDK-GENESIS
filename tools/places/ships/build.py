"""Wrecks of examples/places, each in its own file here; what they share is in yard.py and in tools/places/wrecks.py.

    python3 tools/places/ships/build.py [model ...]               # examples/places/models/<model>.glb
    python3 tools/places/ships/build.py --pictures [model ...]    # models/<model>.webp for the cards
"""
import importlib
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent)]
import wrecks  # noqa: E402

MODELS = sorted(p.stem for p in HERE.glob("*.py") if p.stem not in ("yard", "boats", "fleet", "liners", "wooden", "rigs", "build"))

if __name__ == "__main__":
    pictures = sys.argv[1:2] == ["--pictures"]
    names = [n.replace("_", "-") for n in sys.argv[1 + pictures:] or MODELS]
    if pictures:
        wrecks.pictures(names)
    else:
        for name in names:
            path = wrecks.OUT / (name + ".glb")
            model = importlib.import_module(name.replace("-", "_")).build()
            triangles = wrecks.kit.write_glb(model, path)
            wrecks.append_grown(model, path)
            print(f"{name:20s}{triangles:8d} triangles{sum(len(g[1]) for g in model.grown):7d} grown{path.stat().st_size // 1000:7d} KB", flush=True)
