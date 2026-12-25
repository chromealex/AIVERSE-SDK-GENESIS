"""Q1/1. Join validated surface intent to ordered organ roles, before meshing."""
from . import traits

ANIMAL_ROLES = ("body", "neck", "head", "sensor", "feather",
                *traits.APPENDAGE["properties"]["kind"]["enum"])
PLANT_ROLES = ("stem", "branch", "rib", "leaf", "leaflet", "trap", "tooth", "pitcher", "lid")


def resolve(vector, plan):
    """Keep the original cover and role separate for C5, with no label dispatch."""
    v = traits.validate(vector)
    parts = plan.get("parts") if type(plan) is dict else None
    if type(parts) is not list or not parts:
        raise ValueError("missing Q1 parts")
    result = {}
    for part in parts:
        if type(part) is not dict:
            raise ValueError("invalid Q1 part")
        key = part.get("id")
        if type(key) is not str or not key or key in result:
            raise ValueError("invalid or duplicate Q1 part ID")
        role = part.get("role")
        if type(role) is not str or not (
            (v["plant"] < 1 and role in ANIMAL_ROLES) or
            (v["plant"] > 0 and role in PLANT_ROLES)
        ):
            raise ValueError("missing or incompatible Q1 organ role")
        cover = traits.validate_cover(part.get("cover"))
        if cover != v["cover"]:
            raise ValueError("Q1 cover differs from snapshot")
        result[key] = {"cover": cover, "role": role}
    return result
