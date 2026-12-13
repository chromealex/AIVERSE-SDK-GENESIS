"""Cross-table regressions for a48bca6. Known scientific failures remain explicit."""
import hashlib
import json
from pathlib import Path
import statistics
import unittest
from xml.etree import ElementTree

from audit import table


class Validation(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(Path("validation.json").read_text())
        cls.bodies = {r["name"]: r for r in cls.data["catalog"]}
        cls.energy = {r["name"]: r for r in cls.data["energy"]}

    def test_coverage_and_nulls(self):
        self.assertEqual(self.bodies.keys(), self.energy.keys())
        for field, n in {"beam_axis_Wm2": 33, "Q_Wm2": 25, "ASR_Wm2": 11,
                         "season_mean_Wm2": 9, "OLR_ref_Wm2": 6, "internal_ref_Wm2": 4,
                         "tidal_ref_Wm2": 0, "wide0_Q_error_Wm2": 24}.items():
            self.assertEqual(sum(r[field] is not None for r in self.energy.values()), n)
        for name, r in self.energy.items():
            b = self.bodies[name]
            self.assertEqual(r["Q_Wm2"] is None, b["e"] is None)
            self.assertEqual(r["Teq_K"] is None, b["bond"] is None)
            if b["group"] == "exo":
                for field in ("T_K", "pressure_Pa", "bond", "rotation_h", "materials"):
                    self.assertIsNone(b[field])
        self.assertIsNone(self.bodies["Mercury"]["pressure_Pa"])
        self.assertEqual(self.bodies["Mercury"]["pressure_upper_Pa"], 5e-10)
        self.assertIsNone(self.energy["Earth"]["ASR_Wm2"])

    def test_no_spurious_independence(self):
        for name in ("Jupiter", "Saturn", "Uranus", "Neptune"):
            r = self.energy[name]
            self.assertAlmostEqual(r["published_net_Wm2"], 0, places=10)
            self.assertLess(r["solar_only_gap_Wm2"], 0)
            self.assertAlmostEqual(r["repeated_internal_Wm2"]-r["net_with_internal_Wm2"],
                                   r["internal_ref_Wm2"], places=8)
            self.assertEqual(r["status"], "inapplicable")
        self.assertIn("ring thermal", self.bodies["Saturn"]["absorbed_scope"])

    def test_local_comparisons(self):
        labels = []
        for r in self.data["observations"]:
            labels.append(r["status"])
            self.assertEqual(r["Pa"], 100000)
            self.assertAlmostEqual(r["sdk_K"]-r["T_K"], r["sdk_minus_reference_K"])
            self.assertEqual(abs(r["sdk_minus_reference_K"]) <= r["u_K"], bool(r["inside_published"]))
        self.assertEqual(labels, ["discrepant", "compatible", "insufficient"])
        rows = table("galileo_layers.csv")
        self.assertEqual(len(rows), 252)
        self.assertTrue(all(abs(float(r["p_bar"])-10) >= .199999 for r in rows))
        self.assertAlmostEqual(statistics.mean(abs(float(r["SDK_minus_ASI_K"])) for r in rows),
                               self.data["galileo"][0]["MAE_K"])

    def test_known_area_sensitivity(self):
        a, b = self.data["scale"]
        for field in ("pressure_Pa", "CO2_ppm", "emission_K"):
            self.assertEqual(a[field], b[field])
        self.assertEqual(b["expected_delta_K"], 0)
        self.assertAlmostEqual(b["T_K"]-a["T_K"], 7.395)  # Negative result at the pinned revision.

    def test_phase_limits(self):
        for r in self.data["phase_summary"]:
            self.assertEqual(r["covered"], 101)
            self.assertEqual(r["low_flips"]+r["high_flips"], 0)
        self.assertEqual(len(self.data["inner/phases"]), 7)
        boundary = table("inner/boundaries.csv")[3]
        self.assertEqual(int(boundary["input"]), 10000000)
        self.assertGreater(float(boundary["result"]), float(boundary["ref_max_K"]))
        self.assertTrue(float(boundary["reference"]) < 272.8 < float(boundary["result"]))
        pure = {r["test"]: r["result"] for r in self.data["controls"] if r["test"].startswith("Huygens")}
        self.assertEqual(pure, {"Huygens_H2O": 0, "Huygens_NH3": 0, "Huygens_CH4": 1})

    def test_satellites(self):
        for name in ("Europa", "Enceladus", "Ganymede"):
            r = self.bodies[name]
            self.assertLess(r["dP_lo_MPa_per_gcm3"], r["dP_hi_MPa_per_gcm3"])
            self.assertIsNone(r["pressure_Pa"])
            self.assertEqual(self.energy[name]["Q_Wm2"], self.energy[r["parent"]]["Q_Wm2"])

    def test_exo_provenance(self):
        rows = table("exo/parameters.csv")
        self.assertEqual(len({(r["name"], r["field"]) for r in rows}), 228)
        self.assertEqual({r["name"] for r in rows}, {k for k,v in self.bodies.items() if v["group"]=="exo"})
        self.assertTrue(all(r["url"] and r["evidence"] for r in rows if r["value"]))
        self.assertIsNone(self.bodies["Proxima Cen b"]["mass_earth"])
        self.assertGreater(self.bodies["Proxima Cen b"]["msini_earth"], 0)

    def test_audit_documents(self):
        for row in self.data["matrix"]:
            self.assertTrue(all(v is not None for v in row.values()))
            self.assertIn(row["status"], ("confirmed", "compatible", "discrepant", "insufficient",
                                          "inapplicable", "missing"))
        for f in ("coverage.svg", "residuals.svg"):
            self.assertTrue(ElementTree.parse(f).getroot().tag.endswith("svg"))
        for line in Path("inputs.sha256").read_text().splitlines():
            digest, name = line.split("  ")
            self.assertEqual(hashlib.sha256(Path(name).read_bytes()).hexdigest(), digest, name)


if __name__ == "__main__":
    unittest.main()
