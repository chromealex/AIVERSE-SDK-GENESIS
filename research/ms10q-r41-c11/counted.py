"""Single-threaded observer for paired C12 probes. No labels recorded."""
from contextlib import ExitStack
from unittest.mock import patch
from morphospace.r4.search_cost import Query


def observe(mod,records,pair,signed):
    if len(pair)!=2 or pair[0]==pair[1]:
        raise ValueError("distinct pair required")
    query=Query()
    state=['legacy',0]
    def tagged(fn,phase):
        def generate(*args):
            depth=0
            end=1
            for i,p in enumerate(fn(*args)):
                if phase=='dyadic' and i>=end:
                    depth+=1
                    end+=8**depth
                state[:]=phase,depth
                yield p
        return generate

    def distance(rec,p):
        if rec['owner']==pair[0]:
            query.point(*state)
        query.field()
        return signed(rec,p)

    with ExitStack() as stack:
        if hasattr(mod,'_extra'):
            for name,phase in (('_axis','analytic'),('_centres','dyadic')):
                stack.enter_context(patch.object(mod,name,tagged(getattr(mod,name),phase)))
        result=mod.prepare(records,distance)(pair)
    report=query.finish(result['kind'])
    if report["field_calls"]!=2*(report["legacy"]+report["extra"]):
        raise ValueError("incomplete field tuple")
    return result,report
