"""Offline R4 controls. Run with -B. --peers uses pinned Git objects only."""
from copy import deepcopy
from pathlib import Path
from unittest.mock import patch
import subprocess
import sys
import types
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
import morphospace.r4 as pkg
from morphospace.r4.attribution import assign, _cycles
from morphospace import mesh

PLAN = dict(parts=[
    dict(id="z", parent=None, color=[1,0,0,1], points=[[0,0,-.71],[0,0,.13]],
         radii=[[.32,.32],[.32,.32]]),
    dict(id="a", parent="z", color=[0,1,0,1], points=[[0,0,-.11],[0,0,.61]],
         radii=[[.21,.21],[.21,.21]])])
RAW = dict(positions=[[0,0,0],[1,0,0],[0,1,0],[0,0,1]],
           indices=[0,2,1,0,1,3,1,2,3,2,0,3])


def field(p):
    return min((p[2]-.1,"a"),(.1,"z"))


class Controls(unittest.TestCase):
    def test_faces(self):
        before = deepcopy((PLAN, RAW))
        calls = []
        def record(p):
            calls.append(p)
            return field(p)
        out = assign(PLAN,RAW,record)
        self.assertEqual(len(calls),4)
        self.assertEqual(calls[0],(1/3,1/3,0))
        self.assertEqual(out,assign(PLAN,RAW,field))
        self.assertEqual(out["face_parts"],["a","z","z","z"])
        self.assertEqual(out["attachments"],[dict(child="a",parent="z",boundary=[0,2,1])])
        self.assertEqual(out["colors"],[[1,0,0,1]]*4)
        mesh.finish(PLAN,out)
        self.assertEqual(before,(PLAN,RAW))

    def test_roots_and_rename(self):
        plan = deepcopy(PLAN)
        plan["parts"][1].update(parent=None,id="z/other")
        labels = assign(plan,RAW,lambda p:(0,"z/other" if p[2]==0 else "z"))
        self.assertEqual(labels["attachments"][0]["child"],"z/other")
        self.assertEqual(labels["face_parts"][0],"z/other")

    def test_field_refusals(self):
        for pair in [(0,"z"),(0,"unknown"),(float("nan"),"a"),(True,"z")]:
            with self.assertRaises(ValueError):
                assign(PLAN,RAW,lambda p:pair)

    def test_bad_weld(self):
        ids = RAW["indices"]
        for bad in [dict(RAW,indices=t) for t in
                    (ids[3:], [0,1,2]+ids[3:], ids*2, [False]+ids[1:],
                     [1,1,2]+ids[3:])] + [dict(RAW,positions=RAW["positions"]+[[0,0,0]])]:
            with self.assertRaises(ValueError):
                assign(PLAN,bad,field)
        with self.assertRaises(ValueError):
            mesh.finish(PLAN,assign(PLAN,dict(RAW,indices=ids[::-1]),field))

    def test_siblings(self):
        plan = deepcopy(PLAN)
        plan["parts"].append(dict(plan["parts"][1],id="b"))
        with self.assertRaisesRegex(ValueError,"foreign"):
            assign(plan,RAW,lambda p:(0,"b") if p[1]==0 else field(p))

    def test_loops(self):
        self.assertEqual(list(_cycles([(4,5),(2,0),(0,1),(3,4),(1,2),(5,3)])),
                         [[0,1,2],[3,4,5]])
        with self.assertRaises(ValueError):
            list(_cycles([(0,1),(0,2)]))

    def test_split(self):
        octa = dict(positions=[[1,0,0],[0,1,0],[-1,0,0],[0,-1,0],[0,0,1],[0,0,-1]],
                    indices=[0,1,4,1,2,4,2,3,4,3,0,4,1,0,5,2,1,5,3,2,5,0,3,5])
        with self.assertRaisesRegex(ValueError,"split"):
            assign(PLAN,octa,lambda p:(0,"a" if all(x>0 for x in p)
                                        or all(x<0 for x in p) else "z"))


def peers():
    for name,sha in [("field","c4d85e08"),("union","e0773391"),("tree","1fce98fc"),
                     ("refine","560a38d2"),("extract","4afe84fc"),("uv","029f91d2"),
                     ("__init__","b8dfa9c5")]:
        path = "morphospace/r4/"+name+".py"
        mod = pkg
        if name != "__init__":
            mod = types.ModuleType(pkg.__name__+"."+name)
            sys.modules[mod.__name__] = mod
            mod.__package__ = pkg.__name__
            setattr(pkg,name,mod)
        data = subprocess.check_output(["git","show",sha+":"+path],cwd=ROOT)
        exec(compile(data,path,"exec"),mod.__dict__)


class Integration(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        peers()

    def test_tie(self):
        p = pkg.field.prepare(PLAN)[0]
        self.assertEqual(pkg.union.prepare([p,dict(p,owner="a")])((0,0,0))[1],"z")

    def test_pipeline(self):
        slots = {"z":"slot-2","a":"slot-1"}
        with self.assertRaises(ValueError):
            pkg.build(PLAN,slots=dict(slots,a="slot-2"))
        stats = {}
        try:
            original = pkg.extract.extract
            expected = []
            primitives = pkg.field.prepare(PLAN)

            def observe(*args):
                raw = original(*args)
                ids = raw["indices"]
                for i in range(0,len(ids),3):
                    a,b,c = [raw["positions"][k] for k in sorted(ids[i:i+3])]
                    point = tuple((x+y+z)/3 for x,y,z in zip(a,b,c))
                    winner = min(primitives,key=lambda p:pkg.field.distance(p,point))
                    expected.append(winner["owner"])
                return raw

            with patch.object(pkg.extract,"extract",observe):
                out = pkg.build(PLAN,slots=slots,stats=stats)
            self.assertEqual(expected,out["faceParts"])
            print(stats["vertices"],stats["triangles"],stats["joins"])
            self.assertEqual(set(map(slots.get,out["faceParts"])),set(slots.values()))
            self.assertEqual(stats["joins"],1)
            saved = deepcopy(out)
            split = pkg.uv.build(PLAN,out)
            for key in ("faceParts","joins"):
                self.assertEqual(split[key],saved[key])
            self.assertEqual([split["source_indices"][i] for i in split["indices"]],
                             saved["indices"])
            print("UV copies",len(split["positions"])-stats["vertices"])
        finally:
            print("last construction stage",stats["stage"])


if __name__ == "__main__":
    if "--peers" in sys.argv:
        sys.argv.remove("--peers")
    else:
        del Integration
    unittest.main()
