"""Decode the PDS LOLA/Kaguya SLDEM2015 tile used by the Copernicus models."""
# GPU-TWIN: exempt — optional offline data preparation.
import argparse
import hashlib
from pathlib import Path
import urllib.request

import numpy as np
from PIL import Image

ROOT = "https://imbrium.mit.edu/DATA/SLDEM2015/TILES/JP2/"
TILE = "SLDEM2015_512_00N_30N_315_360"
FILES = {
    TILE + "_JP2.LBL": "92a5cf8ae95e5d40e6d312247352cb595e7b41d6500582a9aa21a9f741b6c472",
    TILE + "_AUX.XML": "9563156903d292077a28e5489597c56da356f92b3c38e6d340a50f69b9b2a613",
    TILE + ".JP2": "631ecdf55f281b6fd8cc4c387d0c5042887cff8c59ec980e31384545b3c31ddb",
}


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def prepare(data, fetch=False):
    data.mkdir(parents=True, exist_ok=True)
    for name, sha in FILES.items():
        path = data / name
        if not path.exists() and fetch:
            partial = path.with_suffix(path.suffix + ".partial")
            with urllib.request.urlopen(ROOT + name, timeout=180) as src, partial.open("wb") as out:
                for chunk in iter(lambda: src.read(1024 * 1024), b""):
                    out.write(chunk)
            if digest(partial) != sha:
                raise ValueError("unexpected PDS payload for " + name)
            partial.replace(path)
        if not path.is_file() or digest(path) != sha:
            raise ValueError("missing or changed PDS input " + name)
    # The pixel-limit exception is restricted to this SHA-verified PDS image.
    limit = Image.MAX_IMAGE_PIXELS
    try:
        Image.MAX_IMAGE_PIXELS = 23040 * 15360
        with Image.open(data / (TILE + ".JP2")) as image:
            if image.size != (23040, 15360) or image.mode != "I;16":
                raise ValueError("expected 512 ppd single-channel SLDEM2015")
            if image.getextrema() != (32768 - 9636, 32768 + 6548):
                raise ValueError("signed JPEG2000 conversion disagrees with PDS AUX statistics")
            # Tile edges 315..360 east and 30..0 north. Crop to 332..348, 16..2.
            crop = image.crop((17*512, 14*512, 33*512, 28*512))
    finally:
        Image.MAX_IMAGE_PIXELS = limit
    # OpenJPEG via Pillow returns signed 16-bit samples with the midpoint at 32768.
    raw = np.asarray(crop).astype("<f4")
    raw -= 32768
    raw *= .5
    output = data / "copernicus.f32"
    raw.tofile(output)
    print("SLDEM2015", raw.shape, float(raw.min()), float(raw.max()), digest(output))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path, required=True)
    parser.add_argument("--fetch", action="store_true", help="download missing PDS files")
    args = parser.parse_args()
    prepare(args.data, args.fetch)
