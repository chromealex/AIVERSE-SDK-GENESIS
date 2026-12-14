"""Morphospace 1.0, stage 1. Pure JSON traits. Distances m, angles rad, Y up, +Z forward."""
import json
import math

VERSION = "morphospace/1"
PI = math.pi
# Append-only vocabulary. JSON carries exact strings, never ordinal indices.
COVERS = ("smooth", "scales", "fur", "feathers", "shell", "cloth",
          "bark", "ribs", "skin", "leaf", "chitin", "mucous")


def number(low, high, default, unit="ratio"):
    return dict(type="number", minimum=low, maximum=high, default=default, unit=unit)


def count(low, high, default):
    return dict(type="integer", minimum=low, maximum=high, default=default, unit="count")


def choice(*values):
    return dict(type="string", enum=list(values), default=values[0])


def color(rgb):
    return dict(type="array", minItems=3, maxItems=3, items=number(0, 1, 0), default=rgb,
                description="Linear RGB, opaque")


def record(fields, required):
    return dict(type="object", properties=fields, required=required, additionalProperties=False)


APPENDAGE = record({
    "kind": choice("limb", "fin", "wing", "tentacle", "antenna", "spine", "blade",
                   "tail", "beak", "digit", "horn", "flap",
                   "membrane", "plate", "trap", "pitcher"),
    "layout": choice("paired", "single", "ring"),
    "count": count(1, 32, 1),
    "position": number(0, 1, .5),
    "spacing": number(0, 1, 0),
    "length": number(.0001, 100, .25, "m"),
    "width": number(.0001, 100, .05, "m"),
    "depth": number(.0001, 100, .05, "m"),
    "segments": count(1, 32, 3),
    "yaw": number(-PI, PI, PI/2, "rad"),
    "pitch": number(-PI, PI, 0, "rad"),
    "bend": number(-PI, PI, 0, "rad"),
    "taper": number(.001, 2, .15),
    "digits": count(0, 12, 0),
    "color": color([.45, .32, .21]),
}, ["kind"])

FIELDS = {
    "version": dict(type="string", const=VERSION, default=VERSION),
    "plant": number(0, 1, 0),
    "symmetry": choice("bilateral", "radial", "asymmetric"),
    "rays": count(1, 64, 8),
    "segments": count(1, 128, 8),
    "length": number(.001, 200, 1, "m"),
    "width": number(.001, 100, .25, "m"),
    "depth": number(.001, 100, .3, "m"),
    "tilt": number(-PI, PI, 0, "rad"),
    "bend": number(-PI, PI, 0, "rad"),
    "taper": number(.001, 2, .2),
    "head": number(0, 2, .2),
    "neck": number(0, 2, .1),
    "tail": number(0, 4, .2),
    "cover": choice(*COVERS),
    "ribs": count(0, 64, 0),
    "color": color([.45, .32, .21]),
    "accent": color([.75, .62, .45]),
    "sensors": count(0, 64, 2),
    "sensorSize": number(0, 1, .06),
    "sensorPosition": number(0, 1, .9),
    "appendages": dict(type="array", items=APPENDAGE, maxItems=32, default=[]),
    "axes": count(1, 64, 1),
    "spread": number(0, PI, .4, "rad"),
    "orders": count(0, 6, 0),
    "branches": count(0, 32, 0),
    "branchStart": number(0, 1, .3),
    "branchAngle": number(0, PI, .7, "rad"),
    "branchScale": number(.01, 1, .55),
    "leaves": count(0, 128, 0),
    "leafLength": number(.0001, 100, .12, "m"),
    "leafWidth": number(.0001, 100, .04, "m"),
    "leafAngle": number(-PI, PI, .6, "rad"),
    "leafBend": number(-PI, PI, .3, "rad"),
    "leafDivisions": count(0, 32, 0),
    "leafColor": color([.12, .48, .07]),
    "variation": number(0, 1, .1),
}
SEED = dict(type="integer", minimum=0, maximum=4294967295, default=42,
            description="External uint32 seed, passed separately, never a vector property")
# C19 / C20 frame conventions. These annotations do not dispatch geometry.
for name, text in {
    "version": "Exact wire version. Unknown versions are rejected.",
    "plant": "Plant allocation. Animal allocation is 1 minus this value.",
    "symmetry": "Global symmetry of the axial body plan.",
    "rays": "Radial repetitions of the body, independent of appendage counts.",
    "segments": "Longitudinal subdivisions along an axis.",
    "length": "Primary axial length.",
    "width": "Full transverse width.",
    "depth": "Full second cross-section dimension.",
    "tilt": "Axis inclination, animal +Z toward +Y.",
    "bend": "Signed axial curvature control.",
    "taper": "Relative terminal section, posterior or radial apex on the animal axis.",
    "head": "Head length relative to length.",
    "neck": "Neck length relative to length.",
    "tail": "Axial extension relative to length.",
    "cover": "Opaque surface intent, refined by organ role. Leaf blade, woody bark, hard chitin and wet mucous film are distinct. Cloth stays opaque. No geometry, label or asset lookup.",
    "ribs": "Longitudinal relief repetitions.",
    "sensors": "Number of sensory elements.",
    "sensorSize": "Relative to the smaller transverse body dimension.",
    "sensorPosition": "Fraction along head when present, otherwise along body.",
    "appendages": "Ordered groups. Empty removes all appendages.",
    "axes": "Primary plant axes at the base.",
    "spread": "Basal axis spread.",
    "orders": "Branch recursion depth. Zero disables branching.",
    "branches": "Branch multiplicity control per axis.",
    "branchStart": "Fraction along parent where lateral branching begins.",
    "branchAngle": "Inclination of a branch to its parent.",
    "branchScale": "Daughter length relative to parent length.",
    "leaves": "Leaf multiplicity control. Zero disables leaves.",
    "leafLength": "Full leaf length.",
    "leafWidth": "Full blade width.",
    "leafAngle": "Leaf insertion angle.",
    "leafBend": "Signed blade curvature control.",
    "leafDivisions": "Lateral divisions of the blade, zero for an undivided blade.",
    "variation": "Strength of seed-dependent variation.",
}.items():
    FIELDS[name]["description"] = text

for name, text in {
    "kind": "Organ construction, never a reference label. membrane: gliding sheet along each flank; plate: armour band across the back; trap and pitcher: plant organs at leaf tips (animals ignore them, plants ignore animal kinds).",
    "layout": "Paired across X, unpaired, or a ring.",
    "count": "Pairs for paired, individual axes for single and ring.",
    "position": "Attachment fraction from posterior 0 to anterior 1.",
    "spacing": "Axial step as a fraction of body length around position.",
    "length": "Length of one appendage.",
    "width": "Full width of one appendage.",
    "depth": "Full second dimension of one appendage.",
    "segments": "Longitudinal subdivisions.",
    "yaw": "From +Z toward +X, or phase of a ring.",
    "pitch": "From horizontal toward +Y.",
    "bend": "Signed curvature along the appendage.",
    "taper": "Relative terminal section.",
    "digits": "Terminal rays per appendage.",
}.items():
    APPENDAGE["properties"][name]["description"] = text

SCHEMA = record(FIELDS, ["version", "plant"])
SCHEMA.update({"$schema": "https://json-schema.org/draft/2020-12/schema",
               "$defs": {"seed": SEED}, "title": VERSION,
               "description": "Full dimensions in m, radians, ratios dimensionless. Y up, +Z forward."})


def _check(rule, value, path):
    kind = rule["type"]
    if kind == "object":
        fields = rule["properties"]
        if type(value) is not dict or value.keys()-fields.keys() or not set(rule["required"]) <= value.keys():
            raise ValueError(path+" missing or unexpected fields")
        return {k: _check(v, value.get(k, v["default"]), path+"."+k) for k,v in fields.items()}
    if kind == "array":
        if type(value) is not list or not rule.get("minItems",0) <= len(value) <= rule["maxItems"]:
            raise ValueError(path+" array size")
        return [_check(rule["items"], x, f"{path}[{i}]") for i,x in enumerate(value)]
    if kind == "string":
        if type(value) is not str or value not in rule.get("enum",[rule.get("const")]):
            raise ValueError(path+" unknown value")
        return value
    allowed = (int,) if kind == "integer" else (int,float)
    if type(value) not in allowed or not rule["minimum"] <= value <= rule["maximum"]:
        raise ValueError(path+" invalid type or range")
    if kind == "integer":
        return value
    return float(value) if value else 0.0


def validate(vector):
    """Check a plain JSON vector and return a detached, fully defaulted dictionary."""
    return _check(SCHEMA, vector, "vector")


def plant_weight(vector):
    return validate(vector)["plant"]


def validate_cover(cover):
    """Exact unitless ASCII token. Do not coerce indices, arrays or string subclasses."""
    return _check(FIELDS["cover"], cover, "cover")


def validate_seed(seed):
    return _check(SEED, seed, "seed")


def defaults():
    return validate({"version": VERSION, "plant": 0.0})


def canonical(vector):
    return json.dumps(validate(vector), sort_keys=True, separators=(",", ":"), allow_nan=False)

def _unique(items):
    result = dict(items)
    if len(result) != len(items):
        raise ValueError("duplicate trait key")
    return result


def loads(text):
    """Validate an untrusted JSON document before duplicate names can be lost."""
    if type(text) not in (str, bytes):
        raise ValueError("expected JSON text")
    try:
        return validate(json.loads(text, object_pairs_hook=_unique))
    except RecursionError as exc:
        raise ValueError("excessive trait nesting") from exc
