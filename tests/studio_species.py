"""Studio's native catalog -> frozen recipes -> repeatable offline assets (Stage 2)."""
from hashlib import sha256
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from export_engines import inspect, run
from gltf_check import check
import world


def reject(path):
    try:
        world.locked(path)
    except ValueError:
        return
    raise AssertionError("Invalid snapshot accepted")


def invoke(project, op, params, ok=True):
    # Reopen the real module on each call, as after restarting Studio.
    data = json.dumps(dict(op=op, params=params)) + "\n"
    line = subprocess.check_output([host, module, project], input=data, text=True, encoding="utf-8")
    answer = json.loads(line)
    assert answer["ok"] == ok, answer.get("error", op)
    return answer.get("result")


def exercise(project):
    request = dict(preset="earth", seed=7, style="cute", creatures=[
        dict(role="producer"), dict(role="grazer", legs=4),
        dict(role="predator", legs=4, scary="low", maxSizeMm=1500)])
    preview = invoke(project, "genesis_world", request)
    assert all(r["satisfied"] for r in preview["design"]["requests"])
    assert preview["creatures"][2]["scaryPermille"] <= 300
    assert preview["creatures"][2]["sizeMm"] <= 1500
    lock = dict(name="forest", action="lock", request=request)
    answer = invoke(project, "genesis_catalog", lock)
    assert answer["species"] == ["producer-0", "grazer-0", "predator-0"]
    assert answer["saved"] == "genesis/species/forest/recipes.json"
    frozen = project / answer["saved"]
    before = frozen.read_bytes()
    record = json.loads(before)
    assert answer["sha256"] == sha256(record["payload"].encode()).hexdigest()
    assert world.locked(frozen) == (request, preview)
    # A new design can use the same catalog name, but cannot overwrite the set.
    other = dict(request, seed=9, style="alien")
    invoke(project, "genesis_catalog", dict(lock, action="save", request=other))
    invoke(project, "genesis_catalog", dict(lock, request=other), False)
    invoke(project, "genesis_catalog", dict(lock, name="../escape"), False)
    for constraint in [dict(role="invalid"), dict(role="grazer", legs=12)]:
        invoke(project, "genesis_catalog", dict(lock, name="bad", request=dict(request, creatures=[constraint])), False)
        assert not (project / "genesis/species/bad").exists()
    blocked = project / "genesis/species/busy"
    blocked.write_text("keep")
    invoke(project, "genesis_catalog", dict(lock, name="busy"), False)
    assert blocked.read_text() == "keep" and frozen.read_bytes() == before

    # Check all three native form vectors offline, avoiding third-party tree textures.
    for c in preview["creatures"]:
        vector = project / (c["species"] + ".json")
        vector.write_text(json.dumps(c["form"]["vector"]))
        glb = vector.with_suffix(".glb")
        run(exporter, "asset", vector, glb, "--tubes", "--seed", c["bakeSeed"],
            "--gravity", preview["planet"]["gravityMilliG"] / 1000)
        plant = c["role"] == "producer"
        inspect(glb, plant, [] if plant else ["Walk", "WalkRootMotion", "Idle"])

    # Replay the actual styled animal recipes through the public CLI.
    output = project / "replay"
    cli = [sys.executable, "-B", world.__file__, bridge, output, "--lod", "2"]
    missing = project / "missing-private-name.json"
    failure = subprocess.run([*cli, "--locked", missing], capture_output=True, text=True)
    assert failure.returncode and "Cannot read species lock" in failure.stderr
    assert missing.name not in failure.stderr and str(project) not in failure.stderr
    assert not output.exists()
    for args in [["--species", "missing"], ["--seed", "1"]]:
        assert subprocess.run([*cli, "--locked", frozen, *args], capture_output=True).returncode
        assert not output.exists()
    damaged = project / "damaged.json"
    damaged.write_text(json.dumps(dict(record, payload=record["payload"] + " ")))
    assert subprocess.run([*cli, "--locked", damaged], capture_output=True).returncode
    assert not output.exists()
    for key, value in [("species", "../invalid"), ("role", "invalid"), ("recipe", {"schema": 0})]:
        bad = json.loads(record["payload"])
        bad["world"]["creatures"][0][key] = value
        payload = json.dumps(bad)
        damaged.write_text(json.dumps(dict(record, payload=payload, sha256=sha256(payload.encode()).hexdigest())))
        reject(damaged)
    run(*cli, "--locked", frozen, "--species", "grazer-0", "--species", "predator-0")
    baked = json.loads((output / "world.json").read_text())
    assert baked["input"] == request and baked["reply"]["creatures"] == preview["creatures"][1:]
    assert not baked["skipped"] and len(baked["creatures"]) == 2
    for exported, source in zip(baked["creatures"], preview["creatures"][1:]):
        assert exported["bakeSeed"] == source["bakeSeed"]
        blob = (output / exported["file"]).read_bytes()
        assert sha256(blob).hexdigest() == exported["sha256"]
        assert any(c["name"] == "Walk" for c in check(blob)["animations"])
    if keep:
        keep.mkdir(parents=True)
        for f in project.glob("*.glb"):
            shutil.copyfile(f, keep / f.name)
        for f in output.glob("*.glb"):
            shutil.copyfile(f, keep / ("locked-" + f.name))
    print("Three Studio roles, three native GLBs and two locked animal bakes OK")


if __name__ == "__main__":
    host, module, bridge, exporter, root = (Path(f).resolve() for f in sys.argv[1:6])
    keep = Path(sys.argv[6]) if len(sys.argv) == 7 else None
    with tempfile.TemporaryDirectory(dir=root) as work:
        exercise(Path(work))
