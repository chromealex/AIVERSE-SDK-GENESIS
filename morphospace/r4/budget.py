"""R4 per-input work limits and separate performance observations.
GPU-TWIN: exempt — offline asset preparation, no simulation state.
"""
import resource
import sys
import time
import tracemalloc

LIMITS = dict(max_nodes=1000000, max_leaves=250000,
              max_samples=1500000, max_triangles=900000)
CAPS = dict(tree=450000, grass=120000, shrub=300000, fern=900000,
            cactus=150000, fish=80000, quadruped=100000, bird=160000,
            arthropod=120000, biped=140000, serpent=80000, medusa=160000,
            cephalopod=160000, hexapod=120000)


def limit(a, b=None):
    """External gate only. No endpoint metadata enters geometry."""
    if a not in CAPS or (b is not None and b not in CAPS):
        raise ValueError("unknown cap")
    return min(LIMITS["max_triangles"], CAPS[a]+(0 if b is None else CAPS[b]))


class Counter:
    def __init__(self, config, object_cap):
        self._limits = {}
        for key, maximum in LIMITS.items():
            n = config.get(key)
            if type(n) is not int or not 0 < n <= maximum:
                raise ValueError("invalid " + key)
            self._limits[key[4:]] = n
        if type(object_cap) is not int or object_cap <= 0:
            raise ValueError("invalid object cap")
        self._limits["triangles"] = min(object_cap, self._limits["triangles"])
        self._counts = dict.fromkeys(self._limits, 0)
        self._live = self._peak = 0
        self._failure = None

    def _reject(self, reason, attempted=None):
        if self._failure is None:
            self._failure = dict(reason=reason, attempted=attempted)
        raise ValueError(self._failure["reason"])

    def _check(self, amount):
        if self._failure or type(amount) is not int or amount <= 0:
            self._reject("invalid charge")

    def charge(self, name, amount=1):
        self._check(amount)
        if name not in self._counts:
            self._reject("unknown resource")
        value = self._counts[name]+amount
        if value > self._limits[name]:
            self._reject("max_"+name, value)
        self._counts[name] = value

    def acquire(self, n):
        self._check(n)
        self._live += n
        self._peak = max(self._live, self._peak)

    def release(self, n):
        self._check(n)
        if n > self._live:
            self._reject("byte underflow")
        self._live -= n

    def report(self):
        return dict(self._counts, limits=self._limits.copy(),
                    payload_live_bytes=self._live, payload_peak_bytes=self._peak,
                    failure=None if self._failure is None else self._failure.copy())


def measure(call, stats):
    """One fresh worker per call. Leave a caller's existing tracer untouched."""
    if tracemalloc.is_tracing():
        raise ValueError("fresh untraced worker required")
    if any(k in stats for k in ('elapsed_ns','python_peak_bytes','rss_peak_bytes','completed')):
        raise ValueError("reused observations")
    tracemalloc.start()
    start = time.perf_counter_ns()
    complete = False
    try:
        result = call()
        complete = True
        return result
    finally:
        elapsed = time.perf_counter_ns()-start
        _, peak = tracemalloc.get_traced_memory()
        tracemalloc.stop()
        rss = resource.getrusage(resource.RUSAGE_SELF).ru_maxrss
        stats.update(completed=complete, elapsed_ns=elapsed, python_peak_bytes=peak,
                     rss_peak_bytes=rss if sys.platform=="darwin" else rss*1024)


def observe(config, object_cap, field, decide, build, extract, stats, *, lattice=None):
    """C1 unbalanced tree and C19 adapters. No retries. Field takes lattice i,j,k."""
    counter = Counter(config, object_cap)
    cfg = dict(config, max_triangles=counter.report()["limits"]["triangles"])
    cache = {}
    corners = 0

    def sampled(point):
        counter.charge("samples")
        result = field(point)
        counter.acquire(8)
        return result

    # C23 owns the memoized lattice in the assembled path.
    owner = lattice(cfg, sampled, {}) if lattice else None

    def value(i,j,k):
        if owner is not None:
            return owner(i,j,k)
        key = i,j,k
        if key not in cache:
            counter.charge("samples")
            cache[key] = field(i,j,k)
            counter.acquire(8)
        return cache[key]

    def corner(i,j,k):
        nonlocal corners
        if not corners % 8:
            counter.charge("nodes")
        corners += 1
        return value(i,j,k)

    def decision(*args):
        action = decide(*args)
        if action == "leaf":
            counter.charge("leaves")
            counter.acquire(16)
        return action

    def run():
        leaves = build(cfg, corner, decision)
        if corners != 8*counter.report()["nodes"]:
            raise ValueError("unexpected C1 corner order")
        if len(leaves) != counter.report()["leaves"]:
            raise ValueError("leaf accounting mismatch")
        surface = extract(leaves, cfg, value)
        indices = surface["indices"]
        if not indices or len(indices)%3:
            raise ValueError("invalid triangles")
        counter.charge("triangles", len(indices)//3)
        counter.acquire(24*len(surface["positions"])+4*len(indices))
        return surface

    try:
        return measure(run, stats)
    except ValueError as exc:
        # Owner guards may reject before calling the observation hook.
        if counter.report()["failure"] is not None:
            raise
        if str(exc) == "triangle budget exceeded":
            # Pinned C19 checks once before each triangle, after validation.
            counter.charge("triangles", cfg["max_triangles"])
            counter.acquire(12*cfg["max_triangles"])
            counter._reject("max_triangles", cfg["max_triangles"]+1)
        if str(exc) == "sample budget":
            counter._reject("max_samples", cfg["max_samples"]+1)
        if str(exc) == "R4 max_nodes exceeded":
            counter._reject("max_nodes", cfg["max_nodes"]+1)
        counter._reject("owner refusal")
        raise
    finally:
        stats.update(counter.report())
