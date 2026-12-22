"""Painted surfaces (skin.py) for our own models of Venus and of the craft in more.py and near.py.

    pip install bpy numpy scipy pillow
    python3 tools/craft/skins.py [--draft] [model ...]

A craft that never landed has no dust. The landers of Venus carry a little of its dark soil: the pictures of Venera 13 and 14
show grains and lumps on the landing ring. How much of it lies there today nobody knows.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import sys
from pathlib import Path

import bpy
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/reproduce/lunar/hardware"), str(ROOT / "tools/craft")]
import more
import near
import skin
import venus

SOIL = np.array((.115, .085, .060), "f4")           # basalt grains, linear; Venera 13 without the orange of the air
LANDED = {"venera_7": .30, "venera_9": .28, "venera_11": .28, "venera_13": .28, "vega_lander": .28, "pioneer_small": .30, "pioneer_large": .30}
FINE = {*LANDED, "mro", "mars_express", "tgo", "hope", "nozomi", "tiangong", "chandra", "xmm_newton", "magellan"} - {"pioneer_small"}      # pictures of 2048, the rest 1024
CRAFT = {**venus.CRAFT, **more.CRAFT, **near.CRAFT}
CRAFT.pop("minerva")                                # 12 cm: solid() welds its thin cells together, it keeps the finishes of kit.py


if __name__ == "__main__":
    small = "--draft" in sys.argv
    for name in [a for a in sys.argv[1:] if a[0] != "-"] or CRAFT:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        skin.dress(CRAFT[name](), ROOT / "examples/craft/models" / (name + ".glb"), size=2048 if name in FINE and not small else 1024,
                   dust=LANDED.get(name, 0), tint=SOIL)
