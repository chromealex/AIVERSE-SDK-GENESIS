"""Audit an AIVERSE lunar --capture run. Optional pixel-identical compact archive."""
import argparse
import csv
import hashlib
import math
from pathlib import Path
import shutil
import numpy as np
from PIL import Image

DISTANCES = (4200000, 250000, 50000, 5000, 200, 40, 4, .65, .085, .020, .020)
POSE = ("distanceM", "width", "height", "pitch", "yaw", "fovY", "units", "nearM", "farM")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def levels(row):
    d=float(row["distanceM"])
    layer=int(row["mapLevel"])
    require((0 <= layer <= 13) if d > 4 else layer == -1, "map index")
    lod=([0] if d > 22000 else []) + ([layer] if d > 4 else []) + ([14] if d <= 4000 else [])
    weight=float(row["oldWeight"])
    require(0<=weight<1 and (weight==0 or layer>0),"bad previous map weight")
    if weight:
        lod.append(layer-1)
    require((min(lod),max(lod)) == (int(row["lodMin"]),int(row["lodMax"])), "surface range")
    active = [i for i in [1,2,3] if int(row[f"macro{i}"]) > 0] or [-1]
    require((active[0],active[-1]) == (int(row["macroMin"]),int(row["macroMax"])), "MACRO range")
    a,b=int(row["strataMin"]),int(row["strataMax"])
    require(0 <= a <= b if int(row["strata"]) else a == b == -1, "cluster depth")
    require(int(row["samplesPerAxis"]) in (2,4) and int(row["resolved"]) == 1, "supersampling")


def validate(rows, disk):
    require(len(rows) == len(DISTANCES), "missing capture")
    for i, (row, distance) in enumerate(zip(rows, DISTANCES)):
        require(all(math.isfinite(float(x)) for x in row.values()), "non-finite sample")
        require(int(row["frame"]) == i and float(row["distanceM"]) == distance,
                "unexpected camera stop")
        require(0 < float(row["nearM"]) < distance < float(row["farM"]), "target clipped")
        require(math.isclose(float(row["units"]), min(1., 200./distance)), "inconsistent scale")
        if i < 4:
            require(int(row["strata"]) == 1 and
                    0 < int(row["nodes"]) <= int(row["resident"]) <= int(row["pages"]) and
                    all(int(row[k]) > 0 for k in ("requested", "drawn", "triangles", "uploadedBytes")),
                    "STRATA cut missing")
            require(not disk or int(row["diskBytes"]) > 0, "missing disk pages")
        if "mapLevel" in row:
            levels(row)
        require(int(row["macro"]) == int(i != 10), "incorrect detail control")
        if 6 <= i <= 9:
            require(0 < int(row["granular3"]) <= int(row["macro3"]), "MACRO3 grains missing")
    require(rows[3]["uploadedBytes"] != rows[1]["uploadedBytes"], "no residency movement")
    require(all(rows[9][k] == rows[10][k] for k in POSE), "different control camera")
    require(all(int(rows[10][k]) == 0 for k in ("macro1", "macro2", "macro3", "granular3")),
            "active MACRO control")


def compare(on, off):
    delta = np.abs(on.astype(float) - off)
    fraction = (delta.max(axis=2) >= 3).mean()
    require(fraction >= .01, "no visible MACRO response")
    return f"RGB MAE {delta.mean():.3f}, pixels changing >=3 codes {fraction:.2%}"


def reject(call):
    try:
        call()
    except ValueError:
        return
    raise AssertionError("invalid flight accepted")


def check(frames, data, disk, out):
    with (frames/"flight.csv").open(newline="", encoding="ascii") as f:
        rows = list(csv.DictReader(f))
    validate(rows, disk)
    require(hashlib.sha256((data/"landing.i16").read_bytes()).hexdigest() ==
            "d17e0176e0b00ca5457ff6bea4e02e8dea5c5b80e70f36bd9ef3d88b112af16d", "grid digest")
    v3 = "mapLevel" in rows[0]
    if v3:
        require(hashlib.sha256((data/"v3/summit.i16").read_bytes()).hexdigest() ==
                "46dd285a506efcc2a6c20609c0e63782a6ab76688015e4636250659351be482e", "summit digest")
        for i,k in [(2,"lodMax"),(8,"macroMax"),(1,"strataMin"),(4,"resolved")]:
            altered = [r.copy() for r in rows]
            altered[i][k] = "-2"
            reject(lambda: validate(altered, disk))
    if out:
        out.mkdir(parents=True, exist_ok=True)
        require(not (out/"flight.csv").exists(), "choose an empty capture destination")
    pair = []
    for i, row in enumerate(rows):
        name = f"{i:02}.png"
        with Image.open(frames/name) as image:
            require(image.size == (int(row["width"]), int(row["height"])), "capture size")
            pixels = np.asarray(image.convert("RGB"))
            require(pixels.std() > 2 and np.mean(pixels.max(axis=2) == 255) < .02,
                    "flat or overexposed capture")
            if i in (9, 10):
                pair.append(pixels[round(image.height * .075):] if v3 else pixels)
            if out:
                image.save(out/name, compress_level=9)
                with Image.open(out/name) as compressed:
                    require(compressed.mode == image.mode and compressed.tobytes() == image.tobytes(),
                            "pixels changed during compression")
    print(compare(*pair))
    for i, key, bad in [(0, "nodes", "0"), (1, "resident", "0"), (4, "units", "0.5"),
                        (9, "granular3", "0"), (10, "macro3", "1"), (10, "pitch", "1.5")]:
        altered = [r.copy() for r in rows]
        altered[i][key] = bad
        reject(lambda: validate(altered, disk))
    reject(lambda: compare(pair[0], pair[0]))
    if out:
        shutil.copyfile(frames/"flight.csv", out/"flight.csv")
    print(f"Landing grid, 11 captures, {11 if v3 else 7} negative controls passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frames", type=Path, required=True)
    parser.add_argument("--data", type=Path, default=Path("docs/lunar"))
    parser.add_argument("--archive", type=Path)
    parser.add_argument("--disk", action="store_true", help="require verified on-disk STRATA reads")
    args = parser.parse_args()
    check(args.frames, args.data, args.disk, args.archive)
