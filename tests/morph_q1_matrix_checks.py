"""Small controls for the native export diagnostics, independent of the slow mesher."""
import subprocess
import unittest
from unittest.mock import patch

import morph_q1_matrix as matrix


class ExportDiagnostics(unittest.TestCase):
    def inspect(self, owners, count=2, cap=2):
        row = dict(cap=cap, issues=[])
        parts = [{"id": "trunk"}, {"id": "leaf"}]
        dump = dict(owners=owners, faces=[(0, 1, 2)] * len(owners))
        with patch.object(matrix.geometry, "decoded", return_value={"faces": [()] * count}):
            matrix.inspect_export(row, parts, dump, b"fixture", False)
        return row

    def test_decoded_export(self):
        # A labelled sweep from the export parity test exercises the actual GLB
        # decoder. It has no stitched joins and cannot qualify a reference.
        import morph_export
        import morphospace
        vector = morphospace.read(matrix.REFERENCES / "quadruped.json")
        plan = morphospace.plan(vector, 42)
        positions, faces, owners, colors = morph_export.sweeps_mesh(plan)
        data = morph_export.python_glb(plan, vector, 42, positions, faces, owners, colors)
        row = dict(cap=len(faces), issues=[])
        dump = dict(faces=faces, owners=owners)
        matrix.inspect_export(row, plan["parts"], dump, data, False)
        self.assertEqual(row["issues"], [])
        self.assertEqual(row["triangles"], len(faces))
        matrix.inspect_export(row, plan["parts"], dump, data, True)
        self.assertIn("smoothness", row["issues"])
        self.assertGreater(row["above30"], 0)
        with self.assertRaises(ValueError):
            matrix.inspect_export(row, plan["parts"], dump, data[:16], False)

    def test_exact_budget(self):
        self.assertEqual(self.inspect([0, 1])["issues"], [])

    def test_missing_part_and_over_budget(self):
        row = self.inspect([0, 0], cap=1)
        self.assertEqual(row["missing"], ["leaf"])
        self.assertCountEqual(row["issues"], ["missing_parts", "over_budget"])

    def test_count_is_from_export(self):
        row = self.inspect([0, 1], count=3)
        self.assertEqual(row["triangles"], 3)
        self.assertCountEqual(row["issues"], ["face_count", "over_budget"])

    def test_unknown_owner(self):
        with self.assertRaises(ValueError):
            self.inspect([0, -1])

    def test_timeout_remains_incomplete(self):
        with patch.object(matrix.subprocess, "run", side_effect=subprocess.TimeoutExpired("morph", 1)):
            row = matrix.measure(("morph", "tree", 42, None, 1, False))
        self.assertEqual((row["status"], row["stage"]), ("timeout", "plan"))


if __name__ == "__main__":
    unittest.main()
