"""Cross-platform determinism of GENESIS outputs.

    platform_checksums.py <build dir> <out.txt>     write SHA-256 of the suite's world outputs
    platform_checksums.py --compare a.txt b.txt...  fail if required outputs differ

Required outputs are the integer/Fixed world models (evolution, biomes, living world, scene
behaviour, multiplayer lockstep trace, Q1 control plans) in both numeric modes: a multiplayer peer on any OS must replay
the same world from the same seed. Mesher output (baked GLB) uses libm floats and is reported
for information only. Line endings are normalised so text-mode writes on Windows compare equal.
"""
import hashlib
import pathlib
import sys

REQUIRED = [f"{name}-{mode}{ext}" for mode in (0, 1) for name, ext in (
    ("evolution", ".txt"), ("biomes", ".txt"), ("living-species", ".txt"),
    ("scene-behavior", ".txt"), ("sync-trace", ".txt"), ("q1-control", ".jsonl"), ("scene-bake", ".vector.json"))]
INFO = ["scene-bake/predator.glb"]


def digest(path, text):
    data = path.read_bytes()
    if text:
        data = data.replace(b"\r\n", b"\n")
    return hashlib.sha256(data).hexdigest()


def write(build, out):
    build = pathlib.Path(build)
    lines, missing = [], []
    for kind, names in (("required", REQUIRED), ("info", INFO)):
        for name in names:
            path = build / name
            if not path.is_file():
                missing.append(name)
                lines.append(f"{kind} {name} missing")
                continue
            lines.append(f"{kind} {name} {digest(path, not name.endswith('.glb'))}")
    pathlib.Path(out).write_text("\n".join(lines) + "\n")
    print("\n".join(lines))
    # Small text outputs go to the log as well, so a divergence can be read from CI alone.
    for name in REQUIRED:
        path = build / name
        if path.is_file() and path.stat().st_size < 32768 and name.endswith(".txt"):
            print(f"::group::{name}")
            print(path.read_text(encoding="utf-8", errors="replace"), end="")
            print("::endgroup::")
    return 1 if any(n in REQUIRED for n in missing) else 0


def read(path):
    rows = {}
    for line in pathlib.Path(path).read_text().splitlines():
        kind, name, value = line.split(" ", 2)
        rows[name] = (kind, value)
    return rows


def compare(files):
    tables = {pathlib.Path(f).stem.removeprefix("checksums-"): read(f) for f in files}
    if len(tables) < 2:
        print(f"::error::need at least two platforms, got {list(tables)}")
        return 1
    ok = True
    names = sorted({n for t in tables.values() for n in t})
    for name in names:
        values = {p: t.get(name, ("required", "absent"))[1] for p, t in tables.items()}
        kind = next(t[name][0] for t in tables.values() if name in t)
        same = len(set(values.values())) == 1 and "missing" not in values.values()
        mark = "same" if same else "DIFFERS"
        print(f"{mark:8} {kind:8} {name}: " + ", ".join(f"{p}={v[:12]}" for p, v in values.items()))
        if not same and kind == "required":
            print(f"::error::{name} differs across platforms")
            ok = False
    print("All platforms produce the same world." if ok else "Platforms diverge.")
    return 0 if ok else 1


if __name__ == "__main__":
    if len(sys.argv) >= 2 and sys.argv[1] == "--compare":
        sys.exit(compare(sys.argv[2:]))
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    sys.exit(write(sys.argv[1], sys.argv[2]))
