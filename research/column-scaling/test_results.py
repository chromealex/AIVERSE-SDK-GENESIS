"""Cross-table acceptance checks. Native assertions run in check.sh first."""
from pathlib import Path
import unittest

from extended import TESTS, table


def rows(name):
    return table(Path(name+".csv"))


class Regression(unittest.TestCase):
    def test_scales(self):
        for case in ("dry","wet"):
            data={(float(r["factor"]),int(r["parts"])):r for r in rows("multiscale") if r["case"]==case}
            self.assertEqual(set(data),set(TESTS))
            self.assertEqual(len({r["after_mean_K"] for r in data.values()}),1)
            for r in data.values():
                self.assertEqual(float(r["after_split_mK"]),0)
                self.assertEqual(float(r["after_vs_anchor_mK"]),0)
            if case=="dry":
                self.assertEqual(float(data[10,1]["before_vs_anchor_mK"]),7395)
                self.assertEqual(float(data[10,16]["before_split_mK"]),-7975)
            self.assertEqual(data[.1,16]["integer_inputs"],"False")

    def test_old_and_new_temperature_paths_are_separate(self):
        self.assertEqual(len(rows("c1_day")),16)
        for r in rows("c1_day"):
            for key in ("delta_K","delta_SW_Wm2","delta_LW_Wm2"):
                self.assertLessEqual(abs(float(r[key])),1e-9)
        self.assertEqual(len(rows("reservoirs")),96)

    def test_exchange_coverage(self):
        cases=rows("finite")
        self.assertEqual(sum(r["status"]=="valid" for r in cases),10)
        for r in cases:
            self.assertEqual(bool(r["total_flux_mmol"]),r["status"]=="valid")
        for r in rows("wind"):
            if float(r["open_m2"])==0:
                self.assertEqual(float(r["transfer_6h_mmol"]),0)

    def test_phase_not_salt_or_vapor(self):
        p=rows("melting")
        self.assertEqual(len(p),10)
        self.assertEqual(p[0]["next_mK_liquid"],"0")
        self.assertEqual(p[-1]["eligible_272_8_before"],"0")
        self.assertEqual(p[-1]["eligible_272_8_after"],"1")
        self.assertLess(max(float(r["after_error_K"]) for r in p),.001)
        self.assertEqual(len(rows("saline")),16)

    def test_coverage_without_earth_defaults(self):
        all_rows=rows("transfer")
        exo=[r for r in all_rows if r["group"]=="exo"]
        self.assertEqual(len(exo),19)
        self.assertEqual(sum(bool(r["orbit_mean_Wm2"]) for r in exo),11)
        self.assertFalse(any(r["P_Pa"] or r["column_kg_m2"] for r in exo))
        self.assertEqual(sum(bool(r["P_Pa"]) for r in all_rows),7)
        self.assertEqual(len(rows("loads")),112)

    def test_mesh(self):
        sample=rows("mesh")
        self.assertTrue(any(r["strict_decrease"]=="fail" for r in sample))
        fine=[r for r in sample if r["latitudes"]=="64"]
        self.assertEqual(len(fine),33)
        for r in fine:
            self.assertLess(abs(float(r["shifted_pct"])),.1)
            self.assertLess(float(r["unweighted_pct"]),-18)

    def test_metadata(self):
        for name in ("sources","dimensions"):
            for r in rows(name):
                self.assertNotIn(None,r)
                self.assertTrue(all(r.values()))


if __name__=="__main__":
    unittest.main()
