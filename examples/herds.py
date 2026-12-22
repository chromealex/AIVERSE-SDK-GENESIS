#!/usr/bin/env python3
"""Animals for the living planet: skinned GLB -> small files examples/atlas/fauna.js draws herds from.

    python3 examples/herds.py SRC --gltfpack GLTFPACK [--out examples/atlas/fauna] [name ...]

SRC holds <name>.glb and <name>.json (metres, y up, nose to +z, feet at zero, a clip Walk without sliding feet, "speed"
of that walk; tools/blender/beasts.py writes them). For every animal it writes

    <name>.bin    deflate: three levels of detail and the poses of every bone in four clips
    <name>.webp   colour of the skin (left) and its normals (right), 2048 x 1024

and fauna.json with sizes, clips and speeds. Who lives where stands in WHO of fauna.js. Clips the models do not bring are
made here from the skeleton: standing, lowering the head, grazing; a body with wings gets beating wings and a glide in a
circle to the left instead. Needs numpy and Pillow.
"""
import argparse
import io
import json
import math
import struct
import subprocess
import tempfile
import zlib
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
FRAMES = {"walk": 32, "idle": 32, "graze": 32, "lower": 16}
FLIGHT = {"flap": 24, "soar": 24}
LEVELS = [(15000, .45), (3000, .1), (1000, 0)]        # triangles of the body, share of the hairs that stay
TYPES = {5120: "i1", 5121: "u1", 5122: "<i2", 5123: "<u2", 5125: "<u4", 5126: "<f4"}
WIDTH = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}


class Glb:
    def __init__(self, file):
        d = Path(file).read_bytes()
        n = struct.unpack_from("<I", d, 12)[0]
        self.j, self.b = json.loads(d[20:20 + n]), d[28 + n:]
        self.parent = {c: i for i, x in enumerate(self.j["nodes"]) for c in x.get("children", [])}
        self.joints = self.j["skins"][0]["joints"]
        self.names = [self.j["nodes"][i]["name"] for i in self.joints]

    def read(self, k):
        a = self.j["accessors"][k]
        v = self.j["bufferViews"][a["bufferView"]]
        t, w = np.dtype(TYPES[a["componentType"]]), WIDTH[a["type"]]
        at, step = v.get("byteOffset", 0) + a.get("byteOffset", 0), v.get("byteStride", t.itemsize * w)
        raw = np.frombuffer(self.b, np.uint8)
        rows = at + np.arange(a["count"])[:, None] * step + np.arange(t.itemsize * w)[None]
        x = raw[rows].reshape(-1).view(t).reshape(a["count"], w)
        if a.get("normalized"):
            x = x.astype(np.float32) / np.iinfo(t).max
        return x

    def picture(self, k):
        i = self.j["images"][self.j["textures"][k]["source"]]
        v = self.j["bufferViews"][i["bufferView"]]
        return Image.open(io.BytesIO(self.b[v.get("byteOffset", 0):v.get("byteOffset", 0) + v["byteLength"]]))

    def parts(self):
        """(material, positions, normals, uv, colour, joints, weights, triangles) of every primitive."""
        for m in self.j["meshes"]:
            for p in m["primitives"]:
                a = p["attributes"]
                n = self.j["accessors"][a["POSITION"]]["count"]
                mat = self.j["materials"][p["material"]]
                base = mat["pbrMetallicRoughness"].get("baseColorFactor", [1, 1, 1, 1])[:3]
                colour = self.read(a["COLOR_0"])[:, :3].astype(np.float32) if "COLOR_0" in a else np.ones((n, 3), np.float32)
                uv = self.read(a["TEXCOORD_0"]).astype(np.float32) if "TEXCOORD_0" in a else np.zeros((n, 2), np.float32)
                weights = self.read(a["WEIGHTS_0"]).astype(np.float32)
                yield [mat["name"], self.read(a["POSITION"]).astype(np.float32), self.read(a["NORMAL"]).astype(np.float32), uv, colour * base,
                       self.read(a["JOINTS_0"]).astype(int), weights / weights.sum(1, keepdims=True), self.read(p["indices"]).reshape(-1, 3).astype(int)]

    def local(self, i, pose=None):
        x = {**self.j["nodes"][i], **(pose or {}).get(i, {})}
        X, Y, Z, w = x.get("rotation", [0, 0, 0, 1])
        m = np.eye(4)
        m[:3, :3] = np.array([[1 - 2 * (Y * Y + Z * Z), 2 * (X * Y - Z * w), 2 * (X * Z + Y * w)], [2 * (X * Y + Z * w), 1 - 2 * (X * X + Z * Z), 2 * (Y * Z - X * w)],
                              [2 * (X * Z - Y * w), 2 * (Y * Z + X * w), 1 - 2 * (X * X + Y * Y)]]) * x.get("scale", [1, 1, 1])
        m[:3, 3] = x.get("translation", [0, 0, 0])
        return m

    def world(self, pose=None):
        out = {}

        def at(i):
            if i not in out:
                p = self.parent.get(i)
                out[i] = self.local(i, pose) if p is None else at(p) @ self.local(i, pose)
            return out[i]
        return np.array([at(i) for i in self.joints])

    def clip(self, name, frames):
        a = next(x for x in self.j["animations"] if x["name"] == name)
        tracks = [(c["target"]["node"], c["target"]["path"], self.read(a["samplers"][c["sampler"]]["input"])[:, 0], self.read(a["samplers"][c["sampler"]]["output"])) for c in a["channels"]]
        t0, t1 = min(t[2][0] for t in tracks), max(t[2][-1] for t in tracks)
        out = []
        for f in range(frames):
            t, pose = t0 + (t1 - t0) * f / frames, {}
            for node, path, key, val in tracks:
                k = int(np.clip(np.searchsorted(key, t, "right") - 1, 0, len(key) - 2)) if len(key) > 1 else 0
                if len(key) > 1:
                    u, p, q = (t - key[k]) / (key[k + 1] - key[k]), val[k], val[k + 1]
                    if path == "rotation" and np.dot(p, q) < 0:
                        q = -q
                    v = p + (q - p) * np.clip(u, 0, 1)
                else:
                    v = val[0]
                if path == "rotation":
                    v = v / np.linalg.norm(v)
                pose.setdefault(node, {})[path] = [float(x) for x in v]
            out.append(self.world(pose))
        return np.array(out), float(t1 - t0)


def turn(axis, a):
    x, y, z = axis
    c, s = math.cos(a), math.sin(a)
    m = np.eye(4)
    m[:3, :3] = np.array([[c + x * x * (1 - c), x * y * (1 - c) - z * s, x * z * (1 - c) + y * s], [y * x * (1 - c) + z * s, c + y * y * (1 - c), y * z * (1 - c) - x * s],
                          [z * x * (1 - c) - y * s, z * y * (1 - c) + x * s, c + z * z * (1 - c)]])
    return m


class Body:
    """Poses by turning bones about the axes of the animal: +x turns the nose down."""
    X, Y, Z = (1, 0, 0), (0, 1, 0), (0, 0, 1)

    def __init__(self, g):
        self.g, self.rest = g, g.world()
        up = [g.joints.index(g.parent[i]) if g.parent.get(i) in g.joints else -1 for i in g.joints]
        self.under = {}
        for k, name in enumerate(g.names):
            self.under[name] = [i for i in range(len(up)) if self.chain(up, i, k)]
        self.neck = sorted(n for n in g.names if n.startswith("neck"))
        self.tail = sorted(n for n in g.names if n.startswith("tail"))
        self.nose = sorted(n for n in g.names if n.startswith("nose"))
        self.ears = [n for n in g.names if n.startswith("ear")]

    @staticmethod
    def chain(up, i, k):
        while i >= 0:
            if i == k:
                return True
            i = up[i]
        return False

    def pose(self, turns):
        w = self.rest.copy()
        for name, axis, a in turns:
            if name not in self.under or not a:
                continue
            k, t = self.g.names.index(name), np.eye(4)
            t[:3, 3] = w[k][:3, 3]
            back = np.eye(4)
            back[:3, 3] = -w[k][:3, 3]
            m = t @ turn(axis, a) @ back
            for i in self.under[name]:
                w[i] = m @ w[i]
        return w

    def sway(self, u, still=1.):
        """Ears, tail and head of an animal that stands: every wave closes over the clip."""
        s = lambda n, p=0.: math.sin(2 * math.pi * (n * u + p))
        flick = max(0., s(2, .1)) ** 6
        out = [(n, self.Z, .10 * s(1, .13 * k) + .16 * s(3, .2 - .12 * k)) for k, n in enumerate(self.tail)]
        out += [(n, self.Y, (.10 * s(1, .3) + .30 * flick * (k == 0) + .12 * s(2, .45)) * (1 if n.endswith("L") else -1)) for k, n in enumerate(self.ears)]
        out += [(n, self.Y, .05 * still * s(1, .05)) for n in self.neck] + [("head", self.Y, .07 * still * s(1, .02))]
        out += [(n, self.X, .05 * s(1, .1 * k) - .03 * k) for k, n in enumerate(self.nose)] + [(n, self.Z, .07 * s(1, .4 - .1 * k)) for k, n in enumerate(self.nose)]
        return out

    def down(self, k):
        """The head lowered by k of the way to the ground."""
        return [(n, x, a * k) for n, x, a in self.reach]

    def aim(self, parts):
        """How far the neck turns until the mouth is at the grass. A trunk goes there instead of the neck."""
        head = self.g.names.index("head")
        body = next(p for p in parts if p[0] == "skin")
        own = body[1][(body[5] == head).astype(float).__mul__(body[6]).sum(1) > .7]
        mouth = np.append(own[own[:, 2].argmax()], 1.)
        inv = np.linalg.inv(self.rest[head])
        if self.nose:
            self.reach = [("head", self.X, .10)] + [(n, self.X, [.10, .10, -.12, -.35][min(k, 3)]) for k, n in enumerate(self.nose)]
            return
        # The neck goes down and forward, the head turns back up against it, so that it hangs with the mouth at the grass.
        share = [1.25, .9, .6, .4][:len(self.neck)]
        nose = own[own[:, 2].argmax()] - self.rest[head][:3, 3]
        droop = math.atan2(-nose[1], nose[2])                       # how far the head hangs already
        best = (9., 0., 0.)
        for a in np.linspace(0, .8, 81):
            total = a * sum(share)
            back = min(1.25 - droop - total, .1)
            self.reach = [(n, self.X, a * s) for n, s in zip(self.neck, share)] + [("head", self.X, back)]
            best = min(best, (abs((self.pose(self.down(1))[head] @ inv @ mouth)[1] - .04 * mouth[1]), a, back))
        off, a, back = best
        if off > .22 * mouth[1]:                                    # a giraffe eats from trees: it only dips its head
            a, back = .14, .12
        self.reach = [(n, self.X, a * s) for n, s in zip(self.neck, share)] + [("head", self.X, back)]
        self.left = off

    def flight(self):
        """Wings that beat from the shoulder to the tip, the hand later than the arm; and still wings of a bird that turns left."""
        s = lambda u, p=0.: math.sin(2 * math.pi * (u - p))
        both = lambda k, a: [(f"wing{k}L", self.Z, a), (f"wing{k}R", self.Z, -a)]
        out = {"flap": [], "soar": []}
        for f in range(FLIGHT["flap"]):
            u = f / FLIGHT["flap"]
            w = self.pose(both(1, .08 + .50 * s(u)) + both(2, -.06 + .26 * s(u, .10)) + both(3, -.05 + .34 * s(u, .19)) + [("tail1", self.X, .06 * s(u, .2))])
            w[:, 1, 3] -= .05 * self.span * s(u, -.02)                        # the body goes up as the wings go down
            out["flap"].append(w)
        for f in range(FLIGHT["soar"]):
            u = f / FLIGHT["soar"]
            w = self.pose(both(1, .10 + .02 * s(u)) + both(2, .02 + .015 * s(2 * u, .1)) + both(3, .05 + .03 * s(2 * u, .3)) + [("tail1", self.Z, -.10 + .10 * s(u, .4)), ("head", self.Z, .22), ("head", self.Y, .12 * s(u))])
            k = turn(self.Z, -.38 + .05 * s(u, .2))                           # banked about the body
            t, back = np.eye(4), np.eye(4)
            t[:3, 3], back[:3, 3] = self.rest[self.g.names.index("chest")][:3, 3], -self.rest[self.g.names.index("chest")][:3, 3]
            out["soar"].append(t @ k @ back @ w)
        return out

    def clips(self):
        out = {}
        n = FRAMES["idle"]
        out["idle"] = [self.pose(self.sway(f / n)) for f in range(n)]
        n = FRAMES["graze"]
        out["graze"] = [self.pose(self.down(1) + self.sway(f / n, .5) + [("head", self.X, .035 * math.sin(6 * math.pi * f / n)), (self.neck[0], self.Y, .10 * math.sin(2 * math.pi * f / n))]
                                  + [(b, self.X, .10 * math.sin(2 * math.pi * (f / n - .1 * k))) for k, b in enumerate(self.nose)]) for f in range(n)]
        n = FRAMES["lower"]
        ease = lambda t: t * t * (3 - 2 * t)
        out["lower"] = [self.pose(self.down(ease(f / (n - 1)))) for f in range(n)]
        return out


def hairs(part, share):
    """Every so many of the loose strands of a mane or a tail; the rest grow a little wider to cover for them."""
    if share >= 1:
        return part
    name, pos, nor, uv, col, joints, weights, tri = part
    root = np.arange(len(pos))
    while True:
        low = np.minimum.reduce([root[tri[:, 0]], root[tri[:, 1]], root[tri[:, 2]]])
        new = root.copy()
        for k in range(3):
            np.minimum.at(new, tri[:, k], low)
        if (new == root).all():
            break
        root = new
    ids, which = np.unique(root, return_inverse=True)
    keep = (np.arange(len(ids)) * share % 1) < share if share else np.zeros(len(ids), bool)
    pos = pos.copy()
    mid = np.stack([np.bincount(which, pos[:, k], len(ids)) for k in range(3)], 1) / np.bincount(which, minlength=len(ids))[:, None]
    pos[:, 0] += (pos[:, 0] - mid[which][:, 0]) * (min(1 / max(share, .1), 3) - 1)
    return [name, pos, nor, uv, col, joints, weights, tri[keep[which[tri[:, 0]]]]]


def level(parts, box):
    """One mesh of 28 bytes a vertex: position and part, normal, uv, colour, bones, weights."""
    rows, tris, n = [], [], 0
    for name, pos, nor, uv, col, joints, weights, tri in parts:
        if not len(tri):
            continue
        used, tri = np.unique(tri, return_inverse=True)
        q = np.zeros(len(used), np.dtype([("p", "<i2", 3), ("m", "<i2"), ("n", "i1", 4), ("t", "<u2", 2), ("c", "u1", 4), ("j", "u1", 4), ("w", "u1", 4)]))
        q["p"] = np.round(np.clip((pos[used] - box[0]) / box[1], -1, 1) * 32767)
        q["m"] = {"skin": 0, "hair": 1, "eye": 2}[name]
        q["n"][:, :3] = np.round(nor[used] * 127)
        q["t"] = np.round(np.clip(uv[used], 0, 1) * 65535)
        q["c"][:, :3] = np.round(np.sqrt(np.clip(col[used], 0, 1)) * 255)
        q["j"] = joints[used]
        w = np.round(weights[used] * 255).astype(int)
        w[np.arange(len(w)), w.argmax(1)] += 255 - w.sum(1)
        q["w"] = w
        rows.append(q)
        tris.append(tri.reshape(-1, 3) + n)
        n += len(used)
    if n > 65535:
        raise SystemExit("more than 65535 vertices in a level")
    return np.concatenate(rows).tobytes(), np.concatenate(tris).astype("<u2").tobytes(), n


def pack(src, name, out, tool):
    g = Glb(src / f"{name}.glb")
    facts = json.loads((src / f"{name}.json").read_text(encoding="utf-8"))
    parts = list(g.parts())
    skin = [p for p in parts if p[0] == "skin"]
    low, high = np.min([p[1].min(0) for p in parts], 0), np.max([p[1].max(0) for p in parts], 0)
    box = ((low + high) / 2, float((high - low).max() / 2 * 1.02))
    total = sum(len(p[7]) for p in parts if p[0] != "hair")
    levels = []
    for want, share in LEVELS:
        keep = [hairs(p, share) for p in parts if p[0] == "hair"]
        if total > want:
            with tempfile.TemporaryDirectory() as t:
                for rough in ([True] if 1000 < want < 5000 else [False, True] if want <= 1000 else [False]):   # -sa reaches the number, but may eat thin legs
                    r = subprocess.run([*tool, "-i", str(src / f"{name}.glb"), "-o", t + "/x.glb", "-noq", "-kn", "-km", "-si", f"{want / total:.4f}", *["-sa"] * rough], capture_output=True, text=True)
                    if r.returncode:
                        raise SystemExit(f"gltfpack {name}: {r.stderr or r.stdout}")
                    q = Glb(t + "/x.glb")
                    if sum(len(p[7]) for p in q.parts() if p[0] != "hair") < 2.5 * want:
                        break
                order = np.array([g.names.index(n) for n in q.names])
                small = [p for p in q.parts() if p[0] != "hair"]
                for p in small:
                    p[5] = order[p[5]]
        else:
            small = [p for p in parts if p[0] != "hair"]
        levels.append(level(small + keep, box))
    bind = g.read(g.j["skins"][0]["inverseBindMatrices"]).reshape(-1, 4, 4).transpose(0, 2, 1).astype(float)
    b = Body(g)
    flies = "wing1L" in g.names
    if flies:
        b.span = facts["wide"] / 2
        clips, beat, frames = b.flight(), .28 * math.sqrt(facts["kg"] / .8) ** .67, FLIGHT       # larger birds beat slower
    else:
        b.aim(parts)
        clips, frames = b.clips(), FRAMES
        clips["walk"], beat = g.clip("Walk", FRAMES["walk"])
    rows, table = [], {}
    for c in frames:
        table[c] = [len(rows), frames[c]]
        rows += [(w @ bind)[:, :3, :] for w in clips[c]]
    bones = np.array(rows).astype("<f4")                            # frame, bone, three rows of the matrix
    skin = next(m for m in g.j["materials"] if m["name"] == "skin")
    colour, normal = [g.picture(k["index"]).convert("RGB").resize((1024, 1024), Image.LANCZOS) for k in (skin["pbrMetallicRoughness"]["baseColorTexture"], skin["normalTexture"])]
    sheet = Image.new("RGB", (2048, 1024))
    sheet.paste(colour, (0, 0))
    sheet.paste(normal, (1024, 0))
    sheet.save(out / f"{name}.webp", "WEBP", quality=84, method=5)
    head = struct.pack("<4I", len(levels), len(rows), len(g.names), 0) + b"".join(struct.pack("<2I", n, len(i) // 2) for _, i, n in levels)
    body = head + b"".join(v + i + b"\0" * (-len(i) % 4) for v, i, _ in levels) + bones.astype("<f2").tobytes()
    (out / f"{name}.bin").write_bytes(zlib.compress(body, 9))
    r = lambda x, k=4: round(float(x), k)
    print(f"{name}: {[len(i) // 6 for _, i, _ in levels]} triangles, {len(g.names)} bones, mouth {getattr(b, "left", 0):.2f} m off the grass, {(out / f'{name}.bin').stat().st_size // 1024} + {(out / f'{name}.webp').stat().st_size // 1024} KB")
    return {"middle": [r(x) for x in box[0]], "half": r(box[1], 5), "clips": table, "beat": r(beat), "speed": facts["speed"], "top": facts["top"], "long": facts["long"],
            **{k: facts[k] for k in ("latin", "kg", "id", "wide") if k in facts}}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("src", type=Path)
    ap.add_argument("names", nargs="*")
    ap.add_argument("--gltfpack", required=True, help="gltfpack program or its cli.js")
    ap.add_argument("--out", type=Path, default=HERE / "atlas" / "fauna")
    a = ap.parse_args()
    a.out.mkdir(parents=True, exist_ok=True)
    tool = ["node", a.gltfpack] if a.gltfpack.endswith(".js") else [a.gltfpack]
    index = a.out / "fauna.json"
    table = json.loads(index.read_text(encoding="utf-8")) if index.exists() else {}
    for name in a.names or sorted(f.stem for f in a.src.glob("*.glb")):
        table[name] = pack(a.src, name, a.out, tool)
    index.write_text(json.dumps(dict(sorted(table.items())), separators=(",", ":")) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
