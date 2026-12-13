"""Inject corruption into a hand-calculated parcel, independent of simulation."""
from copy import deepcopy
import unittest

import audit


def parcel():
    initial = {"P.aq": 0., "P.rock": .001, "Si.aq": 0.,
               "Fe.fes": 1., "S.fes": 1., "Fe.pyrite": 1., "S.pyrite": 2.,
               "Fe.II": 0., "Fe.III": 0., "O2.air": .25, "O2.aq": 0., "O2.used": 0.}
    return dict(initial=initial,
                final={**initial, "P.aq": .001, "P.rock": 0., "O2.air": 0., "O2.aq": .25},
                flows=[["P.rock", "P.aq", .001], ["O2.air", "O2.aq", .25]],
                residual=dict.fromkeys(("P", "Si", "Fe", "S", "O2"), 0.),
                sample=dict(liquidSolutionKg=500., phase="liquid", seaPressureDbar=0.,
                            temperatureC=15, salinity=35, phosphateMol=.001, silicateMol=0.,
                            phosphateUmolKg=2., silicateUmolKg=0., reasons=[],
                            oceanAlkalinity=dict(phosphateUmolKg=2., silicateUmolKg=0.)))


class AuditTests(unittest.TestCase):
    def reject(self, case):
        with self.assertRaises(ValueError):
            audit.check({"tampered": case})

    def test_stocks(self):
        audit.check({"liquid": parcel()})
        for bad in (-1, float("nan"), float("inf"), True, None, "0", .002):
            case = parcel()
            case["final"]["Si.aq"] = bad
            self.reject(case)
        case = parcel()
        case["residual"]["P"] = .001
        self.reject(case)

    def test_integrated_transfers(self):
        case = parcel()
        case["flows"][:1] = [["P.rock", "P.aq", .0005]] * 2
        self.reject(case)
        case = parcel()
        case["flows"].clear()
        self.reject(case)
        case = parcel()
        case["flows"].extend([["P.aq", "Si.aq", .001], ["Si.aq", "P.aq", .001]])
        self.reject(case)

    def test_stoichiometry(self):
        case = parcel()
        for key in ("initial", "final"):
            case[key]["S.pyrite"] = 1.
        self.reject(case)
        case = parcel()
        case["initial"]["Fe.II"] = 1.
        case["final"]["Fe.III"] = 1.
        case["flows"].append(["Fe.II", "Fe.III", 1.])
        self.reject(case)
        case["flows"].append(["O2.aq", "O2.used", .25])
        case["final"].update({"O2.aq": 0., "O2.used": .25})
        audit.check({"oxic": case})

    def test_units_and_pair(self):
        for key, bad in (("liquidSolutionKg", .5), ("phosphateUmolKg", .002),
                         ("phase", "ice"), ("silicateUmolKg", None), ("oceanAlkalinity", {}),
                         ("oceanAlkalinity", {"phosphateUmolKg": 2.})):
            case = parcel()
            case["sample"][key] = bad
            self.reject(case)

    def test_growth(self):
        case = parcel()
        case["initial"]["P.bio_a"] = 0.
        case["final"]["P.bio_a"] = .001
        case["initial"]["P.rock"] = .002
        case["flows"][0][-1] = .002
        case["flows"].append(["P.aq", "P.bio_a", .001])
        case["sample"].update(modelYear=1, regionId=1, reservoirId="bay", source="test")
        env = dict(phase="liquid", kg=500, dbar=0, tempC=15, sp=35,
                   region=1, reservoir="bay", source="test")
        case["schedule"] = [dict(env=env, sample=case["sample"], dtYr=.5, steps=2)]
        case["grantedMolC"] = {"a": .1}
        cohort = dict(growthMolCyr=.1, energyJyr=10, costJmolC=100, quota={"P": .01})
        case["cfg"] = {"c2": {"cohorts": {"a": cohort}}}
        audit.check({"growth": case})
        case["grantedMolC"]["a"] = .09
        self.reject(case)
        case["grantedMolC"]["a"] = .1
        cohort["energyJyr"] = 9
        self.reject(case)

    def test_ice(self):
        case = parcel()
        for key in ("initial", "final"):
            case[key]["P.aq_retained"] = 0.
            case[key]["O2.aq_retained"] = 0.
        for key in ("P.aq", "O2.aq"):
            q = case["final"][key]
            case["flows"].append([key, key+"_retained", q])
            case["final"].update({key: 0., key+"_retained": q})
        case["sample"].update(liquidSolutionKg=0., phase="ice", phosphateMol=0.,
                              phosphateUmolKg=None, silicateUmolKg=None,
                              oceanAlkalinity={}, reasons=["noLiquid"])
        audit.check({"ice": deepcopy(case)})
        case["sample"]["phosphateUmolKg"] = 0.
        self.reject(case)


if __name__ == "__main__":
    unittest.main()
