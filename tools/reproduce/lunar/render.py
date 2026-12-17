"""Reproduce the three lunar reference plates from the prepared mission data."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

from PIL import Image

Image.MAX_IMAGE_PIXELS = 400_000_000
VIEWS = {"near": (4096, 2), "far": (4096, 2), "copernicus": (3072, 3)}


def checked(path, digest):
    h = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            h.update(chunk)
    if h.hexdigest() != digest:
        raise ValueError("unexpected lunar data")
    return path


def atlas(data, target, region):
    # The lossy RGB derivative can differ slightly across JPEG implementations.
    # Check against the local digest from maps.py and pin both mission sources.
    metadata = json.loads((data / "maps.json").read_text())
    source = metadata["source"]["lroc_color_16bit_srgb.tif"]
    if source["sha256"] != "4be1ed002f72c2a96ab245af64cf8a84c560d5498a2a7e7e3b568d38e2833752":
        raise ValueError("unexpected color source")
    dem = checked(data / "ldem_64_uint.tif", "0f40bce8b42864deddb6943a38474879e691d5b20647aa5e54c2612b23106499")
    rgb = checked(data / "albedo.jpg", metadata["derived_sha256"]["albedo.jpg"])
    with target.open("wb") as out:
        out.write(struct.pack("<6I", 0x314D4544, 23040, 11520, 27360, 13680, int(region)))
        for path, size, mode in ((dem, (23040, 11520), "I;16"), (rgb, (27360, 13680), "RGB")):
            with Image.open(path) as image:
                if image.size != size or image.mode != mode:
                    raise ValueError("invalid plate map")
                w, h = size
                for j in range(0, h, 512):
                    out.write(image.crop((0, j, w, min(j + 512, h))).tobytes())
        if region:
            tile = checked(data / "copernicus.f32", "b3ca6aac6a84fc0d8439337b5a9d1d8840c929b99836e84ebf9a2a7362555024")
            with tile.open("rb") as src:
                shutil.copyfileobj(src, out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--data", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--view", choices=VIEWS)
    parser.add_argument("--width", type=int, help="override plate width in pixels (128 to 8192)")
    args = parser.parse_args()
    if args.width is not None and not 128 <= args.width <= 8192:
        parser.error("width out of range")
    args.out.mkdir(parents=True, exist_ok=True)
    views = [args.view] if args.view else list(VIEWS)
    with tempfile.TemporaryDirectory(dir=args.out) as folder:
        tmp = Path(folder)
        dataset = tmp / "maps.bin"
        atlas(args.data, dataset, "copernicus" in views)
        for view in views:
            width, samples = VIEWS[view]
            ppm = tmp / "plate.ppm"
            subprocess.run([args.binary.resolve(), dataset, view, ppm, str(args.width or width),
                            str(samples), "0", "1"], check=True)
            result = tmp / (view + ".png")
            with Image.open(ppm) as frame:
                frame.save(result, compress_level=7)
                print(view, frame.size, frame.getextrema(), flush=True)
            result.replace(args.out / result.name)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError):
        raise SystemExit("Check the verified map set, executable and writable output space.") from None
