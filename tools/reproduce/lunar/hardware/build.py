"""Build the lunar hardware in Blender and store it as GLB files.

    pip install bpy numpy
    python3 tools/reproduce/lunar/hardware/build.py [name ...]
"""
# GPU-TWIN: exempt — offline asset authoring only.
from pathlib import Path
import sys

from kit import write_glb
import instruments
import landers
import rovers

OUTPUT = Path(__file__).resolve().parents[4] / "docs/lunar/craft/hardware"

if __name__ == "__main__":
    models = {**rovers.CRAFT, **landers.CRAFT, **instruments.CRAFT}
    OUTPUT.mkdir(parents=True, exist_ok=True)
    for name in sys.argv[1:] or models:
        path = OUTPUT / (name + ".glb")
        triangles = write_glb(models[name](), path)
        print(f"{name:14s}{triangles:7d} triangles{path.stat().st_size // 1000:6d} KB")
