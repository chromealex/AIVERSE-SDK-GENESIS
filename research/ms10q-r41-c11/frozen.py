"""Frozen R4.1 input-level work audit. No output labels or geometry."""
from collections import Counter
import json
from pathlib import Path
import sys
import time
from counted import observe
import control_contacts
from trial import cases
from morphospace import q1,r4
from morphospace.r4 import contacts,field,union,tree,refine
from morphospace.r4.search_cost import Refinement,profile


def audit(plan):
    prim=field.prepare(plan)
    cfg=r4.config(prim)
    expected=union.diagnose(plan,prim)
    counts=Counter()
    def scan():
        for record in expected:
            owners=tuple(record['owners'])
            old,base=observe(control_contacts,prim,owners,field.distance)
            new,row=observe(contacts,prim,owners,field.distance)
            assert all(new[k]==record[k] for k in ('kind','point','indices','values'))
            assert row['legacy']==base['legacy']
            if old['kind']!='unknown':
                assert old==new and row['extra']==0
            counts[old['kind']+'_'+new['kind']]+=1
            for key in ('legacy','analytic','dyadic','field_calls','exhausted'):
                counts[key]+=row[key]
            counts['max_depth']=max(counts['max_depth'],row['max_depth'])
            counts['max_extra']=max(counts['max_extra'],row['extra'])
    stats={}
    profile(scan,stats)
    out=dict(links=len(expected),counts=dict(counts),paired_search=stats)
    try:
        sample=union.checked(plan,prim)
    except ValueError as exc:
        assert str(exc) in ('contact gap','contact unknown')
        out['stop']=str(exc)
        return out
    counter=Refinement(cfg)
    owner={}
    value=r4.lattice(cfg,counter.sample(sample),owner)
    decide=counter.wrap(refine.prepare(prim,cfg))
    start=time.perf_counter_ns()
    try:
        leaves=tree.build(cfg,value,decide)
    except ValueError as exc:
        assert str(exc) in ('sample budget','R4 max_nodes exceeded','max_leaves',
                            'R4 depth exhausted','unresolved axial midpoint','field contradicts support')
        out['stop']=str(exc)
    else:
        assert len(leaves)==counter.counts['leaves']
        out['stop']='tree complete'
    out['tree_ns']=time.perf_counter_ns()-start
    assert counter.counts['samples']==owner['samples']
    out['work']=counter.report()
    return out


if __name__=='__main__':
    assert __debug__
    jobs=list(cases())
    assert len(jobs)==6
    rows=[]
    for _,_,plan,_,_ in jobs:
        before=q1.digest(plan)
        rows.append(audit(plan))
        assert before==q1.digest(plan)
        print('completed inputs',len(rows),flush=True)
    assert sum(x['links'] for x in rows)==109
    assert sum(x['counts'].get('overlap_overlap',0) for x in rows)==92
    Path(sys.argv[1]).write_text(json.dumps(rows,sort_keys=True,indent=2)+chr(10))
