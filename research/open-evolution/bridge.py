"""Proposed read-only boundary. No reproduction decision or physical debit."""
from dataclasses import dataclass
from mapping import validate, signature


@dataclass(frozen=True)
class Source:
    source_id: str
    origin: str
    retained: bool
    representation: str
    program: tuple


@dataclass(frozen=True)
class Allocation:
    tick: int
    region: int
    # Distinct committed C2 birth IDs, after all external costs and constraints.
    slots: tuple


def annotate(ledger, allocation, proposals):
    """Pure join by approved slot. Ledger maps global C2 birth IDs to records."""
    tick, region, ids = allocation.tick, allocation.region, allocation.slots
    if (type(tick) is not int or tick < 0 or type(region) is not int or region not in range(64)
            or not isinstance(ids, tuple) or not all(type(i) is str and i for i in ids)
            or len(set(ids)) != len(ids) or set(proposals) != set(ids)):
        raise ValueError('inconsistent approved births')
    result = ledger.copy()
    for slot in ids:
        source = proposals[slot]
        if (not source.source_id or not source.origin or source.retained is not True
                or not validate(source.representation, source.program, 12)):
            raise ValueError('missing retention evidence or invalid description')
        record = (tick, region, source, signature(source.representation, source.program))
        if slot in result and result[slot] != record:
            raise ValueError('conflicting birth ID')
        result[slot] = record
    return result


def check():
    from dataclasses import replace
    from mapping import start
    s = Source('test', 'synthetic', True, 'dag', start('dag'))
    a = Allocation(1, 47, ('a',))
    one = annotate({}, a, {'a': s})
    assert one['a'][3] == 170 and annotate(one, a, {'a': s}) == one
    assert annotate(one, Allocation(2, 47, ()), {}) == one
    for offer, proposed in [(replace(a, region=64), {'a': s}),
                            (replace(a, slots=('a','a')), {'a': s}),
                            (a, {'a': s, 'b': s}), (a, {}),
                            (a, {'a': replace(s, retained=False)}),
                            (a, {'a': replace(s, program=())}),
                            (replace(a, tick=2), {'a': s})]:
        try:
            annotate(one, offer, proposed)
        except ValueError:
            continue
        raise AssertionError('unapproved annotation')
    assert len(one) == 1
