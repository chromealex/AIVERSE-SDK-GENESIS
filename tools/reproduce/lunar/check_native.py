"""Check the three fixed AIVERSE lunar views, independent of PNG compression."""
import argparse
import math
from pathlib import Path

import numpy as np
from PIL import Image


def require(valid, problem):
    if not valid:
        raise ValueError(problem)


def patch(gray, u, v, radius=.008):
    h, w = gray.shape
    x, y, d = round(w*u), round(h*v), round(w*radius)
    require(0 < d <= min(x, w-x, y, h-y), "sample outside frame")
    return gray[y-d:y+d, x-d:x+d]


def landmark(gray, side, lat, lon):
    # Project named selenographic sites from the reference sphere onto the
    # fixed orthographic camera. This ignores local relief in the projection.
    p, t = math.radians(lat), math.radians(lon)
    x = 17.374*math.cos(p)*math.cos(t)
    y = 17.374*math.sin(p)
    z = -17.374*math.cos(p)*math.sin(t)
    u = .5-side*(z+1.7)/38.4
    v = .5-(y*math.cos(.02)-side*math.sin(.02)*x)/38.4
    return float(np.median(patch(gray, u, v)))


def check(name, pixels):
    h, w = pixels.shape[:2]
    crater = name == "copernicus"
    require(w >= 800 and h >= 800 and abs(w/h-(1.6 if crater else 1)) < .002,
            "unexpected framebuffer aspect or resolution")
    require(pixels.shape == (h, w, 4) and pixels[:, :, 3].min() == 255, "opaque RGBA required")
    gray = pixels[:, :, :3].mean(axis=-1)
    require(np.mean(gray >= 254) < .001 and gray.std() > 25, "clipped or featureless image")
    corners = gray[::h-1, ::w-1]
    if crater:
        require(corners.min() > 5, "crater mesh ends inside frame")
        west = patch(gray, .26, .40, .05).mean()
        east = patch(gray, .74, .40, .05).mean()
        require(east-west > 20, "expected a shadow on the western inner wall")
    else:
        side = 1 if name == "moon" else -1
        require(corners.max() < 5, "globe background")
        require(side*(gray[:, w//2:].mean()-gray[:, :w//2].mean()) > 10, "phase direction")
        # Copernicus and Tycho should be brighter than adjacent terrain.
        # The maria and the floor of Tsiolkovskiy should be darker.
        sites = ([(16.18, 59.10, -1), (9.62, -20.08, 1), (-43.30, -11.22, 1)] if side == 1
                 else [(27.28, 148.12, -1), (-20.38, 128.97, -1)])
        for lat, lon, sign in sites:
            center = landmark(gray, side, lat, lon)
            nearby = sum(landmark(gray, side, lat+d, lon) for d in (-14, 14))*.5
            require(sign*(center-nearby) > 10, f"orientation or texture mismatch at {lat}, {lon}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frames", type=Path, required=True)
    args = parser.parse_args()
    for name in ("moon", "far", "copernicus"):
        with Image.open(args.frames/f"native-{name}.png") as image:
            check(name, np.asarray(image))
            print(name, image.width, image.height, "OK")


if __name__ == "__main__":
    try:
        main()
    except OSError:
        raise SystemExit("Native frame missing or unreadable") from None
    except ValueError as error:
        raise SystemExit(str(error)) from None
