"""Synthetic journal and analytic lattice controls. No candidate forms."""
from copy import deepcopy
import sys
import types
import unittest
from compare import ROOT, GATES, baseline, evaluate, rows, show


class TestPair(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.base=baseline()
        cls.samples=[dict(mode=m,scope=s,seed=seed,index=i,plan=b["plan"],
                     slots=b["slots"],status="exported",checks=dict.fromkeys(GATES,"pass"),
                     sha256="d"*64,mapping="e"*64,planes=["measured"]*b["slots"])
                     for (m,s,seed,i),b in cls.base.items()]

    def setUp(self):
        self.items=deepcopy(self.samples)

    def test_complete(self):
        self.assertTrue(evaluate(self.base,self.items[::-1])["complete"])

    def test_missing(self):
        self.items.pop()
        self.assertFalse(evaluate(self.base,self.items)["complete"])
        with self.assertRaises(ValueError):
            evaluate(self.base,self.items+[self.items[0]])
        with self.assertRaises(ValueError):
            rows(b'{"mode":1,"mode":0}')

    def test_lost(self):
        for r in self.items:
            if self.base[r["mode"],r["scope"],r["seed"],r["index"]]["checks"].get("joint")=="pass":
                for field in ("checks","sha256","mapping","planes"):
                    del r[field]
                r.update(status="rejected",reason="synthetic",stage="extract")
        result=evaluate(self.base,self.items)
        self.assertFalse(result["complete"])
        for m in "01":
            count=result["panels"]["reference-"+m]
            self.assertEqual((count["lost_full"],count["lost_export"],count["new_export"]),(2,2,16))

    def test_new_failure(self):
        for r in self.items:
            if r["slots"]:
                r["checks"]["materials"]="synthetic"
                r["checks"]["joint"]="blocked"
                r.pop("planes")
        c=evaluate(self.base,self.items)["panels"]["midpoint-0"]
        self.assertEqual((c["new_error_materials"],c["old_unknown"],c["new_unknown"]),(8,15,21))

    def test_plan_and_mode(self):
        self.items[0]["plan"]="9"*64
        result=evaluate(self.base,self.items)
        self.assertFalse(result["complete"])
        self.assertEqual(result["mode_drift"],1)
        self.items[0]["plan"]=self.samples[0]["plan"]
        self.items[0]["sha256"]="b"*64
        self.assertEqual(evaluate(self.base,self.items)["mode_drift"],1)

    def test_fake_evidence(self):
        recorded=next(r for r in self.items if r["slots"])
        recorded["planes"].pop()
        with self.assertRaises(ValueError):
            evaluate(self.base,self.items)
        recorded["status"]="rejected"
        with self.assertRaises(ValueError):
            evaluate(self.base,self.items)

    def test_unknown_gate(self):
        self.items[0]["checks"].pop("s11")
        self.assertFalse(evaluate(self.base,self.items)["complete"])

    def test_c23_lattice(self):
        sys.path.insert(0,str(ROOT))
        module=types.ModuleType("morphospace.r4")
        module.__package__=module.__name__
        path="morphospace/r4/__init__.py"
        exec(compile(show(path,"b8dfa9c59e340b9f83cf07418d48de37f3808f03"),path,"exec"),module.__dict__)
        cfg=module.config([dict(lo=(-1,)*3,hi=(1,)*3,radius=1.)])
        stats={}
        value=module.lattice(cfg,lambda p:(sum(x*x for x in p)**.5-1,0),stats)
        self.assertEqual(value(131072,131072,131072),-1)
        self.assertEqual(value(131072,131072,131072),-1)
        self.assertEqual(stats["samples"],1)
        self.assertEqual(value(196608,131072,131072),0)
        with self.assertRaises(ValueError):
            value(-1,0,0)
        with self.assertRaises(ValueError):
            module.lattice(cfg,lambda p:(-1,0),{})(0,0,0)


if __name__=="__main__":
    unittest.main()
