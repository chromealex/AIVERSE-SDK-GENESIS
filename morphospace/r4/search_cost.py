"""Offline observer for R4.1. No scoring, fallback or geometric state."""
import time
import tracemalloc

EXTRA = 4096
MAX_DEPTH = 8
LIMITS = dict(nodes=1000000, leaves=250000, samples=1500000, triangles=900000)


class Query:
    """One budget across all intersecting tuples and all extra seed types."""
    def __init__(self):
        self._data = dict(legacy=0, analytic=0, dyadic=0, field_calls=0,
                          max_depth=0, refusal=None, kind=None)
        self._phase = 0

    @property
    def remaining(self):
        return EXTRA-self._data["analytic"]-self._data["dyadic"]

    def _active(self):
        if self._data["kind"] is not None or self._data["refusal"]:
            raise ValueError("closed query")

    def _fail(self, reason):
        self._data.update(refusal=reason, kind="unknown")
        raise ValueError(reason)

    def point(self, phase, depth=0):
        self._active()
        order = {"legacy":0, "analytic":1, "dyadic":2}
        if phase not in order or order[phase]<self._phase:
            self._fail("invalid search order")
        if type(depth) is not int or not 0<=depth<=MAX_DEPTH or (phase!="dyadic" and depth):
            self._fail("invalid depth")
        if phase!="legacy" and self.remaining==0:
            self._fail("extra search budget")
        self._phase = order[phase]
        self._data[phase] += 1
        self._data["max_depth"] = max(self._data["max_depth"],depth)

    def field(self):
        self._active()
        if not self._data["legacy"] and self.remaining==EXTRA:
            self._fail("field before point")
        self._data["field_calls"] += 1

    def finish(self, kind):
        self._active()
        if kind not in ("gap","unknown","overlap"):
            self._fail("invalid outcome")
        if kind=="gap" and (self.remaining<EXTRA or self._data["legacy"]):
            self._fail("gap after sampling")
        if kind=="overlap" and not self._data["field_calls"]:
            self._fail("unmeasured witness")
        self._data["kind"] = kind
        return self.report()

    def report(self):
        return dict(self._data, extra=EXTRA-self.remaining, remaining=self.remaining,
                    exhausted=self.remaining==0 and self._data["kind"]=="unknown")


class Refinement:
    """For the ordinary C1 DFS only. Counts decisions, not balancing passes."""
    def __init__(self, config):
        self.limits = {k:config["max_"+k] for k in LIMITS}
        if any(type(n) is not int or not 0<n<=LIMITS[k] for k,n in self.limits.items()):
            raise ValueError("invalid limits")
        self.counts = dict(nodes=0,leaves=0,split=0,skip=0,samples=0,triangles=0)
        self.refusal = None

    def _check(self):
        if self.refusal:
            raise ValueError(self.refusal)

    def _add(self, key, n=1):
        self._check()
        if type(n) is not int or n<=0 or self.counts[key]+n>self.limits[key]:
            self.refusal="max_"+key
            raise ValueError(self.refusal)
        self.counts[key]+=n

    def wrap(self, decide):
        def counted(center,size,values):
            self._add("nodes")
            try:
                action=decide(center,size,values)
                if action=="leaf":
                    self._add("leaves")
                elif action in ("split","skip"):
                    self.counts[action]+=1
                else:
                    raise ValueError("invalid action")
                return action
            except ValueError:
                self.refusal=self.refusal or "decision"
                raise
        return counted

    def sample(self, fn):
        def counted(p):
            self._add("samples")
            return fn(p)
        return counted

    def emit(self, triangles):
        self._add("triangles",triangles)

    def report(self):
        return dict(self.counts,refusal=self.refusal)


def profile(fn, stats):
    """Use one untraced worker per call. Measure even when fn refuses."""
    if stats or tracemalloc.is_tracing():
        raise ValueError("fresh observations required")
    complete=False
    tracemalloc.start()
    start=time.perf_counter_ns()
    try:
        result=fn()
        complete=True
        return result
    finally:
        elapsed=time.perf_counter_ns()-start
        peak=tracemalloc.get_traced_memory()[1]
        tracemalloc.stop()
        stats.update(elapsed_ns=elapsed,python_peak_bytes=peak,completed=complete)
