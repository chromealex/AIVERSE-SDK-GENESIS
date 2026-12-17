"""Paired, motion-compensated stability measurements for lunar tour PNGs."""
import argparse
import csv
import math
from pathlib import Path

import numpy as np
from PIL import Image


def require(ok, message):
    if not ok:
        raise ValueError(message)


def pose(row):
    return tuple(float(row[k]) for k in ("distanceM", "pitch", "fovY"))


def intersect(h, w, camera, scale=10):
    # Centre fifth in each dimension. Camera yaw is constant, so work in
    # horizontal camera axes: lateral X and Z positive towards the camera.
    d, pitch, fov = camera
    y, x = np.mgrid[-(h//scale):h//scale, -(w//scale):w//scale]
    f = .5*h / math.tan(.5*fov)
    depth = d / (1 + (y+.5) / (f*math.tan(pitch)))
    return (x+.5) * depth/f, (y+.5) * depth/(f*math.sin(pitch))


def project(h, w, camera, x, z):
    d, pitch, fov = camera
    k = (.5*h / math.tan(.5*fov)) / (d-z*math.cos(pitch))
    return (w-1)/2 + x*k, (h-1)/2 + z*math.sin(pitch)*k


def sample(image, camera, x, z):
    h, w = image.shape
    u, v = project(h, w, camera, x, z)
    i, j = np.floor(u).astype(int), np.floor(v).astype(int)
    require(i.min() >= 0 and j.min() >= 0 and i.max()+1 < w and j.max()+1 < h,
            "projection outside frame")
    a, b = u-i, v-j
    return ((1-b)*((1-a)*image[j, i] + a*image[j, i+1]) +
            b*((1-a)*image[j+1, i] + a*image[j+1, i+1]))


def residual(left, right, first, second):
    # Symmetric reprojection avoids assigning interpolation blur to just one frame.
    centre = tuple(.5*(a+b) for a, b in zip(first, second))
    x, z = intersect(*left.shape, centre)
    a, b = sample(left, first, x, z), sample(right, second, x, z)
    # Two-pixel local contrast on a common raster. A dim or blurred material
    # can reduce the absolute residual without improving this normalized score.
    def contrast(m):
        return .5 * (abs(m[2:] - m[:-2]).mean() + abs(m[:, 2:] - m[:, :-2]).mean())
    return float(abs(a-b).mean()), float(.5*(contrast(a)+contrast(b)))


def read(folder):
    with (folder / "flight.csv").open(newline="", encoding="ascii") as f:
        rows = [r for r in csv.DictReader(f) if .02 <= float(r["distanceM"]) <= .1]
    require(len(rows) >= 3 and float(rows[-1]["distanceM"]) == .02, "missing final approach")
    require(len({(r["width"], r["height"], r["yaw"]) for r in rows}) == 1, "pose convention")
    require(all(int(r["macro"]) and int(r["granular3"]) for r in rows), "missing granular MACRO3")
    return rows


def compare(before, after):
    a, b = read(before), read(after)
    keys = ("frame", "width", "height", "pitch", "yaw", "fovY", "distanceM", "nearM", "farM")
    require(len(a) == len(b) and all(x[k] == y[k] for x, y in zip(a, b) for k in keys),
            "mismatched frame sequence")
    rows = []
    previous = None
    for row in a:
        i = int(row["frame"])
        images = []
        for folder in (before, after):
            with Image.open(folder / f"{i:05}.png") as frame:
                require(frame.size == (int(row["width"]), int(row["height"])), "wrong size")
                images.append(np.asarray(frame.convert("L"), np.float32))
        if previous is not None:
            require(i == int(previous["frame"])+1 and pose(previous)[0] > pose(row)[0], "camera jump")
            values = [residual(p, q, pose(previous), pose(row)) for p, q in zip(last, images)]
            require(all(c > 0 and math.isfinite(e) for e, c in values), "flat or invalid patch")
            rows.append([i, row["distanceM"], *(v for e, c in values for v in (e, c, e/c))])
        previous, last = row, images
    return rows


def field(path):
    # Every third of the frame contributes, including any sky or shadow.
    # This is image contrast, not an optical sharpness or focus metric.
    with Image.open(path) as frame:
        luminance = np.asarray(frame.convert("L"), np.float32)

    def variation(tile):
        return .5 * (abs(tile[:, 2:] - tile[:, :-2]).mean() +
                     abs(tile[2:] - tile[:-2]).mean())

    tiles = [[variation(tile) for tile in np.array_split(strip, 3, axis=1)]
             for strip in np.array_split(luminance, 3)]
    result = np.array(tiles)
    require(min(luminance.shape) >= 9 and np.isfinite(result).all(), "bad field")
    return result


def self_test():
    h, w = 360, 640
    a, b = (.041, .72, .55), (.040, .71, .54)
    def image(p):
        x, z = intersect(h, w, p, 2)
        return 110 + 500*x + 730*z
    err, _ = residual(image(a), image(b), a, b)
    shift, _ = residual(image(a), image(b)+13, a, b)
    require(err < .0001 and abs(shift-13) < .0001, "camera or interpolation error")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("--csv", type=Path)
    parser.add_argument("--field", type=Path, action="append", default=[],
                        help="also report a 3x3 grid of two-pixel contrast on this PNG")
    args = parser.parse_args()
    try:
        self_test()
        data = compare(args.before, args.after)
        if args.csv:
            with args.csv.open("w", newline="", encoding="ascii") as f:
                out = csv.writer(f, lineterminator="\n")
                out.writerow(("frame", "distanceM", "beforeMAE", "beforeContrast", "beforeRatio",
                              "afterMAE", "afterContrast", "afterRatio"))
                out.writerows(data)
        print(len(data), "pairs. Median MAE, contrast and ratio, before then after")
        print(np.median(np.array(data, float)[:, 2:], axis=0).round(5))
        for index, image in enumerate(args.field):
            print("Field", index + 1, "top to bottom")
            print(field(image).round(2))
    except (OSError, ValueError, KeyError) as err:
        parser.error(str(err) if type(err) is ValueError else "check files and capture format")
