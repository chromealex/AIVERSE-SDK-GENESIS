"""Client of the native `gait` method: integer rig requests and glTF-ready clips.

See docs/gait.md. Requests carry micrometres and milli-g, replies carry micrometres,
quaternions scaled by 1e6 and microseconds; `clips` converts them to the metres,
unit quaternions and seconds that `fauna_mesh.encode` expects.
"""
import json
from pathlib import Path
import subprocess
import tempfile
import numpy as np
from bake import require
from fauna_legs import _CHAINS, _names


def rig_request(rig, legs, gravity_milli_g, body="root", head=None, tail=None, frames=None, froude=None):
    """Build a request from `(name, parent, absolute position in metres)` and leg chains."""
    names = [name for name, _, _ in rig]
    require(len(set(names))==len(names), "Duplicate bone name")
    seen = set()
    bones = []
    for name, parent, position in rig:
        require(parent is None or parent in seen, f"Bone {name} listed before its parent")
        p = np.asarray(position, dtype=float)
        require(p.shape==(3,) and np.isfinite(p).all(), f"Bad rest position for {name}")
        bones.append(dict(name=name, parent=parent or "", positionUm=[int(v) for v in np.rint(p*1e6)]))
        seen.add(name)
    chains = [list(chain) for chain in legs]
    require(chains and all(len(c)>=2 and set(c)<=seen for c in chains), "Leg chains must name rig bones")
    request = dict(gravityMilliG=int(gravity_milli_g), bones=bones, legs=chains, body=body)
    for key, value in (("head", head), ("tail", tail)):
        if value is not None:
            require(value in seen, f"Unknown {key} bone {value}")
            request[key] = value
    require(body in seen, f"Unknown body bone {body}")
    if frames is not None:
        request["frames"] = int(frames)
    if froude is not None:
        request["froudePermille"] = int(froude)
    return request


def solve(bridge, request):
    """Run `bridge @request.json --gait` and return the parsed reply."""
    text = json.dumps(request, allow_nan=False, separators=(",", ":"))
    require(len(text)<=256*1024, "Gait request exceeds 256 KiB")
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/"gait.json"
        path.write_text(text)
        run = subprocess.run([str(Path(bridge).resolve()), "@"+str(path), "--gait"],
                             capture_output=True, text=True)
    require(run.returncode==0, f"Native gait failed: {run.stderr.strip() or run.returncode}")
    reply = json.loads(run.stdout)
    require(reply.get("method")=="gait" and reply.get("schema")==1, "Expected GENESIS gait schema 1")
    return reply


def clips(reply):
    """Convert reply clips to `encode` clips: seconds, metres and unit XYZW quaternions."""
    out = []
    for clip in reply["clips"]:
        times = np.asarray(clip["timesUs"], dtype=float)*1e-6
        require(times.ndim==1 and len(times)>=2 and times[0]==0 and np.all(np.diff(times)>0),
                f'Bad key times in {clip["name"]}')
        moves = {}
        for bone, keys in clip.get("translations", {}).items():
            v = np.asarray(keys, dtype=float)*1e-6
            require(v.shape==(len(times), 3), f"Bad translation keys for {bone}")
            moves[bone] = v
        turns = {}
        for bone, keys in clip.get("rotations", {}).items():
            q = np.asarray(keys, dtype=float)*1e-6
            require(q.shape==(len(times), 4), f"Bad rotation keys for {bone}")
            norm = np.linalg.norm(q, axis=1, keepdims=True)
            require(np.all(abs(norm-1)<.01), f"Rotation keys for {bone} are not unit quaternions")
            turns[bone] = q/norm
        out.append(dict(name=clip["name"], loop=bool(clip.get("loop", True)), times=times,
                        translations=moves, rotations=turns))
    return out


def summary(reply):
    """Everything but the keys, for GLB extras."""
    keep = ("pattern", "legCount", "cycleUs", "strideUm", "speedUmPerSecond", "froudePermille",
            "dutyPermille", "reachLimited", "legs", "checks", "gaits")
    info = {key: reply[key] for key in keep if key in reply}
    info["clips"] = [dict(name=c["name"], keys=len(c["timesUs"]), durationUs=c["timesUs"][-1])
                     for c in reply["clips"]]
    return info


def deer_legs():
    """The four leg chains of the deer rig, hip or shoulder to hoof, in footfall order."""
    return [_names(prefix, front) for prefix, front, _ in _CHAINS]
