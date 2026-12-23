#!/usr/bin/env python3
"""The planets of the history of the Universe (examples/world/Cosmos.h): two pictures beside web.bin.

    python3 tools/world/cosmos_worlds.py SITE OUT

SITE: the published site (or a folder with its solar/ and atlas/), whose maps are taken. OUT: examples/world/cosmos.

    worlds.webp   thirteen maps under each other, 1024 x 512 each: Jupiter, Saturn, Uranus, Neptune, Mercury, Mars, the Moon, clouds of the Earth, Io, Europa,
                  Ganymede, Callisto, Triton
    past.webp     heights of the Earth, 512 x 256 each, one age under another, in the code of examples/drift.py; the ages are PAST in cosmos.js

Turns and heights of the plates are those of examples/drift.py: published for the last 1800 and 540 million years, assumed before.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "examples"))
import drift                                                                                    # noqa: E402

AGES = [*range(0, 541, 10), 600, 700, 800, 1000, 1300, 1600, 2000, 2400]                    # Myr ago; older worlds keep the last one under a higher sea
MAPS = ["solar/jupiter/color.jpg", "solar/saturn/color.jpg", "solar/uranus/color.jpg", "solar/neptune/color.jpg", "solar/mercury/globe/color.jpg", "atlas/mars/globe/color.jpg", "solar/moon/globe/color.jpg"]
MOONS = ["io", "europa", "ganymede", "callisto", "triton"]                                    # under the clouds


def main():
    site, out = Path(sys.argv[1]), Path(sys.argv[2])
    sheet = Image.new("RGB", (1024, 512 * (8 + len(MOONS))))
    for i, name in enumerate(MAPS):
        sheet.paste(Image.open(site / name).convert("RGB").resize((1024, 512), Image.LANCZOS), (0, 512 * i))
    c = np.asarray(Image.open(site / "atlas/earth/globe/cloud-layer.jpg").convert("RGB").resize((1024, 512), Image.LANCZOS), np.float32) / 255
    grey = np.clip(c[..., 0] * 1.0 + c[..., 1] * .55, 0, 1)
    sheet.paste(Image.fromarray(np.uint8(grey * 255)).convert("RGB"), (0, 512 * 7))
    for i, name in enumerate(MOONS):
        sheet.paste(Image.open(site / "solar" / name / "globe/color.jpg").convert("RGB").resize((1024, 512), Image.LANCZOS), (0, 512 * (8 + i)))
    sheet.save(out / "worlds.webp", quality=84, method=6)
    plates = drift.Plates(ROOT / "examples/planets/earth-plates.json")
    today = drift.decode(plates.dated[0][1])
    cells = []
    for ago in AGES:
        world = today if ago == 0 else plates.world(float(ago), plates.at(float(ago)), today, drift.BED)[1]
        cells.append(drift.code(np.asarray(world, np.float32)))
        print(ago, round(float((world > 0).mean()), 3), flush=True)
    Image.fromarray(np.concatenate(cells)).convert("RGB").save(out / "past.webp", quality=80, method=6)


if __name__ == "__main__":
    main()
