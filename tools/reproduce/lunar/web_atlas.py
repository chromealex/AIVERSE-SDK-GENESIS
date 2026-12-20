"""Prepare the deferred lunar DEM and linear reflectance atlas for WebAtlas.h.

The source maps and their calibration limits are described in docs/lunar-maps.md.
All raster rows are north first. The global cells are centred, the Copernicus
elevation inset includes both boundary vertices. The site materials use relative
linear luminance, not an absolute bolometric albedo measurement.
"""
# GPU-TWIN: exempt — offline asset conversion.
import argparse
from io import BytesIO
from pathlib import Path

import numpy as np
from PIL import Image

from geometry import unpack

SOURCE = Path(__file__).resolve().parents[3] / "docs/lunar"


def encode_heights(metres, step):
    """Separate low/high bytes of zigzag row differences for outer gzip."""
    samples = np.rint(metres / step).astype(np.int32)
    delta = np.diff(samples, axis=1, prepend=np.zeros((len(samples), 1), np.int32))
    zig = (delta << 1) ^ (delta >> 31)
    if zig.max() >= 65536 or np.max(np.abs(samples * step)) > 15000:
        raise ValueError("elevation out of range")
    return zig.astype("<u2").view(np.uint8).reshape(-1, 2).T.tobytes()


def luminance(name, size, target):
    doc, data = unpack((SOURCE / name).read_bytes())
    view = doc["bufferViews"][doc["images"][0]["bufferView"]]
    start = view.get("byteOffset", 0)
    with Image.open(BytesIO(data[start:start+view["byteLength"]])) as image:
        if image.size != size:
            raise ValueError("unexpected lunar colour map dimensions")
        # Apply the sRGB transfer before resampling or mixing channels.
        c = np.arange(256, dtype=np.float32) / 255
        linear = np.where(c <= .04045, c / 12.92, ((c+.055) / 1.055)**2.4)
        y = np.zeros(size[::-1], np.float32)
        for channel, weight in zip(image.convert("RGB").split(), (.2126, .7152, .0722)):
            y += weight * linear[np.asarray(channel)]
        reduced = Image.fromarray(y).resize(target, Image.Resampling.BOX)
        return np.rint(255 * np.asarray(reduced)).astype(np.uint8).tobytes()


def build():
    # LDEM_16 and the uniform SLDEM2015 crop store half metres relative
    # to the 1737.4 km sphere. Average global cells, keep inset vertices.
    globe = np.fromfile(SOURCE / "v5/globe.i16", "<i2").reshape(1440, 2, 2880, 2)
    region = np.fromfile(SOURCE / "v4/region.i16", "<i2").reshape(2049, 2049)
    return b"LATLAS01" + b"".join((
        encode_heights(.5 * globe.mean(axis=(1, 3)), 8),
        encode_heights(.5 * region[::2, ::2], 2),
        luminance("moon.glb", (4096, 2048), (1920, 960)),
        luminance("copernicus.glb", (456, 456), (456, 456)),
    ))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    args.out.mkdir(exist_ok=True, parents=True)
    output = args.out / "atlas.bin"
    if output.is_symlink():
        raise ValueError("unsafe atlas output link")
    payload = build()
    output.write_bytes(payload)
    print("Lunar atlas bytes", len(payload))


if __name__ == "__main__":
    main()
