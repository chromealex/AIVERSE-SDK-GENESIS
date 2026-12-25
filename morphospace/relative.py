"""E2 relative coordinates. Composition, time and correspondence belong to E1."""
from math import isfinite

from . import events

VERSION = "ms10q-events/3"


def _normalize(endpoint):
    body, slots, parts, parents, depths = endpoint
    axes = zip(*(point for p in parts.values() for point in p["points"]))
    D = max(max(max(axis)-min(axis) for axis in axes),
            max(2*max(r) for p in parts.values() for r in p["radii"]))
    if not isfinite(D) or D <= 0:
        raise ValueError("invalid endpoint span")
    normalized = {}
    for address, p in parts.items():
        fields = {field: [[x/D for x in row] for row in p[field]]
                  for field in ("points", "radii")}
        normalized[address] = dict(p, **fields)
    # The original body remains untouched for both endpoint returns.
    return D, (body, slots, normalized, parents, depths)


class Path(events.Path):
    def _geometry(self):
        self.D0, self._a = _normalize(self._a)
        self.D1, self._b = _normalize(self._b)
        return super()._geometry()

    def _interior(self, k, *, cohort=None):
        record = super()._interior(k, cohort=cohort, preserve_offsets=True)
        u = k/events.TICKS
        scale = (1-u)*self.D0 + u*self.D1
        for p in record["plan"]["parts"]:
            for field in ("points", "radii"):
                p[field] = [[x*scale for x in row] for row in p[field]]
        return record

    def limits(self, t14):
        """One-sided continuations at an event, in caller order. Diagnostics only."""
        if type(t14) is not int:
            raise ValueError("invalid clock")
        k = events.TICKS-t14 if self.reverse else t14
        if k not in self._events:
            raise ValueError("not an event")
        sides = (self._interior(k, cohort=k-1), self._interior(k, cohort=k))
        return sides[::-1] if self.reverse else sides


def prepare(a, b, seed=42):
    return Path(a, b, seed)
