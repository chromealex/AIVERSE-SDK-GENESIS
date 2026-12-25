"""The time of the year on planets: tests/PlanetSeason.cpp with the Earth's year out of its file.

    python3 tests/seasons.py planet_season
"""
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def main():
    raw = zlib.decompress((ROOT / "examples/world/seasons/earth.bin").read_bytes())
    with tempfile.TemporaryDirectory() as d:
        year = Path(d) / "earth"
        year.write_bytes(raw)
        return subprocess.run([sys.argv[1], str(year)]).returncode


if __name__ == "__main__":
    raise SystemExit(main())
