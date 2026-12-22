"""Trees and bushes of the living world: the skeletons and leaves of plants.py as three plain meshes each.

    pip install bpy pillow scipy
    python tools/blender/trees.py ATLAS examples/scene/kit

ATLAS holds foliage.webp and relief.webp (plants.py --web writes them). The planet viewer turns its far leaves
to the camera; a game mesh cannot, so here every level is made of fixed cards: sprays on the shoots beside you,
fewer and larger sprays farther off. Writes trees.glb (meshes <kind>.<variant>.<level>,
primitives bark and leaves, a crown's own shade in the vertex colour), trees_leaves.png (grey leaves, alpha)
and trees_relief.jpg (normals). The colour of a leaf belongs to the planet and its season.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import sys
from pathlib import Path
from types import SimpleNamespace

import numpy as np
from PIL import Image

from kit import Glb
from plants import CARD, Mesh, broadleaf, bush, cards, conifer, openness, sprays, thin_out, unit, wood


def fewer(mesh, rng, p, d, light, names, n, scale):
    """The same sprays, fewer and larger: far off a leaf twice its size still reads as leaves and gaps."""
    i = thin_out(rng, p, n)
    cards(mesh, rng, p[i] - d[i] * .2 * scale, d[i], light[i], names, scale, .9)


# kind: grower, seeds, leaves on shoots thinner than, share of them, pictures and their size, (count, size) of the two far levels
PLAN = (("broad", broadleaf, (11, 12, 13), .016, .30, ("broad.a", "broad.b"), 1.12, ((760, 1.95), (230, 3.0))),
        ("needle", conifer, (21, 22), .0125, .62, ("needle.a", "needle.b"), .92, ((1100, 1.55), (330, 2.5))),
        ("bush", bush, (31, 32), .0062, .22, ("small.a", "small.b"), .62, ((330, .98), (90, 1.7))))


def pieces(mesh):
    """The mesh of plants.py as wood and leaves, wound so that the face of a leaf looks out of the crown."""
    v, i = mesh.done()
    p, f = v[:, :3] + v[:, 3:6], i.reshape(-1, 3)
    out = []
    for name, leaf in (("bark", False), ("leaves", True)):
        t = f[(v[f[:, 0], 6] == CARD) == leaf]
        if not len(t):
            continue
        used, t = np.unique(t, return_inverse=True); t = t.reshape(-1, 3)
        q, n = p[used], unit(v[used, 9:12])
        a, b, c = q[t[:, 0]], q[t[:, 1]], q[t[:, 2]]
        away = (np.cross(b - a, c - a) * n[t].sum(1)).sum(1) < 0
        t[away] = t[away][:, [0, 2, 1]]
        # Metres of the grown tree; leaves come four corners to a card, so the scene can move a card and keep its shape.
        out.append(SimpleNamespace(surface=name, tint=(1, 1, 1), two=leaf, paint=False, v=q, n=n,
                                   uv=v[used, 7:9], f=t, colour=np.clip((.22 + .82 * v[used, 12]) * (.86 + .28 * v[used, 17]), 0, 1)))
    return out


if __name__ == "__main__":
    source, out = Path(sys.argv[1]), Path(sys.argv[2])
    glb = Glb()
    for kind, grow, seeds, thin, share, near, size, levels in PLAN:
        for k, seed in enumerate(seeds):
            rng = np.random.default_rng(seed + 100)
            sk, H, R = grow(seed)
            p, d = sprays(rng, sk, thin, share)
            light, top = openness(p, H, R, R * .22), sk.r.max()
            a = Mesh(H, R); wood(a, sk, thin * .75, 11, 2); cards(a, rng, p, d, light, near, size)
            b = Mesh(H, R); wood(b, sk, top * .16, 7, 3); fewer(b, rng, p, d, light, near, *levels[0])
            c = Mesh(H, R); wood(c, sk, top * .45, 4, 6); fewer(c, rng, p, d, light, near, *levels[1])
            for level, m in enumerate((a, b, c)):
                parts = pieces(m)
                glb.mesh(f"{kind}.{k}.{level}", parts)
                print(f"{kind}.{k}.{level}: {sum(len(q.f) for q in parts)} triangles")
    glb.write(out / "trees.glb")
    leaves = np.asarray(Image.open(source / "foliage.webp").convert("RGBA"))
    grey = (leaves[..., 0] // 4 * 4).astype(np.uint8)
    Image.fromarray(np.stack([grey, np.where(leaves[..., 3] < 6, 0, leaves[..., 3] // 8 * 8 + 7).astype(np.uint8)], -1), "LA").save(out / "trees_leaves.png", optimize=True)
    Image.open(source / "relief.webp").convert("RGB").resize((1024, 1024), Image.LANCZOS).save(out / "trees_relief.jpg", quality=85)
