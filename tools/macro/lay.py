"""Where the stones lie that the pictures of the ground show: the viewer stands them there as bodies when one comes near.

    pip install numpy pillow
    python3 tools/macro/lay.py                  # examples/world/materials/lying.bin

The pictures of examples/atlas/ground were taken from above of beds strewn with the twelve stones of stones.bin
(tools/blender/ground.py, cover.py). Their dice are cast here again without Blender; tone and place in the palette are read
from the picture itself, so a body has the colour of what is drawn under it.

lying.bin, little endian: "LAY1", uint32 patches; per patch char[16] name, float side in metres, uint32 stones; then the stones of
all patches, 13 bytes each, large ones first:
  uint16 x, y      in 1/65536 of the side, y up the picture
  uint8 size       half the width: SMALL * 2^(v / 28) metres
  uint8 turn       round the upright, v / 256 of a circle; int8 tilt[2]: round x, then round y, v / 80 radians, before that
  uint8 model      of stones.bin
  int8 lift        of its soil line over the bed, v / 100 of the size
  uint8 flat       height against that of the model, v / 200
  uint8 tone       brightness of the picture there, v / 100; uint8 place: in the palette, v / 255
"""
import math
import struct
import sys
import types
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parents[2]
SMALL, LARGE = .0024, .13                       # metres; less than that is a matter of grains, more is a slab and not a stone
STREWN = ("sand", "pebbles", "soil", "slabs", "rock", "regolith")
HEAPED = ("gravel", "cobbles", "shells", "ash", "clay", "duricrust")

for name in ("bpy", "bmesh", "mathutils", "mathutils.bvhtree", "mathutils.noise"):
    sys.modules.setdefault(name, types.ModuleType(name))
for name in ("BVHTree", "Vector", "Matrix", "Quaternion", "Euler"):
    for m in ("mathutils", "mathutils.bvhtree"):
        setattr(sys.modules[m], name, object)
sys.modules["mathutils"].noise = sys.modules["mathutils.noise"]; sys.modules["mathutils"].bvhtree = sys.modules["mathutils.bvhtree"]
sys.path.insert(0, str(HERE / "tools" / "blender"))
import cover                                    # noqa: E402
import ground                                   # noqa: E402


class Heap(cover.Heap):
    """Notes what is laid instead of laying it."""
    def __init__(self, side, bed, rng):
        super().__init__(side, bed, rng); self.all = []

    def height(self, x, y): return 0.

    def put(self, thing, size, x, y, z, turn, tilt=(0, 0), tone=1., place=None, flat=1.):
        if isinstance(thing, int):
            self.all.append((x, y, size, turn, tilt[0], tilt[1], thing, z / size, flat))


def stones_of(name):
    """x, y, size, turn, two tilts, model, lift in sizes, height against the model's."""
    if name in STREWN:
        L = ground.PATCHES[name].side
        return L, [(x, y, r, turn, 0., 0., ground.KINDS.index(kind) * ground.EACH + int(which), -sink, 1.)
                   for x, y, r, kind, sink, tone, mask, turn, which in ground.strewn(name)]
    L, bed, look, fill = cover.MATERIALS[name]
    cover.stones = lambda kind: [ground.KINDS.index(kind) * ground.EACH + i for i in range(ground.EACH)]
    heap = Heap(L, bed, np.random.default_rng(sum(map(ord, name)))); fill(heap)
    return L, heap.all


def main():
    head, body = b"", b""
    for name in STREWN + HEAPED:
        L, all_ = stones_of(name); size = 1024
        tone = np.asarray(Image.open(HERE / "examples/atlas/ground" / f"{name}_tone.webp").convert("RGB"), np.float32) / 255
        rows, great = [], []
        for x, y, r, turn, a, b, model, lift, flat in sorted(all_, key=lambda s: -s[2]):
            if not SMALL <= r <= LARGE or any(math.hypot((x - q[0] + L / 2) % L - L / 2, (y - q[1] + L / 2) % L - L / 2) < q[2] * .62 for q in great if q[2] > r * 1.8):
                continue                        # too small, or under a larger one
            great.append((x, y, r)) if r > L * .004 else None
            c, d, n = x / L * size, (1 - y / L) * size, max(r * .5 / L * size, .5); k = int(math.ceil(n))
            i, j = np.meshgrid(np.arange(int(c) - k, int(c) + k + 1), np.arange(int(d) - k, int(d) + k + 1)); near = np.hypot(i + .5 - c, j + .5 - d) <= max(n, .8)
            seen = tone[j[near] % size, i[near] % size].mean(0)
            byte = lambda v: int(np.clip(round(v), 0, 255)); sign = lambda v: int(np.clip(round(v), -127, 127))
            rows.append(struct.pack("<HHBBbbBbBBB", int(x / L * 65536) & 65535, int(y / L * 65536) & 65535, byte(math.log2(r / SMALL) * 28), int(turn / (2 * math.pi) * 256) & 255,
                                    sign(a * 80), sign(b * 80), model, sign(lift * 100), byte(flat * 200), byte(seen[0] * 200), byte(seen[1] * 255)))
        head += struct.pack("<16sfI", name.encode(), L, len(rows)); body += b"".join(rows); print(name, L, len(rows), "of", len(all_))
    out = HERE / "examples/world/materials/lying.bin"; out.write_bytes(b"LAY1" + struct.pack("<I", len(STREWN + HEAPED)) + head + body); print(out.stat().st_size, "bytes")


if __name__ == "__main__":
    main()
