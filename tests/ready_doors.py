"""Every house that ships with the page has doors one can walk through: unpacks examples/world/ready and hands it to world_doors.

    python tests/ready_doors.py BUILD/world_doors
"""
import gzip
import subprocess
import sys
import tempfile
from pathlib import Path

ready = sorted((Path(__file__).parent.parent / "examples/world/ready").glob("*.houses.gz"))
assert ready, "no ready houses"
with tempfile.TemporaryDirectory() as to:
    files = []
    for f in ready:
        files.append(Path(to) / f.stem)
        files[-1].write_bytes(gzip.decompress(f.read_bytes()))
    sys.exit(subprocess.run([sys.argv[1], *map(str, files)], check=False).returncode)
