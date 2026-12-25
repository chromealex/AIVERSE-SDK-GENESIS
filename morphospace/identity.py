"""E1/1 endpoint identity. Only construction slots and ancestry enter the key."""
import re

from . import traits


def _require(ok, reason):
    if not ok:
        raise ValueError("identity: " + reason)


_N = r"(?:0|[1-9][0-9]*)"
_GROUP = re.compile(rf"appendage/({_N})/(paired|ring|single)/({_N})/([LRN])")
_CHILD = re.compile(rf"(stem|branch|leaf|rib|sensor|digit|feather)/{_N}")
_PAIR = re.compile(rf"leaflet/{_N}/[LR]")
_KINDS = traits.APPENDAGE["properties"]["kind"]["enum"]


def _validate(role, local, parent, parent_slot):
    group = _GROUP.fullmatch(local)
    if group:
        allowed = ("body", "head") if role in ("antenna", "beak") else ("body",)
        _require(role in _KINDS and parent in allowed, "appendage parent or kind")
        _require((group[2] == "paired") == (group[4] != "N"), "layout and side")
        return group[2] == "paired"
    if _PAIR.fullmatch(local):
        _require(role == "leaflet" and parent == "leaf", "leaflet parent or role")
        return True
    if local in ("body", "neck", "head", "tail"):
        allowed = {"body": (None,), "neck": ("body",),
                   "head": ("body", "neck"), "tail": ("body",)}
        _require(role == local and parent in allowed[local], "axial ancestry")
        return False
    child = _CHILD.fullmatch(local)
    _require(child and role == child[1], "unknown local slot or role")
    if role in ("digit", "feather"):
        _require(_GROUP.fullmatch(parent_slot), "missing appendage parent")
        _require(role != "feather" or parent in ("wing", "tail"), "feather parent")
    elif role == "sensor":
        _require(parent in ("head", "body"), "sensor parent")
    elif role == "stem":
        _require(parent is None, "non-root stem")
    else:
        _require(parent in ("stem", "branch"), "plant parent")
    return False


def index(plan, slots):
    """Combine explicit local slots in parent-first order. No geometry matching."""
    parts = plan.get("parts") if type(plan) is dict else None
    _require(type(parts) is list and parts and type(slots) is dict, "plan or slots")
    result, roles, used, pairs = {}, {}, set(), {}
    for part in parts:
        _require(type(part) is dict and "parent" in part, "part fields")
        key, role, parent = part.get("id"), part.get("role"), part["parent"]
        _require(type(key) is str and key and key not in result, "duplicate or invalid id")
        _require(type(role) is str and type(slots.get(key)) is str, "role or slot")
        _require(parent is None or (type(parent) is str and parent in result), "missing parent")
        local = slots[key]
        paired = _validate(role, local, roles.get(parent), slots.get(parent, ""))
        _require((parent, local) not in used, "ambiguous sibling slot")
        used.add((parent, local))
        if paired:
            pairs.setdefault((parent, role, local[:-1]), set()).add(local[-1])
        prefix = "" if parent is None else result[parent] + "/"
        result[key] = prefix + role + ":" + local
        roles[key] = role
    _require(result.keys() == slots.keys(), "orphan slot")
    _require(all(s == {"L", "R"} for s in pairs.values()), "incomplete symmetry")
    return result


def match(left, right):
    """Classify resolved endpoint keys in a traversal-independent order."""
    for mapping in (left, right):
        _require(type(mapping) is dict and mapping and
                 all(type(v) is str and v for v in mapping.values()), "invalid mapping")
        _require(len(set(mapping.values())) == len(mapping), "ambiguous mapping")
    a, b = set(left.values()), set(right.values())
    return {"keep": sorted(a & b), "drop": sorted(a - b), "add": sorted(b - a)}


def resolve(vector, seed, plan):
    """Bind a complete unmodified V1 endpoint. Never renumber an active subset."""
    from . import animal_events, animals, plant_events

    v = traits.validate(vector)
    traits.validate_seed(seed)
    parts = plan.get("parts") if type(plan) is dict else None
    _require(type(parts) is list and parts, "endpoint")
    local = {}
    if v["plant"] < 1:
        local = animal_events.slots(v, seed)
        reference = animals.build(v, seed)["parts"]
        _require(len(reference) == len(local) and len(parts) >= len(reference), "animal count")
        # Exact endpoint provenance prevents a relabelled sibling swap.
        # Geometry never participates in cross-endpoint correspondence.
        _require(parts[:len(reference)] == reference, "animal endpoint differs from construction")
    if v["plant"] > 0:
        botanical = plant_events.bind(v, seed, parts[len(local):])
        _require(not (local.keys() & botanical.keys()), "owner collision")
        local.update(botanical)
    return index(plan, local)


def slots(vector, plan, seed):
    """C25 positional spelling, with plan before seed."""
    return resolve(vector, seed, plan)
