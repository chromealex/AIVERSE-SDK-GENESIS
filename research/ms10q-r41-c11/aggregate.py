"""Check per-input parity locally, retain only whole-suite totals."""
from collections import Counter
import json
from pathlib import Path
import sys


def total(rows):
    assert len(rows)==6
    counts=Counter()
    for r in rows:
        c=r['counts']
        assert r['stop']=='contact unknown' and 'work' not in r
        assert r['paired_search']['completed']
        assert c['max_extra']<=4096 and c['max_depth']<=8
        assert c['field_calls']==2*(c['legacy']+c['analytic']+c['dyadic'])
        assert c['unknown_unknown']==c['exhausted']
        assert c['overlap_overlap']+c['unknown_unknown']+c.get('unknown_overlap',0)==r['links']
        counts.update(c)
    for k in ('max_extra','max_depth'):
        counts[k]=max(x['counts'][k] for x in rows)
    assert sum(r['links'] for r in rows)==109 and counts['overlap_overlap']==92
    return dict(counts)


def stable(rows):
    return [{k:v for k,v in x.items() if k!='paired_search'} for x in rows]


if __name__=='__main__':
    assert __debug__
    trials=[json.loads((Path(sys.argv[1])/f'out{i}.json').read_text()) for i in (1,2)]
    assert stable(trials[0])==stable(trials[1])
    totals=total(trials[0])
    assert totals==total(trials[1])
    timings=[dict(paired_ns=sum(x['paired_search']['elapsed_ns'] for x in rows),
                  max_python_peak_bytes=max(x['paired_search']['python_peak_bytes'] for x in rows))
             for rows in trials]
    report=dict(jobs=6,links=109,counts=totals,contact_refusals=6,trees_started=0,
                measured_tree_cost=None,measurements=timings)
    out=Path(sys.argv[1])/'aggregate.json'
    out.write_text(json.dumps(report,indent=2,sort_keys=True)+chr(10))
    print('paired replay matched')
