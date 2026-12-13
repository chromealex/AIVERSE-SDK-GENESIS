"""Recheck changed surface cases. Full clean regeneration is verify.sh --sweep."""
import ast
import csv
import gzip
import io
import subprocess
from pathlib import Path
import sys

from sweep import COLS, jobs, sample, OUT, REF

HERE=Path(__file__).parent.relative_to(Path.cwd())
RESULT=HERE/"results"
BENCH=sys.argv[1]
def need(ok):
    if not ok:
        raise ValueError("differential proof failed")


def show(name):
    return subprocess.check_output(["git","show",BENCH+":"+str(name)],stderr=subprocess.DEVNULL)


def normalized(source, new):
    tree=ast.parse(source)
    parts=[]
    for node in tree.body:
        if isinstance(node,ast.FunctionDef):
            if node.name=="events" or new and node.name=="_solid":
                continue
            if new and node.name=="_raster":
                need(ast.unparse(node.body[-2])=="_solid(field)")
                del node.body[-2]
        if new and isinstance(node,ast.ImportFrom) and node.module=="bisect":
            continue
        if new and isinstance(node,ast.Assign) and ast.unparse(node.targets[0])=="_NEIGHBORS":
            continue
        parts.append(ast.dump(node))
    return parts


def key(r):
    return r[0],r[1],float(r[2])


def read(data):
    src=csv.reader(io.StringIO(data.decode()))
    need(next(src)==COLS)
    return list(src)


def main():
    for path in [*Path("morphospace").rglob("*.py"),*Path("morphospace").rglob("*.json"),
                 Path("tests/morphospace_geometry.py"),HERE/"sweep.py"]:
        old=show(path)
        if path.name in ("mesh.py","transitions.py"):
            need(normalized(old,False)==normalized(path.read_bytes(),True))
        else:
            need(old==path.read_bytes())
    # Only the event schedule and an additive fill of previously missing
    # voxels may differ. Recheck all positions affected by this fill.
    audit=(RESULT/"raster.txt").read_text().splitlines()
    changed={(a,b,float(t)) for a,b,t,n in
             (line.split() for line in (RESULT/"changed.txt").read_text().splitlines()) if int(n)>0}
    grid=list(csv.DictReader((RESULT/"grid.csv").open()))
    need(len(audit)==len(grid)==91)
    for line,r in zip(audit,grid):
        fields,count=line.split()
        need(fields==",".join(r[k] for k in ("left","right","samples","sha256")))
        need(int(count)==sum(j[:2]==(r["left"],r["right"]) for j in changed))
    src=read(gzip.decompress(show(RESULT/"all.csv.gz")))+read((RESULT/"extra.csv").read_bytes())
    rows={key(r):r for r in src}
    order=list(jobs())
    need(set(rows)==set(order) and len(rows)==len(src)==len(order)==5455 and changed<=set(rows))
    OUT.mkdir(exist_ok=True)
    ref=OUT.parent/"references"
    ref.mkdir(exist_ok=True)
    for k in REF:
        (ref/(k+".glb")).write_bytes((RESULT/"glb"/(k+".glb")).read_bytes())
    redo=changed|{k for k,r in rows.items() if r[3]!="pass"}
    for job in sorted(redo):
        rows[job]=sample(job)
    with (OUT/"all.csv").open("w") as f:
        writer=csv.writer(f,lineterminator="\n")
        writer.writerow(COLS)
        writer.writerows(rows[j] for j in order)
    print("sampled",len(rows),"changed",len(changed),"regenerated",len(redo),"reused",len(rows)-len(redo))


if __name__=="__main__":
    main()
