"""Build metric, self-contained Moon and Copernicus GLBs from measured maps."""
# GPU-TWIN: exempt — optional offline asset conversion.
import argparse
from io import BytesIO
from pathlib import Path
import sys

import numpy as np
from PIL import Image

from sldem import digest

# Reuse the SDK packer and structural validator for the actual exported bytes.
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "examples"))
from bake import pack, require, unpack
from gltf_check import check

RADIUS = 1737400.
LAT, LON, SPAN = 9.62, -20.08, 6.
SIZE = 640
PATCH = 512
LOLA_SHA = "0f40bce8b42864deddb6943a38474879e691d5b20647aa5e54c2612b23106499"
SLDEM_SHA = "b3ca6aac6a84fc0d8439337b5a9d1d8840c929b99836e84ebf9a2a7362555024"


def reference(u, v, globe):
    """Radial normal and unit vector to the east, in the chosen frame."""
    lon = np.radians(360*u-180 if globe else SPAN*(u-.5))
    lat = np.radians(90-180*v if globe else LAT+SPAN*(.5-v))
    sl, cl, sp, cp = np.sin(lon), np.cos(lon), np.sin(lat), np.cos(lat)
    if globe:
        n = np.stack((cl*cp, sp, -sl*cp), axis=-1)
        east = np.stack((-sl, np.zeros_like(sl), -cl), axis=-1)
    else:
        s, c = np.sin(np.radians(LAT)), np.cos(np.radians(LAT))
        # Rigid east, up, south frame at the centre, preserving curvature.
        n = np.stack((sl*cp, c*cl*cp+s*sp, s*cl*cp-c*sp), axis=-1)
        east = np.stack((cl, -c*sl, -s*sl), axis=-1)
    return n, east


def globe_heights(data):
    path = data / "ldem_64_uint.tif"
    require(digest(path) == LOLA_SHA, "unexpected LOLA DEM")
    limit = Image.MAX_IMAGE_PIXELS
    block = 23040 // SIZE
    require(block*SIZE == 23040 and block % 2 == 0, "integer area filter")
    grid = np.empty((SIZE//2+1, SIZE+1))
    try:
        Image.MAX_IMAGE_PIXELS = 23040 * 11520
        with Image.open(path) as im:
            require(im.size == (23040, 11520) and im.mode == "I;16", "LOLA format")
            # Mean radial samples over a cell centred at each vertex.
            # Both seam copies and all pole copies have exactly equal heights.
            for j in range(len(grid)):
                lo, hi = max(0, j*block-block//2), min(11520, j*block+block//2)
                strip = np.asarray(im.crop((0, lo, 23040, hi)))
                if j == 0 or j == len(grid)-1:
                    grid[j] = strip.mean()
                else:
                    strip = np.roll(strip, block//2, axis=1)
                    grid[j, :-1] = strip.reshape(block, SIZE, block).mean(axis=(0, 2))
                    grid[j, -1] = grid[j, 0]
    finally:
        Image.MAX_IMAGE_PIXELS = limit
    return (grid-20000)*.5


def crater_data(data):
    path = data / "copernicus.f32"
    require(digest(path) == SLDEM_SHA, "unexpected SLDEM2015 crop")
    raster = np.memmap(path, mode="r", dtype="<f4", shape=(7168, 8192))
    n = int(SPAN*512)
    # The source raster covers -28..-12 E, +16..+2 N. Resample exactly
    # onto a 6 degree crop, including a halo for the edge normals.
    x = (LON-SPAN/2+28)*512
    y = (16-LAT-SPAN/2)*512
    margin = 8
    raw = Image.fromarray(raster[int(y)-margin:int(y)+n+margin,
                                 int(x)-margin:int(x)+n+margin])
    x, y = x % 1+margin, y % 1+margin
    aligned = raw.resize((n+8, n+8), Image.Resampling.BILINEAR,
                         box=(x-4, y-4, x+n+4, y+n+4))
    # Average 6x6 native cells centred on each vertex, including all borders.
    require(PATCH*6 == n, "patch sampling")
    heights = np.asarray(aligned)[1:-1, 1:-1].reshape(PATCH+1, 6, PATCH+1, 6).mean(axis=(1, 3))
    # Independent high-frequency normals on a 1536-square, 2x2 filtered grid.
    z = np.asarray(aligned).reshape(n//2+4, 2, n//2+4, 2).mean(axis=(1, 3))
    phi = np.radians(LAT+SPAN/2-(np.arange(n//2, dtype=np.float32)+.5)/256)
    arc = (RADIUS+z[2:-2, 2:-2])*np.radians(np.float32(1/256))
    sx = (z[2:-2, 3:-1]-z[2:-2, 1:-3])/(2*arc*np.cos(phi[:, None]))
    sy = (z[3:-1, 2:-2]-z[1:-3, 2:-2])/(2*arc)
    # +X east, +Y north, +Z radial. Raster rows increase toward the south.
    normals = np.stack((-sx, sy, np.ones_like(sx)), axis=2)
    normals /= np.linalg.norm(normals, axis=2, keepdims=True)
    pixels = np.rint(127.5*(1+normals)).astype(np.uint8)
    png = BytesIO()
    Image.fromarray(pixels).save(png, "PNG", compress_level=7)
    return heights, png.getvalue()


def mesh(height, globe):
    ny, nx = np.subtract(height.shape, 1)
    rows = np.arange(1, ny) if globe else np.arange(ny+1)
    u, v = np.meshgrid(np.arange(nx+1)/nx, rows/ny)
    uv = np.column_stack((u.ravel(), v.ravel()))
    h = height[rows].ravel()
    ids = np.arange(len(uv), dtype=np.uint32).reshape(u.shape)
    a, b = ids[:-1, :-1].ravel(), ids[1:, :-1].ravel()
    faces = [np.column_stack((a, b, a+1)), np.column_stack((a+1, b, b+1))]
    if globe:
        # A fan with a distinct midpoint U per wedge. No collapsed quad.
        n = len(uv)
        centres = (np.arange(nx)+.5)/nx
        north = np.arange(n, n+nx, dtype=np.uint32)
        south = north+nx
        faces.extend((np.column_stack((north, ids[0, :-1], ids[0, 1:])),
                      np.column_stack((south, ids[-1, 1:], ids[-1, :-1]))))
        uv = np.vstack((uv, np.column_stack((centres, np.zeros(nx))),
                        np.column_stack((centres, np.ones(nx)))))
        h = np.concatenate((h, np.full(nx, height[0, 0]), np.full(nx, height[-1, 0])))
    # Canonicalize longitude at the meridian, before trigonometry.
    u = np.where(uv[:, 0] == 1, 0., uv[:, 0]) if globe else uv[:, 0]
    normal, east = reference(u, uv[:, 1], globe)
    if globe:
        normal[north], normal[south] = [0, 1, 0], [0, -1, 0]
    position = normal*(RADIUS+h[:, None])
    if not globe:
        position[:, 1] -= RADIUS
    tangent = np.column_stack((east, np.ones(len(uv))))
    return position, normal, tangent, uv, np.vstack(faces)


def encode(height, colour, normal_map, globe):
    pos, normal, tangent, uv, faces = mesh(height, globe)
    data, views, accessors = bytearray(), [], []

    def store(blob, target=None):
        data.extend(bytes(-len(data) % 4))
        view = dict(buffer=0, byteOffset=len(data), byteLength=len(blob))
        if target:
            view["target"] = target
        views.append(view)
        data.extend(blob)
        return len(views)-1

    def attribute(values, kind, bounded=False):
        idx = kind == "SCALAR"
        values = values.astype("<u4" if idx else "<f4")
        acc = dict(bufferView=store(values.tobytes(), 34963 if idx else 34962),
                   componentType=5125 if idx else 5126, count=len(values), type=kind)
        if bounded:
            acc.update(min=values.min(axis=0).tolist(), max=values.max(axis=0).tolist())
        accessors.append(acc)
        return len(accessors)-1

    attrs = dict(POSITION=attribute(pos, "VEC3", True), NORMAL=attribute(normal, "VEC3"),
                 TANGENT=attribute(tangent, "VEC4"), TEXCOORD_0=attribute(uv, "VEC2"))
    primitive = dict(attributes=attrs, indices=attribute(faces.ravel(), "SCALAR"), material=0)
    images = [dict(bufferView=store(colour), mimeType="image/jpeg" if globe else "image/png"),
              dict(bufferView=store(normal_map), mimeType="image/png")]
    pbr = dict(baseColorTexture=dict(index=0), metallicFactor=0, roughnessFactor=.95)
    material = dict(name="Lunar regolith", pbrMetallicRoughness=pbr, normalTexture=dict(index=1))
    name = "Moon" if globe else "Copernicus"
    info = dict(referenceRadiusM=RADIUS, verticalScale=1, heightSource="LOLA" if globe else "SLDEM2015")
    if not globe:
        info.update(centreLonE=LON, centreLatN=LAT, spanDeg=SPAN, frame="east up south")
    doc = dict(asset=dict(version="2.0", generator="GENESIS lunar V1",
                          copyright="NASA/GSFC/ASU, LRO LOLA, JAXA/SELENE"),
               scene=0, scenes=[dict(nodes=[0])], nodes=[dict(name=name, mesh=0)],
               meshes=[dict(name=name, primitives=[primitive], extras=info)],
               materials=[material], images=images,
               textures=[dict(source=i, sampler=0) for i in range(2)],
               samplers=[dict(wrapS=10497 if globe else 33071, wrapT=33071)],
               accessors=accessors, bufferViews=views, buffers=[dict(byteLength=len(data))])
    return pack(doc, data)


def verify(blob, globe):
    """Check indexed geometry, material references and orientation after packing."""
    report = check(blob)
    doc, data = unpack(blob)
    primitive = doc["meshes"][0]["primitives"][0]

    def read(index, width, dtype="<f4"):
        acc = doc["accessors"][index]
        view = doc["bufferViews"][acc["bufferView"]]
        return np.frombuffer(data, dtype, acc["count"]*width, view["byteOffset"]).reshape(-1, width)

    attrs = primitive["attributes"]
    pos = read(attrs["POSITION"], 3).astype(float)
    n = read(attrs["NORMAL"], 3)
    t = read(attrs["TANGENT"], 4)
    uv = read(attrs["TEXCOORD_0"], 2)
    tri = read(primitive["indices"], 1, "<u4").reshape(-1, 3)
    require(np.all((uv >= 0) & (uv <= 1)) and np.all(t[:, 3] == 1), "UV and tangent sign")
    require(np.allclose(np.linalg.norm(t[:, :3], axis=1), 1, atol=1e-6) and
            np.max(np.abs(np.sum(n*t[:, :3], axis=1))) < 1e-6, "tangent basis")
    require(np.bincount(tri.ravel(), minlength=len(pos)).min() > 0, "orphan vertex")
    a, b, c = pos[tri[:, 0]], pos[tri[:, 1]], pos[tri[:, 2]]
    require(np.all(np.sum(np.cross(b-a, c-a)*n[tri[:, 0]], axis=1) > 0),
            "collapsed or inward triangle")
    require(np.ptp(uv[tri, 0], axis=1).max() < .01, "wrapped U inside a triangle")
    if globe:
        west, east = uv[:, 0] == 0, uv[:, 0] == 1
        for seq in (pos, n, t):
            require(np.array_equal(seq[west], seq[east]), "open meridian")
        for pole in (0, 1):
            points = pos[uv[:, 1] == pole]
            require(len(points) == SIZE and np.array_equal(points.min(0), points.max(0)), "pole gap")
        require(len(tri) == SIZE*(SIZE-2), "globe fan count")
    else:
        pos[:, 1] += RADIUS
        require(len(tri) == PATCH*PATCH*2, "patch triangle count")
    heights = np.linalg.norm(pos, axis=1)-RADIUS
    require(heights.min() > -12000 and heights.max() < 12000, "lunar units")
    require(np.max(np.abs(pos/(RADIUS+heights[:, None])-n)) < 1e-6, "radial basis")
    # Reconstruct the mapping on the exported topology, including tangent sign.
    basis, eastward = reference(uv[:, 0].astype(float), uv[:, 1].astype(float), globe)
    require(np.max(np.abs(basis-n)) < 1e-6 and np.max(np.abs(t[:, :3]-eastward)) < 1e-6,
            "UV orientation")
    mat = doc["materials"][primitive["material"]]
    require(mat["pbrMetallicRoughness"]["metallicFactor"] == 0 and
            mat["pbrMetallicRoughness"]["roughnessFactor"] == .95, "regolith material")
    require("uri" not in doc["buffers"][0], "external model buffer")
    for i, binding in enumerate((mat["pbrMetallicRoughness"]["baseColorTexture"], mat["normalTexture"])):
        tex = doc["textures"][binding["index"]]
        sampler = doc["samplers"][tex["sampler"]]
        require(sampler["wrapS"] == (10497 if globe else 33071) and
                sampler["wrapT"] == 33071, "map wrap mode")
        img = doc["images"][tex["source"]]
        require("uri" not in img, "external texture")
        view = doc["bufferViews"][img["bufferView"]]
        start = view["byteOffset"]
        with Image.open(BytesIO(data[start:start+view["byteLength"]])) as image:
            expected = ((4096, 2048), (2048, 1024)) if globe else ((456, 456), (1536, 1536))
            require(image.mode == "RGB" and image.size == expected[i] and
                    image.get_format_mimetype() == img["mimeType"], "material texture")
            if i:
                require(image.getextrema()[2][0] >= 128, "back-facing normal map")
                # Positive R tilts east on an eastward-downhill slope. Positive
                # G tilts north on a southward-uphill slope. Detail maps and
                # displaced vertices have different bandwidths.
                res = SIZE if globe else PATCH
                rows = res//2-1 if globe else res+1
                count = rows*(res+1)
                dz_s, dz_e = np.gradient(heights[:count].reshape(rows, res+1))
                xy = np.minimum((uv[:count]*image.size).astype(int), np.array(image.size)-1)
                rg = np.asarray(image)[xy[:, 1], xy[:, 0]].astype(float)-127.5
                require(np.corrcoef(-dz_e.ravel(), rg[:, 0])[0, 1] > .4 and
                        np.corrcoef(dz_s.ravel(), rg[:, 1])[0, 1] > .4,
                        "normal map disagrees with terrain slopes")
            image.load()
    return report["vertices"], len(tri), float(heights.min()), float(heights.max())


def build(data, out, verify_only=False):
    out.mkdir(parents=True, exist_ok=True)
    for globe in (True, False):
        target = out / ("moon.glb" if globe else "copernicus.glb")
        if verify_only:
            blob = target.read_bytes()
        elif globe:
            height = globe_heights(data)
            normal = (data / "normal-2k.png").read_bytes()
            colour = (data / "albedo-4k.jpg").read_bytes()
            blob = encode(height, colour, normal, globe)
        else:
            height, normal = crater_data(data)
            colour = (data / "copernicus-albedo.png").read_bytes()
            blob = encode(height, colour, normal, globe)
        result = verify(blob, globe)
        require(len(blob) < 25000000, "portable GLB size exceeded")
        if not verify_only:
            target.write_bytes(blob)
        print(target.name, len(blob), *result, digest(target))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path)
    parser.add_argument("--verify", action="store_true", help="check the two existing GLBs only")
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    if not args.verify and not args.data:
        parser.error("--data is required to build the models")
    build(args.data, args.out, args.verify)
