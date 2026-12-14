"""Opt-in R4 CPU authoring path. The Q1/R2 default is unchanged."""
# GPU-TWIN: exempt — offline asset construction, outside engine ticks.
from math import isfinite

from .. import mesh, q1
from ..q1 import require


def config(primitives):
    """Fixed dyadic lattice in metres, not a resolution tuning interface."""
    require(bool(primitives), "empty primitive set")
    for p in primitives:
        require(len(p["lo"]) == len(p["hi"]) == 3 and
                all(isfinite(a) and isfinite(b) and a < b
                    for a, b in zip(p["lo"], p["hi"])) and
                isfinite(p["radius"]) and p["radius"] > 0, "primitive extent")
    lo = tuple(map(min, zip(*(p["lo"] for p in primitives))))
    hi = tuple(map(max, zip(*(p["hi"] for p in primitives))))
    span = max(b-a for a, b in zip(lo, hi))
    origin = tuple(a + (b-a)*0.5 - span for a, b in zip(lo, hi))
    step = 2*span / (1 << 18)
    require(isfinite(step) and step > 0 and
            all(isfinite(x) and x+step > x for x in origin), "lattice precision")
    return dict(origin=origin, step=step, depth=18, samples_per_radius=4,
                max_nodes=1000000, max_leaves=250000, max_samples=1500000,
                max_triangles=900000)


def lattice(cfg, sample, stats):
    cache = {}
    n = 1 << cfg["depth"]
    step = cfg["step"]
    x, y, z = cfg["origin"]
    stats["samples"] = 0

    def value(i, j, k):
        require(type(i) is type(j) is type(k) is int and
                0 <= i <= n and 0 <= j <= n and 0 <= k <= n, "lattice address")
        key = (i, j, k)
        if key not in cache:
            require(len(cache) < cfg["max_samples"], "sample budget")
            d, _ = sample((x+i*step, y+j*step, z+k*step))
            require(isfinite(d), "nonfinite distance")
            require(d > 0 or (0 not in key and n not in key), "root contact")
            cache[key] = d
            stats["samples"] = len(cache)
        return cache[key]

    return value


def _start(plan, slots, stats):
    if stats is None:
        stats = {}
    stats.clear()
    stats["stage"] = "preflight"
    try:
        stats["span"] = q1.preflight(plan)
        mesh.preflight(plan)
    except (KeyError, TypeError, OverflowError) as exc:
        raise ValueError("malformed plan") from exc
    names = {p["id"] for p in plan["parts"]}
    if slots is not None:
        require(isinstance(slots, dict) and set(slots) == names and
                all(isinstance(s, str) and s for s in slots.values()) and
                len(set(slots.values())) == len(names), "invalid active slots")
    stats.update(parts=len(names), planSha256=q1.digest(plan))
    return stats


def _surface(plan, stats):
    from . import attribution, extract, field, refine, tree, union
    stats["stage"] = "field"
    primitives = field.prepare(plan)
    require([p["owner"] for p in primitives] ==
            [p["id"] for p in plan["parts"] for _ in p["points"][1:]],
            "incomplete sweep")
    cfg = config(primitives)
    stats.update(primitives=len(primitives), step=cfg["step"], stage="contacts")
    sample = union.checked(plan, primitives)
    stats["stage"] = "tree"
    value = lattice(cfg, sample, stats)
    decide = refine.prepare(primitives, cfg)
    stats["nodes"] = 0

    def counted(center, size, values):
        stats["nodes"] += 1
        return decide(center, size, values)

    leaves = tree.build(cfg, value, counted)
    stats["leaves"] = len(leaves)
    require(0 < len(leaves) <= cfg["max_leaves"], "leaf count")
    stats["stage"] = "extract"
    raw = extract.extract(leaves, cfg, value)
    del leaves, value
    stats.update(vertices=len(raw["positions"]), triangles=len(raw["indices"])//3)
    require(0 < len(raw["indices"]) <= 3*cfg["max_triangles"] and
            len(raw["indices"]) % 3 == 0, "triangle count")
    stats["stage"] = "attribution"
    attributed = attribution.assign(plan, raw, sample)
    stats["stage"] = "weld"
    surface = mesh.finish(plan, attributed)
    require(q1.digest(plan) == stats["planSha256"], "plan changed")
    stats.update(stage="surface", joins=len(surface["joins"]))
    return surface


def build(plan, *, slots=None, stats=None):
    """Return a welded mesh. On refusal stats retains the last entered stage."""
    return _surface(plan, _start(plan, slots, stats))


def export_active(vector, seed, plan, *, slots=None, stats=None):
    """Return GLB bytes and the standard Q1 face and seam sidecar."""
    stats = _start(plan, slots, stats)
    from .. import covers, glb
    from . import materials, rig, uv
    stats["stage"] = "covers"
    fields = covers.resolve(vector, plan)
    surface = _surface(plan, stats)
    stats["stage"] = "uv"
    surface = uv.build(plan, surface)
    stats["stage"] = "rig"
    skin = rig.build(plan, surface)
    stats["uvCopies"] = uv.check_skin(surface, skin)
    stats["stage"] = "materials"
    pbr = materials.build(plan, surface, fields, seed)
    stats["stage"] = "glb"
    data = glb.export(surface, skin, pbr)
    require(q1.digest(plan) == stats["planSha256"], "plan changed")
    sidecar = q1.bind(data, plan, surface, pbr)
    stats.update(stage="exported", bytes=len(data))
    return data, sidecar
