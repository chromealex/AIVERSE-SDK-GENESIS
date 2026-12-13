"""Audit the recorded sample set without generating meshes."""
import csv
import gzip
import io
from pathlib import Path
import tempfile
import os

from analyze import summarize


def audit(folder):
    with tempfile.TemporaryDirectory(dir=os.environ["BUILD_ROOT"]) as temp:
        dest=Path(temp)
        stream=gzip.decompress((folder/"all.csv.gz").read_bytes())
        path=dest/"all.csv"
        path.write_bytes(stream)
        with (folder/"grid.csv").open() as f:
            grid=list(csv.DictReader(f))
        dataset=list(csv.DictReader(io.StringIO(stream.decode())))
        if sum(int(r["samples"]) for r in grid)!=len(dataset):
            raise ValueError("coverage")
        with (folder/"refs.csv").open() as f:
            refs={r["reference"]:r["sha256"] for r in csv.DictReader(f)}
        for r in dataset:
            if r["stage"]=="pass":
                t=float(r["t"])
                if t in (0,1) and r["sha256"]!=refs[r["right" if t else "left"]]:
                    raise ValueError("endpoint")
                if len(bytes.fromhex(r["sha256"]))!=32:
                    raise ValueError("digest")
        try:
            summarize(path,dest)
        finally:
            for name in ("pairs.csv","failures.json"):
                if (folder/name).read_bytes()!=(dest/name).read_bytes():
                    raise ValueError("summary mismatch")


if __name__=="__main__":
    audit(Path(__file__).parent/"results")
