"""Offline regression tests for the UE import gate. No Unreal Editor is invoked."""
from types import SimpleNamespace
import unittest

from unreal_import import ROLES, compare, editor_motion, motion_check


class ImportChecks(unittest.TestCase):
    def test_motion_thresholds(self):
        for clip, distance, rotation in [("Idle", 1., 0.), ("WalkRootMotion", 0., 1.), ("Walk", 0., 0.)]:
            with self.subTest(clip=clip), self.assertRaises(RuntimeError):
                motion_check("grazer", clip, distance, rotation)

    def test_pose_sampling(self):
        # A quaternion sign flip represents exactly the same rotation.
        def transform(t, bone):
            return SimpleNamespace(translation=SimpleNamespace(x=0., y=t * advance),
                                   rotation=SimpleNamespace(x=0., y=0., z=0., w=1. if not t else -1.))

        poses = SimpleNamespace(get_anim_pose_at_time=lambda clip, t, opts: t,
                                get_bone_names=lambda pose: ["root", "limb0_L_1"], get_bone_pose=transform)
        ue = SimpleNamespace(AnimPoseExtensions=poses, AnimPoseEvaluationOptions=SimpleNamespace)
        animation = SimpleNamespace(get_play_length=lambda: 1.)
        advance = 0.
        with self.assertRaisesRegex(RuntimeError, "no leg rotation"):
            editor_motion(ue, animation, "grazer", "Walk")
        advance = 50.
        self.assertEqual(editor_motion(ue, animation, "grazer", "WalkRootMotion"), 50.)

    def test_complete_report_and_scale(self):
        expected = {role: dict(travel_cm=50.) for role in ROLES}
        result = dict(roles={role: dict(root_cm={"WalkRootMotion": 51.}) for role in ROLES})
        compare(expected, result)
        result["roles"]["grazer-0"]["root_cm"]["WalkRootMotion"] = .50
        with self.assertRaisesRegex(RuntimeError, "root scale"):
            compare(expected, result)
        del result["roles"]["grazer-0"]
        with self.assertRaisesRegex(RuntimeError, "Incomplete"):
            compare(expected, result)


if __name__ == "__main__":
    unittest.main()
