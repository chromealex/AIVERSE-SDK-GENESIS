"""C23 frozen six-input cohort. Keep per-input data local and ephemeral."""
from collections import Counter
import itertools
import json
import os
from pathlib import Path
import pickle
import platform
import subprocess
import sys
import tempfile

from replay import ROOT, BASE, check, compare, encode

FREEZE = "35cca8e9a265993a49dbd00c06dfd8561cc1a9f1"
AREA = "research/ms10q-r4-c23/"


def stage(root):
    def read(rev, path):
        return subprocess.check_output(["git", "show", rev+":"+path], cwd=ROOT)
    source = root/"src"
    folder = source/"morphospace/r4"
    folder.mkdir(parents=True)
    (folder/"__init__.py").write_bytes(read(FREEZE, "morphospace/r4/__init__.py"))
    for name in ("stage.py","pins.json","trial.py","FREEZE.md"):
        (source/name).write_bytes(read(FREEZE, AREA+name))
    env = dict(os.environ, BUILD_ROOT=str(root), GIT_DIR=str(ROOT/".git"),
               GIT_WORK_TREE=str(ROOT))
    subprocess.run(["python3","-B","stage.py"], env=env, cwd=source, check=True)
    for name in ("audit.jsonl.gz","mid.jsonl"):
        path = "research/ms10q-r2-c17/"+name
        check(read(BASE,path) == (ROOT/path).read_bytes(), "archive")
    src = root/"r4"
    return dict(os.environ, PYTHONPATH=os.pathsep.join(map(str, (source,src,src/"research/ms10q-package"))))


def work(folder, arch, mode):
    import trial
    import morphospace as m
    from morphospace.r4 import tree, extract
    from morphospace_replay import image_bytes
    if arch == "archive":
        check(sys.version_info[:3] == (3,10,22), "archive interpreter")
        jobs = list(trial.cases())
        check(len(jobs) == 6, "cohort")
        (folder/"inputs").write_bytes(pickle.dumps(jobs))
        return
    check(platform.machine() == arch and sys.version_info[:3] == (3,12,0), "worker")
    jobs = pickle.loads((folder.parent/"inputs").read_bytes())
    # Stock driver stops on the first mismatch. Never bypass its digest checks.
    try:
        regenerated = list(trial.cases())
        check(len(regenerated) == 6, "regeneration")
    except AssertionError as exc:
        import traceback
        line = traceback.extract_tb(exc.__traceback__)[-1].lineno
        (folder/"archive_mismatch").write_bytes(encode(line))
    build, emit, export = tree.build, extract.extract, m.r4.export_active

    def trace_tree(*args):
        cells = build(*args)
        save("tree", cells)
        return cells

    def trace_extract(*args):
        raw = emit(*args)
        for key in ("positions","indices"):
            save(key, raw[key])
        return raw

    def trace_export(*args, **kw):
        raw, audit = export(*args, **kw)
        save("glb", raw)
        save("audit", audit)
        for i, block in enumerate(image_bytes(raw)):
            save("resource"+str(i),block)
        return raw, audit

    tree.build, extract.extract, m.r4.export_active = trace_tree, trace_extract, trace_export
    for i, (v, seed, plan, slots, cap) in enumerate(jobs):
        def save(key,obj):
            (folder/f"{i}.{key}").write_bytes(obj if isinstance(obj, bytes) else encode(obj))
        snap = m.snapshot(v,seed,mode)
        save("snapshot",snap)
        save("plan",plan)
        save("stats",trial.measure(snap["vector"],snap["seed"],plan,slots,cap))


def run(root):
    env = stage(root)
    def launch(cmd, out, arch, mode, rep):
        subprocess.run([*cmd,"-B",__file__,str(out),arch,str(mode)],cwd=ROOT,
                       env=dict(env,PYTHONHASHSEED=str(17+rep)), timeout=1200, check=True)
    launch(["python3"],root,"archive",0,0)
    runs = {}
    for key in itertools.product(range(2),repeat=3):
        a, mode, rep = key
        arch = ("arm64","x86_64")[a]
        out = root/str(len(runs))
        out.mkdir()
        launch(["arch","-"+arch,sys.executable],out,arch,mode,rep)
        runs[key] = out
        counts = Counter(json.loads(p.read_bytes())["stage"] for p in out.glob("*.stats"))
        mismatch = out/"archive_mismatch"
        reasons = Counter(json.loads(p.read_bytes()).get("reason") for p in out.glob("*.stats"))
        print(arch, mode, rep, dict(counts), dict(reasons), "driver assertion line",
              mismatch.read_text() if mismatch.exists() else None, flush=True)
    ok = True
    for axis, name in enumerate(("architecture","mode","process")):
        pairs = [compare(d,runs[k[:axis]+(1,)+k[axis+1:]]) for k,d in runs.items() if not k[axis]]
        print(name,pairs.count([]),"/ 4",Counter(x.split(".")[-1] for p in pairs for x in p))
        print("locked plans only",sum(not set(p).difference({"archive_mismatch"}) for p in pairs),"/ 4")
        ok &= not any(pairs)
    check(ok, "different output")
    if any((d/"archive_mismatch").exists() or len(list(d.glob("*.glb"))) != 6 for d in runs.values()):
        sys.exit(2)


if __name__ == "__main__":
    try:
        if len(sys.argv) == 4:
            work(Path(sys.argv[1]), sys.argv[2], int(sys.argv[3]))
        else:
            base = Path(os.environ["BUILD_ROOT"]).resolve()
            check(base != ROOT and ROOT not in base.parents, "external build required")
            with tempfile.TemporaryDirectory(dir=base) as temp:
                run(Path(temp))
    except Exception as exc:
        import traceback
        print(type(exc).__name__,[(t.name,t.lineno) for t in traceback.extract_tb(exc.__traceback__)])
        sys.exit(1)
