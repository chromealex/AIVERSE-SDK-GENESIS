"""Audit local detail across the complete lunar flight, before and after encoding."""
import argparse
import csv
from pathlib import Path
import subprocess

import numpy as np
from PIL import Image


def measure(image):
    # 8x6 tiles over the entire output. Probe every other pixel in both axes.
    h, w = image.shape
    if w % 16 or h % 12:
        raise ValueError("use a 16 by 12 divisible framebuffer")
    valid = (image >= 24) & (image < 250)
    valid[:round(48*h/720), :round(420*w/1280)] = False
    valid[-10:, :] = False
    valid[:, -10:] = False

    def tiles(a):
        return a.reshape(6, h//12, 8, w//16).sum(axis=(1, 3))

    ref = image[::2, ::2].astype(np.int16)
    good = valid[::2, ::2].copy()
    signals = []
    for gap in (1, 9):
        # Width and height are even, gaps are odd. Use the same probe sites
        # at both scales. The last ten rows and columns are already masked.
        edge = (gap+1)//2
        good[:, :-edge] &= valid[::2, gap:-1:2]
        good[:-edge] &= valid[gap:-1:2, ::2]
        delta = np.zeros_like(ref)
        delta[:, :-edge] = abs(image[::2, gap:-1:2] - ref[:, :-edge])
        delta[:-edge] += abs(image[gap:-1:2, ::2] - ref[:-edge])
        signals.append(delta)

    n = tiles(good)
    # Reject tiles with fewer than 20% valid probes. Require both the 1-pixel
    # and 9-pixel neighbours so a terminator or caption cannot boost the score.
    keep = n >= (w*h//(8*6*4))*.2
    if not np.any(keep):
        raise ValueError("no sufficiently lit tiles")
    fine, wide = [tiles(s*good)/(2*np.maximum(n, 1)) for s in signals]
    ratio = fine / np.maximum(wide, .01)
    low = np.where(keep, ratio, np.inf)
    bottom = np.unravel_index(low.argmin(), low.shape)

    # Distinguish gradual variation across the field from a sharp change
    # at a material boundary. Never compare across a discarded tile.
    pairs = []
    for axis in (0, 1):
        a, b = np.moveaxis(keep, axis, 0), np.moveaxis(ratio, axis, 0)
        pairs.append(np.abs(np.diff(b, axis=0))[a[:-1] & a[1:]])
    adjacent = np.concatenate(pairs)
    if not adjacent.size:
        raise ValueError("no sufficiently lit adjacent tiles")

    def p10(x):
        return float(np.percentile(x[keep], 10))

    return (int(keep.sum()), float(np.median(fine[keep])), p10(fine),
            float(np.median(ratio[keep])), p10(ratio), float(ratio[bottom]),
            int(bottom[1]), int(bottom[0]), float(adjacent.max()))


def self_test():
    ramp = np.broadcast_to(np.arange(160, dtype=np.uint8)+32, (120, 160)).copy()
    sharp = ramp.copy()
    sharp[:, 1::2] += 33
    if not (abs(measure(ramp)[3]-1/9) < 1e-6 and measure(sharp)[3] > .7):
        raise ValueError("detail probe")
    before = measure(ramp)
    seam = ramp.copy()
    seam[:, 80:] = sharp[:, 80:]
    if before[-1] > 1e-6 or measure(seam)[-1] < .6:
        raise ValueError("spatial contrast transition")
    ramp[:8, :52] = 220
    if before != measure(ramp):
        raise ValueError("caption mask")


def caption(image):
    # Stay inside the dark backing rectangle. The labels change with the
    # renderer counters, so compare decoded pixels only to the same pose.
    h = image.shape[0]
    return image[round(h*14/720):round(h*40/720), round(h*18/720):round(h*395/720)]


def report(rows, out, video=False, hud=False):
    keys = ("tiles", "fine", "fineP10", "ratio", "ratioP10", "minRatio", "weakX", "weakY")
    header = ["frame", "distanceM", *keys]
    if video:
        header.extend("mp4" + k for k in keys)
        if hud:
            header.extend(("hudMAE", "hudTextMAE"))
    header.append("spatialDelta")
    if video:
        header.append("mp4SpatialDelta")
    with out.open("w", newline="", encoding="ascii") as f:
        writer = csv.writer(f, lineterminator="\n")
        writer.writerow(header)
        writer.writerows(rows)


def run(folder, out, video=None):
    with (folder / "flight.csv").open(newline="", encoding="ascii") as f:
        trace = list(csv.DictReader(f))
    w, h = int(trace[0]["width"]), int(trace[0]["height"])
    decoder = None
    if video:
        decoder = subprocess.Popen(
            ["ffmpeg", "-v", "error", "-nostdin", "-xerror", "-i", str(video),
             "-frames:v", str(len(trace)), "-pix_fmt", "rgb24", "-f", "rawvideo", "-"],
            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    rows = []
    hud = "lodMin" in trace[0]
    try:
        for i, row in enumerate(trace):
            if i != int(row["frame"]):
                raise ValueError("incomplete tour")
            with Image.open(folder / f"{i:05}.png") as image:
                if image.size != (w, h):
                    raise ValueError("unexpected image size")
                raw = np.asarray(image.convert("L"))
                *values, spatial = measure(raw)
                jumps = [spatial]
            if decoder:
                buf = decoder.stdout.read(w*h*3)
                frame = Image.frombytes("RGB", (w, h), buf)
                decoded = np.asarray(frame.convert("L"))
                *metrics, spatial = measure(decoded)
                values.extend(metrics)
                jumps.append(spatial)
                if hud:
                    error = abs(caption(raw).astype(np.int16) - caption(decoded))
                    text = caption(raw) >= 100
                    if not text.any():
                        raise ValueError("missing label")
                    values += (float(error.mean()), float(error[text].mean()))
            rows.append([i, row["distanceM"], *values, *jumps])
        if decoder and decoder.wait():
            raise ValueError("incomplete decode")
    finally:
        if decoder and decoder.poll() is None:
            decoder.kill()
            decoder.wait()
    report(rows, out, bool(video), hud)
    a = np.array(rows, float)
    print(len(a), "frames. Worst median, p10, tile and adjacent median change")
    for col in (5, 6, 7):
        i = a[:, col].argmin()
        print(i, "d", round(a[i, 1], 6), round(a[i, col], 4))
    delta = abs(np.diff(a[:, 5]))
    print(int(delta.argmax())+1, round(float(delta.max()), 4))
    spatial = a[:, -2 if video else -1]
    i = int(spatial.argmax())
    print("Largest local contrast ratio change", i, round(float(spatial[i]), 4))
    if video:
        ratio = a[:, 11] / np.maximum(a[:, 3], 1e-4)
        print("Decoded / source 1px contrast p10/50/90", np.percentile(ratio, [10, 50, 90]))
        if hud:
            print("Worst caption / text MAE", np.max(a[:, -4:-2], axis=0).round(3))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frames", type=Path, required=True)
    parser.add_argument("--csv", type=Path, required=True)
    parser.add_argument("--video", type=Path)
    args = parser.parse_args()
    try:
        self_test()
        run(args.frames, args.csv, args.video)
    except (ValueError, KeyError, IndexError, OSError, subprocess.SubprocessError):
        parser.error("check tour PNGs, CSV, ffmpeg and output location")
