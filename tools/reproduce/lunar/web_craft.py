"""Static lazy-loadable lunar hardware. The separate Apollo LM is unchanged."""
# GPU-TWIN: exempt — offline asset conversion and validation only.
from io import BytesIO
import os
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory

import numpy as np
from PIL import Image

from geometry import check, pack, require

HERE = Path(__file__).resolve().parent
FOIL = HERE.parents[2] / "docs/lunar/craft/foil"


def _maps(path):
    """Reuse the native colour, tangent-normal and glTF G/B response maps."""
    with path.open("rb") as source:
        for i in range(3):
            width, height = struct.unpack("<II", source.read(8))
            raw = source.read(width * height * 4)
            image = Image.frombytes("RGBA", (width, height), raw).convert("RGB")
            side = 192 if path.stem == "0" else 96
            image = image.resize((side, side), Image.Resampling.LANCZOS)
            jpeg = BytesIO()
            image.save(jpeg, format="JPEG", quality=86 if i == 1 else 82,
                       optimize=True, subsampling=0)
            yield jpeg.getvalue()


def _model(path, maps):
    data = bytearray()
    primitives = []
    doc = dict(asset=dict(version="2.0", generator="GENESIS lunar hardware"),
               scene=0, scenes=[dict(nodes=[0])], nodes=[dict(name=path.stem, mesh=0)],
               meshes=[dict(primitives=primitives)], materials=[], images=[], textures=[],
               samplers=[dict(wrapS=10497, wrapT=10497, minFilter=9987, magFilter=9729)],
               accessors=[], bufferViews=[])

    def view(payload, **fields):
        data.extend(bytes(-len(data) % 4))
        doc["bufferViews"].append(dict(buffer=0, byteOffset=len(data), byteLength=len(payload), **fields))
        data.extend(payload)
        return len(doc["bufferViews"]) - 1

    def accessor(values, shape, **fields):
        indices = shape == "SCALAR"
        ref = view(values.tobytes(), target=34963 if indices else 34962)
        doc["accessors"].append(dict(bufferView=ref, componentType=5123 if indices else 5126,
                                     count=len(values), type=shape, **fields))
        return len(doc["accessors"]) - 1

    textures = {}
    with path.open("rb") as stream:
        count, = struct.unpack("<I", stream.read(4))
        for _ in range(count):
            finish, nv, ni, *tint = struct.unpack("<III4f", stream.read(28))
            vertices = np.fromfile(stream, dtype="<f4", count=nv*12).reshape(nv, 12)
            indices = np.fromfile(stream, dtype="<u4", count=ni)
            require(nv and ni and ni % 3 == 0 and len(indices) == ni and indices.max() < nv,
                    "Invalid craft topology")
            # Weld only identical complete vertices, keeping hard edges and UV seams.
            vertices, inverse = np.unique(vertices, axis=0, return_inverse=True)
            require(len(vertices) < 65536, "Craft primitive exceeds 16-bit indices")
            triangles = inverse.reshape(-1)[indices].astype("<u2")
            positions = vertices[:, :3]
            if path.stem == "impact":
                radius = np.hypot(positions[:, 0], positions[:, 2])
                require(radius.min() > 1.94 and radius.max() < 3.7, "Debris outside support annulus")
            attributes = dict(POSITION=accessor(positions, "VEC3", min=positions.min(0).tolist(),
                                                max=positions.max(0).tolist()),
                              NORMAL=accessor(vertices[:, 3:6], "VEC3"),
                              TANGENT=accessor(vertices[:, 6:10], "VEC4"),
                              TEXCOORD_0=accessor(vertices[:, 10:12], "VEC2"))
            if finish not in textures:
                textures[finish] = len(doc["images"])
                for jpeg in maps[finish]:
                    doc["textures"].append(dict(source=len(doc["images"]), sampler=0))
                    doc["images"].append(dict(bufferView=view(jpeg), mimeType="image/jpeg"))
            start = textures[finish]
            pbr = dict(baseColorFactor=tint, baseColorTexture=dict(index=start),
                       metallicFactor=1, roughnessFactor=1, metallicRoughnessTexture=dict(index=start+2))
            primitives.append(dict(attributes=attributes, indices=accessor(triangles, "SCALAR"),
                                   material=len(doc["materials"])))
            doc["materials"].append(dict(pbrMetallicRoughness=pbr, doubleSided=True,
                                         normalTexture=dict(index=start+1)))
        require(count and not stream.read(1), "Invalid craft payload")
    doc["buffers"] = [dict(byteLength=len(data))]
    blob = pack(doc, data)
    check(blob)
    return blob


def export_craft(output_dir):
    """Build the native mesh converter in an isolated host scratch directory."""
    engine = Path(os.environ["AIVERSE_ROOT"]).resolve()
    root = Path(os.environ["BUILD_ROOT"]).resolve()
    output_dir = Path(output_dir)
    with TemporaryDirectory(prefix="lunar-hardware-", dir=root) as scratch:
        tmp = Path(scratch)
        exe = tmp / "export"
        subprocess.run([os.environ.get("HOST_CXX", "c++"), "-std=c++20", "-O2",
                        "-I", str(engine), str(HERE / "WebCraftExport.cpp"),
                        str(engine / "engine/game/gen/GenNoise.cpp"), "-o", str(exe)], check=True)
        subprocess.run([str(exe), str(tmp), str(FOIL)], check=True)
        maps = {int(p.stem): tuple(_maps(p)) for p in tmp.glob("*.maps")}
        models = sorted(tmp.glob("*.mesh"))
        require(len(models) == 17 and not (tmp / "lm.mesh").exists(), "Incomplete lunar hardware")
        for model in models:
            (output_dir / (model.stem + ".glb")).write_bytes(_model(model, maps))
