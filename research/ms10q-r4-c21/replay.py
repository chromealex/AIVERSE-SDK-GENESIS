"""R4 synthetic replay, two native modes, two Python architectures, two processes."""
import hashlib
import itertools
import json
import math
import os
from pathlib import Path
import platform
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
BASE = "8558f9816f8e20aeef382d0cc75a3305467a0c5e"
SOURCES = {
    "__init__": "b8dfa9c59e340b9f83cf07418d48de37f3808f03",
    "tree": "1fce98fc28f9c8cb5ce74284a2ae5ebcdff40cd0",
    "extract": "4afe84fc36a34ee0c7b4b9b8e7b490768a1e16b5",
    "field": "c4d85e082c7330b2c6a12dafb2de27aa9dd0a215",
    "union": "e07733912c66c909793f4c527ddfd26bccb855a4",
    "refine": "560a38d228cf65481e418e44923d958e4eee1633",
    "attribution": "1a30c1c5e6715ed628a2d2ef6daa843130738243",
    "rig": "2e5353238c66167beda14b4dd94b01648e49f2dd",
    "uv": "029f91d2acc03f94ab2bb0b4d72d0ecf9c28eb19",
    "materials": "465e66387ea32b19ec4be678d00c90236fd41298",
}


def check(condition, message):
    if not condition:
        raise RuntimeError(message)


def encode(x):
    return json.dumps(x, separators=(",", ":"), allow_nan=False).encode()


def same(a, b):
    return hashlib.sha256(a).digest() == hashlib.sha256(b).digest() and a == b


def controls():
    from morphospace.r4 import tree, extract, lattice, field, union
    cfg = dict(origin=(-2.,)*3, step=1., depth=2, max_nodes=73,
               max_leaves=64, max_samples=125, max_triangles=12)
    sample = lambda p: (math.hypot(*p)-1., "a")
    decide = lambda center, size, values: "split" if size > 1 else "leaf"
    value = lattice(cfg, sample, {})
    cells = tree.build(cfg, value, decide)
    offsets = [(b & 1, b >> 1 & 1, b >> 2) for b in range(8)]
    expected = [tuple(2*x+y for x, y in zip(a, b))+(1,) for a in offsets for b in offsets]
    check(cells == expected, "DFS")
    raw = extract.extract(cells, cfg, value)
    check(len(raw["positions"]) == 8 and len(raw["indices"]) == 36, "zero outside")
    check([tuple(int(x > 0) for x in p) for p in raw["positions"]] ==
          list(itertools.product(range(2), repeat=3)), "vertex numbering")
    for perm in (cells[::-1], cells[3:]+cells[:3]):
        check(same(encode(raw), encode(extract.extract(perm, cfg, value))), "permutation")
    square = [(0,0,0), (1,0,0), (1,1,0), (0,1,0)]
    check(extract._split(range(4), square) == ((0,1,2), (0,2,3)), "equal diagonals")
    p = field.prepare(fixture("a"))[0]
    tied = [dict(p, owner=str(i)) for i in reversed(range(8))]
    for items in (tied, tied[::-1]):
        check(union.prepare(items)((0.,)*3)[1] == items[0]["owner"], "equal distances")
    errors = {}
    for limit in ("max_nodes", "max_leaves", "max_samples", "max_triangles"):
        low = dict(cfg, **{limit: cfg[limit]-1})
        try:
            v = lattice(low, sample, {})
            extract.extract(tree.build(low, v, decide), low, v)
        except ValueError as exc:
            errors[limit] = str(exc)
    check(len(errors) == 4, "budget refusal")
    adaptive = dict(cfg, depth=3, step=.5, max_nodes=400, max_leaves=300,
                    max_samples=729, max_triangles=600)
    def split(center, size, values):
        return "split" if size > (1. if center[0] < 0 else .5) else "leaf"

    v = lattice(adaptive, lambda p: (math.hypot(*p)-1.3, "a"), {})
    mixed = tree.build(adaptive, v, split)
    check({c[3] for c in mixed} == {1,2}, "adaptive fixture")
    transition = extract.extract(mixed, adaptive, v)
    check(same(encode(transition), encode(extract.extract(mixed[::-1], adaptive, v))),
          "transition numbering")
    return [cells, raw, errors, mixed, transition]


def fixture(cover):
    return dict(parts=[dict(id="p", parent=None, role="body", cover=cover,
                            color=[.5,.5,.5,1.], points=[[0.,0.,-.5],[0.,0.,.5]],
                            radii=[[.5,.5],[.5,.5]])])


def worker(folder, arch, mode):
    check(platform.machine() == arch and sys.version_info[:3] == (3,12,0), "interpreter")
    sys.path[:0] = [str(ROOT), str(ROOT/"tests")]
    import morphospace as m
    m.__path__.insert(0, str(folder.parent))
    from morphospace import r4
    from morphospace.r4 import tree, extract
    from morphospace_replay import image_bytes
    (folder/"controls").write_bytes(encode(controls()))
    build, emit = tree.build, extract.extract

    def trace_tree(*args):
        cells = build(*args)
        save("tree", cells)
        return cells

    def trace_extract(cells, cfg, value):
        raw = emit(cells, cfg, value)
        check(same(encode(raw), encode(emit(cells[::-1], cfg, value))), "reverse")
        for stage in ("positions", "indices"):
            save(stage, raw[stage])
        return raw

    tree.build, extract.extract = trace_tree, trace_extract
    for index, seed in enumerate((42,43)):
        def save(stage, obj):
            (folder/f"{index}.{stage}").write_bytes(obj if isinstance(obj, bytes) else encode(obj))

        snap = m.snapshot(dict(version=m.traits.VERSION, plant=0), seed, mode)
        save("snapshot", snap)
        v = m.traits.validate(snap["vector"])
        plan = fixture(v["cover"])
        save("plan", plan)
        stats = {}
        try:
            data, audit = r4.export_active(v, snap["seed"], plan, stats=stats)
        except ValueError as exc:
            save("refusal", [stats, str(exc)])
            continue
        save("glb", data)
        save("audit", audit)
        save("stats", stats)
        for i, block in enumerate(image_bytes(data)):
            save(f"resource{i}", block)


def compare(a, b):
    names = {p.name for d in (a,b) for p in d.iterdir()}
    return sorted(name for name in names if not (a/name).exists() or not (b/name).exists()
                  or not same((a/name).read_bytes(), (b/name).read_bytes()))


def replay(root):
    check(not same(b"abc", b"abd"), "negative control")
    subprocess.run(["git","diff","--quiet",BASE,"--","morphospace","tests/morphospace_replay.py"],
                   cwd=ROOT, check=True)
    (root/"r4").mkdir()
    for name, rev in SOURCES.items():
        path = f"morphospace/r4/{name}.py"
        (root/"r4"/(name+".py")).write_bytes(subprocess.check_output(
            ["git","show",rev+":"+path], cwd=ROOT))
    runs = {}
    for code in itertools.product(range(2), repeat=3):
        a, mode, rep = code
        arch = ("arm64","x86_64")[a]
        folder = root/str(len(runs))
        folder.mkdir()
        subprocess.run(["arch", "-"+arch, sys.executable, "-B", __file__,
                        str(folder), arch, str(mode)], check=True, timeout=180,
                       env=dict(os.environ, PYTHONHASHSEED=str(17+rep)))
        runs[code] = folder
    failed = False
    for axis, name in enumerate(("architecture","mode","process")):
        pairs = [compare(d, runs[k[:axis]+(1,)+k[axis+1:]])
                 for k,d in runs.items() if not k[axis]]
        print(name, pairs.count([]), "/", len(pairs), sorted(set().union(*pairs)))
        failed |= any(pairs)
    exports = sum(len(list(d.glob("*.glb"))) for d in runs.values())
    print("exports", exports, "/ 16")
    for p in runs[0,0,0].glob("*.refusal"):
        print(json.loads(p.read_bytes())[0]["stage"], json.loads(p.read_bytes())[1])
    check(not failed and exports == 16, "incomplete replay")
    first = runs[0,0,0]
    check(not same((first/"0.glb").read_bytes(), (first/"1.glb").read_bytes()), "seed")
    controls_out = json.loads((first/"controls").read_bytes())
    print("transition cells, triangles", len(controls_out[3]), len(controls_out[4]["indices"])//3)
    print("budget controls", list(controls_out[2].values()))
    print("resource count", len(list(first.glob("0.resource*"))))
    for index in range(2):
        print("synthetic sha256", hashlib.sha256((first/f"{index}.glb").read_bytes()).hexdigest())
    print("synthetic triangles", json.loads((first/"0.stats").read_bytes())["triangles"])


def main():
    if len(sys.argv) == 4:
        worker(Path(sys.argv[1]), sys.argv[2], int(sys.argv[3]))
    else:
        base = Path(os.environ["BUILD_ROOT"]).resolve()
        check(base != ROOT and ROOT not in base.parents, "external build required")
        with tempfile.TemporaryDirectory(dir=base) as temp:
            replay(Path(temp))


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        # Keep machine paths and temporary output out of logs.
        print(type(exc).__name__, "line", exc.__traceback__.tb_next.tb_lineno,
              str(exc) if type(exc) is RuntimeError else "replay stopped", file=sys.stderr)
        sys.exit(1)
