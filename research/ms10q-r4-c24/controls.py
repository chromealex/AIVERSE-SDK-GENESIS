from math import cos, sin, tau
import unittest
from morphospace.r4.attribution import assign


def plan(parents):
    return dict(parts=[dict(id=k,parent=v,color=[1,1,1,1]) for k,v in parents.items()])
from seam24 import check

P = {"a":None, "b":"a", "c":"a"}


def cube():
    pts = [(x,y,z) for z in (0,1) for x,y in ((0,0),(1,0),(1,1),(0,1))]
    quads = [[0,3,2,1],[4,5,6,7]]
    for i in range(4):
        j = (i+1)%4
        quads.append([i,j,j+4,i+4])
    return dict(positions=pts, indices=[k for a,b,c,d in quads for k in (a,b,c,a,c,d)],
                face_parts=list("bbcc"+"a"*8),
                attachments=[dict(child=c,parent="a",boundary=q) for c,q in zip("bc",quads)])


def pair(delta):
    a,b = cube(),cube()
    a["positions"].extend(tuple(x+y for x,y in zip(p,delta)) for p in b["positions"])
    a["indices"].extend(i+8 for i in b["indices"])
    return a


class Tests(unittest.TestCase):
    def bad(self,s,reason,parents=None):
        with self.assertRaisesRegex(ValueError,reason):
            check(s,parents=parents)

    def test_attribution(self):
        def sample(point):
            z = point[2]
            return 0., "b" if z==0 else "c" if z==1 else "a"
        m = assign(plan(P),cube(),sample)
        self.assertEqual(check(m,parents=P)["seamEdges"],8)
        m["attachments"][1]["boundary"].reverse()
        self.bad(m,"seam mismatch",P)

    def test_siblings_uv(self):
        s = cube()
        self.assertEqual(check(s,parents=P)["seamEdges"],8)
        s["positions"].append(s["positions"][0])
        s["indices"][0] = 8
        self.assertEqual(check(s,parents=P)["vertices"],8)
        s["positions"][8] = (0,0,2**-50)
        self.bad(s,"open edge")

    def test_transition(self):
        s = cube()
        s["positions"].append((.5,0,0))
        s["indices"][3:6] = [0,2,8,8,2,1]
        self.bad(s,"open edge")
        s["indices"][15:18] = [0,8,5,8,1,5]
        self.assertEqual(check(s,levels=[1]*8+[2])["mixed"],4)
        s["indices"].pop()
        self.bad(s,"partial")

    def test_winding(self):
        s = cube()
        s["indices"].reverse()
        self.bad(s,"inward")
        s["indices"][:3] = reversed(s["indices"][:3])
        self.bad(s,"repeated")
        s = cube()
        del s["indices"][:3]
        self.bad(s,"open")
        s = cube()
        s["indices"][0] = 3
        self.bad(s,"degenerate")

    def test_intersections(self):
        self.bad(pair((1,1,1)),"pinched")
        self.bad(pair((.5,.5,.5)),"intersection")
        self.bad(pair((.5,.5,1)),"intersection")
        self.bad(pair((2,0,0)),"disconnected")
        s = cube()
        s["positions"][6] = (.5,.5,-.5)
        self.bad(s,"intersection")

    def test_claims(self):
        for path,reason in [([0,3,2],"seam"),([1,2,3,0],"seam"),
                            ([0,3,2,0],"branch"),([4,5,6,7],"seam")]:
            s = cube()
            s["attachments"][0]["boundary"] = path
            self.bad(s,reason,P)
        s = cube()
        s["attachments"].reverse()
        s["attachments"].pop()
        self.bad(s,"extra",P)
        self.bad(cube(),"false parent",dict(P,b="c"))
        s = cube()
        s["face_parts"][:4] = list("bbbb")
        self.bad(s,"split",dict(a=None,b="a"))

    def test_multiple_cycles(self):
        points,indices,owners = [],[],[]
        for i in range(12):
            u = tau*i/12
            for j in range(8):
                v = tau*j/8
                points.append(((3+cos(v))*cos(u),(3+cos(v))*sin(u),sin(v)))
                a,b = 8*i+j,8*i+(j+1)%8
                c,d = (b+8)%96,(a+8)%96
                indices.extend([a,d,c,a,c,b])
                owners.extend(["b" if i<6 else "a"]*2)
        s = dict(positions=points,indices=indices,face_parts=owners,
                 attachments=[dict(child="b",parent="a",boundary=list(reversed(range(8))))])
        self.assertEqual(check(s)["euler"],0)
        parents = dict(a=None,b="a")
        self.bad(s,"seam mismatch",parents)
        multi = assign(plan(parents),s,lambda p:(0.,"b" if p[1]>0 else "a"))
        self.assertEqual(len(multi["attachments"]),2)
        self.bad(multi,"seam mismatch",parents)


if __name__=="__main__":
    unittest.main()
