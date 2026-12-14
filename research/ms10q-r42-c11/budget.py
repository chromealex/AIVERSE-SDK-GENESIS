"""Streaming observer of C12 evidence. Geometry must still pass C12 verify."""
from collections import Counter, deque
from hashlib import sha256
import json

EXTRA, POPS, DEPTH = 4096, 16384, 48


def require(ok):
    if not ok:
        raise ValueError("invalid contact search accounting")


def encode(x):
    if isinstance(x, (tuple, list)):
        return [encode(v) for v in x]
    return x.hex() if isinstance(x, float) else x


class Meter:
    def __init__(self):
        self.queue = deque()
        self.c = Counter()
        self.phase = -1
        self.hit = self.unresolved = self.result = None
        self.digest = sha256()

    def update(self, line):
        # C12 calls this once per canonical LF-terminated event.
        self.event(*json.loads(line))

    def hexdigest(self):
        return self.digest.hexdigest()

    def event(self, *fields):
        tag, *args = encode(fields)
        phase = ("owners","source","scan","extra","root","cell","end").index(tag)
        require(self.phase <= phase and self.result is None)
        require(not self.hit or tag == "end")
        if self.phase < 0:
            require(tag == "owners")
        else:
            require(tag != "owners")
        self.phase = phase
        c = self.c
        c[tag] += 1
        if tag in ("scan", "extra"):
            require(c["extra"] <= EXTRA and type(args[-1]) is bool)
            if args[-1]:
                self.hit = tag
        elif tag == "root":
            self.queue.append((*args, 0))
        elif tag == "cell":
            ids, d, lo, hi, lower, action, detail = args
            require(c[tag] <= POPS and type(d) is int and 0 <= d <= DEPTH)
            require(self.queue and self.queue.popleft() == (ids, lo, hi, d))
            require(action in ("exclude","inside","split","collapse","depth","tangent"))
            c[action] += 1
            c["bounds"] += len(lower)
            c["peakDepth"] = max(c["peakDepth"], d)
            require(len(lower) == len(ids))
            if action == "split":
                j, mid = detail
                require(d < DEPTH and type(j) is int and j in range(3))
                for a,b in ((lo, hi[:j]+[mid]+hi[j+1:]),
                            (lo[:j]+[mid]+lo[j+1:], hi)):
                    self.queue.append((ids, a, b, d+1))
            elif action == "inside":
                self.hit = "cell"
            elif action in ("depth", "collapse"):
                require((d == DEPTH) == (action == "depth"))
                self.unresolved = self.unresolved or action
            elif action == "tangent":
                require(d == 0)
        elif tag == "end":
            kind, reason, nodes, depth, pending = args
            require(all(type(n) is int for n in (nodes, depth, pending)))
            require((nodes, depth, pending) == (c["cell"], c["peakDepth"], len(self.queue)))
            if self.hit:
                expected = ("overlap", self.hit)
            elif pending:
                require(nodes == POPS)
                expected = ("unknown", "budget")
            elif self.unresolved:
                expected = ("unknown", self.unresolved)
            elif c["tangent"]:
                expected = ("tangent", "exact")
            else:
                expected = ("gap", "cover" if c["root"] else "supports")
            require((kind, reason) == expected)
            self.result = expected
        c["peakQueue"] = max(c["peakQueue"], len(self.queue))
        self.digest.update((json.dumps(encode(fields), separators=(",",":"))+"\n").encode("ascii"))

    def finish(self, record):
        require(self.result is not None)
        kind, reason = self.result
        c = self.c
        proof = dict(nodes=c["cell"], depth=c["peakDepth"], reason=reason,
                     sha256=self.hexdigest())
        require(record["kind"] == kind and record["proof"] == proof)
        require(all(type(record["proof"][k]) is int for k in ("nodes","depth")))
        return dict(c, kind=kind, reason=reason, admitted=kind=="overlap",
                    pending=len(self.queue), probes=c["scan"]+c["extra"]+c["cell"]-c["exclude"])


def observed(primitives, record):
    """Audit by isolated C12 replay, never alter production module globals."""
    from types import FunctionType
    from morphospace.r4 import contacts
    owners = record["owners"]
    require(contacts.verify(primitives, owners, record) is True)
    m = Meter()
    fn = contacts.prepare
    instrumented = FunctionType(fn.__code__, dict(fn.__globals__, sha256=lambda: m),
                                fn.__name__, fn.__defaults__, fn.__closure__)
    replay = instrumented(primitives)(owners)
    require(replay["proof"] == record["proof"])
    return m.finish(record)
