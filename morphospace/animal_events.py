"""E1/1 endpoint provenance. Geometry stays in animals, clocks in C25."""
from . import animals, traits


class _RecordingPlan(animals._Plan):
    """Observe V1 emission before any survival filtering or parent remapping."""

    def __init__(self, vector, seed):
        super().__init__(vector, seed)
        self.local = {}
        self.used = set()
        self.sensor_index = 0
        self.group = None

    def add(self, parent, points, radii, color, up=None, *, role):
        if self.group is not None:
            # The first emission belongs to the group even when its kind
            # is "digit" or "tail". Only subsequent emissions are children.
            if self.chain_root is None:
                if role != self.group["kind"] or parent is not self.host:
                    raise ValueError("unexpected appendage origin")
                slot = self.address
            elif parent is self.chain_root and role in self.children:
                slot = f"{role}/{self.children[role]}"
                self.children[role] += 1
            else:
                raise ValueError("unexpected dependent organ")
        elif role == "sensor":
            slot = f"sensor/{self.sensor_index}"
            self.sensor_index += 1
        elif role in ("body", "neck", "head", "tail"):
            slot = role
        else:
            raise ValueError("unexpected axial organ")
        key = (parent["id"] if parent is not None else None, slot)
        if key in self.used:
            raise ValueError("duplicate animal slot")
        self.used.add(key)
        part = super().add(parent, points, radii, color, up, role=role)
        self.local[part["id"]] = slot
        if self.group is not None and self.chain_root is None:
            self.chain_root = part
        return part

    def chain(self, parent, root, yaw, a, cap=None, normal=None, upright=None):
        # Consume the exact (repetition, sign) order of _Plan.appendages.
        # Zero yaw and coincident positions cannot erase a left/right pair.
        layout = a["layout"]
        i, side = divmod(self.ordinal, 2 if layout == "paired" else 1)
        sign = ("L", "R")[side] if layout == "paired" else "N"
        self.address = f"appendage/{self.group_index}/{layout}/{i}/{sign}"
        self.ordinal += 1
        self.host = parent
        self.chain_root = None
        self.children = {"digit": 0, "feather": 0}
        super().chain(parent, root, yaw, a, cap, normal, upright)
        feathers = self.v["cover"] == "feathers" and a["kind"] in ("wing", "tail")
        if self.chain_root is None or self.children != {
            "digit": a["digits"], "feather": a["segments"] if feathers else 0
        }:
            raise ValueError("incomplete appendage family")

    def record(self):
        if self.v["plant"] == 1:
            return {}
        body = self.trunk()
        head = self.axial(body)
        self.sensors(head)
        expected = self.v["sensors"] if self.v["sensorSize"] else 0
        if self.sensor_index != expected:
            raise ValueError("incomplete sensor set")
        for index, row in enumerate(self.v["appendages"]):
            self.group_index, self.group, self.ordinal = index, row, 0
            self.appendages(body, head, row)
            if self.ordinal != row["count"] * (2 if row["layout"] == "paired" else 1):
                raise ValueError("incomplete appendage group")
        return self.local


def slots(vector, seed):
    """Return {endpoint part ID: parent-relative slot} for C18 identity.resolve."""
    return _RecordingPlan(traits.validate(vector), traits.validate_seed(seed)).record()

def bind(vector, seed, parts):
    """Check only the ordered animal endpoint, never a partial active set."""
    recorded = _RecordingPlan(traits.validate(vector), traits.validate_seed(seed))
    local = recorded.record()
    if type(parts) is not list or parts != recorded.finish()["parts"]:
        raise ValueError("animal endpoint differs from original construction")
    return local
