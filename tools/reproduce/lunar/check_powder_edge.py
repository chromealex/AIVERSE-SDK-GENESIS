"""Measure detail on a fixed slope frame. See docs/lunar-web for camera pose."""
import argparse
from statistics import mean

from PIL import Image


def contrast(image, spans):
    # Clip rare rock silhouettes. Compare equal depths away from the HUD.
    return mean(min(abs(image[x, y + 1] - image[x, y]), 25)
                for left, right in spans for x in range(left, right) for y in range(435, 488))


def check(frame):
    with Image.open(frame) as source:
        if source.size != (1280, 720):
            raise ValueError("Expected the 1280 × 720 slope capture")
        pixels = source.convert("L")
    centre = contrast(pixels.load(), [(410, 805)])
    outside = contrast(pixels.load(), [(15, 180), (1110, 1265)])
    ratio = centre / max(outside, .01)
    print(f"Centre {centre:.2f}, sides {outside:.2f}, ratio {ratio:.2f}")
    if min(centre, outside) < 3 or not .75 <= ratio <= 1.33:
        raise SystemExit("Missing or uneven grain contrast")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("frame")
    check(parser.parse_args().frame)
