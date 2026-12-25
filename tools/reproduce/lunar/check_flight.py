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


def adaptive_grid(row, site=False):
    """Check the submitted hierarchy or the explicit indexed fallback."""
    d=float(row["distanceM"])
    require("siteDrawn" in row and "mapLevel" in row, "missing adaptive telemetry")
    if int(row["strata"]):
        require(int(row["strata"]) == 1 and
                0 < int(row["nodes"]) <= int(row["resident"]) <= int(row["pages"]) and
                all(int(row[k]) > 0 for k in ("requested", "drawn", "triangles", "uploadedBytes")),
                "STRATA cut missing")
        require(int(row["diskBytes"]) >= 0 and int(row["diskBytes"]) % 4 == 0,
                "invalid page reads")
    else:
        require(all(int(row[key]) == 0 for key in
                    ("nodes","pages","resident","requested","uploadedBytes","diskBytes")),
                "unexpected STRATA traffic")
    require(int(row["siteDrawn"]) == int(site and d <= 110000), "site geometry")
    if (site and d>6000) or (not site and d>4):
        require(int(row["drawn"])>0 and int(row["triangles"])>0, "missing adaptive grid")
    if d>1000000:
        require(int(row["mapLevel"]) == -1, "unexpected distant chart")


def levels(row, site=False, allow_native=False, adaptive=False):
    d=float(row["distanceM"])
    layer=int(row["mapLevel"])
    if adaptive:
        adaptive_grid(row,site)
    if site:
        require(-1 <= layer <= 13 and (d > 2200 or layer == -1), "site map index")
    else:
        require((0 <= layer <= 13) if d > 4 and (not adaptive or d <= 1000000) else layer == -1, "map index")
    globe=site or d>22000
    if adaptive and not site:
        globe=d>98304/1.7 or (d>4 and layer==0)
    if adaptive and site and d<=6000:
        # A low grazing view can still see beyond the local rings.
        globe=int(row.get("globeDrawn",row["drawn"]))>0
    lod=([0] if globe else []) + ([layer] if layer >= 0 else [])
    if "siteDrawn" in row:
        require(int(row["siteDrawn"]) == int(site and d <= 110000), "site geometry")
    elif d <= 4000:  # Archived V3 traces counted the local patch as level 14.
        lod.append(14)
    lod=lod or [-1]
    weight=float(row["oldWeight"])
    require(0<=weight<1 and (weight==0 or layer>0),"bad previous map weight")
    if weight:
        lod.append(layer-1)
    require((min(lod),max(lod)) == (int(row["lodMin"]),int(row["lodMax"])), "surface range")
    active = [i for i in [1,2,3] if int(row[f"macro{i}"]) > 0] or [-1]
    require((active[0],active[-1]) == (int(row["macroMin"]),int(row["macroMax"])), "MACRO range")
    a,b=int(row["strataMin"]),int(row["strataMax"])
    require(0 <= a <= b if int(row["strata"]) else a == b == -1, "cluster depth")
    samples=int(row["samplesPerAxis"])
    resolved=int(row["resolved"])
    ground_only=d<=120 and float(row["pitch"])-.5*float(row["fovY"])>.25
    require((samples in (2,4) and resolved == 1) or
            (allow_native and not ground_only and samples == 1 and resolved == 0 and
             int(row["budgetLimited"]) == 0), "supersampling")


def projected_grains(row):
    # The current 45 micron soil profile uses layout 10 and admits a
    # foreground twice as dense as the focal plane, in output pixels.
    d = float(row["distanceM"])
    size = 45e-6 * int(row["height"]) / (d * math.tan(float(row["fovY"]) / 2))
    grains = int(row["granular3"])
    require(0 <= grains <= int(row["macro3"]), "inconsistent grain draws")
    if size <= .45:
        require(grains == int(row["macro3"]) == int(row["macro2"]) == 0,
                "subpixel grain geometry")
    if d <= .085 and size > .45 and int(row["macro"]):
        require(grains > 0, "missing resolved grain draws")


def validate(rows, disk, site=False, allow_native=False, adaptive=False):
    require(len(rows) == len(DISTANCES), "missing capture")
    for i, (row, distance) in enumerate(zip(rows, DISTANCES)):
        if site:
            distance=max(distance, 2.)
            require("siteDrawn" in row, "missing site telemetry")
        require(all(math.isfinite(float(x)) for x in row.values()), "non-finite sample")
        require(int(row["frame"]) == i and float(row["distanceM"]) == distance,
                "unexpected camera stop")
        require(0 < float(row["nearM"]) < distance < float(row["farM"]), "target clipped")
        require(math.isclose(float(row["units"]), min(1., 200./distance)), "inconsistent scale")
        if adaptive and disk and (site or distance > 4):
            require(int(row["strata"]) == 1 and int(row["diskBytes"]) > 0, "missing disk pages")
        if not adaptive and i < (1 if site else 4):
            require(int(row["strata"]) == 1 and
                    0 < int(row["nodes"]) <= int(row["resident"]) <= int(row["pages"]) and
                    all(int(row[k]) > 0 for k in ("requested", "drawn", "triangles", "uploadedBytes")),
                    "STRATA cut missing")
            require(not disk or int(row["diskBytes"]) > 0, "missing disk pages")
        if adaptive or "mapLevel" in row:
            levels(row, site, allow_native, adaptive)
        require(int(row["macro"]) == int(i != 10), "incorrect detail control")
        projected_grains(row)
        if i in (6, 9) and distance >= 2:
            require(int(row["macro1"]) > 0, "missing material appearance")
    if not site and not adaptive:
        require(rows[3]["uploadedBytes"] != rows[1]["uploadedBytes"], "no residency movement")
    require(all(rows[9][k] == rows[10][k] for k in POSE), "different control camera")
    require(all(int(rows[10][k]) == 0 for k in ("macro1", "macro2", "macro3", "granular3")),
            "active MACRO control")


def compare(on, off, site=False):
    delta = np.abs(on.astype(float) - off)
    fraction = (delta.max(axis=2) >= 3).mean()
    if site:
        # The site camera stops at 2 m. The 10–45 micron grains remain
        # subpixel here. Verify draw counts above and reject visible popping.
        require(fraction < .01, "large change in subpixel site grains")
    else:
        require(fraction >= .01, "no visible MACRO response")
    return f"RGB MAE {delta.mean():.3f}, pixels changing >=3 codes {fraction:.2%}"


def reject(call):
    try:
        call()
    except ValueError:
        return
    raise AssertionError("invalid flight accepted")


def check(frames, data, disk, out, site=False, allow_native=False, adaptive=False):
    with (frames/"flight.csv").open(newline="", encoding="ascii") as f:
        rows = list(csv.DictReader(f))
    validate(rows, disk, site, allow_native, adaptive)
    require(hashlib.sha256((data/"landing.i16").read_bytes()).hexdigest() ==
            "d17e0176e0b00ca5457ff6bea4e02e8dea5c5b80e70f36bd9ef3d88b112af16d", "grid digest")
    v3 = "mapLevel" in rows[0]
    if v3:
        require(hashlib.sha256((data/"v3/summit.i16").read_bytes()).hexdigest() ==
                "46dd285a506efcc2a6c20609c0e63782a6ab76688015e4636250659351be482e", "summit digest")
        native=sum(int(r["samplesPerAxis"]) == 1 for r in rows)
        print(f"Native 1x without resolve: {native}/{len(rows)}")
        for i,k in [(2,"lodMax"),(8,"macroMax"),(1,"strataMin"),(4,"resolved")]:
            altered = [r.copy() for r in rows]
            altered[i][k] = "-2"
            reject(lambda: validate(altered, disk, site, allow_native, adaptive))
        altered = [r.copy() for r in rows]
        altered[9].update(samplesPerAxis="1", resolved="0")
        reject(lambda: validate(altered, disk, site, True, adaptive))
    if site:
        for i,k,bad in [(9,"siteDrawn","0"), (0,"siteDrawn","1"), (9,"mapLevel","0")]:
            altered = [r.copy() for r in rows]
            altered[i][k] = bad
            reject(lambda: validate(altered, disk, site, allow_native, adaptive))
    if out:
        out.mkdir(parents=True, exist_ok=True)
        require(not (out/"flight.csv").exists(), "choose an empty capture destination")
    pair = []
    for i, row in enumerate(rows):
        name = f"{i:02}.png"
        with Image.open(frames/name) as image:
            require(image.size == (int(row["width"]), int(row["height"])), "capture size")
            pixels = np.asarray(image.convert("RGB"))
            crop=max(38,round(image.height * .075)) if v3 else 0
            pixels=pixels[crop:]
            require(pixels.std() > 2 and np.mean(pixels.max(axis=2) == 255) < .02,
                    "flat or overexposed capture")
            if i in (9, 10):
                pair.append(pixels)
            if out:
                image.save(out/name, compress_level=9)
                with Image.open(out/name) as compressed:
                    require(compressed.mode == image.mode and compressed.tobytes() == image.tobytes(),
                            "pixels changed during compression")
    print(compare(*pair, site=site))
    controls = ([(0,"pages","-1"),(0,"strata",str(1-int(rows[0]["strata"]))),(1,"drawn","0"),(0,"triangles","0")]
                if adaptive else [(0,"nodes","0"),(0 if site else 1,"resident","0")])
    for i, key, bad in controls + [(4, "units", "0.5"),
                        (9, "granular3", "1" if site else "0"), (10, "macro3", "1"), (10, "pitch", "1.5")]:
        altered = [r.copy() for r in rows]
        altered[i][key] = bad
        reject(lambda: validate(altered, disk, site, allow_native, adaptive))
    reject(lambda: compare(pair[0], 255-pair[0] if site else pair[0], site))
    if out:
        shutil.copyfile(frames/"flight.csv", out/"flight.csv")
    print(f"Landing grid, 11 captures, {(15 if site else 12 if v3 else 7)+(2 if adaptive else 0)} negative controls passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frames", type=Path, required=True)
    parser.add_argument("--data", type=Path, default=Path("docs/lunar"))
    parser.add_argument("--archive", type=Path)
    parser.add_argument("--disk", action="store_true", help="require verified on-disk STRATA reads")
    parser.add_argument("--site", action="store_true", help="audit a landing site capture with 2 m approach limit")
    parser.add_argument("--allow-native", action="store_true", help="accept explicit 1x frames without resolve where sky is enabled")
    parser.add_argument("--adaptive", action="store_true", help="audit bounded DEM draws, including the indexed fallback")
    args = parser.parse_args()
    check(args.frames, args.data, args.disk, args.archive, args.site, args.allow_native, args.adaptive)
