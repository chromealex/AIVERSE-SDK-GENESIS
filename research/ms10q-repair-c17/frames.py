"""Independent C6 check at all 28 fixed inputs before composition."""
import json
import sys
import types
from pathlib import Path
import morphospace as m
from stage import git,resolve
from morphospace.q1 import require,digest


def read(sha):
    mod=types.ModuleType("sections")
    exec(compile(git("show",sha+":morphospace/sections.py"),"sections.py","exec"),mod.__dict__)
    return mod


if __name__=="__main__":
    sha=resolve(sys.argv[1])
    before,after=map(read,("a6201108",sha))
    total=changes=cases=0
    for f in sorted(Path("morphospace/references").glob("*.json")):
        for seed in (42,43):
            v=m.snapshot(m.read(f),seed)["vector"]
            plan=m.plan(v,seed)
            sig=digest(plan)
            cases+=1
            for part in plan["parts"]:
                old=before.frames(part)
                new=after.frames(part)
                require(len(old)==len(new)==len(part["points"]),"lost station")
                changes+=sum(a!=b for a,b in zip(old,new))
                total+=len(old)
            require(digest(plan)==sig,"changed plan")
    require(cases==28,"coverage")
    print(json.dumps(dict(owner=sha,inputs=cases,frames=total,changed=changes)))
