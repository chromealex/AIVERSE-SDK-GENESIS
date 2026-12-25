"""E1 plant endpoint addresses. Only C25 schedules changes to the active set."""
from . import plants, traits


def _construction(v):
    """Mirror plants.build's discrete emission loops, including breadth limits.

    Indices below refer only to the immutable endpoint construction. Geometry,
    seed noise and station density cannot move a slot to another lineage.
    """
    if not v["plant"]:
        return
    level = list(range(v["axes"]))
    for i in level:
        yield None, "stem", f"stem/{i}"
    stems = level.copy()
    for _ in range(v["orders"]):
        if not v["branches"]:
            break
        fan = min(v["branches"], max(1, 96 // len(level)))
        start = len(stems)
        for parent in level:
            for j in range(fan):
                yield parent, "branch", f"branch/{j}"
        level = list(range(start, start + fan * len(level)))
        stems.extend(level)

    ribs = min(v["ribs"], max(1, 256 // len(stems)))
    for parent in stems:
        for j in range(ribs):
            yield parent, "rib", f"rib/{j}"

    count = min(v["leaves"], max(1, 256 // len(level)))
    if not count:
        return
    divisions = min(v["leafDivisions"], max(1, 448 // (count * len(level))))
    blade = len(stems) * (1 + ribs)
    for parent in level:
        for j in range(count):
            yield parent, "leaf", f"leaf/{j}"
            for k in range(divisions):
                for side in ("L", "R"):
                    yield blade, "leaflet", f"leaflet/{k}/{side}"
            blade += 1 + 2 * divisions


def slots(vector, seed):
    """C18 local slots keyed by the original plants.build ID, before any event."""
    traits.validate_seed(seed)
    v = traits.validate(vector)
    return {f"p{i}": slot for i, (_, _, slot) in enumerate(_construction(v))}


def bind(vector, seed, parts):
    """Verify an ordered endpoint against construction before C18 path indexing."""
    traits.validate_seed(seed)
    if type(parts) is not list:
        raise ValueError("expected plant endpoint list")
    result = {}
    for i, (part, spec) in enumerate(zip(parts, _construction(traits.validate(vector)), strict=True)):
        parent, role, slot = spec
        key = f"p{i}"
        expected = None if parent is None else f"p{parent}"
        if (type(part) is not dict or part.get("id") != key or "parent" not in part
                or part["parent"] != expected or part.get("role") != role):
            raise ValueError(f"invalid plant endpoint lineage at {key}")
        result[key] = slot
    # Check provenance after slot construction. Substituted geometry, even
    # under unchanged labels, cannot participate as an original endpoint.
    if parts != plants.build(vector, seed)["parts"]:
        raise ValueError("plant endpoint differs from original construction")
    return result


def dependencies(parts, addresses):
    """Plant lineage ledger for an endpoint or a C25 active snapshot.

    Keys are full C18 addresses, not transient p-numbers. The returned
    mapping is also the input to changes(). Pair sides must move together.
    """
    if type(parts) is not list or type(addresses) is not dict:
        raise ValueError("invalid plant event inputs")
    ancestry = {"stem": (None,), "branch": ("stem", "branch"),
                "rib": ("stem", "branch"), "leaf": ("stem", "branch"),
                "leaflet": ("leaf",)}
    result = {}
    seen = {None: (None, None)}
    pairs = {}
    for part in parts:
        if type(part) is not dict or "parent" not in part:
            raise ValueError("invalid event part")
        key, role, parent = part.get("id"), part.get("role"), part["parent"]
        if (type(key) is not str or not key or key in seen or type(role) is not str
                or (parent is not None and type(parent) is not str) or parent not in seen):
            raise ValueError("invalid event hierarchy")
        path = addresses.get(key)
        if type(path) is not str or not path:
            raise ValueError("missing event address")
        seen[key] = (path, role)
        if role not in ancestry:
            continue
        base, parent_role = seen[parent]
        prefix = (base + "/" if base else "") + role + ":" + role + "/"
        if parent_role not in ancestry[role] or not path.startswith(prefix) or path in result:
            raise ValueError("ambiguous plant ancestry")
        rank, sep, side = path[len(prefix):].partition("/")
        if not rank.isascii() or not rank.isdecimal() or (rank.startswith("0") and len(rank)>1):
            raise ValueError("invalid plant rank")
        if role == "leaflet":
            if side not in ("L", "R"):
                raise ValueError("invalid leaflet side")
            pairs.setdefault(prefix + rank, set()).add(side)
        elif sep:
            raise ValueError("unexpected plant suffix")
        result[path] = base
    if len(addresses) != len(parts) or any(len(sides) != 2 for sides in pairs.values()):
        raise ValueError("orphaned address or incomplete leaflet pair")
    return result


def changes(before, after):
    """Atomic semantic delta between two dependencies() results, parents first."""
    if any(before[k] != after[k] for k in before.keys() & after.keys()):
        raise ValueError("changed persistent parent")
    return {"add": sorted(after.keys() - before.keys()),
            "drop": sorted(before.keys() - after.keys())}
