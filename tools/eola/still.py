#!/usr/bin/env python3
"""A still of the city in its clouds: python3 tools/eola/still.py FOLDER VIEW OUT.jpg [WIDTH HEIGHT SAMPLES] ; FOLDER holds `sky`, built from sky.cpp (docs/eola.md)."""
import subprocess
import sys
from pathlib import Path

import OpenImageIO as oiio  # pip install openimageio
import numpy as np
from PIL import Image, ImageFilter

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import city  # noqa: E402


def env(folder):
    """The sky as a light for the city, in the format of Radiance."""
    if (folder / "env.hdr").exists():
        return
    subprocess.run([folder / "sky", "env", folder / "env.raw"], check=True)
    a = np.fromfile(folder / "env.raw", np.float32).reshape(512, 1024, 4)[..., :3]
    e = np.floor(np.log2(np.maximum(a.max(-1), 1e-9))) + 1
    o = np.concatenate([np.clip(a * (256 / 2 ** e)[..., None], 0, 255), (e + 128)[..., None]], -1).astype("uint8")
    (folder / "env.hdr").write_bytes(b"#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y 512 +X 1024\n" + o.tobytes())


def main(folder, view, out, w=1600, h=900, samples=64):
    folder = Path(folder)
    env(folder)
    subprocess.run([sys.executable, HERE / "city.py", "shot", folder, view, str(w), str(h), str(samples)], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    f = oiio.ImageInput.open(str(folder / f"{view}.exr"))
    px, part = {}, 0
    while f.seek_subimage(part, 0):
        a = np.asarray(f.read_image(part, 0, 0, f.spec().nchannels, oiio.FLOAT)).reshape(h, w, -1)
        px.update({n.split(".", 1)[1]: a[..., i] for i, n in enumerate(f.spec().channelnames)})
        part += 1
    f.close()
    rgb, alpha, depth = np.stack([px[f"Combined.{c}"] for c in "RGB"], -1), px["Combined.A"], px["Depth.Z"]
    eye, to, wide = city.VIEWS[view]
    put = lambda v: ",".join(map(str, v))
    run = lambda name, *more: (subprocess.run([folder / "sky", "view", folder / name, str(w), str(h), str(wide), put(eye), put(to), *more], check=True), np.fromfile(folder / name, np.float32).reshape(h, w, 4))[1]
    behind = run("behind.raw")[..., :3]
    np.where(alpha > .02, depth, 1e9).astype(np.float32).tofile(folder / "depth.raw")
    front = run("front.raw", folder / "depth.raw")
    a = alpha[..., None]
    x = behind * (1 - a) + a * front[..., :3] + rgb * front[..., 3:]
    small = Image.fromarray((np.clip(x / 8, 0, 1) * 255).astype("uint8")).resize((w // 4, h // 4), Image.BILINEAR).filter(ImageFilter.GaussianBlur(h / 90))
    x = x * .93 + np.asarray(small.resize((w, h), Image.BILINEAR), np.float32) / 255 * 8 * .07
    x = x * .72
    x = np.clip((x * (2.51 * x + .03)) / (x * (2.43 * x + .59) + .14), 0, 1) ** (1 / 2.2)
    Image.fromarray((x * 255 + .5).astype("uint8")).save(out, quality=92)


if __name__ == "__main__":
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    main(*sys.argv[1:4], *map(int, sys.argv[4:7]))
