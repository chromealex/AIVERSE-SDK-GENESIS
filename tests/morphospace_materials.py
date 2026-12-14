"""Independent Q1 material gate. No asset paths or visual output."""
import hashlib
import json
import math
import struct
import zlib

if __package__:
    from .morphospace_geometry import at, decode, natural, require
else:
    from morphospace_geometry import at, decode, natural, require


def digest(b):
    return hashlib.sha256(b).hexdigest()


def compare(first, second):
    require(type(first) is bytes and type(second) is bytes and first == second, "GLB replay mismatch")
    return digest(first)


def pixels(payload):
    """C3 profile, RGB8 with no ancillary colour overrides. Decode all filters."""
    require(payload.startswith(b"\x89PNG\r\n\x1a\n"), "PNG signature")
    pos, tags, stream = 8, [], bytearray()
    while pos < len(payload):
        n, tag = struct.unpack_from(">I4s", payload, pos)
        end = pos+8+n
        require(end+4 <= len(payload) and zlib.crc32(payload[pos+4:end]) ==
                struct.unpack_from(">I", payload, end)[0], "PNG CRC")
        chunk = payload[pos+8:end]
        if tag == b"IHDR":
            require(not tags and chunk == struct.pack(">IIBBBBB", 64, 64, 8, 2, 0, 0, 0),
                    "PNG profile")
        elif tag == b"IDAT":
            require(tags and tags[-1] in (b"IHDR", b"IDAT"), "PNG order")
            stream.extend(chunk)
        else:
            require(tag == b"IEND" and not n and end+4 == len(payload), "PNG chunk")
        tags.append(tag)
        pos = end+4
    require(tags and tags[-1] == b"IEND", "PNG ending")
    decoder = zlib.decompressobj()
    raw = decoder.decompress(stream, 64*193+1)
    require(decoder.eof and not decoder.unused_data and len(raw) == 64*193, "PNG data")
    out = bytearray()
    for i in range(0, len(raw), 193):
        mode = raw[i]
        require(mode <= 4, "PNG filter")
        for j, value in enumerate(raw[i+1:i+193]):
            a = out[-3] if j >= 3 else 0
            b = out[-192] if i else 0
            c = out[-195] if i and j >= 3 else 0
            p = a+b-c
            pred = min((a, b, c), key=lambda x: abs(p-x)) if mode == 4 else 0
            out.append((value+(0, a, b, (a+b)//2, pred)[mode]) % 256)
    return out


def materials(doc, binary):
    images, hashes = [], []
    for im in doc["images"]:
        require(im["mimeType"] == "image/png" and "uri" not in im, "embedded PNG")
        view = at(doc["bufferViews"], im["bufferView"])
        offset = natural(view.get("byteOffset", 0))
        end = offset+natural(view["byteLength"])
        require(natural(view["buffer"]) == 0 and offset % 4 == 0 and
                end <= doc["buffers"][0]["byteLength"] and "byteStride" not in view,
                "image bounds")
        payload = binary[offset:end]
        images.append((payload, pixels(payload)))
        hashes.append(digest(payload))

    used, slots, records = set(), {}, []
    for mat in doc["materials"]:
        require(mat.get("alphaMode", "OPAQUE") == "OPAQUE", "opacity")
        p = mat["pbrMetallicRoughness"]
        color = p["baseColorFactor"]
        require(len(color) == 4 and color[3] == 1, "alpha")
        require(all(type(x) in (float, int) and 0 <= x <= 1 for x in
                    [*color, p["metallicFactor"], p["roughnessFactor"]]), "PBR factors")
        rec = {k: p[k] for k in ("baseColorFactor", "metallicFactor", "roughnessFactor")}
        decoded = {}
        for key in ("baseColorTexture", "metallicRoughnessTexture", "normalTexture"):
            if key == "normalTexture" and key not in mat:
                continue
            ref = (mat if key == "normalTexture" else p)[key]
            require(natural(ref.get("texCoord", 0)) == 0, "UV selection")
            if key == "normalTexture":
                require(ref.get("scale", 1) == 1, "normal scale")
            texture = at(doc["textures"], ref["index"])
            used.add(ref["index"])
            if "sampler" in texture:
                sampler = at(doc["samplers"], texture["sampler"])
                require(all(sampler.get(k, 10497) == 10497 for k in ("wrapS", "wrapT")), "wrap")
            idx = texture["source"]
            payload, rgb = at(images, idx)
            require(slots.setdefault(idx, key) == key, "mixed texture semantics")
            if key == "metallicRoughnessTexture":
                require(all(x == 255 for x in rgb[::3]) and not any(rgb[2::3]), "MR channels")
            if key == "normalTexture":
                require(min(rgb[2::3]) >= 128, "normal hemisphere")
            rec[key] = payload
            decoded[key] = rgb
        # C3 a8ba80aa encodes neutral sRGB from the same height as linear G.
        base = decoded["baseColorTexture"]
        for j, g in enumerate(decoded["metallicRoughnessTexture"][1::3]):
            linear = (136+2*(254-g))/255
            code = round(255*(1.055*linear**(1/2.4)-.055))
            require(base[3*j:3*j+3] == bytes([code]*3), "sRGB modulation")
        records.append(rec)
    require(len(used) == len(doc["textures"]) and len(slots) == len(images), "unused texture")
    return records, hashes


# Independent C5 profile oracle, pinned 649ffc74. No producer dispatch.
ROUGH = dict(smooth=.54, scales=.46, fur=.96, feathers=.76, shell=.49,
             cloth=.89, bark=.94, ribs=.66, skin=.61, leaf=.58, chitin=.39, mucous=.24)


def token(part):
    role, cover = part["role"], part["cover"]
    require(cover in ROUGH and type(role) is str and role, "surface intent")
    for result, roles in (("leaf", ("leaf", "leaflet", "blade")),
                          ("feathers", ("feather",)),
                          ("mucous", ("sensor", "tentacle", "fin")),
                          ("chitin", ("beak", "horn", "spine", "antenna"))):
        if role in roles:
            return result
    if cover == "smooth" and role in ("body", "neck", "head", "tail"):
        return "mucous"
    if cover == "shell" and role not in ("stem", "branch", "rib", "leaf", "leaflet"):
        return "chitin"
    if cover == "cloth" and role in ("neck", "head", "digit"):
        return "skin"
    return cover


def expectations(plan, seed, build_maps, normal=True):
    """Regenerate C3 bytes from trusted plan roles, never from decoded labels."""
    result, cache = {}, {}
    for part in plan["parts"]:
        name = token(part)
        if name not in cache:
            record = dict(baseColorFactor=[1]*4, metallicFactor=0, roughnessFactor=ROUGH[name])
            for key, blob in build_maps(name, seed).items():
                if normal or key != "normal":
                    record[key+"Texture"] = blob
            cache[name] = record
        result[part["id"]] = cache[name]
    return result


def check(data, plan, audit, expected):
    doc, read = decode(data)
    require(audit["schema"] == "ms10q/1" and audit["sha256"] == digest(data), "GLB binding")
    require(audit["planSha256"] == digest(json.dumps(plan, sort_keys=True,
            separators=(",", ":"), allow_nan=False).encode()), "plan binding")
    def forbidden(x):
        if isinstance(x, dict):
            return any(k in ("uri", "extensions") or forbidden(v) for k, v in x.items())
        return isinstance(x, list) and any(map(forbidden, x))
    require(not forbidden(doc), "external or extended resource")
    require(not doc.get("extensionsUsed") and not doc.get("extensionsRequired"), "extensions")
    binary = data[28+struct.unpack_from("<I", data, 12)[0]:]
    records, hashes = materials(doc, binary)
    parts = {p["id"] for p in plan["parts"]}
    require(parts and len(parts) == len(plan["parts"]), "part IDs")
    if expected is not None:
        require(set(expected) == parts, "expected coverage")
    mesh, = doc["meshes"]
    mapping, face, previous = {}, 0, -1
    attrs = mesh["primitives"][0]["attributes"]
    pos = read(attrs["POSITION"], "VEC3")
    uv = read(attrs["TEXCOORD_0"], "VEC2")
    normals = read(attrs["NORMAL"], "VEC3")
    tangents = read(attrs["TANGENT"], "VEC4") if "TANGENT" in attrs else None
    require(len(pos) == len(uv) == len(normals), "attribute count")
    colors = read(attrs["COLOR_0"], "VEC4")
    require(len(colors) == len(pos) and all(c[3] == 1 for c in colors), "vertex opacity")
    seams = {}
    for p, n in zip(pos, normals):
        prior = seams.setdefault(p, n)
        require(abs(math.hypot(*n)-1) <= 1e-4 and
                math.dist(prior, n) <= 2*math.sin(math.radians(.05)), "smooth seam normal")
    if tangents:
        require(len(tangents) == len(pos), "tangent count")
        for t, n in zip(tangents, normals):
            require(t[3] in (-1, 1) and abs(math.hypot(*t[:3])-1) <= 1e-4 and
                    abs(math.hypot(*n)-1) <= 1e-4 and
                    abs(sum(a*b for a, b in zip(t, n))) <= 1e-4, "tangent frame")
    touched = set()
    for prim in mesh["primitives"]:
        require(prim["attributes"] == attrs and prim.get("mode", 4) == 4, "primitive")
        m = prim["material"]
        rec = at(records, m)
        require(m == previous+1, "material order")
        previous = m
        require(("normalTexture" in rec) == bool(tangents), "normal map basis")
        ids = read(prim["indices"], "SCALAR", (5121, 5123, 5125))
        require(len(ids) % 3 == 0, "triangle count")
        for i in range(0, len(ids), 3):
            a, b, c = (r[0] for r in ids[i:i+3])
            touched.update((a, b, c))
            u, v, w = uv[a], uv[b], uv[c]
            det = (v[0]-u[0])*(w[1]-u[1])-(w[0]-u[0])*(v[1]-u[1])
            require(det != 0, "degenerate UV")
            if tangents:
                require(all(tangents[j][3]*det > 0 for j in (a, b, c)), "handedness")
            part = audit["faceParts"][face]
            require(natural(audit["faceMaterials"][face]) == m and
                    mapping.setdefault(part, m) == m, "face assignment")

            face += 1
    require(previous+1 == len(records) and len(touched) == len(pos), "unused data")
    require(face == len(audit["faceParts"]) == len(audit["faceMaterials"]) and
            set(mapping) == parts, "part coverage")
    for part in plan["parts"]:
        rec = records[mapping[part["id"]]]
        require(rec["roughnessFactor"] == ROUGH[token(part)] and rec["metallicFactor"] == 0
                and rec["baseColorFactor"] == [1]*4, "role profile")
        if expected is not None:
            require(expected[part["id"]] == rec, "cover assignment")
    return dict(sha256=digest(data), textures=hashes, faces=face, materials=len(records),
                seamCopies=len(set(zip(pos, uv)))-len(set(pos)), parts=len(mapping),
                assignment="checked" if expected is not None else "unknown",
                normalOmission=None if tangents else "no tangent attribute")


def validate(data, plan, audit, *, expected=None):
    try:
        return check(data, plan, audit, expected)
    except (KeyError, IndexError, TypeError, AttributeError, OverflowError,
            struct.error, zlib.error, RecursionError) as exc:
        raise ValueError("malformed Q1 material data") from exc
