"""Deferred 8 x 4 orbital normal and colour tiles in the same frame as moon.glb.

Use --source with normal.png from maps.py (8192 x 4096, LOLA LDEM_64).
Without it the local V5 LOLA LDEM_16 grid supplies the slopes at its native
resolution. No synthetic terrain or illumination is baked into the normals.
Attribution and tangent conventions are in docs/lunar-maps.md. To reproduce
the high-resolution source outside the repository, run from the SDK root:

    python3 tools/reproduce/lunar/maps.py --data "$DATA"
    python3 tools/reproduce/lunar/web_orbit.py --source "$DATA/normal.png" --out "$BUILD_ROOT/lunar-web-assets"

maps.py verifies the NASA masters before baking the V1 images. Add --offline
to the first command to require already downloaded masters.
The TIFF next to normal.png supplies LROC colour, or specify --color
(GENESIS_LUNAR_ORBIT_COLOR). The fallback is the V1 4096 x 2048 GLB map.
For web_build.sh, export GENESIS_LUNAR_ORBIT_NORMAL="$DATA/normal.png".
"""
# GPU-TWIN: exempt — offline asset preparation via the existing map baker.
import argparse
import os
from pathlib import Path

import numpy as np
from PIL import Image

from geometry import unpack
from io import BytesIO
from maps import tangent_normals, open_map, source as verified, COLOR

EDGE = 1024
SIZE = (8 * EDGE, 4 * EDGE)
SOURCE = Path(__file__).resolve().parents[3] / "docs/lunar"


# Above 67.5 degrees the longitudinal derivative of a lat/lon chart
# diverges. Fit one azimuthal equidistant sector inside each existing
# 45-degree page, leaving gutters at the pole and the equatorial join.
CAP, ORIGIN, GAIN = .125, .007, .85


def polar_mesh(pos, normal, tangent, uv, faces):
    centres = uv[faces].mean(axis=1)
    chart = np.where(np.minimum(centres[:, 1], 1-centres[:, 1]) < CAP,
                     1+np.floor(8*centres[:, 0]).astype(int), 0)
    # Duplicate only seam vertices. Preserve all original triangle positions.
    keys, remap = np.unique(faces+len(uv)*chart[:, None], return_inverse=True)
    index, sector = keys % len(uv), keys // len(uv)
    active = sector > 0
    tex, tang = uv[index], tangent[index]
    u, v = tex[active].T
    centre = (sector[active]-.5)/8
    angle = 2*np.pi*(u-centre)
    sign = np.where(v < .5, 1, -1)
    r = np.minimum(v, 1-v)*GAIN
    x, y = centre+.5*r*np.sin(angle), ORIGIN+r*np.cos(angle)
    tex[active] = np.column_stack((x, np.where(v < .5, y, 1-y)))
    east = tang[active, :3]
    north = np.cross(normal[index[active]], east)
    tang[active, :3] = east*np.cos(angle[:, None])-north*(sign*np.sin(angle))[:, None]
    triangles = remap.reshape(faces.shape)
    # Regression: one unit of rim travel must cost a comparable number of
    # texels in any direction, even on triangles touching the exact pole.
    for pole in (-1, 1):
        cap = triangles[(chart != 0) & (pole * (.5-centres[:, 1]) > 0)]
        a = normal[index[cap]]
        b = tex[cap]*np.array([2*np.pi, np.pi])
        if not len(cap) or np.max(a[:, :, 1]*pole) < .999999:
            raise ValueError("Missing polar fan")
        jacobian = np.linalg.pinv(a[:, 1:]-a[:, :1]) @ (b[:, 1:]-b[:, :1])
        singular = np.linalg.svd(jacobian, compute_uv=False)
        if not np.all((singular > .80) & (singular < .90)):
            raise ValueError("Stretched polar UV chart")
    return pos[index], normal[index], tang, tex, triangles


def polar_map(image, normal):
    """Inverse of polar_mesh, evaluated in texel centres before slicing JPEGs."""
    width, height = image.size
    target = image.copy()
    # Do not let a pole sample the opposite hemisphere. The first 0.007
    # of each edge and the last 0.012 before the join are texture guards.
    rows = int(.119*height)
    half = width//8
    x = 2*((np.arange(half)+.5)/width-.0625)
    y = (np.arange(rows)[:, None]+.5)/height-ORIGIN
    angle = np.clip(np.arctan2(x, y), -np.pi/8-.045, np.pi/8+.045)
    theta = np.cos(angle)[:, :, None]
    turn = np.sin(angle)[:, :, None]
    for side in [0, 1]:
        signs = 1-2*side
        radius = np.hypot(x, y)/GAIN
        row = np.clip((side+signs*radius)*height-.5, 0, height-1)
        j = np.floor(row).astype(int)
        fy = (row-j)[:, :, None]
        # Read only used source rows. Both ends of the meridian wrap.
        offset = j.min()
        src = np.asarray(image.crop((0, offset, width, j.max()+2)))
        j -= offset
        for sector in range(8):
            column = width*((sector+.5)/8+angle/(2*np.pi))-.5
            i = np.floor(column).astype(int)
            fx = (column-i)[:, :, None]
            a, b = i % width, (i+1) % width
            pixels = ((src[j, a]*(1-fx)+src[j, b]*fx)*(1-fy)+
                      (src[j+1, a]*(1-fx)+src[j+1, b]*fx)*fy)
            if normal:
                e, n = pixels[:, :, :1]-127.5, pixels[:, :, 1:2]-127.5
                pixels[:, :, :1] = 127.5+e*theta-signs*n*turn
                pixels[:, :, 1:2] = 127.5+signs*e*turn+n*theta
            tile = Image.fromarray(np.uint8(np.clip(pixels+.5, 0, 255)))
            if side:
                tile = tile.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
            target.paste(tile, (sector*half, side*(height-rows)))
    return target


def check_polar_sampling():
    """Probe real raster row order and all eight longitudes in each cap."""
    w, h = 1024, 512
    y, x = np.indices((h, w))
    gradient = np.stack((255*(x+.5)/w, 255*(y+.5)/h, 255*(y+.5)/h), axis=-1)
    probe = np.asarray(polar_map(Image.fromarray(np.uint8(gradient+.5)), False))
    for side in [0, 1]:
        for sector in range(8):
            for angle in [-.27, 0, .27]:
                for r in [.022, .064, .11]:
                    centre = (sector+.5)/8
                    i = int(w*(centre+.5*GAIN*r*np.sin(angle)))
                    j = int(h*(ORIGIN+GAIN*r*np.cos(angle)))
                    pixel = probe[h-1-j if side else j, i].astype(float)
                    expected = np.array([centre+angle/(2*np.pi), 1-r if side else r])
                    if np.max(np.abs(pixel[:2]-255*expected)) > 3:
                        raise ValueError("Polar texture orientation mismatch")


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
    parser.add_argument("--color", type=Path, default=os.getenv("GENESIS_LUNAR_ORBIT_COLOR") or None)
    args = parser.parse_args()
    check_polar_sampling()
    if not args.color and args.source and (args.source.parent / COLOR).is_file():
        args.color = args.source.parent / COLOR
    save(args.out, orbital_normals(args.source), "", EDGE, 92,
         "LDEM_64" if args.source else "LDEM_16")
    if args.color:
        if args.color.name != COLOR:
            raise ValueError("Expected the CGI Moon Kit LROC master")
        with open_map(verified(args.color.parent, COLOR, True)) as image:
            color = image.resize((6144, 3072), Image.Resampling.LANCZOS)
    else:
        doc, data = unpack((SOURCE / "moon.glb").read_bytes())
        view = doc["bufferViews"][doc["images"][0]["bufferView"]]
        start = view.get("byteOffset", 0)
        with Image.open(BytesIO(data[start:start+view["byteLength"]])) as image:
            color = image.convert("RGB").resize((6144, 3072), Image.Resampling.LANCZOS)
    save(args.out, color, "color_", 768, 94, "LROC" if args.color else "LROC V1 4K")


def save(out, image, prefix, edge, quality, label):
    image = polar_map(image, not prefix)
    folder = out / "orbit"
    if folder.is_symlink():
        raise ValueError("Unsafe output folder")
    folder.mkdir(exist_ok=True, parents=True)
    total = largest = 0
    # Keep the 8 x 4 geographic page identifiers for the streaming ranker.
    # 4:4:4 preserves both signed chart-space slope channels.
    for y in range(4):
        for x in range(8):
            tile = image.crop((x*edge, y*edge, (x+1)*edge, (y+1)*edge))
            output = folder / f"{prefix}{x}_{y}.jpg"
            if output.is_symlink():
                raise ValueError("Unsafe orbital tile output")
            tile.save(output, "JPEG", quality=quality, optimize=True, subsampling=0)
            size = output.stat().st_size
            total += size
            largest = max(size, largest)
    print("Orbital", label,
          "32 tiles, total bytes", total, "largest", largest)


if __name__ == "__main__":
    main()
