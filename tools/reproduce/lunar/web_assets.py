"""Pack the web demo from checked-in data. Requires numpy, Pillow and ffmpeg.

python3 tools/reproduce/lunar/web_assets.py --out "$BUILD_ROOT/lunar-web-assets"
"""
# GPU-TWIN: exempt — offline asset conversion only.
import argparse
import json
from io import BytesIO
from pathlib import Path
import subprocess

import numpy as np
from PIL import Image

from geometry import reference, SIZE, PATCH, mesh, pack, require, unpack, check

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


def bump_maps(h, roughness, metal):
    # Tangent-space relief and glTF G/B roughness/metallic channels.
    du, dv = [np.roll(h, 1, ax)-np.roll(h, -1, ax) for ax in (1, 0)]
    one = np.ones_like(h)
    normal = np.dstack((du, dv, one))
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    yield compressed(127.5*(1+normal), 85)
    yield compressed(255*np.dstack((one, roughness, metal)), 84)


def placard(blob):
    # The ink and the blanket share an image but not a finish.
    def resize(rgb):
        return np.asarray(Image.fromarray(np.uint8(rgb)).resize(
            (512, 512), Image.Resampling.LANCZOS), dtype=float)

    with Image.open(BytesIO(blob)) as source:
        rgb = np.asarray(source.convert("RGB"), dtype=float)
    mask = np.all(rgb == (196, 135, 14), axis=2)
    require(mask.mean()>.5, "Unexpected LM placard background")
    with Image.open(SOURCE/"craft/foil/folds.png") as im:
        fold = np.asarray(im.convert("L").resize((rgb.shape[1], rgb.shape[0]),
                                                 Image.Resampling.LANCZOS), dtype=float)
    gold = np.clip(48+fold*1.03, 0, 255)
    rgb[mask] = gold[mask, None]*[1., .57, .31]
    y, x = np.where(~mask)
    yield np.array([[x.min()-3, y.min()-3], [x.max()+4, y.max()+4]])/rgb.shape[1::-1]
    yield compressed(resize(rgb), 90)
    foil = resize(mask*255)/255
    fold = resize(fold)/255
    yield from bump_maps(.4+foil*(1.9*fold-.95), .56-foil*(.19+.13*fold), .04+.72*foil)


def hardware_maps(nozzle):
    # Brushed sleeves, retaining bands and recessed joints. Nozzle has
    # closer spaced cooling ribs and a hotter, oxidised finish at the lip.
    y, x = np.indices((256, 256))
    rng = np.random.default_rng(11)
    grain = rng.normal(0, .04, x.shape)
    if nozzle:
        seam = np.cos(2*np.pi*y/16)**8
        worn = .5+.5*np.cos(2*np.pi*y/256)
        value = .79-.25*seam-.25*worn+grain
        yield compressed(255*value[:, :, None]*[1., .94, .88], 84)
        yield from bump_maps(.26*seam+grain, .47+.2*worn+grain, .69-.25*worn+grain)
    else:
        brush = grain+rng.normal(0, .043, (1, 256))
        band = (y<14) | ((y>20) & (y<25)) | ((y>167) & (y<179))
        edge = (y>=14) & (y<=16)
        value = .79+.03*np.sin(2*np.pi*x/64)+brush-.37*band+.13*edge
        yield compressed(value*255, 82)
        yield from bump_maps(.24*band+.12*edge+brush*.5, .37+.21*band+brush, .75-.34*band+brush)


def blanket_maps():
    # The same source scans as FoilLoad.h, filtered for the browser.
    def scan(name, mode="L"):
        with Image.open(SOURCE/"craft/foil"/(name+".png")) as im:
            small = im.convert(mode).resize((512, 512), Image.Resampling.LANCZOS)
            return np.asarray(small, dtype=np.float32)/255

    fold = scan("folds")
    colour = .14*scan("foil_color")+.20+.94*fold
    rough = .09+.52*scan("foil_rough")+.07*(1-fold)
    metal = .48+.43*scan("foil_metal")
    xy = (2*scan("foil_normal", "RGB")[:, :, :2]-1)*.92
    for axis in (0, 1):
        xy[:, :, 1-axis] += 1.24*(np.roll(fold, 1, axis)-np.roll(fold, -1, axis))
    normal = np.dstack((xy, np.ones_like(fold)))
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    mr = np.dstack((np.ones_like(rough), rough, metal))
    for pixels in (colour, .5+.5*normal, mr):
        yield compressed(pixels*255, 78)


def hardware_charts(pos, normal, indices, tile):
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
    uv = np.column_stack(((p*u).sum(axis=1), (p*v).sum(axis=1)))/tile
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

    def add_maps(blobs):
        first = len(doc["textures"])
        for blob in blobs:
            doc["textures"].append(dict(source=len(doc["images"]), sampler=0))
            doc["images"].append(dict(bufferView=len(chunks), mimeType="image/jpeg"))
            views.append(dict(buffer=0))
            chunks.append(blob)
        return first

    blanket = add_maps(blanket_maps())
    aluminium = add_maps(hardware_maps(False))
    nozzle = hardware_maps(True)
    # Keep the original decal UVs. Reuse the two image slots for new colours
    # and remove the constant gray nozzle bitmap from the startup payload.
    source = doc["images"][0]
    chunks[source["bufferView"]] = next(nozzle)
    source["mimeType"] = "image/jpeg"
    exhaust = 0
    nozzle_normal = add_maps(nozzle)
    finishes = [
        (blanket, (.68, .234, .076), 1.17),
        (aluminium, (.89, .91, .94), .64),
        (exhaust, (.28, .27, .26), .52),
        (exhaust, (.39, .38, .36), .52),
        (aluminium, (.095, .102, .116), .44),
        (aluminium, (.52, .55, .58), .45),
        (blanket, (.54, .16, .055), .55),
        (aluminium, (.98, .97, .94), .82),
    ]
    for prim in doc["meshes"][0]["primitives"]:
        idx = acc[prim["indices"]]
        require(idx["componentType"]==5125, "Expected 32-bit LM indices")
        indices = read(prim["indices"], "<u4")
        m = prim["material"]
        mat = doc["materials"][m]
        pbr = mat["pbrMetallicRoughness"]
        attrs = prim["attributes"]
        p, n = [read(attrs[k], "<f4").reshape(-1, 3) for k in ("POSITION", "NORMAL")]
        if m in (8, 9):
            colour = pbr["baseColorTexture"]["index"]
            image = doc["images"][doc["textures"][colour]["source"]]
            index = image["bufferView"]
            maps = placard(chunks[index])
            bounds = next(maps)
            chunks[index] = next(maps)
            image["mimeType"] = "image/jpeg"
            relief = add_maps(maps)
            tint = (1., 1., 1.)
            uv = read(attrs["TEXCOORD_0"], "<f4").reshape(-1, 2)
            a, b, c = indices[:3]
            frame = np.linalg.solve(uv[[b,c]]-uv[a], p[[b,c]]-p[a])
            # Trim the rigid oversize NASA backing to the printed ID so the
            # surrounding reflective foil stays visible on both faces.
            trimmed = np.clip(uv, bounds[0], bounds[1])
            p = p+(trimmed-uv)@frame
            uv = trimmed
            for key, fn in (("min", np.min), ("max", np.max)):
                acc[attrs["POSITION"]][key] = fn(p.astype("<f4"), axis=0).tolist()
            t = frame[0]-n*(n@frame[0])[:, None]
            t /= np.linalg.norm(t, axis=1, keepdims=True)
            tangent = np.column_stack((t, np.sign(np.cross(n, t)@frame[1])))
        else:
            colour, tint, tile = finishes[m]
            relief = nozzle_normal if colour==exhaust else colour+1
            p, n, uv, tangent, indices = hardware_charts(p, n, indices, tile)
        pbr.update(baseColorFactor=[*tint, 1.], baseColorTexture=dict(index=colour),
                   metallicRoughnessTexture=dict(index=relief+1), metallicFactor=1., roughnessFactor=1.)
        mat["normalTexture"] = dict(index=relief)
        require(np.isfinite(tangent).all() and (abs(tangent[:, 3])==1).all(), "Bad tangent frame")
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
    spectrum = np.fft.rfft2(grain)/(.022**2+freq**2)**.82
    bed = np.fft.irfft2(spectrum*np.exp(-(freq/.46)**6))
    bed *= .16/np.std(np.roll(bed, -1, 0)-bed)
    # Patches of compacted fines alternate with rougher ejecta.
    patch = np.fft.irfft2(np.fft.rfft2(grain)*np.exp(-(freq/.006)**2))
    patch = np.clip(.82+.26*patch/patch.std(), .48, 1.35)
    bed *= patch
    # Displace fine pits and their lips across the tile boundary. All
    # dimensions are in texels, one texel represents 3.2 mm of soil.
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
    colour = 206+12*grain+8*bed/bed.std()+21*np.clip(bed-local, -2, .75)+chips
    yield compressed(colour, 76)
    yield compressed(127.5*(1+normal), 79)


def dust_maps():
    # A 25.6 mm field at 25 micrometres per texel. Keep the angular chips
    # and broader compacted areas in colour as well as local slope so they
    # survive minification. No directional lighting is baked into the tile.
    n = 1024
    rng = np.random.default_rng(116103)
    f = np.hypot(np.fft.fftfreq(n)[:, None], np.fft.rfftfreq(n))

    def band(lo, hi):
        spectrum = np.fft.rfft2(rng.standard_normal((n, n)))
        field = np.fft.irfft2(spectrum*np.exp(-(f/hi)**4)*(1-np.exp(-(f/lo)**4)))
        return field/field.std()

    ridges = np.abs(band(.035, .14))
    grain = band(.12, .48)
    fines = band(.015, .07)
    packed = np.clip(.88+.19*band(.005, .019), .5, 1.28)
    h = packed*(.19*grain+.39*fines-.24*ridges)
    pigment = 208+11*fines+13*grain-6*ridges
    # Submillimetre angular inclusions and partly buried mineral fragments.
    for cx, cy, r, angle, hue in rng.random((2200, 5)):
        radius = 2+15*r**5
        a = angle*2*np.pi
        edge = int(np.ceil(1.4*radius))
        dy, dx = np.mgrid[-edge:edge+1, -edge:edge+1]
        x, y = (dx+int(n*cx))%n, (dy+int(n*cy))%n
        u = (dx*np.cos(a)+dy*np.sin(a))/radius
        v = (dy*np.cos(a)-dx*np.sin(a))/radius
        w = np.maximum(np.abs(u-.22*v)+.38*np.abs(v), 1.38*np.abs(v)+.23*u)
        cap = np.clip(np.minimum(1-w, .62+.23*u-.16*v), 0, 1)
        h[y, x] += radius*(.31+.52*hue)*cap
        pigment[y, x] += (hue*126-78)*np.minimum(1, cap*4)
    dx, dz = [.5*(np.roll(h, 1, ax)-np.roll(h, -1, ax)) for ax in (1, 0)]
    normal = np.dstack((dx, dz, np.ones_like(dx)))
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    yield compressed(pigment, 79)
    yield compressed(127.5*(1+normal), 84)


def orbit(doc, data):
    # A unit sphere with the measured lunar maps, in the same east, up,
    # south frame as the landing mesh. Map zero longitude is at u=0.5.
    sites = json.loads((SOURCE/"sites.json").read_text())["sites"]
    site = next(s for s in sites if s["id"]=="A11_LM")
    up, east = reference(.5+site["lon"]/360, .5-site["lat"]/180, True)
    frame = np.column_stack((east, up, np.cross(east, up)))
    require(np.allclose(up@frame, [0, 1, 0]) and np.linalg.det(frame)>.99999, "Apollo frame")
    _, normal, tangent, uv, faces = mesh(np.zeros((65, 129)), True)
    normal = normal@frame
    tangent[:, :3] = tangent[:, :3]@frame
    maps = []
    for img in doc["images"]:
        v = doc["bufferViews"][img["bufferView"]]
        start = v.get("byteOffset", 0)
        raw = data[start:start+v["byteLength"]]
        with Image.open(BytesIO(raw)) as im:
            size = (1280, 640) if maps else (2048, 1024)
            layer = im.convert("RGB" if maps else "L").resize(size, Image.Resampling.LANCZOS)
            maps.append(compressed(np.asarray(layer, dtype=float), 89))
    doc["meshes"][0]["extras"] = dict(frame="A11_LM east up south", radius=1)
    return normal.copy(), normal, tangent, uv, faces, maps


def landing_heights():
    # Nominal spacing 0.375 m around Apollo, then a smooth expansion to
    # +/-768 m. WebGround reconstructs the grid on load, so we transfer
    # neither a large index buffer nor normals/tangents at every grid point.
    core = np.arange(161)*.375
    t = np.arange(1, 97)/96
    apron = 60+36*t+672*t**3
    axis = np.r_[-apron[::-1], -core[:0:-1], core, apron].astype("<f4")
    x, z = np.meshgrid(axis.astype(float), axis.astype(float))
    radius = np.hypot(x, z)
    # Protect only the four footplate contact areas. The rest of the
    # footprint retains low, irregular relief between the landing legs.
    foot = np.hypot(np.maximum(abs(x), abs(z))-4.25, np.minimum(abs(x), abs(z)))
    clear = np.clip((foot-.86)/.65, 0, 1)
    rng = np.random.default_rng(5864)
    h = np.zeros_like(radius)
    # Aperiodic undulations on multiple scales. The smallest octave fades
    # where the increasingly coarse sample spacing would alias its slopes.
    spacing = np.gradient(axis)
    footprint = np.maximum(spacing[None, :], spacing[:, None])
    for pitch in (1.3, 3.2, 8, 19, 51, 125):
        gate = np.clip(pitch/footprint-2, 0, 1)*np.clip((radius-3)/pitch, .45 if pitch<3.5 else 0, 1)
        for angle, phase in rng.uniform(0, 2*np.pi, (6, 2)):
            q = x*np.cos(angle)+z*np.sin(angle)
            h += .006*pitch*gate*np.sin(phase+2*np.pi*q/pitch)

    # Degraded impact bowls and asymmetric raised rims. Restrict work to
    # each bowl's support, including small impacts across the entire apron.
    for ring, count in [(8, 54), (16, 110), (32, 180), (64, 170),
                        (128, 128), (256, 96), (512, 80)]:
        for angle, offset, scale, erosion in rng.random((count, 4)):
            a, r = angle*2*np.pi, ring*(1+offset)
            cx, cz = r*np.cos(a), r*np.sin(a)
            width = max(.65, r*(.024+.16*scale**3))
            def span(c):
                return slice(*axis.searchsorted([c-2*width, c+2*width]))
            ij = span(cz), span(cx)
            u, v = (x[ij]-cx)/width, (z[ij]-cz)/width
            d = np.hypot(u+.14*v, (.86+.3*erosion)*v)
            rim = (.30+.09*np.sin(4*u+2*v))*np.exp(-((d-1.05)/.29)**2)
            depth = (.19-.09*erosion)*width
            h[ij] += np.clip(width/footprint[ij]-.6, 0, 1)*depth*(rim-np.maximum(1-d*d, 0))
    h += .023*rng.standard_normal(h.shape)*np.clip((95-radius)/36, 0, 1)
    mask = np.clip((740-np.maximum(abs(x), abs(z)))/134, 0, 1)
    h *= clear*mask*mask*(3-2*mask)
    require(np.max(np.abs(h[foot<=.86]))==0 and np.std(h[radius<3])>.008 and np.abs(h).max()<65, "Landing relief bounds")
    require(len(axis)==513 and np.all(np.diff(axis)>0), "Landing axis")
    # Signed 2 mm residuals from the shared reference paraboloid.
    return axis.tobytes()+np.rint(h*500).astype("<i2").tobytes()


def landing(doc):
    # Minimal valid glTF material carrier. WebGround generates the mesh from
    # landing.bin before uploading it to the shared renderer.
    pos = np.array([[-1, 0, -1], [1, 0, -1], [-1, 0, 1], [1, 0, 1]])
    normal = np.tile([0, 1, 0], (4, 1))
    tangent = np.tile([1, 0, 0, -1], (4, 1))
    uv = .5+.5*pos[:, (0, 2)]
    faces = np.array([[0, 2, 1], [1, 2, 3]])
    doc["nodes"][0]["name"] = "Landing"
    doc["meshes"][0].update(name="Landing", extras=dict(frame="east up south",
                            heightSource="Illustrative ground around the LM"))
    doc["asset"]["copyright"] = "GENESIS procedural regolith"
    doc["samplers"][0].update(wrapS=10497, wrapT=10497, minFilter=9987, magFilter=9729)
    doc["materials"][0]["pbrMetallicRoughness"]["baseColorFactor"] = [.48, .47, .46, 1]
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
    globe = name in ("globe", "moon")
    doc, data = unpack((SOURCE/("moon.glb" if globe else "copernicus.glb")).read_bytes())
    require(len(doc["bufferViews"]) == 7 and len(doc["accessors"]) == 5,
            "Unexpected lunar GLB layout")
    pos, normal, tangent, uv, faces, maps = (
        landing(doc) if name == "landing" else orbit(doc, data) if name == "globe" else terrain(doc, data, globe))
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
    if name == "landing":
        first = len(doc["textures"])
        for blob in dust_maps():
            index = len(doc["bufferViews"])
            doc["bufferViews"].append(dict(buffer=0))
            store(index, blob)
            doc["textures"].append(dict(sampler=0, source=len(doc["images"])))
            doc["images"].append(dict(mimeType="image/jpeg", bufferView=index))
        # Keep both material slots in the GLB for normal/sRGB upload routing.
        # WebGround installs the requested finish as an indexed override.
        doc["materials"].append(dict(name="Angular lunar fines",
            pbrMetallicRoughness=dict(baseColorFactor=[.48, .47, .46, 1],
                                      baseColorTexture=dict(index=first),
                                      metallicFactor=0, roughnessFactor=.95),
            normalTexture=dict(index=first+1)))
    doc["buffers"][0]["byteLength"] = len(payload)
    doc["asset"]["generator"] = "GENESIS lunar web"
    print(name, len(faces), "triangles, Y bounds", float(pos[:, 1].min()), float(pos[:, 1].max()))
    return pack(doc, payload)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    out = parser.parse_args().out.resolve()
    require(not out.is_relative_to(SOURCE), "Choose a separate output directory")
    out.mkdir(parents=True, exist_ok=True)
    heights = out/"landing.bin"
    require(heights.resolve().is_relative_to(out), "Unsafe output link")
    heights.write_bytes(landing_heights())
    total = heights.stat().st_size
    for name in ("craft/lm", "landing", "globe", "copernicus", "moon"):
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
