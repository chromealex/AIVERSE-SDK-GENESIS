"""Offline regression tests for the UE import gate. No Unreal Editor is invoked."""
from copy import deepcopy
from types import SimpleNamespace
import unittest
import math

from unreal_import import CLIPS, POSES, ROLES, check_bindings, compare, editor_motion, motion_check, sample_leg, leg_angles, leg_deltas


class ImportChecks(unittest.TestCase):
    def test_motion_thresholds(self):
        for clip, distance, rotation in [("Idle", 1., 0.), ("WalkRootMotion", 0., 1.), ("Walk", 0., 0.)]:
            with self.subTest(clip=clip), self.assertRaises(RuntimeError):
                motion_check("grazer", clip, distance, rotation)

    def test_pose_sampling(self):
        # A quaternion sign flip represents exactly the same rotation.
        def transform(t, bone):
            return SimpleNamespace(translation=SimpleNamespace(x=0., y=t * advance, z=0.),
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

    def test_scene_binding(self):
        doc = dict(nodes=[{"children": [1]}, {}, {}], scenes=[{"nodes": [0]}],
                   skins=[dict(skeleton=0, joints=[0, 1, 2])])
        with self.assertRaisesRegex(RuntimeError, "disconnected"):
            check_bindings("animal", doc, b"")
        doc["scenes"][0]["nodes"].append(2)
        with self.assertRaisesRegex(RuntimeError, "outside root"):
            check_bindings("animal", doc, b"")

    def test_texture_binding(self):
        doc = dict(nodes=[dict(mesh=0)], scenes=[{"nodes": [0]}],
                   meshes=[dict(primitives=[dict(material=0, attributes={})])],
                   materials=[dict(pbrMetallicRoughness=dict(baseColorTexture=dict(index=0)))],
                   textures=[dict(source=1)], images=[dict(bufferView=0, mimeType="image/png")],
                   bufferViews=[dict(buffer=0, byteLength=20)])
        with self.assertRaisesRegex(RuntimeError, "missing UV"):
            check_bindings("tree", doc, b"")
        doc["meshes"][0]["primitives"][0]["attributes"]["TEXCOORD_0"] = 0
        with self.assertRaisesRegex(RuntimeError, "invalid texture source"):
            check_bindings("tree", doc, b"")
        doc["textures"][0]["source"] = 0
        with self.assertRaisesRegex(RuntimeError, "invalid embedded PNG"):
            check_bindings("tree", doc, bytes(20))

    def setUp(self):
        self.expected = {}
        self.report = dict(mode="editor", version="5.6", folder="/Game/Genesis_mock", sha256={}, roles={})
        for role in ROLES:
            clips = [] if role == "producer-0" else list(CLIPS)
            motion = {c: dict(seconds=1., root_cm=[50*t if c == "WalkRootMotion" else 0. for t in POSES])
                      for c in clips}
            if clips:
                motion["Walk"]["leg_degrees"] = {"limb_l": [0., 10., 20., 15., 5., 0.],
                                                  "limb_r": [0., 30., 15., 5., 20., 0.]}
                walk = motion["Walk"]
                walk["leg_cm"] = {"limb_l": [2., 4., 7.], "limb_r": [-2., 4., 7.]}
                walk["leg_xyzw"] = {
                    bone: [(math.sin(math.radians(a)/2), 0., 0., math.cos(math.radians(a)/2))
                           for a in angles] for bone, angles in walk["leg_degrees"].items()}
            self.expected[role] = dict(sha256=role, motion=motion)
            self.report["sha256"][role] = role
            self.report["roles"][role] = dict(meshes=1, clips=clips, motion=deepcopy(motion),
                                              root_cm={c: motion[c]["root_cm"][-1] for c in clips})

    def test_shortest_arc_and_clamping(self):
        # A negative quaternion represents the same 90 degree bend.
        h = .5**.5
        angles = leg_angles(sample_leg([.1, .9], [(0., 0., 0., 1.), (0., 0., -h, -h)], [0., .3, .5, 1.]))
        for angle, expected in zip(angles, [0., 22.5, 45., 90.]):
            self.assertAlmostEqual(angle, expected)

    def test_rotation_basis_and_sign(self):
        walk = self.report["roles"]["grazer-0"]["motion"]["Walk"]
        # Exchange Y and Z. A reflected X rotation requires the opposite sign.
        for bone, (x, y, z) in walk["leg_cm"].items():
            walk["leg_cm"][bone] = [x, z, y]
            walk["leg_xyzw"][bone] = [(-a, -c, -b, w) for a, b, c, w in walk["leg_xyzw"][bone]]
        compare(self.expected, self.report)
        samples = walk["leg_xyzw"]["limb_l"]
        x, _, _, w = samples[2]
        samples[2] = (-x, 0., 0., -w)
        compare(self.expected, self.report)
        for q in [(0., x, 0., w), (-x, 0., 0., w)]:
            samples[2] = q
            with self.assertRaisesRegex(RuntimeError, "axis or direction"):
                compare(self.expected, self.report)

    def test_nonidentity_first_pose(self):
        # Z quarter-turn followed by X quarter-turn in the parent frame.
        h = .5**.5
        delta = leg_deltas([(0., 0., h, h), (.5, -.5, .5, .5)])[1]
        for x, y in zip(delta, (h, 0., 0., h)):
            self.assertAlmostEqual(x, y)

    def test_missing_or_degenerate_basis(self):
        role = "grazer-0"
        walk = self.report["roles"][role]["motion"]["Walk"]
        walk["leg_cm"] = {}
        with self.assertRaisesRegex(RuntimeError, "offsets"):
            compare(self.expected, self.report)
        walk["leg_cm"] = {b: [1., 0., 0.] for b in walk["leg_degrees"]}
        self.expected[role]["motion"]["Walk"]["leg_cm"] = walk["leg_cm"]
        with self.assertRaisesRegex(RuntimeError, "ambiguous"):
            compare(self.expected, self.report)

    def test_walk_evidence(self):
        for bad in (None, [0.]*6, [0., 20., 10., 15., 5., 0.], [float("nan")]*6, [0.]*5):
            data = deepcopy(self.report)
            legs = data["roles"]["grazer-0"]["motion"]["Walk"]["leg_degrees"]
            if bad is None:
                del legs["limb_l"]
            else:
                legs["limb_l"] = bad
            with self.subTest(bad=bad), self.assertRaisesRegex(RuntimeError, "limb_l"):
                compare(self.expected, data)

    def test_editor_walk_angles(self):

        def transform(t, bone):
            angle = t * math.pi / 4
            return SimpleNamespace(translation=SimpleNamespace(x=0., y=0., z=0.),
                                   rotation=SimpleNamespace(x=0., y=0., z=math.sin(angle), w=math.cos(angle)))

        poses = SimpleNamespace(get_anim_pose_at_time=lambda clip, t, opts: t,
                                get_bone_names=lambda pose: ["root", "Limb_L"], get_bone_pose=transform)
        ue = SimpleNamespace(AnimPoseExtensions=poses, AnimPoseEvaluationOptions=SimpleNamespace)
        samples = {}
        editor_motion(ue, SimpleNamespace(get_play_length=lambda: 1.), "grazer", "Walk", samples)
        angles = samples["Walk"]["leg_degrees"]["limb_l"]
        self.assertEqual(len(angles), len(POSES))
        for t, angle in zip(POSES, angles):
            self.assertAlmostEqual(angle, 90*t)

    def test_complete_report_and_scale(self):
        compare(self.expected, self.report)
        animal = self.report["roles"]["grazer-0"]
        # Endpoints match. Timing of the motion does not.
        animal["motion"]["WalkRootMotion"]["root_cm"][3] = 0.
        with self.assertRaisesRegex(RuntimeError, "root scale"):
            compare(self.expected, self.report)
        del self.report["roles"]["grazer-0"]
        with self.assertRaisesRegex(RuntimeError, "Incomplete"):
            compare(self.expected, self.report)

    def test_offline_is_not_editor_evidence(self):
        with self.assertRaisesRegex(RuntimeError, "Not an Unreal Editor"):
            compare(self.expected, dict(mode="offline", editor_run=False, source=self.expected))
        self.report["sha256"]["predator-0"] = "stale"
        with self.assertRaisesRegex(RuntimeError, "input changed"):
            compare(self.expected, self.report)

    def test_all_poses_required(self):
        for key, value in [("root_cm", [0.]*5), ("root_cm", [float("nan")]*6), ("seconds", 2.)]:
            with self.subTest(key=key):
                data = deepcopy(self.report)
                data["roles"]["locked-grazer-0"]["motion"]["Idle"][key] = value
                with self.assertRaises(RuntimeError):
                    compare(self.expected, data)


if __name__ == "__main__":
    unittest.main()
