"""Pack the web demo from checked-in data. Requires numpy, Pillow and ffmpeg.

python3 tools/reproduce/lunar/web_assets.py --out "$BUILD_ROOT/lunar-web-assets"
"""
# GPU-TWIN: exempt — offline asset conversion only.
import argparse
from io import BytesIO
from pathlib import Path
import subprocess

import numpy as np
from PIL import Image

from geometry import SIZE, PATCH, mesh, pack, require, unpack, check

SOURCE = Path(__file__).resolve().parents[3] / "docs/lunar"


def jpeg(data, width, height):
    blob = subprocess.run([
        "ffmpeg", "-v", "error", "-nostdin", "-i", "pipe:0",
        "-vf", f"scale={width}:{height}:flags=lanczos", "-frames:v", "1",
        "-c:v", "mjpeg", "-pix_fmt", "yuvj444p", "-q:v", "4", "-threads", "1",
        "-f", "image2pipe", "pipe:1"
    ], input=data, stdout=subprocess.PIPE, check=True).stdout
    with Image.open(BytesIO(blob)) as image:
        require(image.size == (width, height) and image.format == "JPEG", "Invalid transcoded map")
        image.verify()
    return blob


def compressed(image, quality):
    buf = BytesIO()
    Image.fromarray(np.uint8(np.clip(image+.5, 0, 255))).save(
        buf, "JPEG", quality=quality, subsampling=0, optimize=True)
    return buf.getvalue()


def placard(blob):
    # Replace the uniform yellow surround, preserving the original lettering
    # and flag from the two NASA decal images, including antialiased edges.
    with Image.open(BytesIO(blob)) as source:
        rgb = np.asarray(source.convert("RGB"), dtype=float)
    mask = np.all(rgb == (196, 135, 14), axis=2)
    require(mask.mean()>.5, "Unexpected LM placard background")
    # Keep the placard on wrinkled insulation instead of a flat backing.
    with Image.open(SOURCE/"craft/foil/folds.png") as im:
        fold = np.asarray(im.convert("L").resize((rgb.shape[1], rgb.shape[0]),
                                                 Image.Resampling.LANCZOS), dtype=float)
    gold = np.clip(48+fold*1.03, 0, 255)
    rgb[mask] = gold[mask, None]*[1., .57, .31]
    return compressed(np.asarray(Image.fromarray(np.uint8(rgb)).resize(
        (512, 512), Image.Resampling.LANCZOS)), 90)


def support_map():
    # Brushed sleeves with dark bands around the struts. Positions are
    # charted below, since the source has collapsed UVs on several rails.
    y, x = np.indices((256, 256))
    rng = np.random.default_rng(11)
    value = 182+7*np.sin(.0982*x)+rng.normal(0, 6, x.shape)+rng.normal(0, 8, (1, 256))
    value[(y<14) | ((y>20) & (y<25)) | ((y>167) & (y<179))] *= .46
    value[(y>=14) & (y<=16)] += 42
    return compressed(value, 80)


def blanket_maps():
    # The same source scans as FoilLoad.h, filtered offline for the 1.44 m tile.
    def scan(name, mode="L"):
        with Image.open(SOURCE/"craft/foil"/(name+".png")) as im:
            small = im.convert(mode).resize((512, 512), Image.Resampling.LANCZOS)
            return np.asarray(small, dtype=np.float32)/255

    fold = scan("folds")
    colour = .26*scan("foil_color")+.40+.42*fold
    rough = .09+.52*scan("foil_rough")+.07*(1-fold)
    metal = .48+.43*scan("foil_metal")
    xy = (2*scan("foil_normal", "RGB")[:, :, :2]-1)*.92
    for axis in (0, 1):
        xy[:, :, 1-axis] += .42*(np.roll(fold, 1, axis)-np.roll(fold, -1, axis))
    normal = np.dstack((xy, np.ones_like(fold)))
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    mr = np.dstack((np.ones_like(rough), rough, metal))
    for pixels in (colour, .5+.5*normal, mr):
        yield compressed(pixels*255, 78)


def foil_charts(pos, normal, indices):
    # Match Builder::project on every face. Split only where one vertex
    # would need two chart axes. Preserve the sign of mirrored UV frames.
    a, b, c = pos[indices.reshape(-1, 3).T]
    faces = np.cross(b-a, c-a)
    ax, ay, az = np.abs(faces).T
    axis = np.where((ay>=ax) & (ay>=az), 1, np.where(ax>=az, 0, 2))
    keys, remap = np.unique(indices*3+axis.repeat(3), return_inverse=True)
    vertex, axis = keys//3, keys%3
    p, n = pos[vertex], normal[vertex]
    u = np.eye(3)[np.where(axis==0, 2, 0)]
    v = np.eye(3)[np.where(axis==1, 2, 1)]
    uv = np.column_stack(((p*u).sum(axis=1), (p*v).sum(axis=1)))/1.44
    t = np.cross(v, n)
    sign = np.where((t*u).sum(axis=1)<0, -1., 1.)
    length = np.linalg.norm(t, axis=1)
    require(length.min()>1e-6, "Degenerate LM tangent")
    t *= (sign/length)[:, None]
    require(np.max(np.abs((t*n).sum(axis=1)))<1e-5, "LM tangent frame")
    return p, n, uv, np.column_stack((t, sign)), remap


def lander():
    doc, data = unpack((SOURCE/"craft/lm.glb").read_bytes())
    views, acc = doc["bufferViews"], doc["accessors"]
    chunks = [data[v["byteOffset"]:v["byteOffset"]+v["byteLength"]] for v in views]

    def read(index, dtype):
        a = acc[index]
        require(a.get("byteOffset", 0)==0 and "byteStride" not in views[a["bufferView"]],
                "Unexpected LM accessor layout")
        return np.frombuffer(chunks[a["bufferView"]], dtype)

    base = len(doc["textures"])
    for m in (8, 9):
        mat = doc["materials"][m]["pbrMetallicRoughness"]
        mat.update(metallicFactor=.36, roughnessFactor=.54)
        image = doc["images"][doc["textures"][mat["baseColorTexture"]["index"]]["source"]]
        index = image["bufferView"]
        chunks[index] = placard(chunks[index])
        image["mimeType"] = "image/jpeg"
    for blob in (*blanket_maps(), support_map()):
        doc["textures"].append(dict(source=len(doc["images"]), sampler=0))
        doc["images"].append(dict(bufferView=len(chunks), mimeType="image/jpeg"))
        views.append(dict(buffer=0))
        chunks.append(blob)
    tints = {0: [.68, .234, .076, 1.], 6: [.54, .16, .055, 1.]}
    for prim in doc["meshes"][0]["primitives"]:
        idx = acc[prim["indices"]]
        require(idx["componentType"]==5125, "Expected 32-bit LM indices")
        indices = read(prim["indices"], "<u4")
        m = prim["material"]
        if m in (1, 5, 7):
            mat = doc["materials"][m]["pbrMetallicRoughness"]
            mat.update(baseColorFactor=[.93, .95, .99, 1.], baseColorTexture=dict(index=base+3),
                       metallicFactor=.57, roughnessFactor=.36)
            attrs = prim["attributes"]
            x, y, z = read(attrs["POSITION"], "<f4").reshape(-1, 3).T
            uv = np.column_stack(((x-z)/.41, (y+.15*np.hypot(x, z))/.72))
            chunks[acc[attrs["TEXCOORD_0"]]["bufferView"]] = uv.astype("<f4").tobytes()
        if m in tints:
            mat = doc["materials"][m]
            mat["pbrMetallicRoughness"].update(baseColorFactor=tints[m],
                baseColorTexture=dict(index=base), metallicRoughnessTexture=dict(index=base+2),
                metallicFactor=1., roughnessFactor=1.)
            mat["normalTexture"] = dict(index=base+1)
            attrs = prim["attributes"]
            p, n = [read(attrs[k], "<f4").reshape(-1, 3) for k in ("POSITION", "NORMAL")]
            p, n, uv, tangent, indices = foil_charts(p, n, indices)
            attrs["TANGENT"] = len(acc)
            acc.append(dict(bufferView=len(chunks), componentType=5126, type="VEC4"))
            views.append(dict(buffer=0, target=34962))
            chunks.append(b"")
            for key, values in (("POSITION", p), ("NORMAL", n), ("TEXCOORD_0", uv), ("TANGENT", tangent)):
                attr = acc[attrs[key]]
                attr["count"] = len(values)
                chunks[attr["bufferView"]] = values.astype("<f4").tobytes()
        require(indices.max()<65535, "LM primitive exceeds 16-bit index range")
        chunks[idx["bufferView"]] = indices.astype("<u2").tobytes()
        idx["componentType"] = 5123
    payload = bytearray()
    for view, chunk in zip(views, chunks, strict=True):
        payload.extend(bytes(-len(payload) % 4))
        view.update(byteOffset=len(payload), byteLength=len(chunk))
        payload.extend(chunk)
    doc["buffers"][0]["byteLength"] = len(payload)
    return pack(doc, payload)


def landing_maps():
    # A level site needs a level tangent map: the regional Copernicus atlas
    # carries the mean slope of its crater wall. Generate a periodic bed with
    # a shared height profile for colour and normals, as in detail_maps.py.
    n = 1024
    rng = np.random.default_rng(5961)
    grain = rng.standard_normal((n, n))
    freq = np.hypot(np.fft.fftfreq(n)[:, None], np.fft.rfftfreq(n))
    spectrum = np.fft.rfft2(grain)/(.003**2+freq**2)**.82
    bed = np.fft.irfft2(spectrum*np.exp(-(freq/.46)**6))
    bed *= .16/np.std(np.roll(bed, -1, 0)-bed)
    # Patches of compacted fines alternate with rougher ejecta.
    patch = np.fft.irfft2(np.fft.rfft2(grain)*np.exp(-(freq/.006)**2))
    patch = np.clip(.82+.26*patch/patch.std(), .48, 1.35)
    bed *= patch
    # Displace fine pits and their lips across the tile boundary. All
    # dimensions are in texels, one texel represents 5 mm of soil.
    for cx, cy, r in rng.random((155, 3)):
        cx, cy, r = cx*n, cy*n, 3/(.12+.88*r)
        edge = int(np.ceil(1.7*r))
        t = np.arange(-edge, edge+1)
        x, y = np.meshgrid(t+int(cx), t+int(cy))
        d = np.hypot(x-cx+.22*(y-cy), 1.3*(y-cy))/r
        bed[y%n, x%n] += .14*r*(.20*np.exp(-((d-1)/.28)**2)-np.maximum(1-d*d, 0))
    # Clusters of small angular chips with asymmetric facets, visible from
    # a few metres away. Larger, shadow-casting stones are scene geometry.
    chips = np.zeros_like(bed)
    for ox, oy in rng.uniform(0, n, (28, 2)):
        for _ in range(rng.integers(5, 24)):
            cx, cy = rng.normal((ox, oy), 35)
            r = 2+rng.random()**3*10
            a = rng.uniform(-np.pi, np.pi)
            t = np.arange(-int(r)-1, int(r)+2)
            x, y = np.meshgrid(t+int(cx), t+int(cy))
            u = ((x-cx)*np.cos(a)+(y-cy)*np.sin(a))/r
            v = ((y-cy)*np.cos(a)-(x-cx)*np.sin(a))/r
            h = np.clip(1-np.maximum(np.abs(u)+.65*np.abs(v), 1.5*np.abs(v)+.15*u), 0, .74)
            bed[y%n, x%n] += r*h*.84
            chips[y%n, x%n] += h*45
    dx, dz = [.5*(np.roll(bed, 1, ax)-np.roll(bed, -1, ax)) for ax in (1, 0)]
    normal = np.dstack((dx, dz, np.ones_like(dx)))
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    # Cavity darkening, no painted directional light.
    local = sum(np.roll(bed, s, ax) for s in (-4, 4) for ax in (0, 1))*.25
    colour = 206+12*grain+15*bed/bed.std()+21*np.clip(bed-local, -2, .75)+chips
    yield compressed(colour, 76)
    yield compressed(127.5*(1+normal), 79)


def landing(doc):
    # Local presentation terrain, not a measured Apollo DEM. Dense sampling
    # around the pads and a coarser curved apron out to the visible horizon.
    axis = np.sinh(np.linspace(-6.5, 6.5, 169))*2.25
    x, z = np.meshgrid(axis, axis)
    radius = np.hypot(x, z)
    y = -radius**2/(2*1737400)
    for pitch in (2, 8, 32, 128):
        wave = np.sin((x+.4*z)/pitch)*np.cos((z-.6*x)/pitch)
        y += .035*pitch*wave*np.clip((radius-5)/pitch, 0, 1)
    # Vary the grazing-angle silhouette without lifting any pad off the bed.
    rng = np.random.default_rng(5864)
    clear = np.clip((radius-5)/1.5, 0, 1)
    for angle, distance, size in rng.random((105, 3)):
        a, r, width = angle*2*np.pi, 6+12*distance, .45+size**2*1.12
        d = np.hypot(x-r*np.cos(a), z-r*np.sin(a))/width
        y += clear*width*(.046*np.exp(-((d-1)/.32)**2)-.16*np.maximum(1-d*d, 0))
    y += clear*.028*rng.standard_normal(y.shape)*np.clip((20-radius)/12, 0, 1)
    # The spacing of this mesh grows with distance. Sample proportionally
    # broader impact bowls there, with eroded asymmetric rims. As on the
    # native site, attenuate the larger hollows near the level landing area.
    apron = np.clip((radius-14)/8, 0, 1)
    for ring in (16, 32, 64, 128, 256, 512):
        for angle, offset, scale, erosion in rng.random((26, 4)):
            a, r = angle*2*np.pi, ring*(1+offset)
            width = r*(.14+.15*scale)
            u, v = (x-r*np.cos(a))/width, (z-r*np.sin(a))/width
            d = np.hypot(u+.14*v, (.85+.3*erosion)*v)
            rim = (.30+.09*np.sin(4*u+2*v))*np.exp(-((d-1.05)/.29)**2)
            depth = (.17-.07*erosion)*width
            y += apron*depth*(rim-np.maximum(1-d*d, 0))
    require(np.max(np.abs(y[radius<=5]))<.00001, "LM pad clearance")
    dz, dx = np.gradient(y, axis, axis)

    def unit(v):
        return v/np.linalg.norm(v, axis=1, keepdims=True)

    def attr(*arrays):
        return np.stack(arrays, axis=-1).reshape(-1, len(arrays))

    ones = np.ones_like(y)
    pos = attr(x, y, z)
    normal = unit(attr(-dx, ones, -dz))
    tangent = np.column_stack((unit(attr(ones, dx, ones*0)), -ones.ravel()))
    uv = attr(.5+x/5.12, .5+z/5.12)
    faces = mesh(y*0, False)[-1]
    doc["nodes"][0]["name"] = "Landing"
    doc["meshes"][0].update(name="Landing", extras=dict(frame="east up south",
                            heightSource="Illustrative ground around the LM"))
    doc["asset"]["copyright"] = "GENESIS procedural regolith"
    doc["samplers"][0].update(wrapS=10497, wrapT=10497, minFilter=9987, magFilter=9729)
    doc["materials"][0]["pbrMetallicRoughness"]["baseColorFactor"] = [.41, .40, .39, 1]
    maps = list(landing_maps())
    return pos, normal, tangent, uv, faces, maps


def terrain(doc, data, globe):
    def view(index):
        v = doc["bufferViews"][index]
        start = v.get("byteOffset", 0)
        return data[start:start+v["byteLength"]]

    # Sample the original metric positions exactly. Rebuild the pole fans
    # with a unique tangent and UV midpoint for every retained wedge.
    xyz = np.frombuffer(view(0), "<f4").reshape(-1, 3)
    if globe:
        rows = xyz[:-2*SIZE].reshape(SIZE//2-1, SIZE+1, 3)[3::4, ::4]
        require(np.array_equal(rows[:, 0], rows[:, -1]), "Open meridian")
        pos = np.vstack((rows.reshape(-1, 3), xyz[-2*SIZE::4]))
        shape = (SIZE//8+1, SIZE//4+1)
    else:
        pos = xyz.reshape(PATCH+1, PATCH+1, 3)[::4, ::4].reshape(-1, 3)
        shape = (PATCH//4+1,)*2
    _, normal, tangent, uv, faces = mesh(np.zeros(shape), globe)
    maps = [jpeg(view(img["bufferView"]), 2048 if globe else 1024, 1024)
            for img in doc["images"]]
    return pos, normal, tangent, uv, faces, maps


def build(name):
    globe = name == "moon"
    doc, data = unpack((SOURCE/("moon.glb" if globe else "copernicus.glb")).read_bytes())
    require(len(doc["bufferViews"]) == 7 and len(doc["accessors"]) == 5,
            "Unexpected lunar GLB layout")
    pos, normal, tangent, uv, faces, maps = (
        landing(doc) if name == "landing" else terrain(doc, data, globe))
    require(len(pos) < 65536 and faces.max() < len(pos), "Index overflow")
    a, b, c = pos[faces.T]
    require(np.all((np.cross(b-a, c-a)*normal[faces[:, 0]]).sum(axis=1) > 0),
            "Inverted or collapsed triangles")
    payload = bytearray()

    def store(index, blob):
        payload.extend(bytes(-len(payload) % 4))
        doc["bufferViews"][index].update(byteOffset=len(payload), byteLength=len(blob))
        payload.extend(blob)

    for i, values in enumerate((pos, normal, tangent, uv, faces.ravel())):
        arr = values.astype("<u2" if i == 4 else "<f4")
        acc = doc["accessors"][i]
        acc.update(count=len(arr), componentType=5123 if i == 4 else 5126)
        if i == 0:
            acc.update(min=arr.min(axis=0).tolist(), max=arr.max(axis=0).tolist())
        store(acc["bufferView"], arr.tobytes())
    for img, blob in zip(doc["images"], maps, strict=True):
        img["mimeType"] = "image/jpeg"
        store(img["bufferView"], blob)
    doc["buffers"][0]["byteLength"] = len(payload)
    doc["asset"]["generator"] = "GENESIS lunar web"
    print(name, len(faces), "triangles, Y bounds", float(pos[:, 1].min()), float(pos[:, 1].max()))
    return pack(doc, payload)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    out = parser.parse_args().out.resolve()
    require(not out.is_relative_to(SOURCE), "Choose a separate output directory")
    total = 0
    for name in ("craft/lm", "landing", "copernicus", "moon"):
        path = out/(name+".glb")
        require(path.resolve().is_relative_to(out), "Unsafe output link")
        blob = lander() if name == "craft/lm" else build(name)
        check(blob)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(blob)
        total += len(blob)
        print(name, len(blob), "bytes")
    print("Total", total, "bytes")


if __name__ == "__main__":
    main()
