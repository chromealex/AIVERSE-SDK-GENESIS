import unittest
from copy import deepcopy

from oracle import allocate, audit_pair


def snapshot(t, n, live, debris, bound):
    return dict(tick=t, cMmol=live+debris+bound,
                lines=[dict(count=k) for k in (0,n,0,0)],
                prebiotic=dict(boundMmol=bound, inputMmol=0, releasedMmol=0,
                               transferredMmol=0, founderCarbonMmol=0),
                biomass=dict(livingMmol=[0,live,0,0,0,0], detritusMmol=debris,
                             supportPermille=0, uptakeMmol=0, turnoverMmol=0,
                             turnoverCarry=[0]*6, assimilationCarry=[0]*3,
                             grazedMmol=0, huntedMmol=0, herbivoreGainMmol=0,
                             predatorGainMmol=0), hydrothermal=dict(fixedMmol=0),
                fixedMmol=0, oxidizedMmol=0,
                geology=dict(burialFluxMmol=0, returnedCMmol=0))


def transfer():
    # 7 bound + 4 input = 2 released + 9 transferred. 8 go directly to founders.
    # 5 debris - 2 oxidized - 1 buried + 3 returned + 2 fixed + (6 - 4)
    # + 2 released + 1 unassigned = 12. Closing C = 8 + 12 = 20.
    prev = snapshot(1,0,0,5,7)
    cur = snapshot(2,2,8,12,0)
    cur.update(fixedMmol=2, oxidizedMmol=2)
    cur["hydrothermal"]["fixedMmol"] = 6
    cur["geology"].update(burialFluxMmol=1, returnedCMmol=3)
    cur["prebiotic"].update(inputMmol=4, releasedMmol=2, transferredMmol=9, founderCarbonMmol=8)
    cur["marine"] = dict(sources=[dict(**cur["prebiotic"], quota=2, region=47, firstPopulation=2)])
    cur["biomass"].update(supportPermille=1000, turnoverCarry=[0,8,0,0,0,0])
    return prev,cur


class TestCarbon(unittest.TestCase):
    def test_founder_debit(self):
        a,b = transfer()
        before = deepcopy((a,b))
        out = audit_pair(a,b)
        self.assertEqual((out["supply"],out["founder"],out["uptake"],out["residual"]), (12,8,0,0))
        self.assertEqual(before,(a,b))

    def test_insufficient_carbon(self):
        r = allocate(0,0,3,2)
        self.assertEqual((r["live"],r["shortfall"],r["detritus"],r["support"]), (2,6,1,250))
        self.assertEqual(allocate(0,0,0,2)["live"],0)

    def test_fractions(self):
        a = allocate(0,0,1,1)
        b = allocate(0,0,1,1,uptake_carry=a["uptake_carry"])
        self.assertEqual((a["live"],a["uptake_carry"],b["live"],b["uptake_carry"]), (0,700,1,400))
        self.assertEqual(allocate(3,0,9,1,0,600)["uptake_carry"],0)
        self.assertEqual(allocate(1,0,0,1,19)["turnover_carry"],0)

    def test_no_instant_reuse(self):
        a = allocate(20,0,0,5,assimilation_permille=1000)
        self.assertEqual((a["turnover"],a["uptake"],a["live"],a["detritus"]), (1,0,19,1))

    def test_extinction(self):
        _,a = transfer()
        b = snapshot(3,0,0,20,0)
        b["biomass"]["turnoverMmol"] = 8
        out = audit_pair(a,b)
        self.assertEqual((out["live"],out["support"],out["turnover_carry"]), (0,0,0))

    def test_corruption(self):
        for key in ("cMmol","tick","oxidizedMmol"):
            a,b = transfer()
            b[key] += 1
            with self.assertRaises(ValueError):
                audit_pair(a,b)
        for key in ("quota","transferredMmol","boundMmol","founderCarbonMmol"):
            a,b = transfer()
            b["marine"]["sources"][0][key] += 1
            with self.assertRaises(ValueError):
                audit_pair(a,b)

    def test_opening_constraint(self):
        a,b = transfer()
        b["oxidizedMmol"] += 4
        b["fixedMmol"] += 4
        with self.assertRaisesRegex(ValueError,"opening detritus"):
            audit_pair(a,b)

    def test_limits(self):
        for args in ((0,1,2,1), (0,4,0,0), (0,0,-1,1), (2,0,1,1,20), (1,0,1,1,0,1000)):
            with self.assertRaises(ValueError):
                allocate(*args)


if __name__ == "__main__":
    unittest.main()
