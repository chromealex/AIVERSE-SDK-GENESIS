from copy import deepcopy
from math import cos,sin,tau
import unittest
from morphospace.r4 import tree,extract,attribution
from audit24 import inspect


def cube():
    pts = [(x,y,z) for z in (0,1) for x,y in ((0,0),(1,0),(1,1),(0,1))]
    quads = [[0,3,2,1],[4,5,6,7]]
    for i in range(4):
        j = (i+1)%4
        quads.append([i,j,j+4,i+4])
    return dict(positions=pts,indices=[k for a,b,c,d in quads for k in (a,b,c,a,c,d)])


def plan(parents):
    return dict(parts=[dict(id=k,parent=v,color=[1,1,1,1]) for k,v in parents.items()])


def labels(sample):
    # Synthetic disjoint labels with unit margin, no geometric tie.
    sample.witness = lambda p: (*sample(p),0,1.)
    return sample


def observe(s,parents,sample):
    try:
        m = attribution.assign(plan(parents),s,labels(sample))
    except ValueError as exc:
        assert "malformed" not in str(exc)
        print("assign refusal",str(exc))
        return "assign refused"
    return inspect(m,parents=parents,source=s)


class Cases(unittest.TestCase):
    def test_duplicates(self):
        for tri in ([0,3,2],[2,3,0]):
            s = cube()
            s["indices"].extend(tri)
            with self.assertRaisesRegex(ValueError,"double face"):
                inspect(s)
        s = cube()
        s["indices"].extend([0,3,1,1,3,2])
        with self.assertRaisesRegex(ValueError,"multiple sheets"):
            inspect(s)

    def test_hidden(self):
        s = cube()
        s["positions"].extend(tuple(.25+x*.5 for x in p) for p in cube()["positions"])
        s["indices"].extend(i+8 for i in cube()["indices"])
        with self.assertRaisesRegex(ValueError,"disconnected"):
            inspect(s)
        s = cube()
        s["indices"].extend([0,2,6,0,6,4])
        with self.assertRaisesRegex(ValueError,"multiple sheets"):
            inspect(s)

    def test_siblings(self):
        s = cube()
        p = dict(a=None,b="a",c="a")
        m = attribution.assign(plan(p),s,labels(lambda t:(0.,{0:"b",1:"c"}.get(t[2],"a"))))
        self.assertEqual(inspect(m,parents=p,source=s)["seamEdges"],8)
        m["positions"].append(m["positions"][0])
        m["indices"][0] = 8
        self.assertEqual(inspect(m,parents=p)["vertices"],8)
        with self.assertRaisesRegex(ValueError,"changed geometry"):
            inspect(m,parents=p,source=s)
        m["face_parts"][4] = "c"
        with self.assertRaisesRegex(ValueError,"branch"):
            inspect(m,parents=p)

    def test_multiple(self):
        s = dict(positions=[],indices=[])
        for i in range(12):
            u = tau*i/12
            for j in range(8):
                v = tau*j/8
                s["positions"].append(((3+cos(v))*cos(u),(3+cos(v))*sin(u),sin(v)))
                a,b = 8*i+j,8*i+(j+1)%8
                s["indices"].extend([a,(a+8)%96,(b+8)%96,a,(b+8)%96,b])
        self.assertEqual(inspect(s)["euler"],0)
        try:
            verdict = observe(s,dict(a=None,b="a"),lambda p:(0.,"b" if p[1]>0 else "a"))
        except ValueError as exc:
            self.assertEqual(str(exc),"seam mismatch")
            verdict = "independent refusal only"
        self.assertIsInstance(verdict,str)
        print("two loops",verdict)

    def test_split(self):
        s = cube()
        s.update(face_parts=list("bbbb"+"a"*8),attachments=[])
        with self.assertRaisesRegex(ValueError,"split patch"):
            inspect(s,parents=dict(a=None,b="a"))

    def test_fields(self):
        cfg = dict(depth=4,origin=(-8.,)*3,step=1.,max_nodes=1000000,max_leaves=250000,
                   max_triangles=900000,max_samples=1500000,samples_per_radius=4)
        def value(i,j,k):
            return ((i-8)**2+(j-8)**2+(k-8)**2)**.5-5.3
        def build(fn):
            leaves = tree.build(cfg,fn,lambda c,h,v:"split" if h>(2 if c[0]<0 else 1) else "leaf")
            return extract.extract(leaves,cfg,fn)
        s = build(value)
        self.assertEqual(s,build(lambda *p:min(value(*p),value(*p))))
        print("coincident",inspect(s))
        self.assertEqual(observe(s,dict(a=None,b="a"),lambda p:(0.,"a")),"assign refused")
        m = attribution.assign(plan(dict(a=None)),deepcopy(s),lambda p:(0.,"a"))
        self.assertEqual(inspect(m,parents=dict(a=None),source=s)["euler"],2)


if __name__=="__main__":
    unittest.main()
