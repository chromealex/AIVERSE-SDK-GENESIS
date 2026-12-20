"""Encode a native lunar --tour and measure discontinuities in the MP4."""
import argparse
import csv
import json
from pathlib import Path
import subprocess

import numpy as np


FPS = 24
HOLD = 36


def require(ok, message):
    if not ok:
        raise ValueError(message)


def ffmpeg(*args):
    return subprocess.check_output(
        ["ffmpeg", "-v", "error", "-nostdin", "-xerror", *args], stderr=subprocess.PIPE)


def trace(folder, allow_native=False, adaptive=False):
    if adaptive:
        from check_flight import levels, reject
    with (folder / "flight.csv").open(newline="", encoding="ascii") as f:
        rows = list(csv.DictReader(f))
    require(len(rows) >= 2, "missing camera motion")
    w, h = int(rows[0]["width"]), int(rows[0]["height"])
    require(w > 0 and h > 0 and w % 2 == h % 2 == 0, "odd frame size")
    distance = []
    native = 0
    for i, row in enumerate(rows):
        distance.append(float(row["distanceM"]))
        require(i == int(row["frame"]) and (folder / f"{i:05}.png").is_file(), "missing frame")
        require((w, h) == (int(row["width"]), int(row["height"])), "resized during capture")
        require(int(row["macro"]) == 1, "MACRO disabled")
        if adaptive:
            levels(row, allow_native=allow_native, adaptive=True)
        if "samplesPerAxis" in row:
            rate = int(row["samplesPerAxis"])
            requested = 4 if distance[-1] <= 7 else 2
            if allow_native and rate == 1:
                sky = distance[-1] > 120 or float(row["pitch"]) - .5 * float(row["fovY"]) <= .25
                require(sky and int(row["resolved"]) == 0 and int(row["budgetLimited"]) == 0,
                        "unexpected native sampling")
                native += 1
            else:
                require(rate in (2, 4) and rate <= requested and int(row["resolved"]) == 1 and
                        int(row["budgetLimited"]) == int(rate < requested), "unexpected SSAA resolve")
            if distance[-1] <= 4:
                require(int(row["granular3"]) > 0, "missing granular detail during approach")
    require(distance[0] == 4200000 and distance[-1] == .02 and
            all(a > b for a, b in zip(distance, distance[1:])), "unexpected orbit path")
    if adaptive:
        for key,bad in (("drawn","0"),("triangles","0"),("diskBytes","1"),("pages","1")):
            altered = dict(rows[0], **{key:bad})
            reject(lambda: levels(altered, allow_native=allow_native, adaptive=True))
    else:
        require(int(rows[0]["strata"]) and int(rows[-1]["granular3"]), "missing STRATA or MACRO3")
    if allow_native:
        print(f"Native 1x without resolve: {native}/{len(rows)}")
    return distance, w, h


def encode(folder, target, n):
    require(target.suffix.lower() == ".mp4", "expected MP4")
    # fps and hold are exact frame counts. The only added frames repeat the
    # terminal image; there is no interpolation or recut of the flight.
    ffmpeg("-y", "-framerate", str(FPS), "-start_number", "0",
           "-i", str(folder / "%05d.png"), "-an", "-map_metadata", "-1",
           "-vf", f"trim=end_frame={n},scale=out_color_matrix=bt709:out_range=tv,"
                  f"format=yuv420p,tpad=stop_mode=clone:stop={HOLD}",
           "-frames:v", str(n + HOLD), "-c:v", "libx264", "-preset", "slow",
           "-tune", "grain", "-crf", "12", "-maxrate", "18800k", "-bufsize", "28000k",
           "-color_primaries", "bt709", "-color_trc", "bt709", "-colorspace", "bt709",
           "-movflags", "+faststart", str(target))


def audit(target, distance, w, h):
    n = len(distance)
    metadata = json.loads(subprocess.check_output(
        ["ffprobe", "-v", "error", "-show_streams", "-of", "json", str(target)],
        stderr=subprocess.PIPE))
    stream, = metadata["streams"]
    require(stream["codec_name"] == "h264" and stream["pix_fmt"] == "yuv420p" and
            stream["avg_frame_rate"] == f"{FPS}/1" and int(stream["nb_frames"]) == n + HOLD and
            (stream["width"], stream["height"]) == (w, h), "unexpected video format")
    # Measure changes at a fixed thumbnail scale. Camera motion can create
    # large local deltas, so report the worst intervals for visual inspection.
    raw = ffmpeg("-i", str(target), "-vf", "scale=160:90:flags=area,format=gray",
                 "-f", "rawvideo", "-")
    gray = np.frombuffer(raw, np.uint8).reshape((n + HOLD, -1)).astype(np.float32)
    means = gray.mean(axis=1)
    require(min(means) > 1 and max(means) < 254, "blank frame")
    mae = np.abs(np.diff(gray, axis=0)).mean(axis=1)
    require(max(mae[n - 1:]) < 2, "unsteady terminal hold")
    print(f"{w}x{h} {n + HOLD} frames, {(n + HOLD)/FPS:g} s, {target.stat().st_size} bytes")
    for title, metric in (("luma", np.abs(np.diff(means))), ("MAE", mae)):
        ids = np.argsort(metric[:n-1])[-6:][::-1]
        print(title, "median", round(float(np.median(metric[:n-1])), 3), "largest",
              " ".join(f"{i+1}@{distance[i+1]:.5g}m={metric[i]:.2f}" for i in ids))
    print("Maximum held-frame MAE", round(float(max(mae[n-1:])), 3))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frames", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--check-only", action="store_true")
    parser.add_argument("--allow-native", action="store_true", help="accept explicit 1x frames without resolve where sky is enabled")
    parser.add_argument("--adaptive", action="store_true", help="audit the bounded DEM grid without STRATA")
    args = parser.parse_args()
    try:
        path, width, height = trace(args.frames, args.allow_native, args.adaptive)
        if not args.check_only:
            encode(args.frames, args.output, len(path))
        audit(args.output, path, width, height)
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as error:
        parser.error(str(error) if type(error) is ValueError else
                     "check frame files, ffmpeg with libx264, ffprobe and output location")
