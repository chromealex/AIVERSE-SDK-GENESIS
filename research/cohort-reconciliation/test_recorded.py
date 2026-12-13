import csv
import unittest
from replay import HERE, inputs, eco, step
from matched import start, run
from rounding import variants


def table(name):
    with (HERE/(name+".csv")).open() as f:
        return list(csv.DictReader(f))


class Recorded(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.groups=inputs()

    def test_population_scope(self):
        for r in table("sdk"):
            v=lambda k:int(r[k])
            self.assertEqual(v("live")+v("photo_live")+v("detritus")+v("bound"),v("organic"))
            self.assertEqual(v("opening_C")+v("founder")+v("uptake")-v("turnover"),v("live"))
            self.assertEqual(v("live")+v("shortfall"),4*v("closing"))
            self.assertEqual(1000*(v("opening")+v("added"))+v("carry_in")+v("births")-v("deaths"),
                             1000*v("closing")+v("carry_out"))
            self.assertEqual(v("world_J"),v("membrane_J")+v("useful_J"))
            self.assertAlmostEqual(float(r["potential_J"]),
                (v("local_J")-v("copy_J"))*v("useful_J")/max(1,v("world_J")),places=8)
        x=self.groups[42,0][297-66]
        self.assertEqual((x.closing,x.photo47,x.live,x.global_N,x.turnover),(0,18,0,164,4))
        self.assertEqual((x.K,x.growth,x.mortality,x.births,x.deaths,x.carry_in,x.carry_out),
                         (13,85,90,78,90,2,990))
        self.assertEqual(step(1,13,85,90,11)["closing"],0)
        self.assertEqual(step(1,13,85,90,12)["closing"],1)

    def test_all_eight(self):
        self.assertEqual(len(table("sdk")),4096)
        for key,rows in self.groups.items():
            n=next(r for r in rows if r.closing==0)
            self.assertEqual(n.tick,next(r.tick for r in rows if r.live==0))
            self.assertFalse(any(r.closing for r in rows if r.tick>n.tick))
            self.assertEqual(bool(n.water),not bool(key[1]))
            self.assertEqual(bool(n.K),bool(n.water))
            self.assertEqual(bool(n.supplied_paths),bool(n.water))
            states,x,detail=run(rows,"fundCarry","E","E")
            self.assertEqual(x["limited_windows"],0)
            self.assertEqual(x["first_zero"],n.tick)
            for s,r in zip(states,rows,strict=True):
                expected=4*(r.closing+r.carry_out/1000) if r.closing else 0.
                self.assertAlmostEqual(s.live,expected)
            self.assertEqual(variants(rows,"sdk")["first_zero"],n.tick)
            self.assertEqual(eco(rows)[-1][0],0)

    def test_equal_funding(self):
        for rows in self.groups.values():
            a=rows[0]
            for funding in ("founder","admitted","fundCarry"):
                state=start(a,funding)
                self.assertAlmostEqual(state.live+state.debris,a.transferred)
            runs=[run(rows,"founder",*law)[1] for law in ("CC","CE","EC","EE")]
            if not a.ice:
                self.assertTrue(all(x["first_zero"] is None for x in runs[:2]))
                self.assertTrue(all(x["first_zero"] is not None for x in runs[2:]))
                self.assertTrue(all(x["short_service_J"]==0 for x in runs))
            for x in runs:
                self.assertLess(x["max_C_error"],1e-8)
                self.assertLess(x["max_J_error"],1e-7)

    def test_paired_grid(self):
        for r in table("paired"):
            if r["axis"]=="units":
                self.assertEqual(float(r["max_live_gap"]),0.)
        local=table("local")
        self.assertEqual(len(local),sum(len(h) for h in self.groups.values()))
        for r in local:
            v=lambda k:float(r[k])
            self.assertAlmostEqual(v("C2_open")+v("gain")-v("loss"),v("C2_live"),places=8)
            self.assertAlmostEqual(v("input_J"),v("service_J")+v("growth_J")+v("unused_J"),places=7)
            self.assertAlmostEqual(v("C2_live"),4*v("C2_N")+v("incomplete_C"),places=8)
        rows=[r for r in table("grid") if r["scale"]!="0"]
        self.assertTrue(all(bool(r["zero"])==bool(int(r["ice"])) for r in rows))


if __name__=="__main__":
    unittest.main()
