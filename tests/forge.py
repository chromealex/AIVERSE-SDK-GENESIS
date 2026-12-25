"""«Собрать свою систему» (docs/own-system.md): its laws and links (tests/forge.mjs, needs node) and its words in every language."""
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FORGE = ROOT / "examples" / "site" / "forge"


def main():
    text = "\n".join((FORGE / f).read_text(encoding="utf-8") for f in ("forge.js", "groups.js", "life.js", "lava.js", "tasks.js", "universe.js"))
    starts = (FORGE / "system.js").read_text(encoding="utf-8").split("const STARTS", 1)[1].split("\n};", 1)[0]
    said = {k for k in re.findall(r"'([^'\n]*)'", re.sub(r"//[^\n]*", "", text) + starts) if re.search("[А-Яа-яЁё]", k)}
    assert len(said) > 120, len(said)
    for lang in sorted((ROOT / "examples/atlas/lang").glob("*.js")):
        have = set(re.findall(r'^"((?:[^"\\]|\\.)*)":', lang.read_text(encoding="utf-8"), re.M))
        lost = sorted(k for k in said if k not in have and "#" + k not in have)      # T.n() keeps its words under #
        assert not lost, f"{lang.name} has no words for {lost}"
    if not shutil.which("node"):
        print("words are there; no node to check the laws")
        return 77
    return max(subprocess.run(["node", ROOT / "tests" / f]).returncode for f in ("forge.mjs", "air.mjs", "past.mjs", "works.mjs"))


if __name__ == "__main__":
    sys.exit(main())
