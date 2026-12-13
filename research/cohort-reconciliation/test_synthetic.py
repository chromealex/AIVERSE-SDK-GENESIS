"""Pre-observation fixtures. No cold-history inputs."""
import sys
import unittest
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT/"src"),str(ROOT/"research/biosphere")]
from population.budget import Stock, Rates, integrate, check
from audit import balance


class Separation(unittest.TestCase):
    def test_equal_N_different_carbon(self):
        # One unit at the same ceiling, while X and live funding differ.
        self.assertEqual(balance(1,1,100,100,0), (0,0,900))
        states = [Stock(8,b,4-b) for b in (1,4)]
        self.assertEqual(sum(states[0]),sum(states[1]))
        self.assertNotEqual(*(integrate(x,1,500,1,8)[0].live for x in states))

    def test_bookkeeping(self):
        s = Stock(8,4,0)
        t,f = integrate(s,1,80,1,8,quantum=4)
        self.assertEqual((f.maintenance,f.construction,f.unused),(40,0,40))
        self.assertEqual(t.live,4)
        self.assertGreater(t.carry,0)
        with self.assertRaises(ArithmeticError):
            check(s,t,f._replace(heat=0),80,Rates())

    def test_distinct_residues(self):
        self.assertEqual(balance(1,0,70,93,162),(-70,0,999))
        self.assertEqual(balance(1,0,70,93,163),(-70,1,0))
        self.assertEqual(balance(0,20,180,90,999),(0,0,999))
        s = Stock(8,4,0,0,.99)
        t,_ = integrate(s,1,0,0,8,quantum=4)
        self.assertEqual((t.live,t.debris,t.carry),(0,4,0))

    def test_fixed_work(self):
        s = Stock(8,4,0)
        for m in (1,4,16,64):
            t,f = integrate(s,1,80,1,8,steps=m)
            self.assertAlmostEqual(f.maintenance+f.construction+f.unused,80)
            self.assertAlmostEqual(sum(t[:4]),12)


if __name__=="__main__":
    unittest.main()
