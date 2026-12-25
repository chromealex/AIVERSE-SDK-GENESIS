"""Focused Q1 diagnostics on the decoded axial animal, both reference seeds."""
from pathlib import Path
import sys

from morph_q1_matrix import SEEDS, measure


def main():
    binary = Path(sys.argv[1]).resolve()
    failed = False
    for seed in SEEDS:
        row = measure((binary, "serpent", seed, binary.parent, None, True))
        print(row, flush=True)
        failed |= row["status"] != "checked"
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
