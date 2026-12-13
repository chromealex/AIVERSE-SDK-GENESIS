"""Run in the offline package. Never display assets, file names or labels."""
import hashlib
import json
from pathlib import Path
import sys

import morphospace as m
from morphospace import textures
from morphospace.q1 import require
sys.path.insert(0,str(Path(m.__file__).parent.parent/"tests"))
import morphospace_detail as detail
import morphospace_geometry as geometry
import morphospace_materials as materials
import morphospace_smooth as smooth
from morphospace_replay import image_bytes

CAPS=dict(tree=450000,grass=120000,shrub=300000,fern=900000,cactus=150000,
          fish=80000,quadruped=100000,bird=160000,arthropod=120000,biped=140000,
          serpent=80000,medusa=160000,cephalopod=160000,hexapod=120000)
CONTROL={"version":"morphospace/1","plant":0,"head":0,"neck":0,"tail":0,"sensorSize":0}


def check(v,seed,mode,cap):
    body=m.plan(v,seed)
    result=dict(seed=seed,parts=len(body["parts"]),limit=cap)
    try:
        raw,a=m.generate_q1(v,seed,mode)
    except ValueError as exc:
        result.update(status="rejected",reason=str(exc))
        return result
    sha=hashlib.sha256(raw).hexdigest()
    result.update(bytes=len(raw),sha256=sha,triangles=len(a["faceParts"]),
                  audit=m.q1.digest(a),images=[hashlib.sha256(x).hexdigest() for x in image_bytes(raw)])
    issues={}
    for name,run in (
            ("materials",lambda:materials.validate(raw,body,a,
                expected=materials.expectations(body,seed,textures.build))),
            ("smooth",lambda:smooth.validate(raw,body,a)),
            ("detail",lambda:detail.validate(raw,body,a)),
            ("geometry",lambda:geometry.validate(raw)),
            ("joint",lambda:geometry.validate_q1(raw,body,a,cap,expected=materials.expectations(body,seed,textures.build)))):
        if name=="joint" and not hasattr(geometry,"validate_q1"):
            issues[name]="Q1 validator unavailable"
            continue
        try:
            run()
            result[name]="pass"
        except ValueError as exc:
            issues[name]=str(exc)
    if result["triangles"]>cap:
        issues["cap"]="triangle cap"
    result.update(status="failed" if issues else "pass",issues=issues)
    return result


def main():
    mode=int(sys.argv[1])
    path=Path(sys.argv[2])
    if sys.argv[3]=="control":
        from plans import boundaries
        boundaries()
        rows=[]
        for seed in (42,43):
            row=check(CONTROL,seed,mode,80000)
            require(row==check(CONTROL,seed,mode,80000),"unstable synthetic")
            rows.append(row)
        path.write_text(json.dumps(rows,sort_keys=True,indent=2)+"\n")
        # Synthetic full-path regression. Never a reference or shape gate.
        require(all(r["status"]=="pass" and len(r["images"])==3 for r in rows),"material control")
        require(rows[0]["images"]!=rows[1]["images"],"ignored texture seed")
        return
    files=sorted((Path(m.__file__).parent/"references").glob("*.json"))
    require({p.stem for p in files}==set(CAPS),"reference roster")
    good=0
    with path.open("w") as f:
        for seed in (42,43):
            for i,p in enumerate(files):
                row=check(m.read(p),seed,mode,CAPS[p.stem])
                row["case"]=i
                f.write(json.dumps(row,sort_keys=True)+"\n")
                f.flush()
                good+=row["status"]=="pass"
    print("qualified",good,"of",len(files)*2)
    require(good==28,"incomplete references")


if __name__=="__main__":
    main()
