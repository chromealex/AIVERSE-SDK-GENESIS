"""Analytic limits, corruption tests and controls on complete recorded intervals."""
import unittest
import math
import csv
from grid import HERE, read, trajectory
from conditional import branches, mixture, phases
from population.budget import Stock, Rates, Flux, integrate, check, capacity, adaptive, dry_span


class Balances(unittest.TestCase):
    def setUp(self):
        self.x = Stock(8.,4.,2.)
        self.p = Rates()

    def test_supply_and_storage(self):
        y,f = integrate(self.x,1.,1000.,1.,8.)
        self.assertAlmostEqual(f.maintenance,40.)
        self.assertAlmostEqual(f.growth,1.)
        self.assertAlmostEqual(f.construction,200.)
        self.assertAlmostEqual(f.unused,760.)
        self.assertAlmostEqual(f.heat,140+100*f.returned)
        self.assertAlmostEqual(sum(y[:4]),14.)
        self.assertGreater(y.buried,0.)

    def test_feedback(self):
        x = Stock(0.,2.,3.)
        a,f = integrate(x,1.,200.,1.,8.)
        b,g = integrate(a,1.,200.,1.,8.)
        self.assertEqual(f.growth+f.maintenance,0.)
        self.assertGreater(g.maintenance,0.)
        self.assertGreater(capacity(a,200,1.,8.,self.p),0.)
        self.assertEqual(capacity(b,200,0.,8.,self.p),0.)
        z,h = integrate(x,1.,200.,1.,8.,Rates(recycle=0))
        self.assertEqual(z.available,0.)
        self.assertEqual(h.returned,0.)

    def test_limits(self):
        y,f = integrate(Stock(.01,10.,0.),1.,1e6,1.,8.)
        self.assertEqual(f.growth,.01)
        self.assertEqual(y.available,0.)
        for wet,energy in [(1.,0.),(0.,1000.)]:
            y,f = integrate(self.x,1.,energy,wet,8.)
            self.assertEqual(f.growth+f.maintenance,0.)
            self.assertLess(y.live,4.)

    def test_stationary_shortcut(self):
        for years in (1.,34.,441.):
            a,ratio = dry_span(self.x,years)
            b,_ = integrate(self.x,years,0.,0.,8.,steps=500)
            self.assertAlmostEqual(math.log(b.live/4),ratio,places=10)
            self.assertAlmostEqual(a.debris,b.debris,places=10)
        a,logratio = dry_span(self.x,4540e6/512)
        self.assertEqual(a.live,0.)  # underflow, not an observed death
        self.assertLess(logratio,-1000000)

    def test_no_resurrection(self):
        dead,f = integrate(Stock(2.,4.7,0.,0.,.99),1.,0.,0.,2.,quantum=4.)
        self.assertEqual(dead.live,0.)
        self.assertAlmostEqual(dead.debris,4.7)
        self.assertEqual(integrate(dead,1.,5000.,1.,2.,quantum=4.)[0].live,0.)
        for k in range(5):
            out = branches(self.x,4,k)
            self.assertEqual(out.live,k)
            self.assertEqual(sum(out[:4]),14.)

    def test_time_and_phases(self):
        ref = integrate(self.x,1.,500.,1.,8.,steps=2048)[0]
        errors = [abs(integrate(self.x,1.,500.,1.,8.,steps=m)[0].live-ref.live)
                  for m in (1,4,16,64)]
        self.assertTrue(all(b<a for a,b in zip(errors,errors[1:])))
        a,_,calls = adaptive(self.x,1.,500.,1.,8.,tol=1e-5)
        self.assertLess(abs(a.live-ref.live),errors[2])
        self.assertGreater(calls,3)
        with self.assertRaises(ArithmeticError):
            adaptive(self.x,1.,500.,1.,8.,tol=1e-12,depth=0)
        self.assertEqual(phases([1,0],[0,20])[-2],20.)

    def test_reject(self):
        for x,t,w,h,p in [(Stock(-1.,1.,0.),1,0,1,self.p),(self.x,0,0,1,self.p),
                (self.x,1,-1,1,self.p),(self.x,1,1,1.1,self.p),(self.x,1,1,1,Rates(stored=201.)),
                (self.x,1,1,1,Rates(loss=float("nan")))]:
            with self.assertRaises(ValueError):
                integrate(x,t,w,h,8.,p)
        for f in (Flux(growth=1),Flux(heat=1),Flux(unused=1),Flux(returned=1)):
            with self.assertRaises(ArithmeticError):
                check(self.x,self.x,f,0.,self.p)

    def test_old_and_new(self):
        data = read()
        expected = {"base":[61,68,76,84],"iceOff":[109,117,125,133],"exchangeOff":[64,71,78,86]}
        with (HERE/"grid.csv").open() as f:
            grid = list(csv.DictReader(f))
        self.assertEqual(len(grid),273)
        for case,zeros in expected.items():
            for m in (16,64):
                got = [int(x["first_zero"]) for x in grid if x["case"]==case and
                       x["seed"]=="42" and x["region"]=="47" and int(x["steps"])==m and int(x["scale"])]
                self.assertEqual(got,zeros)
        t = list(trajectory(data["exchangeOff",42,47],0,16))
        self.assertEqual(t[1][0].tick,57)
        self.assertEqual(t[1][0].original,0)
        self.assertAlmostEqual(t[1][1].live,4.623713,places=5)
        r = mixture(data["iceOff",42,47],1000,16)
        self.assertAlmostEqual(r[7],1-(1-math.exp(-10.2))**6190,places=10)


if __name__ == "__main__":
    unittest.main()
