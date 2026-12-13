"""Known fixtures. Hidden histories and external IDs never enter segment()."""
from observer import METHODS, contacts, segment


def arc(start, stop):
    return tuple(i % 16 for i in range(start, start + (stop-start) % 16 + 1))


def mask(*arcs, channel=0, bridge=False):
    cells = [[0.0]*4 for _ in range(16)]
    for region in arcs:
        for i in region:
            cells[i][channel] = 0.8
    if bridge:
        cells[5][0] = 0.39
    return tuple(map(tuple, cells))


def fixtures():
    a, b, union = arc(1, 4), arc(7, 10), arc(1, 10)
    ab, both = mask(a, b), mask(union)
    x = mask(arc(2, 5))
    pairs = mask(a, arc(9, 12))
    left = mask(a, arc(6, 9))
    right = mask(a, arc(6, 9), bridge=True)
    # name, frames, expected signatures, true unique (interval, source, target)
    yield "C1", [mask(arc(i, i+3)) for i in (14, 15, 0)] + [mask(arc(0, 4), channel=1)], \
        "move/move/resize", {(0, 14, 15), (1, 15, 0), (2, 0, 0)}
    yield "C2", [x, mask(), x], "exit/enter", set()
    yield "C3", [ab, both, ab], "merge+merge/split+split", None
    yield "C4", [both, ab], "split+split", None
    yield "C5", [ab, both], "merge+merge", None
    yield "C6", [left, right], "merge+merge", None
    yield "C7", [x, mask(arc(3, 6))], "gap", None
    yield "C8", [mask(arc(0, 5), arc(8, 13)), mask(arc(4, 9), arc(12, 1))], \
        "+".join(["ambiguous"]*4), None
    yield "C9_keep", [x, x], "same", {(0, 2, 2)}
    yield "C9_replace", [x, x], "same", set()
    for cause in ("chance", "forcing"):
        yield "C9_"+cause, [x, mask(arc(10, 13))], "enter+exit", set()
    yield "C10", [pairs, pairs], "same+same", {(0, 1, 1), (0, 9, 9)}


def rejected(events, claims):
    """Check proposed contacts against geometry, without asserting ancestry."""
    visible = {(e.left, e.right) for e in events if e.j is not None}
    return set(claims) - visible


def fmt(x):
    return "" if x is None else format(x, ".8g")


def controls():
    scores, graph = [], []
    histories = {}
    for case, frames, expected, truth in fixtures():
        for method in METHODS:
            history = tuple(segment(i*2 if case == "C7" else i, cells, method)
                            for i, cells in enumerate(frames))
            histories[case, method] = history
            predicted = set()
            signature, changes, errors = [], 0, 0
            for old, new in zip(history, history[1:]):
                events = contacts(old, new)
                if case == "C10":
                    errors = len(rejected(events, ((1, 9), (9, 1))))
                signature.append("+".join(sorted(e.kind for e in events)))
                for e in events:
                    if e.support in ("strong", "weak"):
                        predicted.add((old.t, e.left, e.right))
                    changes += int(e.d is not None and e.d > 0.2)
                    graph.append(dict(case=case, method=method, t0=old.t, t1=new.t,
                                      left=e.left, right=e.right, contact=e.kind,
                                      support=e.support, J=fmt(e.j), D=fmt(e.d)))
            result = "/".join(signature)
            if method == "raw" and (result != expected or (case == "C1" and changes != 1)
                                    or (case == "C10" and errors != 2)):
                raise AssertionError((case, result, changes, errors))
            scores.append(dict(case=case, method=method, expected_raw=expected,
                               observed=result, changed=changes, rejected_ids=errors,
                               tp=None if truth is None else len(predicted & truth),
                               fp=None if truth is None else len(predicted - truth),
                               fn=None if truth is None else len(truth - predicted)))
    return scores, graph, histories
