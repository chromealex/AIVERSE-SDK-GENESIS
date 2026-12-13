"""Run independent owner checks and fail on unrelated rejections."""
from hashlib import sha256
from math import hypot
from struct import pack_into, unpack_from

import morphospace_detail as detail
import morphospace_geometry as geometry
import morphospace_smooth as smooth
from morphospace import mesh
import fixture_encoder as glb
from negative import cases, fixture, plan


def require(ok, label):
    if not ok:
        raise AssertionError(label)


def verdict(fn, args, expected):
    try:
        fn(*args)
    except ValueError as exc:
        if expected and str(exc).startswith(expected):
            return str(exc)
        raise
    require(not expected, "missed "+expected)
    return "pass"


def inspect_case(name, data, source, audit):
    args = data, source, audit
    geometry.validate(data)
    topology = "pass"
    detail_error = {"lost":"missing part a1", "swapped":"missing section a0@"}.get(name,"")
    result = verdict(detail.validate, args, detail_error)
    measured = smooth.measure_glb(data)
    expected = {"shared_normal":["fan_normal"],"normal":["fan_normal"], "stairs":["face_angle","staircase"],
                "turned":["face_angle"], "seam":["seam_normal"]}.get(name,[])
    require(measured["errors"] == expected, name+str(measured["errors"]))
    verdict(smooth.validate, args, "smoothness " if expected else "")
    require(len(set(measured["staircase"])) == (4 if name=="stairs" else 0), name)
    require(not measured["bad_lengths"], "unit length")
    combined = "not-run"
    if expected or detail_error:
        reason = "missing part patch" if name=="lost" else detail_error or "smoothness "
        combined = verdict(geometry.validate_q1,(*args,4096),reason)
        require(all(e in combined for e in expected), "wrong aggregate reason")
    print(name, topology, combined, result, "+".join(expected) or "pass", len(measured["staircase"]),
          "%.6f"%measured["max_normal_deg"], "%.6f"%measured["max_seam_deg"],
          sha256(data).hexdigest(), sep=";")
    return measured


def shared():
    # Real C23 single-part surface, synthetic input and trivial bind.
    source = dict(parts=plan()["parts"][:1])
    surf = mesh.build(source)
    n = len(surf["positions"])
    skin = dict(bones=[dict(parent=-1,translation=[0]*3,
                            inverseBind=[int(i%5==0) for i in range(16)])],
                joints=[[0]*4]*n,weights=[[1,0,0,0]]*n)
    data = glb.export(surf, skin)
    audit = detail.bind(data,source,surf)
    inspect_case("shared",data,source,audit)
    # Patch one NORMAL triple directly in the GLB and refresh its binding.
    doc, read = geometry.decode(data)
    idx = doc["meshes"][0]["primitives"][0]["attributes"]["NORMAL"]
    view = doc["bufferViews"][doc["accessors"][idx]["bufferView"]]
    start = 28+unpack_from("<I",data,12)[0]+view["byteOffset"]
    x,y,z = read(idx,"VEC3")[0]
    tangent = (-y,x,0) if abs(z)<.9 else (0,-z,y)
    v = [a+.25*b/hypot(*tangent) for a,b in zip((x,y,z),tangent)]
    damaged = bytearray(data)
    pack_into("<3f",damaged,start,*(a/hypot(*v) for a in v))
    damaged = bytes(damaged)
    inspect_case("shared_normal",damaged,source,detail.bind(damaged,source,surf))


def main():
    print("case;topology;aggregate;detail;smooth;witness;fan_deg;seam_deg;sha256")
    records = {name:(data,p,a) for name,data,p,a in cases()}
    clean,p,a = records["clean"]
    require(records["swapped"][0]==clean and records["swapped"][2]["faceParts"]!=a["faceParts"],
            "map-only mutation")
    require(all(row[1]==p for row in records.values()),"changed input")
    results = {name:inspect_case(name,*args) for name,args in records.items()}
    require(results["stairs"]["above_30"]==results["turned"]["above_30"]>0,"angle control")
    for case in ("split","seam"):
        inspect_case(*fixture(case))
    shared()
    geometry.negative_controls((*records["stairs"],4096),(*records["lost"],4096))


if __name__ == "__main__":
    main()
