"""Static Apollo surface-era exhibits attached to the optional web LM mesh.

Approximate installation pose before ascent, not present-day condition.
Ladder reference https://science.nasa.gov/resource/apollo-11-plaque/
"""
# GPU-TWIN: exempt — offline asset generation only.
from io import BytesIO
from math import cos, sin, tau

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from geometry import check, pack, unpack


def colors():
    image = Image.new("RGB", (988, 520), "#f6f5eb")
    draw = ImageDraw.Draw(image)
    for i in range(0, 13, 2):
        draw.rectangle((0, 40*i, 987, 40*i+39), fill="#ad1936")
    draw.rectangle((0, 0, 395, 279), fill="#243966")
    for row in range(9):
        for col in range(6-row%2):
            x, y = 33+66*col+33*(row%2), 28+28*row
            draw.polygon([(x+r*sin(tau*i/10), y-r*cos(tau*i/10))
                          for i, r in enumerate([12, 5]*5)], fill="white")
    return image


def plaque():
    # Simplified lettering and hemisphere engraving, no simulated signatures.
    image = Image.new("RGB", (640, 576), "#cdcac2")
    draw = ImageDraw.Draw(image)
    ink = "#23211e"
    draw.rounded_rectangle((7, 7, 632, 568), 18, outline=ink, width=3)
    for x in (26, 614):
        for y in (26, 550):
            draw.ellipse((x-8, y-8, x+8, y+8), fill=ink)
    for x in (230, 410):
        for width in (72, 39):
            draw.ellipse((x-width, 28, x+width, 172), outline=ink, width=4)
        draw.line((x-72, 100, x+72, 100), fill=ink, width=3)
    for i, line in enumerate(("HERE MEN FROM THE PLANET EARTH",
                              "FIRST SET FOOT UPON THE MOON", "JULY 1969, A.D.",
                              "WE CAME IN PEACE FOR ALL MANKIND", "APOLLO 11")):
        try:
            font = ImageFont.load_default(size=30)
        except TypeError:
            font = ImageFont.load_default()
        mask = Image.new("L", (800, 64))
        ImageDraw.Draw(mask).text((0, 0), line, font=font, fill=255)
        mask = mask.crop(mask.getbbox())
        w = min(564, round(27*mask.width/mask.height))
        image.paste(ink, ((640-w)//2, 210+i*70, (640-w)//2+w, 237+i*70),
                    mask.resize((w, 27), Image.Resampling.LANCZOS))
    return image


def exhibit(blob, eagle):
    doc, raw = unpack(blob)
    data = bytearray(raw)

    def view(payload):
        data.extend(bytes(-len(data) % 4))
        doc["bufferViews"].append(dict(buffer=0, byteOffset=len(data), byteLength=len(payload)))
        data.extend(payload)
        return len(doc["bufferViews"])-1

    def attr(values, kind):
        ids = kind == "SCALAR"
        a = np.asarray(values, dtype="<u2" if ids else "<f4")
        entry = dict(bufferView=view(a.tobytes()), type=kind, count=len(a),
                     componentType=5123 if ids else 5126)
        if kind == "VEC3":
            entry.update(min=a.min(0).tolist(), max=a.max(0).tolist())
        doc["accessors"].append(entry)
        return len(doc["accessors"])-1

    def surface(name, faces, image=None, metal=.62):
        p, n, uv, tangents, indices = [], [], [], [], []
        for quad, coords in faces:
            a, b, _, d = map(np.asarray, quad)
            t = b-a
            t /= np.linalg.norm(t)
            normal = np.cross(d-a, t)
            normal /= np.linalg.norm(normal)
            indices.extend(len(p)+i for i in (0, 3, 2, 0, 2, 1))
            p.extend(quad)
            n.extend([normal]*4)
            tangents.extend([(*t, -1)]*4)
            uv.extend(coords)
        if name == "US flag":
            # Average adjacent panels across shared UVs to soften fold terminators.
            normals = {}
            for key, value in zip(uv,n):
                normals[key] = normals.get(key, 0) + value
            n = [normals[key]/np.linalg.norm(normals[key]) for key in uv]
        pbr = dict(metallicFactor=metal, roughnessFactor=.48 if metal else .95)
        if image is not None:
            buffer = BytesIO()
            image.save(buffer, "PNG")
            doc["images"].append(dict(bufferView=view(buffer.getvalue()), mimeType="image/png"))
            doc["textures"].append(dict(source=len(doc["images"])-1))
            pbr.update(baseColorTexture=dict(index=len(doc["textures"])-1))
        doc["materials"].append(dict(name=name, doubleSided=True, pbrMetallicRoughness=pbr))
        if name == "US flag":
            doc["materials"][-1]["extras"] = dict(aiverseThinTransmission=.54, aiverseShadowDiffusion=.035)
        attributes = dict(POSITION=attr(p, "VEC3"), NORMAL=attr(n, "VEC3"),
                          TANGENT=attr(tangents, "VEC4"), TEXCOORD_0=attr(uv, "VEC2"))
        doc["meshes"][0]["primitives"].append(dict(attributes=attributes,
            indices=attr(indices, "SCALAR"), material=len(doc["materials"])-1))

    # The mast is inside the grounded LM footprint. The horizontal bar
    # holds the cloth out in vacuum. The folds remain fixed.
    x, z = -3.08, 3.03
    # Keep the cloth clear of the struts and avoid an edge-on solar path.
    def flag_point(u, y, v):
        return x+.8660254*u+.5*v, y, z-.5*u+.8660254*v
    square = [(0, 0), (1, 0), (1, 1), (0, 1)]
    posts = []
    for horizontal in (False, True):
        def point(i, j):
            u, v = .014*cos(i*tau/12), .014*sin(i*tau/12)
            if horizontal:
                return flag_point(1.53*j, 2.24+u, v)
            return x+u, 2.28-2.284*j, z+v
        for i in range(12):
            posts.append(([point(i, 0), point(i+1, 0), point(i+1, 1), point(i, 1)], square))
    surface("Lunar flag assembly", posts)

    def cloth(u, v):
        crease = sin(11*u+1.6*v)+.24*sin(23*u-3*v)
        return flag_point(1.52*u, 2.24-.91*v+.017*v*crease,
                .016*v*min(1, u*8)*crease)

    folds = []
    for i in range(48):
        for j in range(8):
            uv = [((i+s)/48, (j+t)/8) for s, t in square]
            folds.append(([cloth(*st) for st in uv], uv))
    surface("US flag", folds, colors(), 0.)
    if eagle:
        # Attach the plaque to two lower rungs on the +Z side.
        def plate(u, v, inset=0):
            return -.17+.23*u, 1.25-.207*v, 3.819+.095*v-inset
        face = [plate(*st) for st in square]
        back = [plate(*st, .042) for st in square]
        surface("Eagle plaque mount", [([face[i-1], face[i], back[i], back[i-1]], square)
                                       for i in range(4)])
        surface("Apollo 11 commemorative plaque", [(face, square)], plaque(), .32)
    doc["buffers"][0]["byteLength"] = len(data)
    result = pack(doc, data)
    check(result)
    return result

