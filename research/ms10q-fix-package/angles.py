"""Split the measured angle violations by source adjacency. Never modify a verdict."""
from collections import Counter
import hashlib
import json
from pathlib import Path
import sys
import morphospace as m
import morphospace_detail as details
import morphospace_smooth as smooth
from pins import require


def angles(raw,audit):
    measured=smooth.measure_glb(raw)
    points,faces,_=details.decoded(raw)
    require(not audit["sharpEdges"],"unexpected sharpness")
    open_edges={}
    counts=Counter()
    for face,source in zip(faces,audit["faceParts"],strict=True):
        x,y,z=[tuple(points[j]) for j in face]
        normal=smooth._unit(smooth._cross(smooth._minus(y,x),smooth._minus(z,x)))
        for u,v in ((x,y),(y,z),(z,x)):
            if (v,u) not in open_edges:
                require((u,v) not in open_edges,"duplicate half edge")
                open_edges[u,v]=source,normal
                continue
            other,opposite=open_edges.pop((v,u))
            if smooth._angle(normal,opposite)>30:
                counts["interface" if other!=source else "within"]+=1
    require(not open_edges and sum(counts.values())==measured["above_30"],"owner discrepancy")
    return dict(max_deg=measured["max_deg"],p95_deg=measured["p95_deg"],
                across=counts["interface"],within=counts["within"])


if __name__=="__main__":
    files=sorted((Path(m.__file__).parent/"references").glob("*.json"))
    for row in map(json.loads,Path(sys.argv[1]).read_text().splitlines()):
        if "sha256" in row:
            v=m.read(files[row["case"]])
            data,audit=m.generate_q1(v,row["seed"],0)
            require(hashlib.sha256(data).hexdigest()==row["sha256"],"different revision")
            print(json.dumps(dict(seed=row["seed"],status=row["status"],**angles(data,audit)),
                             sort_keys=True),flush=True)
