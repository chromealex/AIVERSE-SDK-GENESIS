"""Reproduce the external lunar texture cache for Visual V1. No engine state."""
from __future__ import annotations

import argparse
import hashlib
import json
import math
from pathlib import Path
import subprocess
import sys

import numpy as np
from PIL import Image, features

BASE = "https://assets.science.nasa.gov/content/dam/science/cds/svs/a000000/a004700/a004720/"
HEIGHT = "ldem_64_uint.tif"
COLOR = "lroc_color_16bit_srgb.tif"
# Full-resolution files on NASA's CGI Moon Kit page. A changed asset needs review.
SOURCES = {
    HEIGHT: (530934146, "0f40bce8b42864deddb6943a38474879e691d5b20647aa5e54c2612b23106499", (23040, 11520), (16,)),
    COLOR: (2618490100, "4be1ed002f72c2a96ab245af64cf8a84c560d5498a2a7e7e3b568d38e2833752", (27360, 13680), (16, 16, 16)),
}
RADIUS_M = 1737400.
CREDIT = ("NASA's Scientific Visualization Studio, CGI Moon Kit, Ernie Wright (USRA), "
          "Noah Petro (NASA/GSFC). LRO LROC WAC and LOLA teams. https://svs.gsfc.nasa.gov/4720/")


class MapError(ValueError):
    """A portable diagnostic that can be shown without a machine-specific path."""


def check(valid, message):
    if not valid:
        raise MapError(message)


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(4 << 20), b""):
            h.update(block)
    return h.hexdigest()


def source(data, name, offline):
    size, sha, _, _ = SOURCES[name]
    target = data / name
    candidate = target
    if not target.exists():
        check(not offline, "Missing " + name)
        candidate = data / (name + ".part")
        if not candidate.exists() or candidate.stat().st_size < size:
            print("Fetching", name, flush=True)
            result = subprocess.run([
                "curl", "--silent", "--fail", "--location", "--proto", "=https",
                "--retry", "4", "--continue-at", "-", "--connect-timeout", "20",
                "--speed-limit", "2048", "--speed-time", "90",
                "--output", str(candidate), BASE + name])
            check(result.returncode == 0, "Download failed for " + name)
    check(candidate.stat().st_size == size and digest(candidate) == sha,
          "Check size and SHA-256 of " + candidate.name)
    if candidate != target:
        candidate.rename(target)
    return target


def open_map(path):
    _, _, shape, bits = SOURCES[path.name]
    # The bytes have already passed a size and digest check. Keep Pillow's
    # standard safety limit in force for any other image in this process.
    old_limit = Image.MAX_IMAGE_PIXELS
    try:
        Image.MAX_IMAGE_PIXELS = math.prod(shape)
        image = Image.open(path, formats=["TIFF"])
        image.load()
    finally:
        Image.MAX_IMAGE_PIXELS = old_limit
    check(image.size == shape and image.tag_v2.get(258) == bits and
          image.tag_v2.get(274, 1) == 1 and image.tag_v2.get(339, (1,))[0] == 1,
          "Unexpected TIFF shape, depth or orientation for " + path.name)
    return image


def tangent_normals(height):
    """Metres on an equirectangular pixel-centre grid to east/north/up normals."""
    rows, cols = height.shape
    check(cols == 2*rows and rows >= 4, "Expected 2:1 full lunar surface")
    angle = math.pi / rows
    result = np.empty((rows, cols, 3), dtype=np.uint8)
    x = np.arange(cols)
    for y in range(rows):
        here = height[y]
        radius = RADIUS_M + here
        # Increase the angular stencil near the poles to sample comparable
        # physical distances. Divide the secant by its eastward baseline.
        parallel = math.sin((y+.5)*angle)
        def derivative(span):
            return (here[(x+span) % cols] - here[(x-span) % cols]) / (
                2*radius*parallel*math.sin(span*angle))

        # Blend normalized secants to avoid a band where an integer step changes.
        span = min(cols//4, 1/parallel)
        lo = math.floor(span)
        east = derivative(lo)
        if span > lo:
            east += (span-lo)*(derivative(lo+1)-east)
        # The next row across a pole is the same latitude at opposite longitude.
        above = height[y-1] if y else np.roll(here, cols//2)
        below = height[y+1] if y+1 < rows else np.roll(here, cols//2)
        north = (above-below) / (2*radius*math.sin(angle))
        up = 1/np.sqrt(1 + east*east + north*north)
        for i, channel in enumerate((-east*up, -north*up, up)):
            result[y, :, i] = np.rint(127.5*(channel+1))
    return result


def normals(dem, width):
    # Pillow's 16-bit box filter preserves the unsigned half-metre scale.
    small = dem.resize((width, width//2), Image.Resampling.BOX)
    z = np.asarray(small, dtype=np.float32)*.5 - 10000.
    return Image.fromarray(tangent_normals(z))


def test():
    # A signed plane in space sampled on the sphere has analytic derivatives
    # even at the wrap and across either pole. Exercise all rows and columns.
    rows = 96
    lon = (np.arange(2*rows)+.5)*math.pi/rows - math.pi
    lat = math.pi/2 - (np.arange(rows)[:, None]+.5)*math.pi/rows
    a = .05*RADIUS_M
    z = a*(np.cos(lat)*np.sin(lon) + np.sin(lat))
    east = a*np.cos(lon)/(RADIUS_M+z)
    north = a*(np.cos(lat) - np.sin(lat)*np.sin(lon))/(RADIUS_M+z)
    reference = np.stack([-east, -north, np.ones_like(z)], axis=-1)
    reference /= np.linalg.norm(reference, axis=-1, keepdims=True)
    check(np.max(np.abs(tangent_normals(z)/127.5-1-reference)) <= .50001/127.5,
          "Incorrect slope, longitude wrap or pole reflection")
    check(np.all(tangent_normals(np.zeros_like(z)) == [128, 128, 255]), "Flat reference")
    # At exactly one sample per degree, identity-scale extraction preserves
    # row and column indices. This checks east longitude and the north edge.
    grid = np.zeros((180, 360, 3), dtype=np.uint8)
    grid[:, :, 0] = np.arange(180)[:, None]
    grid[:, :, 1] = np.arange(360) % 256
    result = patch(Image.fromarray(grid), 10, -20, 6, 6)
    check(np.array_equal(result, grid[77:83, 157:163]), "Cropped texture registration")


def patch(image, lat, lon, span, pixels):
    """Sample a local square in angular coordinates with no date-line crossing."""
    scale = image.width/360.
    x = (180+lon)*scale
    y = (90-lat)*scale
    d = .5*span*scale
    check(0 <= x-d < x+d <= image.width and 0 <= y-d < y+d <= image.height,
          "Patch exceeds texture bounds")
    return image.transform((pixels, pixels), Image.Transform.EXTENT,
                           (x-d, y-d, x+d, y+d), Image.Resampling.BILINEAR)


def landmark(image, lat, lon, radius_deg):
    # Equal angular sampling around a named feature. The floor is away
    # from central peaks. The latitude factor accounts for meridian convergence.
    units = image.width/360.
    extent = math.ceil(radius_deg*units*1.6/math.cos(math.radians(lat)))
    px, py = (lon+180)*units, (90-lat)*units
    x, y = round(px)-extent, round(py)-extent
    tile = image.crop((x, y, x+2*extent, y+2*extent))
    if image.mode == "RGB":
        values = np.asarray(tile.convert("L"))
    else:
        values = .5*np.asarray(tile, dtype=np.float32) - 10000.
    row, col = np.ogrid[:tile.height, :tile.width]
    radial = np.hypot((col+x+.5-px)*math.cos(math.radians(lat)), row+y+.5-py)
    radial /= units*radius_deg
    return [float(np.median(values[(radial > a) & (radial < b)]))
            for a, b in ((.25, .6), (.9, 1.1))]


def seam(image):
    # Compare wrap discontinuity to adjacent differences in 16 pixels on each side.
    size = image.width
    strips = [np.asarray(image.crop((x, 0, x+16, image.height)), dtype=np.float32)
              for x in (size-16, 0)]
    jump = np.abs(strips[0][:, -1]-strips[1][:, 0]).mean()
    nearby = sum(np.abs(np.diff(strip, axis=1)).mean() for strip in strips)*.5
    check(0 < nearby and jump < 3*nearby, "Inspect texture wrap")
    return float(jump/nearby)


def inspect(image):
    sites = {"copernicus": (9.62, -20.08, 1.58), "tycho": (-43.30, -11.22, 1.41),
             "mare_crisium": (16.18, 59.10, 9.17)}
    values = {name: landmark(image, *site) for name, site in sites.items()}
    for name in ("copernicus", "tycho"):
        inside, rim = values[name]
        if image.mode == "RGB":
            check(inside > values["mare_crisium"][0]+10, "Check LROC registration at " + name)
        else:
            check(rim > inside+1000, "Check LOLA registration at " + name)
    return {"interior_rim_medians": values, "seam_relative": seam(image)}


def write_image(image, destination):
    image.info.clear()  # No inherited source XMP, file history or preview metadata.
    temporary = destination.with_suffix(".tmp")
    if destination.suffix == ".jpg":
        image.save(temporary, "JPEG", quality=95, subsampling=0)
    else:
        image.save(temporary, "PNG")
    temporary.replace(destination)


def build(data, offline):
    check(features.check("libtiff"), "Pillow must include TIFF support")
    data.mkdir(parents=True, exist_ok=True)
    metadata = {
        "attribution": CREDIT, "source": {k: {"url": BASE+k, "sha256": v[1], "pixels": v[2]}
                                         for k, v in SOURCES.items()},
        "geography": "Equirectangular pixel centres, W180..E180 and N90..S90, east positive.",
        "radius_m": RADIUS_M, "height_m": "(uint16 - 20000) / 2 after promotion to float",
        "normal": "linear RGB8 east/north/up in radial sphere basis, unit scale",
        "albedo": "sRGB8, artistic LROC CGI base color",
        "copernicus_albedo": "6 degrees square, centred at 9.62 N 20.08 W",
    }
    outputs = {}
    with open_map(source(data, HEIGHT, offline)) as dem:
        check(dem.mode == "I;16" and dem.getextrema() == (1771, 41514), "Unexpected LOLA scale")
        metadata["height_checks_m"] = inspect(dem)
        for width, name in [(2048, "normal-2k.png"), (8192, "normal.png")]:
            write_image(normals(dem, width), data/name)
            outputs[name] = digest(data/name)
    with open_map(source(data, COLOR, offline)) as color:
        check(color.mode == "RGB", "Unexpected LROC color mode")
        metadata["color_checks_srgb8"] = inspect(color)
        region = patch(color, 9.62, -20.08, 6, 456)
        for image, name in ((region, "copernicus-albedo.png"), (color, "albedo.jpg"),
                            (color.resize((4096, 2048), Image.Resampling.LANCZOS), "albedo-4k.jpg")):
            write_image(image, data/name)
            outputs[name] = digest(data/name)
    metadata["derived_sha256"] = outputs
    (data/"maps.json").write_text(json.dumps(metadata, indent=2, sort_keys=True)+"\n",
                                  encoding="utf-8")
    print("Verified two NASA masters and built", len(outputs), "external textures.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path, help="External cache for the TIFF pair and textures")
    parser.add_argument("--offline", action="store_true", help="Require existing TIFFs")
    parser.add_argument("--test", action="store_true", help="Run synthetic tests only")
    args = parser.parse_args()
    test()
    if args.test:
        print("Lunar normal checks passed.")
        return
    if args.data is None:
        parser.error("--data is required to build textures")
    build(args.data, args.offline)


if __name__ == "__main__":
    try:
        main()
    except MapError as error:
        print("Lunar maps:", error, file=sys.stderr)
        sys.exit(1)
    except (OSError, ValueError, Image.DecompressionBombError) as error:
        print("Lunar cache or decoder failure:", type(error).__name__, file=sys.stderr)
        sys.exit(1)
