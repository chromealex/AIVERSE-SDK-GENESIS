from copy import deepcopy
import unittest
from audit import compare,digest,old


def panels():
    rows=[]
    for j,kinds in enumerate((("overlap","unknown","unknown"),("overlap","overlap","unknown"),
                              ("overlap","overlap","tangent"))):
        links=[]
        for i,k in enumerate(kinds):
            e=dict(edge=digest(i),kind=k,witness=digest(i+1) if k=="overlap" else old.EMPTY)
            if j==2:
                e.update(proof=dict(sha256=digest(i+2),nodes=1,depth=0,
                                    reason="cell" if k=="overlap" else "exact"),
                         margin=1. if k=="overlap" else None,verified=True,independent=True)
            links.append(e)
        stats=dict(parts=4,primitives=4,step=1.,span=5.,planSha256=digest(4),stage="contacts")
        r=dict(scope="synthetic",index=0,seed=1,tick=None,plan=digest(4),stats=stats,
               status="rejected",reason="contact "+kinds[-1])
        rows.append(dict(cases=[dict(result=r,links=links)],counts=dict(old.Counter(kinds))))
    return rows


class Test(unittest.TestCase):
    def test_order(self):
        a,b,c=panels()
        expected=compare(a,b,c)
        self.assertEqual(expected["groups"]["unresolved"]["tangent"],1)
        c["cases"][0]["links"].reverse()
        self.assertEqual(compare(a,b,c),expected)

    def test_loss(self):
        a,b,c=panels()
        x,y,_=c["cases"][0]["links"]
        x.update(witness=digest(99))
        y.update(kind="gap",witness=old.EMPTY,margin=None)
        y["proof"]["reason"]="cover"
        c["counts"].update(overlap=1,gap=1)
        g=compare(a,b,c)["groups"]
        self.assertEqual(g["original"]["changed"],1)
        self.assertEqual(g["added"]["lost"],1)

    def test_substitution(self):
        a,b,c=panels()
        for change in (lambda x:x["links"].pop(),lambda x:x["links"][1].update(verified=1),
                       lambda x:x["links"][0].update(proof=""),
                       lambda x:x["links"][0].update(margin=0),
                       lambda x:x["links"][0].update(independent=False),
                       lambda x:x["links"][0]["proof"].update(nodes=16385),
                       lambda x:x["links"][0]["proof"].update(reason="cover"),
                       lambda x:x["links"][2].update(witness=digest(7)),
                       lambda x:x["links"][1].update(edge=digest(0)),
                       lambda x:x["result"].update(index=False),
                       lambda x:x["result"]["stats"].update(step=2),
                       lambda x:x["result"]["stats"].update(stage="tree"),
                       lambda x:x["result"].update(status="pass"),
                       lambda x:x["result"].update(plan=digest(6))):
            z=deepcopy(c)
            change(z["cases"][0])
            with self.assertRaises(ValueError):
                compare(a,b,z)

    def test_progress(self):
        a,b,c=panels()
        job=c["cases"][0]
        job["links"][-1].update(kind="overlap",witness=digest(7),margin=1.)
        job["links"][-1]["proof"]["reason"]="cell"
        c["counts"]={"overlap":3}
        job["result"]["stats"]["stage"]="tree"
        job["result"]["reason"]="budget"
        r=compare(a,b,c)
        self.assertEqual(r["counts"]["tree"],1)
        self.assertEqual(r["counts"]["exported"],0)
        self.assertEqual(r["groups"]["unresolved"]["overlap"],1)


if __name__=="__main__":
    unittest.main()
