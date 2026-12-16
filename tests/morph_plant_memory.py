"""Opt-in macOS/Linux RSS and binary replay check for the C++ plant mesher."""

import argparse
import hashlib
import os
from pathlib import Path
import re
import sys
import tempfile
import time


def measure(binary, directory, label, profile, plant, rebuild):
    dest = directory / (label + ".glb")
    log = directory / (label + ".log")
    traits = Path(__file__).resolve().parents[1] / "morphospace" / "references" / (plant + ".json")
    args = [str(binary), "export", str(traits), "42", "-", str(dest)]
    env = {k: v for k, v in os.environ.items() if not k.startswith("MORPH_")}
    env.update(MORPH_THREADS="2", MORPH_PROFILE=profile, MORPH_TIME="1")
    if rebuild:
        env["MORPH_DC_REBUILD"] = "1"
    start = time.monotonic()
    with log.open("wb") as stream:
        actions = [(os.POSIX_SPAWN_DUP2, stream.fileno(), fd) for fd in (1, 2)]
        pid = os.posix_spawn(str(binary), args, env, file_actions=actions)
        _, status, usage = os.wait4(pid, 0)
    seconds = time.monotonic() - start
    rss = usage.ru_maxrss / (1024**2 if sys.platform == "darwin" else 1024)
    if status or not dest.is_file() or dest.stat().st_size == 0:
        raise ValueError(f"{label} export failed")
    digest = hashlib.sha256(dest.read_bytes()).hexdigest()
    rounds = re.findall(rb"dc round (faces|defects) (\d+)", log.read_bytes())
    if not rounds or not rss:
        raise ValueError(f"{label} missing contour or memory measurements")
    print(f"{label} {plant} {profile} peak {rss:.1f} MiB, {seconds:.2f} s, "
          f"{len(rounds) // 2} rounds, sha256 {digest}")
    return rss, digest, rounds


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--plant", choices=("cactus", "shrub"), default="cactus")
    parser.add_argument("--profile", choices=("game", "bake"), default="game")
    parser.add_argument("--rebuild", action="store_true")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(dir=args.scratch) as root:
        common = args.profile, args.plant, args.rebuild
        before = measure(args.before.resolve(), Path(root), "before", *common)
        after = measure(args.after.resolve(), Path(root), "after", *common)
    if before[1:] != after[1:]:
        raise ValueError("GLB bytes or contour diagnostics changed")
    if after[0] >= before[0]:
        raise ValueError("peak RSS did not decrease")


if __name__ == "__main__":
    try:
        main()
    except OSError:
        sys.exit("Cannot run morph or write to the scratch directory")
    except ValueError as exc:
        sys.exit(str(exc))
