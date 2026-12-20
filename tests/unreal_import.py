"""Check input GLBs offline or import and inspect them in an open UE5 project."""
from hashlib import sha256
import json
import math
import os
from pathlib import Path
import sys

ROLES = ("producer-0", "grazer-0", "predator-0", "locked-grazer-0", "locked-predator-0")
CLIPS = ("Idle", "Walk", "WalkRootMotion")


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
        require(rotation > 1e-5, role + " no leg rotation in Walk")


def source_motion(role, doc, binary):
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
        rotation = 0.
        for channel in animation["channels"]:
            target = channel["target"]
            joint = target["node"]
            require(joint in skin["joints"], role + " animation targets a non-joint")
            index = animation["samplers"][channel["sampler"]]["output"]
            if joint == root and target["path"] == "translation":
                positions = vectors(doc, binary, index)
                # Source is Y-up. The native and locked bakers advance along Z and X.
                delta = positions[:, [0, 2]] - positions[0, [0, 2]]
                horizontal = np.linalg.norm(delta, axis=1)
                travel[clip] = 100 * float(horizontal[-1] if clip == "WalkRootMotion" else horizontal.max())
            if target["path"] == "rotation" and leg(doc["nodes"][joint]["name"]):
                a = doc["accessors"][index]
                view = doc["bufferViews"][a["bufferView"]]
                require(a["componentType"] == 5126 and a["type"] == "VEC4", role + " leg key format")
                start = view.get("byteOffset", 0) + a.get("byteOffset", 0)
                q = np.frombuffer(binary, "<f4", count=a["count"] * 4, offset=start).reshape(-1, 4)
                rotation = max(rotation, 1 - float(np.abs(q @ q[0]).min()))
        require(clip in travel, role + " missing root translation in " + clip)
        motion_check(role, clip, travel[clip], rotation)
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
        clips = {a["name"] for a in data.get("animations", [])}
        skins = data.get("skins", [])
        if role == "producer-0":
            require(not skins and not clips, "Expected static tree")
        else:
            require(len(skins) == 1 and skins[0]["joints"] and set(CLIPS) <= clips, role + " skeleton or clips")
            expected[role]["travel_cm"] = source_motion(role, data, binary)
        print(role, expected[role])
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


def editor_motion(ue, animation, role, clip):
    # Evaluate local transforms before root extraction. UE is Z-up in cm.
    api = ue.AnimPoseExtensions
    options = ue.AnimPoseEvaluationOptions(should_retarget=False, extract_root_motion=False,
                                           incorporate_root_motion_into_pose=True)
    poses = [api.get_anim_pose_at_time(animation, f * animation.get_play_length(), options)
             for f in (0., .2, .4, .6, .8, 1.)]
    names = api.get_bone_names(poses[0])
    roots = [n for n in names if str(n).casefold() == "root"]
    require(len(roots) == 1, role + " missing root bone")
    points = [api.get_bone_pose(pose, roots[0]).translation for pose in poses]
    travel = [math.hypot(p.x - points[0].x, p.y - points[0].y) for p in points]
    distance = travel[-1] if clip == "WalkRootMotion" else max(travel)
    rotation = 0.
    if clip == "Walk":
        for name in filter(leg, names):
            q = [api.get_bone_pose(pose, name).rotation for pose in poses]
            for a in q[1:]:
                dot = sum(getattr(a, k) * getattr(q[0], k) for k in "xyzw")
                rotation = max(rotation, 1 - abs(dot))
    motion_check(role, clip, distance, rotation)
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
    travel = {}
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
            travel[expected_name] = editor_motion(ue, matches[0], role, expected_name)
    return dict(meshes=len(meshes), root_cm=travel, clips=sorted(a.get_name() for a in clips))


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
    for role in ROLES:
        require((source / (role + ".glb")).is_file(), "Missing " + role)
    folder = "/Game/Genesis_" + uuid4().hex[:12]
    registry = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    require(not registry.does_directory_exist(folder), "Destination already exists")
    print("GENESIS import", folder)
    for role in ROLES:
        import_role(unreal, source, folder + "/" + role.replace("-", "_"), role)
    result = verify_set(folder)
    if report:
        with Path(report).open("x", encoding="utf-8") as out:
            json.dump(result, out, allow_nan=False)
    return folder


def compare(expected, result):
    require(set(result["roles"]) == set(ROLES), "Incomplete Unreal report")
    for role, record in result["roles"].items():
        if role != "producer-0":
            require(math.isclose(record["root_cm"]["WalkRootMotion"], expected[role]["travel_cm"],
                                 rel_tol=.05, abs_tol=.5), role + " root scale or motion changed")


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
    parser.add_argument("--editor", type=Path)
    parser.add_argument("--project", type=Path)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    if any((args.editor, args.project, args.report)) and not all((args.editor, args.project, args.report)):
        parser.error("--editor, --project and --report are required together")
    inputs = preflight(args.preflight)
    if args.editor:
        run_editor(args.preflight, inputs, args.editor, args.project, args.report)
    else:
        print("Unreal Editor import NOT run")
