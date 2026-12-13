"""Exercise the limb geometry and the exported local keys without a renderer."""
import json
from pathlib import Path
import sys
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"examples"))
from fauna_legs import legs, gait_clip, locomotion
from fauna_mesh import Mesh


# Reference shapes and gravity at the last living generation of each population.
FIELDS = ("trunkMm", "depthMm", "widthMm", "legMm", "limbPermille", "webPermille", "gravityMilliG")
SHAPES = {
    "earth": (920, 520, 400, 811, 1000, 0, 1000),
    "superEarth": (946, 663, 528, 597, 1680, 0, 2000),
    "ocean": (1081, 460, 430, 471, 1220, 1000, 1000),
    "redStar": (851, 479, 363, 810, 910, 0, 1000),
    "locked": (760, 582, 458, 531, 1267, 0, 1000),
    "alteredAir": (1025, 516, 396, 999, 931, 0, 1000),
}


def check_walk(traits, joints):
    info = locomotion(traits, joints)
    json.dumps(info, allow_nan=False)
    times, translations, rotations = gait_clip(traits, joints)
    assert not translations and len(rotations)==20
    assert times[0]==0 and times[-1]==info["cycleSeconds"] and np.all(np.diff(times)>0)
    assert info["maxLengthErrorMm"]<1e-6 and info["maxStanceErrorMm"]<1e-6
    assert info["minContacts"]==3 and info["stanceFraction"]==.75
    assert abs(info["peakEqualShareNPerKg"]*3-9.81*traits["gravityMilliG"]/1000)<1e-8
    # Forward kinematics on actual local quaternions, at exported float precision.
    # A complex number represents XY, the hinge plane. Z remains fixed.
    frame = {"chest": (0j, 1, 0j), "pelvis": (0j, 1, 0j)}
    contacts = np.zeros(len(times), dtype=int)
    midway = frame.copy()
    for name, parent, (x, y, _) in joints:
        rest = complex(x,y)
        prev, basis, point = frame[parent]
        q = rotations[name].astype(np.float32).astype(float)
        assert np.array_equal(q[0], q[-1]) and not q[:, :2].any()
        assert np.max(abs(np.linalg.norm(q, axis=1)-1))<1e-6
        assert np.min(np.sum(q[:-1]*q[1:], axis=1))>0
        assert np.max(abs(2*np.arctan2(q[:, 2], q[:, 3])))<np.deg2rad(50)
        turn = (q[:, 3]+1j*q[:, 2])**2
        turn /= abs(turn)
        pivot = point+basis*(rest-prev)
        assert np.max(abs(abs(pivot-point)-abs(rest-prev)))<1e-7
        frame[name] = rest, basis*turn, pivot
        # At the midpoint SLERP is the normalized sum for these unit
        # quaternions on the same hemisphere.
        old, middle_basis, middle_point = midway[parent]
        half = q[:-1]+q[1:]
        half_turn = (half[:, 3]+1j*half[:, 2])**2
        middle = middle_point+middle_basis*(rest-old)
        midway[name] = rest, middle_basis*half_turn/abs(half_turn), middle
        if name.endswith("_hoof"):
            h = pivot.imag-y
            stance = abs(h)<1e-6
            assert h.min()>-1e-6 and h.max()>.09*traits["legMm"]/1000
            assert np.sum(stance[:-1])==int((len(times)-1)*info["stanceFraction"])+1
            contacts += stance
            planted = stance[:-1] & stance[1:]
            world = pivot.real*1000+times*info["speedMmPerSecond"]
            assert np.max(abs(np.diff(world)[planted]))<1e-3
            expected = (pivot[:-1]+pivot[1:])/2
            assert np.max(abs(middle[planted]-expected[planted]))<1e-5
            assert (middle.imag-y).min()>-1e-5
    assert contacts.min()==3 and contacts.max()==4
    return frame


def check_shape(traits):
    mesh = Mesh()
    joints = legs(mesh, traits)
    frame = check_walk(traits, joints)
    bones = {name:i for i, name in enumerate(frame)}
    assert len(bones)==22
    names = list(frame)
    for material in mesh.parts:
        p, n, uv, faces, ids, weights = mesh.surface(material, bones)
        assert p[:, 1].min()>=0 and np.isfinite(uv).all()
        assert np.allclose(np.linalg.norm(n, axis=1), 1)
        assert weights.min()>=0 and np.allclose(weights.sum(axis=1), 1)
        a,b,c = p.astype(np.float32)[faces].transpose(1,0,2)
        assert np.min(np.linalg.norm(np.cross(b-a,c-a), axis=1))>0
        if material=="hoof":
            # Transform all horn surfaces, including accessory claws. Check both
            # contact count and clearance, independently of the pivot trajectories.
            assert np.all(weights[:, 0]==1)
            tips = set()
            contacts = []
            for index in np.unique(ids[:, 0]):
                name = names[index]
                rest, basis, pivot = frame[name]
                x,y,_ = p[ids[:, 0]==index].T
                lowest = (pivot[:, None]+basis[:, None]*(x+1j*y-rest)).imag.min(axis=1)
                assert lowest.min()>-1e-6
                if name.endswith("_hoof"):
                    tips.add(name)
                    assert y.min()==0
                    contacts.append(abs(lowest)<1e-6)
            assert len(tips)==4 and np.sum(contacts,axis=0).min()==3
    soles = [part for part in mesh.parts["hoof"] if part[0][:,1].min()==0]
    assert len(soles)==(12 if traits["webPermille"]>500 else 8)
    return sum(len(rows) for rows in mesh.parts.values())


if __name__=="__main__":
    for key, shape in SHAPES.items():
        count = check_shape(dict(zip(FIELDS, shape)))
        print(key, count, "surfaces checked")
