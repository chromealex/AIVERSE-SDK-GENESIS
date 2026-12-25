import argparse
import sys
import os
import tempfile
from pathlib import Path
from . import generate, read


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--mode", type=int, required=True, choices=[0, 1])
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--other", type=Path)
    parser.add_argument("--t", type=float)
    parser.add_argument("--seed", type=int, default=42)
    parser.add_argument("--output", type=Path, required=True)
    a = parser.parse_args()
    if (a.other is None) != (a.t is None):
        parser.error("--other requires --t and vice versa")
    if a.output.suffix.lower() != ".glb":
        parser.error("expected GLB output")
    v = read(a.input)
    if a.other is not None:
        from . import transitions
        v = transitions.interpolate(v, read(a.other), a.t)
    result = generate(v, a.seed, a.mode)
    with tempfile.NamedTemporaryFile(dir=a.output.parent, delete=False) as out:
        try:
            out.write(result)
            out.close()
            os.replace(out.name, a.output)
        finally:
            Path(out.name).unlink(missing_ok=True)


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print("Morphospace generation failed:", type(exc).__name__, file=sys.stderr)
        sys.exit(1)
