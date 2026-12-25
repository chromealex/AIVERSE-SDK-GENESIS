"""The short tasks of «Собрать свою систему» (docs/own-system.md) against the model itself: tests/tasks.mjs, needs node."""
import shutil
import subprocess
import sys
from pathlib import Path


def main():
    if not shutil.which("node"):
        print("no node to solve the tasks with")
        return 77
    return subprocess.run(["node", Path(__file__).with_name("tasks.mjs"), sys.argv[1]]).returncode


if __name__ == "__main__":
    sys.exit(main())
