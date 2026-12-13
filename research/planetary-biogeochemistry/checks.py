"""Contracts and analytic controls, supplementary to the independent posting audit."""
import unittest
from dataclasses import replace
from math import fsum
from copy import deepcopy
import json
from pathlib import Path
import hashlib

import column as m
from column import c3,adapter,YEAR
from coupling import records,station_sample


class Controls(unittest.TestCase):
    def test_owner_blobs(self):
        for line in Path("owners.sha256").read_text().splitlines():
            sha,name=line.split()
            self.assertEqual(hashlib.sha256(Path(name).read_bytes()).hexdigest(),sha,name)

    def test_timing(self):
        opening=m.setup("B10")
        w=m.window(opening,3600)
        closed,_=m.advance(opening,w)
        with self.assertRaises(ValueError):
            m.advance(closed,w)
        for kwargs in (dict(source="unregistered"),dict(epoch=1.),dict(seconds_per_year=365*86400),
                       dict(run="C"),dict(sub=2)):
            with self.assertRaises(ValueError):
                m.advance(opening,replace(w,**kwargs))
        for n in (1,4,24):
            s=m.setup("B10")
            values=[]
            for _ in range(n):
                s,log=m.advance(s,m.window(s,86400//n))
                values.extend(v for k,i,a,j,b,v in log if k=="river" and b=="Si")
            self.assertAlmostEqual(fsum(values),.02*86400/YEAR,places=14)

    def test_exhaustion(self):
        s=m.setup("poor_N")
        s["layers"][0]["P.rock"]=1e-14
        s,log=m.advance(s,m.window(s,YEAR))
        self.assertEqual(s["layers"][0]["P.rock"],0.)
        self.assertTrue(all(b["N.no3"]==0 and b["N.nh4"]==0 for b in s["layers"]))
        copy=deepcopy(s)
        with self.assertRaises(ValueError):
            m.packets(s["layers"],[("a",0,1,40000),("b",0,2,40000)])
        self.assertEqual(s,copy)
        for x in (-1.,float("nan"),float("inf"),False):
            with self.assertRaises(ValueError):
                m.setup("B01",mixing=x)

    def test_mesh(self):
        errors=[]
        for n in (4,8,16,32,64):
            # Midpoint integral of x(1+x)/2. Directed transfers use C3's own tracer slots.
            cells=[dict(kg=1/n,T=4.,P=(1+(i+.5)/n)/n,Si=2/n) for i in range(n)]
            cells.append(dict(kg=1.,T=4.,P=0.,Si=0.))
            edges=[("deep",i,n,(i+.5)/(2*n*n)) for i in range(n)]
            m.packets(cells,edges,("P","Si"))
            self.assertAlmostEqual(cells[-1]["Si"],.5)
            errors.append(abs(cells[-1]["P"]-5/12))
        for a,b in zip(errors,errors[1:]):
            self.assertAlmostEqual(a/b,4.,places=8)

    def test_phase_and_mobile(self):
        unmodified=c3.ocean(1000.,4.,35.)
        import os
        self.assertTrue(os.environ["BUILD_ROOT"])
        for mode in (0,1):
            sdk=c3.Native(mode)
            frozen=dict(unmodified,H=-2.2*1000*c3.CP)
            x=c3.state(sdk,frozen)
            self.assertGreater(x["ice_kg"],0)
            self.assertAlmostEqual(x["liquidSolutionKg"]+x["ice_kg"],1000.)
            self.assertAlmostEqual(x["liquid_kg"]+x["salt_kg"],x["liquidSolutionKg"])
            with self.assertRaises(ValueError):
                c3.parcel(frozen,x,1000.)
            wet=c3.commit({0:unmodified,1:{**dict.fromkeys(unmodified,0.),"water":100.}},
                          [("input",1,0,{"water":100.})])
            y=c3.state(sdk,wet[0])
            self.assertAlmostEqual(y["liquidSolutionKg"],1100.)
            self.assertAlmostEqual(wet[0]["P"]*1e6/y["liquidSolutionKg"],2/1.1)

    def test_samples(self):
        w=c3.interval("contract",3600)
        at=adapter.Site(w.run,1,"upper",3600)
        s=adapter.Surface(at,"liquid",0,1000.,35.,4.,2300.,2050.)
        p,si=records(at,"liquid",0.,.01)
        good=station_sample(s,p,si,"test",w)
        self.assertEqual(good["modelYear"],3600/YEAR)
        self.assertEqual(good["phosphateUmolKg"],0.)
        self.assertEqual(good["silicateUmolKg"],10.)
        for surface in (replace(s,solution_kg=0),replace(s,solution_kg=None),replace(s,phase="ice"),
                        replace(s,phase=None),replace(s,sea_dbar=10)):
            self.assertIsNone(station_sample(surface,p,si,"test",w)["oceanAlkalinity"])
        for bad in (replace(p,site=replace(at,time_s=0)),replace(p,site=replace(at,region=2)),
                    replace(p,unit="mmol"),replace(p,amount=-1.)):
            self.assertIsNone(station_sample(s,bad,si,"test",w)["oceanAlkalinity"])
        self.assertNotIn("silicateUmolKg",station_sample(s,None,si,"test",w)["oceanAlkalinity"])

    def test_control_identities(self):
        log=json.loads(Path("ledger.json").read_text())
        self.assertEqual(log["B03"]["final"],log["B07"]["final"])
        for case in m.C:
            self.assertFalse(any(row[0]=="particle" for row in log[case]["flows"]))
        for case in ("B05","isolated"):
            self.assertFalse(any(row[0] in ("mix","loop") for row in log[case]["flows"]))
        for l in log["B04"]["final"]:
            self.assertTrue(l["P"]>0 and l["Si"]>0)
        for case,data in log.items():
            for l in data["final"]:
                self.assertAlmostEqual(l["S.pyrite"],2*l["Fe.pyrite"],places=10)
                self.assertAlmostEqual(l["S.fes"],l["Fe.fes"],places=10)


if __name__=="__main__":
    unittest.main()
