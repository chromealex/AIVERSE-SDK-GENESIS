"""Component replay only, from the C23 freeze. No geometry export."""
from collections import Counter
import hashlib
import json
import subprocess
import sys
import types
from morphospace import r4, q1

freeze = "35cca8e9a265993a49dbd00c06dfd8561cc1a9f1"
folder = "research/ms10q-r4-c23/"


def read(path, rev=freeze):
    return subprocess.check_output(["git", "show", rev+":"+path])


def load(name, code):
    module = types.ModuleType(name)
    sys.modules[name] = module
    exec(compile(code, name, "exec"), module.__dict__)
    return module


def main():
    read(folder+"FREEZE.md")
    sys.path[:0] = ["research/ms10q-package", "tests"]
    pins = json.loads(read(folder+"pins.json"))
    for name in ("field", "contacts", "union", "morphospace_sections_s11"):
        path, = [p for p in pins if p.endswith("/"+name+".py")]
        rev, digest = pins[path]
        code = read(path, rev)
        assert hashlib.sha256(code).hexdigest() == digest
        if name.startswith("morphospace_"):
            load(name, code)
        else:
            setattr(r4, name, load("morphospace.r4."+name, code))
    exec(compile(read("morphospace/r4/__init__.py"), "driver", "exec"), r4.__dict__)
    jobs = list(load("trial", read(folder+"trial.py")).cases())
    assert len(jobs) == 6
    counts = Counter()
    for _, _, plan, slots, _ in jobs:
        before = q1.digest(plan)
        r4._start(plan, slots, {})
        prim = r4.field.prepare(plan)
        r4.config(prim)
        try:
            r4.union.checked(plan, prim)
        except ValueError as exc:
            assert str(exc) in ("contact gap", "contact unknown")
            counts[str(exc)] += 1
        else:
            counts["checked"] += 1
        # Independent diagnostics only. Never pass a refused plan downstream.
        classify = r4.contacts.prepare(prim)
        sample = r4.union.prepare(prim)
        for part in plan["parts"]:
            if part.get("parent") is not None:
                result = classify((part["parent"],part["id"]))
                counts["pair "+result["kind"]] += 1
            for p in part["points"]:
                expected = min((r4.field.distance(row,p),i,row["owner"])
                               for i,row in enumerate(prim))
                assert sample(p) == (expected[0],expected[2])
                counts["points"] += 1
        assert before == q1.digest(plan)
    print(json.dumps(counts,sort_keys=True))


if __name__ == "__main__":
    main()
