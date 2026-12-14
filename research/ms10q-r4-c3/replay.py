"""R4 embedded replay observer. Records stay in memory."""
import struct
import morphospace_materials as gate
from morphospace import textures


def layers(raw, audit):
    """Diagnostic decomposition only. Use inspect for acceptance."""
    doc, _ = gate.decode(raw)
    binary = raw[28+struct.unpack_from("<I",raw,12)[0]:]
    records, _ = gate.materials(doc,binary)
    attrs = doc["meshes"][0]["primitives"][0]["attributes"]

    def attribute(name):
        acc = doc["accessors"][attrs[name]]
        view = doc["bufferViews"][acc["bufferView"]]
        start = view.get("byteOffset",0)+acc.get("byteOffset",0)
        width = 8 if name == "TEXCOORD_0" else 16
        stride = view.get("byteStride",width)
        if stride == width:
            return binary[start:start+width*acc["count"]]
        return b"".join(binary[i:i+width] for i in range(start,start+stride*acc["count"],stride))

    channels = ("baseColorTexture","metallicRoughnessTexture","normalTexture")
    gate.require("TANGENT" in attrs and all("normalTexture" in r for r in records),
                 "missing tangent or normal map")
    return dict(png=tuple(tuple(r[k] for k in channels) for r in records),
                uv=(attribute("TEXCOORD_0"),attribute("TANGENT")),
                pbr=(doc["materials"],doc["textures"],doc.get("samplers",[]),
                     audit["faceMaterials"],audit["faceParts"]),glb=raw)


def inspect(raw, plan, audit, seed):
    expected = gate.expectations(plan,seed,textures.build)
    gate.validate(raw,plan,audit,expected=expected)
    return layers(raw,audit)


def compare(left,right):
    return {k:left[k]==right[k] for k in ("png","uv","pbr","glb")}
