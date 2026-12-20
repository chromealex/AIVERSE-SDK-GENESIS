"""Deferred 8 x 4 orbital normal tiles in the same frame as moon.glb.

Use --source with normal.png from maps.py (8192 x 4096, LOLA LDEM_64).
Without it the local V5 LOLA LDEM_16 grid supplies the slopes at its native
resolution. No synthetic terrain or illumination is baked into the normals.
Attribution and tangent conventions are in docs/lunar-maps.md. To reproduce
the high-resolution source outside the repository, run from the SDK root:

    python3 tools/reproduce/lunar/maps.py --data "$DATA"
    python3 tools/reproduce/lunar/web_orbit.py --source "$DATA/normal.png" --out "$BUILD_ROOT/lunar-web-assets"

maps.py verifies the NASA masters before baking the V1 images. Add --offline
to the first command to require already downloaded masters.
For web_build.sh, export GENESIS_LUNAR_ORBIT_NORMAL="$DATA/normal.png".
"""
# GPU-TWIN: exempt — offline asset preparation via the existing map baker.
import argparse
import os
from pathlib import Path

import numpy as np
from PIL import Image

from maps import tangent_normals

EDGE = 1024
SIZE = (8 * EDGE, 4 * EDGE)
SOURCE = Path(__file__).resolve().parents[3] / "docs/lunar"


def orbital_normals(source):
    if source is not None:
        with Image.open(source) as image:
            if image.mode != "RGB" or image.size != SIZE:
                raise ValueError("Expected the V1 8192 x 4096 linear RGB normal.png")
            return image.copy()
    # Differentiate at the physical sample spacing before reconstruction.
    height = np.fromfile(SOURCE / "v5/globe.i16", "<i2").reshape(2880, 5760)
    normal = tangent_normals(height.astype(np.float32) * .5)
    return Image.fromarray(normal).resize(SIZE, Image.Resampling.BICUBIC)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--source", type=Path, default=os.getenv("GENESIS_LUNAR_ORBIT_NORMAL") or None,
                        help="V1 normal.png from maps.py")
    args = parser.parse_args()
    image = orbital_normals(args.source)
    folder = args.out / "orbit"
    if folder.is_symlink():
        raise ValueError("Unsafe output folder")
    folder.mkdir(exist_ok=True, parents=True)
    total = largest = 0
    # Pixel centres, west to east, north to south. Channels encode east,
    # north and up respectively. 4:4:4 preserves both signed slope channels.
    for y in range(4):
        for x in range(8):
            tile = image.crop((x*EDGE, y*EDGE, (x+1)*EDGE, (y+1)*EDGE))
            output = folder / f"{x}_{y}.jpg"
            if output.is_symlink():
                raise ValueError("Unsafe orbital tile output")
            tile.save(output, "JPEG", quality=92, optimize=True, subsampling=0)
            size = output.stat().st_size
            total += size
            largest = max(size, largest)
    print("Orbital normals", "LDEM_64" if args.source else "LDEM_16",
          "32 tiles, total bytes", total, "largest", largest)


if __name__ == "__main__":
    main()
