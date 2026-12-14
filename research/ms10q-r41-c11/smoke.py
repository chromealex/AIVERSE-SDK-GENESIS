"""Synthetic fixtures only. Count every evaluated tuple without changing point order."""
from counted import observe
from math import dist
import json
import sys
from morphospace import r4
from morphospace.r4 import contacts,contacts41,refine,refine41,field,tree,extract
from morphospace.r4.search_cost import Refinement,profile


def cylinder(owner):
    z=(0.,0.,1.)
    return dict(owner=owner,lo=(-1.,-1.,-1.3),hi=(1.,1.,1.3),radius=1.,
                _data=((0.,0.,-.3),(0.,0.,.3),z,(1.,0.,0.),(0.,1.,0.),
                       0.,(1.,1.),(1.,1.),.6,None,None))


def search(mod,case):
    a,b=cylinder('a'),cylinder('b')
    if case=='gap':
        b['lo']=(2.,-1.,-1.)
        b['hi']=(3.,1.,1.)
    if case=='touch':
        b['lo']=(1.,-1.,-1.)
        b['hi']=(2.,1.,1.)
    records=[a,b]+([dict(a)] if case=='multi' else [])
    def signed(rec,p):
        if case=='early':
            return field.distance(rec,p)
        if case=='axis':
            return dist(p,(0.,0.,.15))-.001
        if case=='centre':
            return dist(p,(-.75,-.75,-.975))-.001
        return 0.

    result, report=observe(mod,records,('a','b'),signed)
    assert result==mod.prepare(records,signed)(('a','b'))
    return report


def mesh(mod,case):
    p=cylinder('a')
    cfg=r4.config([p])
    if case!='mesh':
        cfg['max_'+case]=10
    counter=Refinement(cfg)
    stats={}
    value=r4.lattice(cfg,counter.sample(lambda x:(field.distance(p,x),'a')),stats)
    decide=counter.wrap(mod.prepare([p],cfg))
    outcome='ok'
    try:
        leaves=tree.build(cfg,value,decide)
        result=extract.extract(leaves,cfg,value)
        counter.emit(len(result['indices'])//3)
        assert len(leaves)==counter.counts['leaves']
    except ValueError as exc:
        outcome=str(exc)
        assert case!='mesh' and outcome in ('sample budget','R4 max_nodes exceeded',
                                             'max_leaves','triangle budget exceeded')
        if outcome=='triangle budget exceeded':
            counter.emit(cfg['max_triangles'])
    assert stats['samples']==counter.counts['samples']
    return dict(counter.report(),outcome=outcome)


def main(version,case):
    assert __debug__
    stats={}
    fn=(lambda: mesh(refine if version=='r4' else refine41,case)) if case in (
        'mesh','nodes','samples','leaves','triangles') else (
        lambda:search(contacts if version=='r4' else contacts41,case))
    report=profile(fn,stats)
    print(json.dumps(dict(version=version,case=case,stats=stats,report=report),sort_keys=True))


if __name__=='__main__':
    main(*sys.argv[1:])
