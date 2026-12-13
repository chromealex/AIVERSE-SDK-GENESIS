"""Directional contacts of immutable C5 observations, with no simulation imports."""
from collections import Counter
from dataclasses import dataclass
from math import isfinite
from typing import Optional, Tuple


METHODS = ("raw", "strict", "smooth")


@dataclass(frozen=True)
class Arc:
    cells: Tuple[int, ...]
    mix: Tuple[float, ...]

    @property
    def key(self):
        return self.cells[0]


@dataclass(frozen=True)
class Frame:
    t: int
    arcs: Tuple[Arc, ...]
    filled: int  # number of fully covered domains, not localized objects


@dataclass(frozen=True)
class Event:
    kind: str
    left: Optional[int] = None
    right: Optional[int] = None
    support: str = "none"
    j: Optional[float] = None
    d: Optional[float] = None


def segment(t, cells, method="raw", isolated=False):
    """Use only the four bound channels per cell. Preserve the edge cuts."""
    n = len(cells)
    if n < 4 or n % 2 or method not in METHODS or type(t) is not int or t < 0:
        raise ValueError("invalid geometry, method or time")
    if any(len(row) != 4 or not all(isfinite(x) and x >= 0 for x in row) for row in cells):
        raise ValueError("invalid observation")
    s = list(map(sum, cells))
    width = n//2 if isolated else n
    arcs, filled = [], 0
    for base in range(0, n, width):
        b = s[base:base+width]
        if method == "smooth":
            padded = [b[0 if isolated else -1], *b, b[-1 if isolated else 0]]
            b = [(padded[k]+2*v+padded[k+2])/4 for k, v in enumerate(b)]
        active = [x >= (0.50 if method == "strict" else 0.35) for x in b]
        if all(active):
            filled += 1
            continue
        for k, yes in enumerate(active):
            if not yes or (active[k-1] and (k or not isolated)):
                continue
            arc = [base+k]
            i = k+1
            while (not isolated or i < width) and active[i % width]:
                arc.append(base + i % width)
                i += 1
            mass = sum(s[j] for j in arc)
            if not mass:
                raise ValueError("a mask cannot determine composition without local mass")
            mix = tuple(sum(cells[j][u] for j in arc)/mass for u in range(4))
            arcs.append(Arc(tuple(arc), mix))
    return Frame(t, tuple(arcs), filled)


def contacts(before, after):
    """Every overlap survives, including non-unique matchings."""
    if after.t <= before.t:
        raise ValueError("out-of-order frames")
    if after.t != before.t+1:
        return (Event("gap"),)
    pairs = [(a, b) for a in before.arcs for b in after.arcs
             if not set(a.cells).isdisjoint(b.cells)]
    outgoing = Counter(a.key for a, _ in pairs)
    incoming = Counter(b.key for _, b in pairs)
    events = [Event("exit", a.key) for a in before.arcs if not outgoing[a.key]]
    events += [Event("enter", None, b.key) for b in after.arcs if not incoming[b.key]]
    for a, b in pairs:
        j = len(set(a.cells) & set(b.cells))/len(set(a.cells) | set(b.cells))
        d = sum(abs(x-y) for x, y in zip(a.mix, b.mix))/2
        forks, joins = outgoing[a.key] > 1, incoming[b.key] > 1
        if forks or joins:
            kind = "ambiguous" if forks and joins else "split" if forks else "merge"
            support = "ambiguous"
        else:
            kind = ("same" if a.cells == b.cells else
                    "move" if len(a.cells) == len(b.cells) else "resize")
            support = "strong" if j >= 0.5 and d <= 0.2 else "weak"
        events.append(Event(kind, a.key, b.key, support, j, d))
    return tuple(events)


def inspect(frames):
    """Returns edge counts, separately from the number of split and merge nodes."""
    counts = Counter()
    longest, lengths = 0, {}
    for previous, current in zip(frames, frames[1:]):
        next_lengths = {}
        events = contacts(previous, current)
        for e in events:
            counts[e.kind] += 1
            counts[e.support + "_edges" if e.support == "ambiguous" else e.support] += 1
            if e.d is not None and e.d > 0.2:
                counts["changed"] += 1
            if e.support == "strong":
                duration = lengths.get(e.left, 0) + 1
                next_lengths[e.right] = duration
                longest = max(longest, duration)
        lengths = next_lengths
        for side, name in (("left", "forks"), ("right", "joins")):
            degree = Counter(getattr(e, side) for e in events if e.j is not None)
            counts[name] += sum(n > 1 for n in degree.values())
    fields = ("enter", "exit", "same", "move", "resize", "changed",
              "forks", "joins", "strong", "weak", "ambiguous_edges")
    return dict(longest=longest,
                localized=sum(bool(p.arcs) for p in frames),
                filled=sum(p.filled for p in frames),
                **{f: counts[f] for f in fields})
