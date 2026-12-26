"""The people of a planet live in the houses that ship for them, leave trails there, and its rain drips off their roofs: unpacks examples/world/ready and hands it to world_trails.

    python tests/ready_trails.py BUILD/world_trails SYSTEMS.json PLANET YEAR [great]
"""
import gzip
import subprocess
import sys
import tempfile
from pathlib import Path

run, systems, planet, year = sys.argv[1:5]
ready = Path(__file__).parent.parent / f"examples/world/ready/life-{planet.lower()}.houses.gz"
with tempfile.TemporaryDirectory() as to:
    houses = Path(to) / ready.stem
    houses.write_bytes(gzip.decompress(ready.read_bytes()))
    sys.exit(subprocess.run([run, systems, planet, year, str(houses), *sys.argv[5:]], check=False).returncode)
