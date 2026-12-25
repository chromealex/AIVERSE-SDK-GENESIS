"""Run one isolated source set in an external tree. Never save an asset."""
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import json
import sys
import morphospace as m
from gates import CAPS, check


def one(item):
    i,path,s=item
    row=check(m.read(path),s,0,CAPS[path.stem])
    return dict(case=i,**row)


if __name__=="__main__":
    root=Path(sys.argv[1])
    if Path(m.__file__).resolve().parent.parent!=root.resolve():
        raise ValueError("import drift")
    refs=sorted((root/"morphospace/references").glob("*.json"))
    if len(refs)!=14 or {p.stem for p in refs}!=set(CAPS):
        raise ValueError("roster")
    tasks=[(i,p,s) for s in (42,43) for i,p in enumerate(refs)]
    with ProcessPoolExecutor(2) as pool:
        rows=list(pool.map(one,tasks))
    print(json.dumps(dict(pins=json.loads((root/"pins.json").read_text()),
                          totals=Counter(r["status"] for r in rows),rows=rows)))
