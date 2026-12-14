"""Only synthetic fields. Run from SDK root with python3 -B."""
from collections import Counter
import hashlib
from itertools import product
from math import dist, sqrt
from pathlib import Path
import os
import struct
import subprocess
import sys
import tempfile
import unittest

sys.path[:0] = [str(Path.cwd()), "tests"]
from morphospace.r4.extract import extract, _split
from morphospace.mesh import angle_normals
import morphospace_geometry as geometry


def config(n):
    return dict(origin=(-1.,)*3, step=2/n, depth=n.bit_length()-1,
                max_nodes=1000000, max_leaves=250000, max_samples=1500000,
                max_triangles=900000, samples_per_radius=4)


def sphere(n, radius):
    return lambda *p: sqrt(sum((x*2/n-1)**2 for x in p))-radius


def halves(n, coarse):
    return [(*p,h) for x,h in ((0,coarse),(n//2,1))
            for p in product(range(x,x+n//2,h),range(0,n,h),range(0,n,h))]


def blob(surface):
    return (b"".join(struct.pack("<ddd",*p) for p in surface["positions"]) +
            b"".join(struct.pack("<I",i) for i in surface["indices"]))


def check(s, radius, max_side):
    f32 = struct.Struct("<fff")
    pos = [f32.unpack(f32.pack(*p)) for p in s["positions"]]
    ids = s["indices"]
    faces = list(zip(*[iter(ids)]*3, strict=True))
    assert len(pos) == len(set(pos))
    edges = Counter((f[k-1],f[k]) for f in faces for k in range(3))
    assert all(n == edges[b,a] == 1 for (a,b),n in edges.items())
    assert len(pos)-len(edges)//2+len(faces) == 2
    for i,j,k in faces:
        x,y,z = pos[i],pos[j],pos[k]
        normal = geometry.cross(geometry.sub(y,x), geometry.sub(z,x))
        assert geometry.dot(normal,x) > 0
    worst = max(abs(dist(p,(0,0,0))-radius) for p in pos)
    assert worst <= max_side*sqrt(3)
    assert geometry.surface(pos, angle_normals(pos,ids), faces, ["test"]*len(faces)) == 1
    print(len(pos), len(faces), format(worst,".7g"), hashlib.sha256(blob(s)).hexdigest()[:16])


def peer(name, sha):
    source = subprocess.check_output(["git","show",sha+":morphospace/r4/"+name+".py"])
    env = {"__package__": "morphospace.r4"}
    exec(compile(source,name+".py","exec"),env)
    return env


class Extraction(unittest.TestCase):
    def test_sphere(self):
        for n,h,r in ((8,1,.5),(16,2,.65625),(32,4,.65625)):
            with self.subTest(n=n):
                leaves = halves(n,h)
                cfg = config(n)
                value = sphere(n,r)
                s = extract(leaves,cfg,value)
                check(s,r,h*cfg["step"])
                self.assertEqual(blob(s), blob(extract(reversed(leaves),cfg,value)))

    def test_peer(self):
        build = peer("tree","1fce98fc28f9c8cb5ce74284a2ae5ebcdff40cd0")["build"]
        prepare = peer("refine","6c0457ca780a09e3365e726ee78cb617ee7deb6c")["prepare"]
        cfg = config(32)
        r = .5625
        value = sphere(32,r)
        boxes = [dict(lo=(-r,)*3,hi=(r,)*3,radius=r),
                 dict(lo=(0.,-r,-r),hi=(r,)*3,radius=.25)]
        leaves = build(cfg,value,prepare(boxes,cfg))
        self.assertEqual({c[3] for c in leaves},{1,2})
        check(extract(leaves,cfg,value),r,2*cfg["step"])

    def test_lattice(self):
        api = peer("__init__","b8dfa9c59e340b9f83cf07418d48de37f3808f03")
        build = peer("tree","1fce98fc28f9c8cb5ce74284a2ae5ebcdff40cd0")["build"]
        prepare = peer("refine","6c0457ca780a09e3365e726ee78cb617ee7deb6c")["prepare"]
        boxes = [dict(lo=(-1.,)*3,hi=(1.,)*3,radius=1.),
                 dict(lo=(0.,-1.,-1.),hi=(1.,)*3,radius=.5)]
        cfg = api["config"](boxes)
        stats = {}
        value = api["lattice"](cfg,lambda p:(dist(p,(0,0,0))-1.,"test"),stats)
        leaves = build(cfg,value,prepare(boxes,cfg))
        samples = stats["samples"]
        s = extract(leaves,cfg,value)
        self.assertEqual(samples,stats["samples"])
        print("C23",len(leaves),samples)
        check(s,1.,.25)

    def test_diagonal(self):
        square = [(0,0,0),(1,0,0),(1,1,0),(0,1,0)]
        self.assertEqual(_split(range(4),square),((0,1,2),(0,2,3)))
        square[2] = (2,1,0)
        self.assertEqual(_split(range(4),square),((0,1,3),(1,2,3)))

    def test_budgets(self):
        cells = halves(4,1)
        value = sphere(4,.5)
        cfg = dict(config(4),max_leaves=64,max_triangles=12)
        self.assertEqual(len(extract(cells,cfg,value)["indices"]),36)
        for key in ("max_leaves","max_triangles"):
            with self.assertRaisesRegex(ValueError,"budget"):
                extract(cells,{**cfg,key:cfg[key]-1},value)

    def test_refusals(self):
        cfg = config(4)
        value = sphere(4,.5)
        cells = halves(4,1)
        for items in ([], cells+[cells[0]],cells+[(0,0,0,2)],[(1,0,0,2)],
                      [c for c in cells if c!=(1,1,1,1)]):
            with self.assertRaises(ValueError):
                extract(items,cfg,value)
        for fn in (lambda *p:1.,lambda *p:float("nan"),lambda i,j,k:i-1):
            with self.assertRaises(ValueError):
                extract(cells,cfg,fn)
        with self.assertRaisesRegex(ValueError,"ambiguous"):
            extract(cells,cfg,lambda *p:(-1)**sum(p))

    def test_process(self):
        with tempfile.TemporaryDirectory(dir=os.environ["BUILD_ROOT"]) as temp:
            def repeat(seed):
                return subprocess.check_output([sys.executable,"-B",__file__,"repeat"],
                    env=dict(os.environ,PYTHONHASHSEED=str(seed),TMPDIR=temp))
            self.assertEqual(repeat(1),repeat(99))


if __name__ == "__main__":
    if sys.argv[1:] == ["repeat"]:
        sys.stdout.buffer.write(blob(extract(halves(16,2),config(16),sphere(16,.65625))))
    else:
        unittest.main()
