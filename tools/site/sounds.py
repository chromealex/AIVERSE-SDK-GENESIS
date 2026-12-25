#!/usr/bin/env python3
"""The recordings of the site (examples/site/sound/*.mp3): download the originals, cut them and even out their loudness.

    python3 tools/site/sounds.py RAW --fetch     # the originals into the folder RAW
    python3 tools/site/sounds.py RAW             # RAW -> examples/site/sound (needs ffmpeg)

Sources, authors and terms: examples/site/sound/CREDITS.md. Every piece becomes mono with the same mean level as the
calculated sounds of sound.js (-20 dB) and is limited, not clipped. The page joins the end to the beginning itself.
"""
import argparse
import re
import subprocess
import urllib.request
from pathlib import Path

OUT = Path(__file__).resolve().parents[2] / "examples/site/sound"
NASA = "https://assets.science.nasa.gov/content/dam/science/psd/mars/downloadable_items/4/"
# name: address, start and length in seconds (None: all of it), kbit/s, and where the lowest rumble is cut, Hz (0: nowhere).
# The microphones of Mars bring most of their power below 50 Hz, which small speakers cannot play: without the cut only knocks are left.
# The piece of the Earth opens with a spoken title and ends in silence.
SOUNDS = {
    "mars-wind": (NASA + "5/45828_SCAM_MIC_SOL004_RUN001.mp3", 0, None, 64, 70),
    "mars-helicopter": (NASA + "46087_20210507_HelicopterFliesOnMars.mp3", 0, 60, 64, 0),
    "mars-rover": (NASA + "5/45857_FILTERED_HIGHLIGHTS_-_Sol16RoverDriveHighlights.mp3", 0, 60, 80, 100),
    "earth": ("https://space-audio.org/sounds/EarthChorus/earchor.mp3", 2.75, 13.6, 80, 0),
    "jupiter": ("https://space.physics.uiowa.edu/plasma-wave/juno/audio/201608/jno-bkom-16-240.mp3", 0, None, 80, 0),
    "saturn": ("https://space.physics.uiowa.edu/space-audio/cassini/SKR1/SKR-03-324.wav", 0, None, 64, 0),
    "perseus": ("https://chandra.cfa.harvard.edu/photo/2022/sonify5/sonify5_perseus.mp4", 0, 30.2, 80, 0),
    "gw150914": ("https://gwosc.org/GW150914data/GW150914_H1_shifted.wav", 0.15, None, 80, 0),
}


def ffmpeg(*args):
    return subprocess.run(["ffmpeg", "-hide_banner", "-nostdin", "-y", *map(str, args)], check=True, capture_output=True, text=True).stderr


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("raw", type=Path)
    ap.add_argument("--fetch", action="store_true")
    ap.add_argument("--only", nargs="+", choices=SOUNDS, default=list(SOUNDS))
    a = ap.parse_args()
    a.raw.mkdir(parents=True, exist_ok=True)
    for name, (url, start, length, rate, low) in SOUNDS.items():
        if name not in a.only:
            continue
        raw = a.raw / (name + Path(url).suffix)
        if a.fetch:
            ask = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
            with urllib.request.urlopen(ask, timeout=120) as r:
                raw.write_bytes(r.read())
            if raw.suffix == ".mp4":                                  # a film: only its sound is kept
                ffmpeg("-i", raw, "-vn", "-c", "copy", raw.with_name("sound-" + raw.name))
                raw.with_name("sound-" + raw.name).replace(raw)
            print(f"{raw}: {raw.stat().st_size} bytes")
            continue
        cut = ["-ss", start, *(["-t", length] if length else []), "-i", raw]
        tone = f"highpass=f={low}:p=2,highpass=f={low}:p=2," if low else ""
        mean = float(re.search(r"mean_volume: (-?[\d.]+) dB", ffmpeg(*cut, "-ac", 1, "-af", tone + "volumedetect", "-f", "null", "-"))[1])
        ffmpeg(*cut, "-ac", 1, "-ar", 44100, "-af", f"{tone}volume={-20 - mean:.1f}dB,alimiter=limit=0.9:level=false", "-map_metadata", -1, "-b:a", f"{rate}k", OUT / f"{name}.mp3")
        print(f"{name}: raised by {-20 - mean:.1f} dB, {(OUT / f'{name}.mp3').stat().st_size / 1e3:.0f} KB")


if __name__ == "__main__":
    main()
