"""Synthetic regressions for a staged R4.1 overlay. No roster or real probes."""
from collections import Counter
from copy import deepcopy
import unittest
from unittest.mock import patch

from morphospace import r4, q1
from morphospace.r4 import attribution as a, extract, field, union


def cylinder(name,parent,start,end,r=.16):
    return dict(id=name,parent=parent,points=[[0.,0.,start],[0.,0.,end]],
                radii=[[r,r]]*2,color=[.2,.3,.4,1.])


PLAN = dict(parts=[cylinder("z",None,0.,.72),cylinder("a","z",.48,1.2)])
TETRA = dict(positions=[[0,0,0],[1,0,0],[0,1,0],[0,0,1]],
             indices=[0,2,1,0,1,3,1,2,3,2,0,3])


class Checks(unittest.TestCase):
    def test_coaxial(self):
        plan = deepcopy(PLAN)
        original = extract.extract
        def observe(*args):
            self.raw = original(*args)
            return deepcopy(self.raw)
        with patch.object(extract,"extract",observe):
            out = r4.build(plan,slots={"z":"first","a":"second"})
        self.assertEqual(plan,PLAN)
        self.assertEqual(len(out["joins"]),1)
        self.assertEqual(self.raw["indices"],out["indices"])
        ids = out["indices"]
        pos = self.raw["positions"]
        oracle = union.prepare(field.prepare(plan))
        directed = set()
        counts = Counter()
        for i in range(0,len(ids),3):
            tri = ids[i:i+3]
            point = tuple(sum(v)/3 for v in zip(*(pos[j] for j in sorted(tri))))
            z = point[2]
            d,raw,_,margin = oracle.witness(point)
            if .48<z<.72:
                counts["tie" if not margin else raw] += 1
            label = out["faceParts"][i//3]
            self.assertEqual(label,"z" if z<=.6 else "a")
            if label=="a":
                directed.update(zip(tri,tri[1:]+tri[:1]))
        loop = out["joins"][0]["loop"]
        self.assertEqual(len(loop),len(set(loop)))
        self.assertEqual(set(zip(loop,loop[1:]+loop[:1])),
                         {(x,y) for x,y in directed if (y,x) not in directed})
        print("raw overlap",sorted(counts.items()),"loop",len(loop),
              "labels",sorted(Counter(out["faceParts"]).values()),q1.digest(out))
        self.assertTrue(counts["tie"] and counts["a"] and counts["z"])
        plan["parts"][0].update(id="other")
        plan["parts"][1].update(parent="other",id="z")
        mapped = a.assign(plan,self.raw,union.prepare(field.prepare(plan)))
        self.assertEqual(mapped["face_parts"],
                         ["other" if v=="z" else "z" for v in out["faceParts"]])
        self.assertEqual(mapped["attachments"][0]["boundary"],loop)

    def test_coincident_or_buried(self):
        for start,end in [(0.,.72),(.1,.6)]:
            plan = dict(parts=[PLAN["parts"][0],cylinder("a","z",start,end)])
            with self.assertRaisesRegex(ValueError,"contained"):
                a.assign(plan,TETRA,union.prepare(field.prepare(plan)))

    def test_missing(self):
        plan = dict(parts=[PLAN["parts"][0],cylinder("a","z",.1,.2,.01)])
        with self.assertRaisesRegex(ValueError,"swallowed"):
            a.assign(plan,TETRA,union.prepare(field.prepare(plan)))

    def test_strict(self):
        plan = dict(parts=[PLAN["parts"][0],cylinder("a","z",.48,1.2,.11)])
        self.assertFalse(a._bands({p["id"]:p for p in plan["parts"]}))
        self.assertEqual(len(r4.build(plan)["joins"]),1)

    def test_pinched_vertex(self):
        raw = dict(positions=TETRA["positions"]+[[-1,0,0],[0,-1,0],[0,0,-1]],
                   indices=TETRA["indices"]+[i+3 if i else 0 for i in TETRA["indices"]])
        with self.assertRaisesRegex(ValueError,"vertex fan"):
            a.assign(dict(parts=PLAN["parts"][:1]),raw,lambda p:(0,"z"))

    def test_fork_and_edge(self):
        with self.assertRaisesRegex(ValueError,"branching"):
            list(a._cycles([(1,2),(2,3),(3,1),(1,4),(4,5),(5,1)]))
        for ids in (TETRA["indices"][3:],[0,1,2]+TETRA["indices"][3:]):
            with self.assertRaisesRegex(ValueError,"edge"):
                a.assign(dict(parts=PLAN["parts"][:1]),dict(TETRA,indices=ids),lambda p:(0,"z"))

    def test_other_tie(self):
        plan = dict(parts=[PLAN["parts"][0],cylinder("a","z",0.,.72,.1)])
        with self.assertRaisesRegex(ValueError,"unresolved"):
            a._resolve(union.prepare(field.prepare(plan)),(0,0,0),{"a","z"},{})


if __name__=="__main__":
    unittest.main()
