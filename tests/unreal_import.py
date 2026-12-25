"""Check input GLBs offline or import and inspect them in an open UE5 project."""
from hashlib import sha256
import json
import math
import os
from pathlib import Path
import sys

ROLES = ("producer-0", "grazer-0", "predator-0", "locked-grazer-0", "locked-predator-0")
CLIPS = ("Idle", "Walk", "WalkRootMotion")
POSES = (0., .2, .4, .6, .8, 1.)


def require(ok, message):
    if not ok:
        raise RuntimeError(message)


def leg(name):
    name = str(name).casefold()
    return name.startswith("limb") or name.endswith(("_hip", "_stifle", "_knee", "_hock"))


def motion_check(role, clip, distance_cm, rotation):
    require(math.isfinite(distance_cm) and
            (distance_cm > 1 if clip == "WalkRootMotion" else distance_cm < .1),
            role + " invalid root travel in " + clip)
    if clip == "Walk":
        require(rotation > .52, role + " no leg rotation in Walk")


def unit_quaternion(q):
    require(len(q) == 4, "Expected xyzw quaternion")
    length = math.hypot(*q)
    require(math.isfinite(length) and abs(length - 1.) < .001, "Invalid leg quaternion")
    return tuple(float(x) / length for x in q)


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def leg_deltas(keys):
    """Local change in the parent frame, q(t) * inverse(q(0))."""
    poses = [unit_quaternion(key) for key in keys]
    a, b, c, d = poses[0]
    deltas = []
    for q in poses:
        x, y, z, w = q
        deltas.append((x*d - w*a - y*c + z*b, y*d - w*b - z*a + x*c,
                       z*d - w*c - x*b + y*a, dot(q, poses[0])))
    return deltas


def leg_angles(deltas):
    return [math.degrees(2 * math.acos(min(1., abs(q[3])))) for q in deltas]


def leg_basis(role, ref, actual):
    """Infer a single signed axis permutation from offsets, never from animation."""
    from itertools import permutations, product
    bones = list(ref["leg_degrees"])
    expected = [ref["leg_cm"][b] for b in bones]
    measured = [actual.get("leg_cm", {}).get(b, ()) for b in bones]
    require(all(len(v) == 3 and all(map(math.isfinite, v)) for v in measured),
            role + " missing or invalid leg offsets")
    energy = sum(dot(v, v) for v in expected)
    matches = []
    for order in permutations(range(3)):
        for signs in product((-1, 1), repeat=3):
            error = sum((x[i]*s - y[j])**2 for x, y in zip(expected, measured)
                        for j, (i, s) in enumerate(zip(order, signs)))
            if error <= .05**2 * energy:
                # Quaternion xyz is an axial vector. Reflections also reverse its sign.
                parity = 1 if order[1] == (order[0]+1) % 3 else -1
                det = parity * math.prod(signs)
                matches.append([(i, s*det) for i, s in zip(order, signs)])
    require(len(matches) == 1, role + " ambiguous or inconsistent leg basis")
    return matches[0]


def compare_leg_axes(role, ref, actual):
    basis = leg_basis(role, ref, actual)
    for bone, degrees in ref["leg_degrees"].items():
        measured = actual.get("leg_xyzw", {}).get(bone, [])
        require(len(measured) == len(POSES), role + " missing Walk rotations for " + bone)
        for q, imported, angle in zip(ref["leg_xyzw"][bone], measured, degrees):
            target = [q[i]*s for i, s in basis] + [q[3]]
            cosine = abs(dot(target, unit_quaternion(imported)))
            error = math.degrees(2 * math.acos(min(1., cosine)))
            require(error <= max(2., .05*angle), role + " changed Walk rotation axis or direction for " + bone)


def sample_leg(times, keys, samples):
    from bisect import bisect_right

    def pose(t):
        i = bisect_right(times, t)
        if i == 0 or i == len(times):
            return keys[0 if i == 0 else -1]
        a, b = unit_quaternion(keys[i-1]), unit_quaternion(keys[i])
        if dot(a, b) < 0:
            b = tuple(-x for x in b)
        f = (t - times[i-1]) / (times[i] - times[i-1])
        theta = math.acos(min(1., dot(a, b)))
        if theta < 1e-7:
            return a
        u, v = math.sin((1-f)*theta), math.sin(f*theta)
        return tuple((u*x + v*y) / math.sin(theta) for x, y in zip(a, b))

    return leg_deltas(pose(t) for t in samples)


def check_bindings(role, doc, binary):
    """The five GENESIS fixtures use self-contained PNGs, not external files."""
    nodes = doc["nodes"]
    roots = doc["scenes"][doc.get("scene", 0)]["nodes"]
    seen, pending = set(), list(roots)
    while pending:
        i = pending.pop()
        require(i not in seen and 0 <= i < len(nodes), role + " invalid scene graph")
        seen.add(i)
        pending.extend(nodes[i].get("children", []))
    require(len(seen) == len(nodes), role + " disconnected node")
    if doc.get("skins"):
        skin, = doc["skins"]
        joints = set(skin["joints"])
        pending = [skin["skeleton"]]
        require(pending[0] in roots, role + " skeleton root is not a scene root")
        while pending:
            i = pending.pop()
            joints.discard(i)
            pending.extend(nodes[i].get("children", []))
        require(not joints, role + " joint outside root hierarchy")
    textured = False
    for node in nodes:
        if "mesh" not in node:
            continue
        animated = bool(doc.get("skins"))
        require((node.get("skin") == 0 if animated else "skin" not in node), role + " mesh binding")
        for prim in doc["meshes"][node["mesh"]]["primitives"]:
            attrs = prim["attributes"]
            if animated:
                require({"JOINTS_0", "WEIGHTS_0"} <= attrs.keys(), role + " unweighted primitive")
            slot = prim.get("material", -1)
            require(0 <= slot < len(doc["materials"]), role + " missing material slot")
            material = doc["materials"][slot]
            pbr = material.get("pbrMetallicRoughness", {})
            textured |= "baseColorTexture" in pbr
            for tex in (pbr.get("baseColorTexture"), pbr.get("metallicRoughnessTexture"),
                        material.get("normalTexture")):
                if tex is None:
                    continue
                require("TEXCOORD_" + str(tex.get("texCoord", 0)) in attrs, role + " missing UV")
                tid = tex["index"]
                require(0 <= tid < len(doc["textures"]), role + " invalid texture")
                image = doc["textures"][tid].get("source", -1)
                require(0 <= image < len(doc["images"]), role + " invalid texture source")
    require(textured, role + " missing base colour texture")
    for image in doc["images"]:
        view = doc["bufferViews"][image["bufferView"]]
        start = view.get("byteOffset", 0)
        end = start + view["byteLength"]
        require(image.get("mimeType") == "image/png" and view["buffer"] == 0 and
                0 <= start < end <= len(binary) and binary[start:start+8] == b"\x89PNG\r\n\x1a\n" and
                binary[end-12:end] == b"\0\0\0\0IEND\xaeB`\x82", role + " invalid embedded PNG")


def source_motion(role, doc, binary, reference):
    import numpy as np
    from bake import vectors
    skin, = doc["skins"]
    root = skin["skeleton"]
    names = [doc["nodes"][j]["name"].casefold() for j in skin["joints"]]
    require(root in skin["joints"] and doc["nodes"][root]["name"] == "root" and
            len(names) == len(set(names)), role + " ambiguous bone names or root")
    require(any(n.get("skin") == 0 and "mesh" in n for n in doc["nodes"]), role + " unbound skin")
    travel = {}
    for animation in doc["animations"]:
        clip = animation["name"]
        if clip not in CLIPS:
            continue
        require(clip not in travel, role + " duplicate " + clip)
        legs, offsets = {}, {}
        targets = set()
        duration = 0.
        for channel in animation["channels"]:
            target = channel["target"]
            joint = target["node"]
            require(joint in skin["joints"], role + " animation targets a non-joint")
            binding = joint, target["path"]
            require(binding not in targets, role + " duplicate animation channel in " + clip)
            targets.add(binding)
            sampler = animation["samplers"][channel["sampler"]]
            index = sampler["output"]
            a = doc["accessors"][sampler["input"]]
            view = doc["bufferViews"][a["bufferView"]]
            require(a["componentType"] == 5126 and a["type"] == "SCALAR" and
                    sampler.get("interpolation", "LINEAR") == "LINEAR", role + " unexpected key format")
            offset = view.get("byteOffset", 0) + a.get("byteOffset", 0)
            times = np.frombuffer(binary, "<f4", count=a["count"], offset=offset)
            duration = max(duration, float(times[-1]))
            if joint == root and target["path"] == "translation":
                positions = vectors(doc, binary, index)
                # Source is Y-up. The native and locked bakers advance along Z and X.
                delta = positions[:, [0, 2]] - positions[0, [0, 2]]
                root_times, root_delta = times, delta
                horizontal = np.linalg.norm(delta, axis=1)
                travel[clip] = 100 * float(horizontal[-1] if clip == "WalkRootMotion" else horizontal.max())
            if target["path"] == "rotation" and leg(doc["nodes"][joint]["name"]):
                a = doc["accessors"][index]
                view = doc["bufferViews"][a["bufferView"]]
                require(a["componentType"] == 5126 and a["type"] == "VEC4", role + " leg key format")
                start = view.get("byteOffset", 0) + a.get("byteOffset", 0)
                q = np.frombuffer(binary, "<f4", count=a["count"] * 4, offset=start).reshape(-1, 4)
                name = doc["nodes"][joint]["name"].casefold()
                legs[name] = times, q
                offsets[name] = [100*x for x in doc["nodes"][joint].get("translation", [0.]*3)]
        require(clip in travel, role + " missing root translation in " + clip)
        samples = np.asarray(POSES) * duration
        axes = [np.interp(samples, root_times, axis) for axis in root_delta.T]
        reference[clip] = dict(seconds=duration, root_cm=(100*np.hypot(*axes)).tolist())
        angles = {}
        if clip == "Walk":
            deltas = {name: sample_leg(t, q, samples) for name, (t, q) in legs.items()}
            angles = {name: leg_angles(q) for name, q in deltas.items()}
            reference[clip].update(leg_degrees=angles, leg_xyzw=deltas, leg_cm=offsets)
        motion_check(role, clip, travel[clip], max(map(max, angles.values()), default=0.))
    return travel["WalkRootMotion"]


def preflight(source):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "examples"))
    from gltf_check import check
    from bake import unpack
    expected = {}
    for role in ROLES:
        file = source / (role + ".glb")
        require(file.is_file(), "Missing " + role)
        blob = file.read_bytes()
        info = check(blob)
        data, binary = unpack(blob)
        expected[role] = dict(sha256=sha256(blob).hexdigest(), vertices=info["vertices"])
        require(data.get("images") and all("uri" not in im and "bufferView" in im for im in data["images"]),
                role + " external texture")
        require(data.get("meshes") and data.get("materials"), role + " geometry or materials")
        check_bindings(role, data, binary)
        clips = {a["name"] for a in data.get("animations", [])}
        skins = data.get("skins", [])
        if role == "producer-0":
            require(not skins and not clips, "Expected static tree")
        else:
            require(len(skins) == 1 and skins[0]["joints"] and set(CLIPS) <= clips, role + " skeleton or clips")
            expected[role]["motion"] = {}
            expected[role]["travel_cm"] = source_motion(role, data, binary, expected[role]["motion"])
        print(role, {k: v for k, v in expected[role].items() if k != "motion"})
    print("GENESIS preflight OK, 5 GLB files")
    return expected


def import_role(ue, source, folder, role):
    task = ue.AssetImportTask()
    task.async_ = False
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("filename", str(source / (role + ".glb")))
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("save", True)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    require(task.get_objects(), role + " produced no assets")


def editor_motion(ue, animation, role, clip, samples=None):
    # Evaluate local transforms before root extraction. UE is Z-up in cm.
    api = ue.AnimPoseExtensions
    options = ue.AnimPoseEvaluationOptions(should_retarget=False, extract_root_motion=False,
                                           incorporate_root_motion_into_pose=True)
    poses = [api.get_anim_pose_at_time(animation, f * animation.get_play_length(), options)
             for f in POSES]
    names = api.get_bone_names(poses[0])
    roots = [n for n in names if str(n).casefold() == "root"]
    require(len(roots) == 1, role + " missing root bone")
    points = [api.get_bone_pose(pose, roots[0]).translation for pose in poses]
    travel = [math.hypot(p.x - points[0].x, p.y - points[0].y) for p in points]
    distance = travel[-1] if clip == "WalkRootMotion" else max(travel)
    rotation = 0.
    angles, deltas, offsets = {}, {}, {}
    if clip == "Walk":
        for name in filter(leg, names):
            transforms = [api.get_bone_pose(pose, name) for pose in poses]
            bone = str(name).casefold()
            offsets[bone] = [getattr(transforms[0].translation, k) for k in "xyz"]
            deltas[bone] = leg_deltas(tuple(getattr(t.rotation, k) for k in "xyzw") for t in transforms)
            values = leg_angles(deltas[bone])
            angles[bone] = values
            rotation = max(rotation, max(values))
    require(all(math.isfinite(x) for x in travel), role + " nonfinite pose")
    motion_check(role, clip, distance, rotation)
    if samples is not None:
        samples[clip] = dict(seconds=animation.get_play_length(), root_cm=travel)
        if clip == "Walk":
            samples[clip].update(leg_degrees=angles, leg_xyzw=deltas, leg_cm=offsets)
    return distance


def verify_role(ue, folder, role):
    # Interchange may return only the main asset. Query the actual package tree.
    registry = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    assets = [registry.load_asset(path) for path in registry.list_assets(folder)]
    require(assets and all(assets), role + " missing or unreadable assets")
    meshes = [a for a in assets if isinstance(a, (ue.StaticMesh, ue.SkeletalMesh))]
    clips = [a for a in assets if isinstance(a, ue.AnimSequence)]
    plant = role == "producer-0"
    expected = ue.StaticMesh if plant else ue.SkeletalMesh
    require(meshes and all(isinstance(m, expected) for m in meshes), role + " wrong mesh type")
    for mesh in meshes:
        slots = mesh.get_editor_property("static_materials" if plant else "materials")
        require(slots and all(s.get_editor_property("material_interface") for s in slots), role + " missing material")
    travel, samples = {}, {}
    if plant:
        require(not clips, "Tree imported with animations")
    else:
        rigs = [m.get_editor_property("skeleton") for m in meshes]
        require(all(r and r.get_path_name().startswith(folder + "/") for r in rigs), role + " missing or shared skeleton")
        for expected_name in CLIPS:
            name = expected_name.casefold()
            matches = [a for a in clips if a.get_name().casefold() == name or
                       a.get_name().casefold().endswith("_" + name)]
            require(len(matches) == 1 and matches[0].get_play_length() > 0 and
                    matches[0].get_editor_property("skeleton") in rigs, role + " invalid " + expected_name)
            travel[expected_name] = editor_motion(ue, matches[0], role, expected_name, samples)
    return dict(meshes=len(meshes), root_cm=travel, motion=samples, clips=sorted(a.get_name() for a in clips))


def verify_set(folder):
    """Read-only check in Unreal Editor, one content subfolder per role."""
    import unreal
    require(folder.startswith("/Game/") and ".." not in folder, "Expected a project content directory")
    records = {}
    for role in ROLES:
        record = records[role] = verify_role(unreal, folder.rstrip("/") + "/" + role.replace("-", "_"), role)
        print(role, record["meshes"], ",".join(record["clips"]))
    print("GENESIS Unreal poses OK", unreal.SystemLibrary.get_engine_version(), folder)
    return dict(version=unreal.SystemLibrary.get_engine_version(), folder=folder, roles=records)


def import_set(source, report=None):
    """Run in an open test project. Never overwrite an existing import."""
    import unreal
    from uuid import uuid4
    source = Path(source).resolve()
    # The full SDK preflight runs outside Unreal. Keep the editor free of NumPy.
    hashes = {}
    for role in ROLES:
        file = source / (role + ".glb")
        require(file.is_file(), "Missing " + role)
        hashes[role] = sha256(file.read_bytes()).hexdigest()
    folder = "/Game/Genesis_" + uuid4().hex[:12]
    registry = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    require(not registry.does_directory_exist(folder), "Destination already exists")
    print("GENESIS import", folder)
    for role in ROLES:
        import_role(unreal, source, folder + "/" + role.replace("-", "_"), role)
    result = verify_set(folder)
    result.update(mode="editor", sha256=hashes)
    if report:
        with Path(report).open("x", encoding="utf-8") as out:
            json.dump(result, out, allow_nan=False)
    return folder


def compare(expected, result):
    require(result.get("mode") == "editor" and result.get("version") and
            result.get("folder", "").startswith("/Game/Genesis_"), "Not an Unreal Editor report")
    require(set(result.get("roles", {})) == set(ROLES), "Incomplete Unreal report")
    for role, record in result["roles"].items():
        require(result.get("sha256", {}).get(role) == expected[role]["sha256"], role + " input changed")
        require(record.get("meshes", 0) > 0, role + " no imported mesh")
        samples = record.get("motion", {})
        travel = record.get("root_cm", {})
        if role == "producer-0":
            require(not samples and not travel and record.get("clips") == [], "Animated tree")
            continue
        require(set(samples) == set(travel) == set(CLIPS), role + " incomplete animation evidence")
        for clip in CLIPS:
            ref, actual = expected[role]["motion"][clip], samples[clip]
            points = actual.get("root_cm", [])
            require(len(points) == len(POSES) and all(math.isfinite(x) and x >= 0 for x in points),
                    role + " invalid pose samples in " + clip)
            require(math.isclose(actual.get("seconds", 0), ref["seconds"], abs_tol=1/30),
                    role + " changed duration in " + clip)
            if clip == "Walk":
                measured = actual.get("leg_degrees", {})
                for bone, wanted in ref["leg_degrees"].items():
                    values = measured.get(bone, [])
                    require(len(values) == len(POSES) and
                            all(0 <= x <= 180 and math.isclose(x, y, rel_tol=.05, abs_tol=2.)
                                for x, y in zip(values, wanted)),
                            role + " changed Walk leg rotation for " + bone)
                require(any(max(measured[b]) > .52 for b in ref["leg_degrees"]),
                        role + " no sampled leg rotation")
                compare_leg_axes(role, ref, actual)
            moving = clip == "WalkRootMotion"
            distance = points[-1] if moving else max(points)
            require(math.isclose(travel[clip], distance), role + " inconsistent root travel")
            if moving:
                require(all(math.isclose(a, b, rel_tol=.05, abs_tol=.5) for a, b in zip(points, ref["root_cm"])),
                        role + " root scale or motion changed")
            else:
                require(distance < .1, role + " stationary root drift")


def run_editor(source, expected, editor, project, report):
    import subprocess
    import tempfile
    require(editor.is_file() and project.is_file() and project.suffix == ".uproject", "Invalid editor or project")
    require(not report.exists(), "Use a fresh report filename")
    with tempfile.TemporaryDirectory(dir=report.parent) as temp:
        result = Path(temp).resolve() / "result.json"
        env = dict(os.environ, GENESIS_GLB=str(source.resolve()), GENESIS_UE_RESULT=str(result))
        subprocess.run([str(editor.resolve()), str(project.resolve()), "-unattended", "-nosplash",
                        "-ExecutePythonScript=" + str(Path(__file__).resolve())], env=env, check=True, timeout=1200)
        require(result.is_file(), "Editor did not complete the import check")
        data = json.loads(result.read_text(encoding="utf-8"))
        compare(expected, data)
        data["source"] = expected
        with report.open("x", encoding="utf-8") as out:
            json.dump(data, out, indent=2, allow_nan=False)
    print("GENESIS Unreal check OK", data["version"], data["folder"])


if os.environ.get("GENESIS_UE_RESULT"):
    import_set(os.environ["GENESIS_GLB"], os.environ["GENESIS_UE_RESULT"])
elif __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("--preflight", type=Path, required=True, help="Directory containing the five input files")
    parser.add_argument("--offline-report", type=Path)
    parser.add_argument("--editor", type=Path)
    parser.add_argument("--project", type=Path)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    if any((args.editor, args.project, args.report)) and not all((args.editor, args.project, args.report)):
        parser.error("--editor, --project and --report are required together")
    if args.offline_report and args.editor:
        parser.error("--offline-report is only available without the editor")
    inputs = preflight(args.preflight)
    if args.offline_report:
        with args.offline_report.open("x", encoding="utf-8") as out:
            json.dump(dict(mode="offline", editor_run=False, source=inputs), out, indent=2, allow_nan=False)
    if args.editor:
        run_editor(args.preflight, inputs, args.editor, args.project, args.report)
    else:
        print("Unreal Editor import NOT run")
