"""Corrupt copies of a real reference export, never the canonical bytes."""
from pathlib import Path
import struct
import json
from morphospace_geometry import validate


def reject(label,data):
    try:
        validate(data)
    except ValueError as exc:
        print(label,str(exc))
        return
    raise AssertionError(label)


if __name__=="__main__":
    raw=(Path(__file__).parent/"results/glb/serpent.glb").read_bytes()
    validate(raw)
    reject("truncated",raw[:-1])
    n,=struct.unpack_from("<I",raw,12)
    doc=json.loads(raw[20:20+n])
    prim=doc["meshes"][0]["primitives"][0]

    def patch(index, fmt, *values):
        a=doc["accessors"][index]
        view=doc["bufferViews"][a["bufferView"]]
        start=28+n+view.get("byteOffset",0)+a.get("byteOffset",0)
        data=bytearray(raw)
        struct.pack_into("<"+fmt,data,start,*values)
        return bytes(data)

    for label,fmt,values in [("NORMAL","fff",(0,0,0)),("POSITION","f",(float("nan"),)),
                            ("JOINTS_0","H",(65535,)),("WEIGHTS_0","ffff",(0,0,0,0))]:
        reject(label,patch(prim["attributes"][label],fmt,*values))
    reject("inverseBind",patch(doc["skins"][0]["inverseBindMatrices"],"f",0.))
    reject("degenerate",patch(prim["indices"],"III",0,0,0))
    reject("index",patch(prim["indices"],"I",0xffffffff))
