"""Stage 1. Trait validation -> native ECS snapshot -> procedural authoring."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
from . import traits


def read(path):
    return traits.loads(Path(path).read_bytes())


def _binary(mode):
    if type(mode) is not int or mode not in (0, 1):
        raise ValueError("numeric mode")
    root = os.getenv("MORPH_NATIVE")
    if not root:
        root = Path(os.environ["BUILD_ROOT"]) / "native"
    return Path(root) / f"morphospace_{mode}"


def snapshot(vector, seed, mode=0):
    body = '{"seed":%d,"vector":%s}' % (traits.validate_seed(seed), traits.canonical(vector))
    proc = subprocess.run([_binary(mode)], input=(body+"\n").encode(),
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=30)
    if proc.returncode:
        raise ValueError("native snapshot rejected")
    envelope = json.loads(proc.stdout)
    snap = envelope["snapshot"]
    if (envelope["schema"] != traits.VERSION or
            envelope["sha256"] != hashlib.sha256(body.encode()).hexdigest() or
            snap["seed"] != seed or traits.canonical(snap["vector"]) != traits.canonical(vector)):
        raise ValueError("snapshot mismatch")
    return snap


def plan(vector, seed):
    v = traits.validate(vector)
    traits.validate_seed(seed)
    weight = traits.plant_weight(v)
    parts = []
    if weight < 1:
        from . import animals
        parts.extend(animals.build(v, seed)["parts"])
    if weight > 0:
        from . import plants
        parts.extend(plants.build(v, seed)["parts"])
    seen = {None}
    for part in parts:
        if part["parent"] not in seen or part["id"] in seen:
            raise ValueError("part hierarchy")
        seen.add(part["id"])
    if not parts:
        raise ValueError("empty plan")
    return {"parts": parts}


def export(snap):
    from . import mesh, rig, glb
    body = plan(snap["vector"], snap["seed"])
    surface = mesh.build(body)
    skin = rig.build(body, surface)
    return glb.export(surface, skin)


def generate(vector, seed, mode=0):
    return export(snapshot(vector, seed, mode))
