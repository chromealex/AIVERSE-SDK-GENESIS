"""Input separation, dimensions and scoring checks."""
from dataclasses import replace
from math import sqrt
import unittest

from benchmark import TRAIN, TEST, read, fit, evaluate, metrics


class Benchmark(unittest.TestCase):
    def setUp(self):
        self.train = read("calibration.csv", TRAIN)
        self.control = read("control.csv", TEST)

    def test_partition(self):
        self.assertTrue(TRAIN.isdisjoint(TEST))
        for row in self.control:
            with self.assertRaises(ValueError):
                fit(self.train+[row])
        with self.assertRaises(ValueError):
            read("control.csv", TRAIN)

    def test_scale_and_totals(self):
        m = fit(self.train)
        self.assertAlmostEqual(m.years, 362.6/32.6)
        self.assertAlmostEqual(m.stock_per_mha, 362.6/3851.3)
        # Re-express both stock and flow in Tg rather than Pg.
        tg = fit([replace(r,stock=1000*r.stock,npp=1000*r.npp) for r in self.train])
        self.assertAlmostEqual(tg.years,m.years)
        self.assertAlmostEqual(tg.npp_per_mha,m.npp_per_mha*1000)

    def test_no_target_leak(self):
        before = evaluate(self.train,self.control)
        for key in ("stock","npp"):
            poisoned = [replace(r, **{key: 99999.0}) if getattr(r,key) else r for r in self.control]
            after = evaluate(self.train,poisoned)
            for x,y in zip(before,after,strict=True):
                if x[2] == key:
                    self.assertNotEqual(x[4],y[4])
                    self.assertEqual((x[5],x[8:]),(y[5],y[8:]))

    def test_no_overlapping_scope(self):
        data = evaluate(self.train,self.control)
        self.assertEqual(len(data),10)
        self.assertFalse(any(row[0]=="open_ocean_phytoplankton" for row in data))
        self.assertEqual(sum(r[1]=="transfer" for r in data),2)
        stats = list(metrics(data))
        self.assertEqual(len(stats),4)
        self.assertTrue(all(k==2 for _,_,k,*_ in stats))
        a,b = (362.6/32.6*25.9-20,362.6/32.6*4.1-10.8)
        self.assertAlmostEqual(stats[0][4],(abs(a)+abs(b))/2)
        self.assertAlmostEqual(stats[0][5],sqrt((a*a+b*b)/2))


if __name__ == "__main__":
    unittest.main()
