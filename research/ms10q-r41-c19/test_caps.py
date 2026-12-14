"""Synthetic-only tests for the pinned R4 and R4.1 extraction boundary."""
import hashlib
import itertools
from math import dist
from pathlib import Path
import struct
import subprocess
import sys
import unittest

sys.path[:0] = [str(Path.cwd()), "tests"]
from morphospace.r4 import config, lattice
from morphospace.r4.extract import extract
from morphospace.mesh import angle_normals
import morphospace_geometry as geo


def git(rev, path):
    return subprocess.check_output(["git","show",rev+":"+path])


def peer(name, sha=None):
    path = "morphospace/r4/"+name+".py"
    digest = None
    if not sha:
        freeze = git("35cca8e9a265993a49dbd00c06dfd8561cc1a9f1",
                     "research/ms10q-r4-c23/FREEZE.md")
        row, = [line.split() for line in freeze.decode().splitlines() if line.startswith("- "+path+" ")]
        sha, digest = row[2:]
    data = git(sha,path)
    if digest is not None:
        assert hashlib.sha256(data).hexdigest()==digest
    env = {"__package__":"morphospace.r4"}
    exec(compile(data,name+".py","exec"),env)
    return env


def validate(s, n=1):
    f32 = struct.Struct("<fff")
    pts = [f32.unpack(f32.pack(*p)) for p in s["positions"]]
    ids = s["indices"]
    faces = list(zip(*[iter(ids)]*3, strict=True))
    assert len(pts)==len(set(pts))
    assert geo.surface(pts,angle_normals(pts,ids),faces,["test"]*len(faces))==n
    print("weld",n,len(pts),len(faces))
    return pts


def grid(h=1):
    cfg = dict(origin=(0.,)*3,step=1.,depth=5,max_leaves=250000,max_triangles=900000)
    cells = [(*p,w) for x,w in ((0,h),(16,1))
             for p in itertools.product(range(x,x+16,w),range(0,32,w),range(0,32,w))]
    return cells,cfg


def cylinder(key,x,lo,hi,r):
    return dict(id=key,parent=None,points=[[x,0.,lo],[x,0.,hi]],radii=[[r,r],[r,r]])


class Boundary(unittest.TestCase):
    def test_short(self):
        field = peer("field")
        build = peer("tree")["build"]
        old = peer("extract")["extract"]
        parts = [cylinder("a",-.115,-.115,.115,.125),
                 cylinder("b",.1775,.001,.014,.0625)]
        prim = field["prepare"](dict(parts=parts))
        cfg = config(prim)
        def sample(p):
            return min((field["distance"](q,p),q["owner"]) for q in prim)

        def run(prepare):
            stats = {}
            value = lattice(cfg,sample,stats)
            leaves = build(cfg,value,prepare(prim,cfg))
            print("leaves",len(leaves),"tree samples",stats["samples"])
            return leaves,value,stats

        leaves,value,stats = run(peer("refine")["prepare"])
        baseline = old(leaves,cfg,value)
        self.assertTrue(all(x<.1 for x,y,z in baseline["positions"]))
        with self.assertRaisesRegex(ValueError,"unresolved interior sign"):
            extract(leaves,cfg,value)
        leaves,value,stats = run(peer("refine","afcb89c9c0d4eb67274864f8ed5f16acf065d85e")["prepare"])
        c1 = peer("tree","619a049c4c33608cb50ddb0b2a17f80963f19f0c")
        decide = peer("refine","afcb89c9c0d4eb67274864f8ed5f16acf065d85e")["prepare"](prim,cfg)
        transferred = c1["build"](cfg,value,decide)
        self.assertEqual(leaves,transferred)
        s = extract(transferred,cfg,value)
        print("final samples",stats["samples"])
        pts = validate(s,2)
        ends = [z for x,y,z in pts if x>.1 and abs(x-.1775)<.03 and abs(y)<.03]
        error = max(abs(min(ends)-.001),abs(max(ends)-.014))
        print("axial error",format(error,".6g"))
        self.assertLessEqual(error,min(c[3] for c in leaves)*cfg["step"])

    def test_transitions(self):
        for h in (2,4):
            cells,cfg = grid(h)
            value = lambda *p: dist(p,(16.,)*3)-10.5
            s = extract(cells,cfg,value)
            self.assertEqual(s,extract(reversed(cells),cfg,value))
            validate(s)
            with self.assertRaises(ValueError):
                extract(cells,dict(cfg,max_triangles=len(s["indices"])//3-1),value)
            cells.remove((16,16,5,1))
            with self.assertRaises(ValueError):
                extract(cells,cfg,value)

    def test_hidden(self):
        cells,cfg = grid(4)
        for q in ((6,6,6),(8,6,6)):
            def value(*p):
                return min(dist(p,q)-.75,dist(p,(24,16,16))-4.5)
            with self.assertRaisesRegex(ValueError,"unresolved interior sign"):
                extract(cells,cfg,value)

    def test_sampling_limit(self):
        cfg = config([dict(lo=(-1.,)*3,hi=(1.,)*3,radius=1.)])
        cfg["max_samples"] = 8
        stats = {}
        value = lattice(cfg,lambda p:(1.,"synthetic"),stats)
        with self.assertRaisesRegex(ValueError,"sample budget"):
            extract([(0,0,0,4)],cfg,value)
        self.assertEqual(stats["samples"],8)

    def test_inward(self):
        cells,cfg = grid()
        with self.assertRaisesRegex(ValueError,"inward or flat"):
            extract(cells,cfg,lambda *p:abs(dist(p,(16,16,16))-8)-2.5)

    def test_resolution(self):
        cells,cfg = grid()
        with self.assertRaisesRegex(ValueError,"coincident float32"):
            extract(cells,dict(cfg,origin=(1e10,)*3),lambda *p:dist(p,(16,16,16))-4.5)


if __name__=="__main__":
    unittest.main()
