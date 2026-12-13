import unittest
from xml.etree import ElementTree
from report import (BANDS, MODELS, column, gradient, interval, map_svg, pearson,
                    profiles, within)
from sections import exclusion, unique


class Checks(unittest.TestCase):
    def test_filter(self):
        r = dict(EXPOCODE="33RO20161119", STNNBR="3", CASTNO="1", SAMPNO="23",
                 BTLNBR_FLAG_W="2", CTDPRS_FLAG_W="", PHSPHT_FLAG_W="2", SILCAT_FLAG_W="2",
                 DATE="20170201", LATITUDE="-21", LONGITUDE="-104",
                 CTDPRS="5999.9", PHSPHT="0", SILCAT="0")
        self.assertEqual(exclusion(r,"P18"), "used")
        self.assertEqual(exclusion(r,"A13.5"), "pressureFlag")
        for patch in (dict(CTDPRS="6000"), dict(PHSPHT="-999"), dict(SILCAT="nan"),
                      dict(SILCAT_FLAG_W="9"), dict(DATE="20160230"), dict(LONGITUDE="-999")):
            self.assertNotEqual(exclusion(r|patch,"P18"), "used")
        with self.assertRaises(ValueError):
            unique([r,r])
        with self.assertRaises(ValueError):
            unique([r,r|dict(EXPOCODE="33RO20180423")])

    def test_profile(self):
        rows = []
        for m in MODELS:
            levels = [(0,6000)] if m=="B01" else [(0,100),(100,6000)] if m=="B02" else BANDS
            for i,(a,b) in enumerate(levels):
                rows.append(dict(model=m, layer=i, top_dbar=a, bottom_dbar=b,
                                 phosphateUmolKg=i, silicateUmolKg=i+1))
        self.assertEqual(profiles(rows)["B02"][2], (1,2))
        for bad in (rows[:-1], [*rows, rows[-1]], [*rows[:-1], rows[-1]|{"top_dbar":3400}]):
            with self.assertRaises(ValueError):
                profiles(bad)

    def test_observables(self):
        x=[(1,2,3,4,a) for a,b in BANDS]
        self.assertEqual(gradient(x), (0,0,0,0))
        self.assertAlmostEqual(column(x)[0], 60/9.81)
        self.assertTrue(within(0.,0.))
        self.assertFalse(within(0.,.001))
        self.assertEqual(interval(["a","a"], [1.,3.]), (2,2))
        self.assertIsNone(pearson([1,1+1e-14], [0,1]))
        self.assertAlmostEqual(pearson([1,2],[4,2]),-1)
        ElementTree.fromstring(map_svg([["I07N","1",-20.,60.,1.,20.,2.,50.]]))


if __name__ == "__main__":
    unittest.main()
