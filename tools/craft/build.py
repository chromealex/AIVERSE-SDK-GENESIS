"""Build the spacecraft of one body in Blender and store them as GLB files (docs/craft.md).

    pip install bpy numpy
    python3 tools/craft/build.py venus [model ...]
    python3 tools/craft/build.py --index
"""
# GPU-TWIN: exempt — offline asset authoring only.
from pathlib import Path
import importlib
import json
import sys

ROOT = Path(__file__).resolve().parents[2]
CRAFT = ROOT / "examples/craft"


def index():
    """Which craft belongs to which body, so that the page never asks for a file that is not there."""
    bodies = {}
    for path in sorted(CRAFT.glob("*.json")):
        if path.name != "index.json":
            data = json.loads(path.read_text("utf-8"))
            bodies[data["body"]] = [c["id"] for c in data["craft"]]
    (CRAFT / "index.json").write_text(json.dumps(bodies, indent=1) + "\n", "utf-8")
    print("index:", {k: len(v) for k, v in bodies.items()})


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    if sys.argv[1] != "--index":
        sys.path[:0] = [str(ROOT / "tools/reproduce/lunar/hardware"), str(ROOT / "tools/craft")]
        from kit import write_glb
        models = importlib.import_module(sys.argv[1]).CRAFT
        (CRAFT / "models").mkdir(parents=True, exist_ok=True)
        for name in sys.argv[2:] or models:
            path = CRAFT / "models" / (name + ".glb")
            triangles = write_glb(models[name](), path)
            print(f"{name:18s}{triangles:7d} triangles{path.stat().st_size // 1000:6d} KB")
    index()
