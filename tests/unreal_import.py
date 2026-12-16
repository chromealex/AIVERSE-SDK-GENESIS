"""Check input GLBs offline or import and inspect them in an open UE5 project."""
from pathlib import Path
import sys

ROLES = ("producer-0", "grazer-0", "predator-0", "locked-grazer-0", "locked-predator-0")
CLIPS = ("Idle", "Walk", "WalkRootMotion")


def require(ok, message):
    if not ok:
        raise RuntimeError(message)


def preflight(source):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "examples"))
    from gltf_check import check
    from bake import unpack
    for role in ROLES:
        file = source / (role + ".glb")
        require(file.is_file(), "Missing " + role)
        blob = file.read_bytes()
        check(blob)
        data, _ = unpack(blob)
        require(data.get("meshes") and data.get("materials"), role + " geometry or materials")
        clips = {a["name"] for a in data.get("animations", [])}
        skins = data.get("skins", [])
        if role == "producer-0":
            require(not skins and not clips, "Expected static tree")
        else:
            require(skins and all(s["joints"] for s in skins) and set(CLIPS) <= clips, role + " skeleton or clips")
    print("GENESIS preflight OK, 5 GLB files")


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
    return dict(meshes=len(meshes), clips=sorted(a.get_name() for a in clips))


def verify_set(folder):
    """Read-only check in Unreal Editor, one content subfolder per role."""
    import unreal
    require(folder.startswith("/Game/") and ".." not in folder, "Expected a project content directory")
    for role in ROLES:
        record = verify_role(unreal, folder.rstrip("/") + "/" + role.replace("-", "_"), role)
        print(role, record["meshes"], ",".join(record["clips"]))
    print("GENESIS Unreal check OK", unreal.SystemLibrary.get_engine_version(), folder)


def import_set(source):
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
    verify_set(folder)
    return folder


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("--preflight", type=Path, required=True, help="Only check the five input files")
    preflight(parser.parse_args().preflight)
    print("Unreal Editor import NOT run")
