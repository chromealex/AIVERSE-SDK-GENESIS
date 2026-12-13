"""Verify the frozen protocol offline with its exact historical source files."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PROTOCOL = Path("research/blind-validation")
BASE = "7ad0f6f4ff6ea394715100b4435ce5f578efd3ee"
REGISTERED = "a48bca6"


def blob(rev, path):
    return subprocess.check_output(["git", "show", f"{rev}:{path.as_posix()}"], cwd=ROOT)


def verify(dest):
    manifest = PROTOCOL / "SHA256SUMS"
    signed = blob(REGISTERED, manifest)
    if signed != (ROOT / manifest).read_bytes():
        raise ValueError("Registration changed")
    for line in signed.decode().splitlines():
        digest, name = line.split()
        path = (ROOT / PROTOCOL / name).resolve().relative_to(ROOT)
        if path.parent == PROTOCOL:
            content = (ROOT / path).read_bytes()
        elif path.parent in (Path("src"), Path("tests")):
            content = blob(BASE, path)
        else:
            raise ValueError("Unexpected protocol dependency")
        if hashlib.sha256(content).hexdigest() != digest:
            raise ValueError(path)
        target = dest / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(content)
    subprocess.run([sys.executable, "-B", "-m", "unittest", "test_protocol"],
                   cwd=dest / PROTOCOL, check=True)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("build", type=Path)
    args = p.parse_args()
    with tempfile.TemporaryDirectory(dir=args.build.resolve()) as stage:
        verify(Path(stage))
    print("Frozen sources and synthetic fixtures verified", BASE)
