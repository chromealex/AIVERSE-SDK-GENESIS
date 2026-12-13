"""Report measured numeric acceptance on current exports reachable in the earlier run."""
import json
import sys
import hashlib
from pathlib import Path
import morphospace as m
from morphospace import textures
from morphospace.q1 import require
import morphospace_geometry as g
import morphospace_materials as mats
from morphospace_replay import image_bytes

p=Path(sys.argv[1])
files=sorted((Path(m.__file__).parent/"references").glob("*.json"))
for r in map(json.loads,p.read_text().splitlines()):
    if "sha256" not in r:
        continue
    v=m.read(files[r["case"]])
    seed=r["seed"]
    body=m.plan(v,seed)
    data,a=m.generate_q1(v,seed,0)
    require((data,a)==m.generate_q1(v,seed,1),"different modes")
    metrics=g.validate_q1(data,body,a,r["limit"],expected=mats.expectations(body,seed,textures.build))
    print(json.dumps(dict(metrics=metrics,seed=seed,case=r["case"],glb_bytes=len(data),
                          sha256=hashlib.sha256(data).hexdigest(),
                          images=[hashlib.sha256(i).hexdigest() for i in image_bytes(data)]),
                     sort_keys=True,allow_nan=False),flush=True)
