from copy import deepcopy
import unittest
from compare import compare,prove,digest,EMPTY


def sample(kind="overlap"):
    stats=dict(stage="contacts",span=1.,step=1/131072,parts=3,primitives=2,planSha256=digest(0))
    result=dict(scope="synthetic",seed=0,tick=None,index=0,plan=digest(0),stats=stats,
                status="rejected",reason="contact unknown")
    links=[dict(edge=digest(1),kind=kind,witness=digest(2) if kind=="overlap" else EMPTY),
           dict(edge=digest(3),kind="unknown",witness=EMPTY)]
    counts={kind:1,"unknown":1} if kind!="unknown" else {"unknown":2}
    return dict(cases=[dict(result=result,links=links)],counts=counts)


class Test(unittest.TestCase):
    def test_gain_loss(self):
        for a,b,n in (("overlap","unknown","lost"),("unknown","overlap","gained")):
            r=compare(sample(a),sample(b))
            self.assertEqual(r["counts"][n],1)

    def test_order(self):
        b=sample()
        b["cases"][0]["links"].reverse()
        self.assertEqual(compare(sample(),b),compare(sample(),sample()))

    def test_changed(self):
        b=sample()
        b["cases"][0]["links"][0]["witness"]=digest(14)
        self.assertEqual(compare(sample(),b)["counts"]["changed"],1)

    def test_invalid(self):
        for edit in (lambda x:x["links"].pop(),
                     lambda x:x["links"].append(x["links"][0]),
                     lambda x:x["result"].update(seed=True),
                     lambda x:x["result"]["stats"].update(step=1),
                     lambda x:x["result"]["stats"].update(stage="tree"),
                     lambda x:x["result"].update(plan=digest(99)),
                     lambda x:x["result"].update(status="pass"),
                     lambda x:x["links"][0].update(edge=digest(99))):
            b=sample()
            edit(b["cases"][0])
            with self.assertRaises(ValueError):
                compare(sample(),b)

    def test_geometry(self):
        prim=[dict(owner=k,lo=(-1.,)*3,hi=(1.,)*3) for k in ("a","b")]
        point=dict(kind="overlap",indices=(0,1),point=(0.,)*3,values=(-1.,)*2)
        def run(r):
            return prove(("a","b"),r,prim,lambda p,x:sum(t*t for t in x)-1.)
        self.assertEqual(run(point)["kind"],"overlap")
        for r in (dict(point,values=(-1.,-2.)),dict(point,indices=(-1,0)),
                  dict(point,point=(1.,0.,0.)),dict(point,point=(float("nan"),)*3)):
            with self.assertRaises(ValueError):
                run(r)
        gap=dict(kind="gap",indices=None,point=None,values=None)
        prim[1].update(lo=(1.,-1.,-1.),hi=(3.,1.,1.))
        with self.assertRaises(ValueError):
            run(gap)
        prim[1].update(lo=(1.01,-1.,-1.))
        self.assertEqual(run(gap)["kind"],"gap")
        prim.append(deepcopy(prim[0]))
        prim[-1]["owner"]="b"
        with self.assertRaises(ValueError):
            run(gap)


if __name__=="__main__":
    unittest.main()
