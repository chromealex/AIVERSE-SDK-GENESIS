"""Necessary conditions for occupancy, support pruning and ownership."""
from audit import *
from morphospace.r4 import config as fixed


def main():
    box=dict(lo=(0.,0.,0.),hi=(1.,1.,1.),radius=.5)
    cfg=config((0.,0.,0.),1./2**18)
    decide=refine.prepare([box],cfg)
    assert decide((-.0625,.5,.5),.125,(1.,)*8)=="leaf"
    assert decide((-.0625,.5,.5),nextafter(.125,inf),(1.,)*8)=="split"
    assert decide((-1.,.5,.5),.125,(1.,)*8)=="skip"
    refused(decide,(-1.,.5,.5),.125,(-1.,)*8)
    refused(tree.build,dict(cfg,depth=0),lambda *args:1.,lambda *args:"split")
    # Exact tie everywhere. No triangle centre can select the second owner.
    prim=compile_parts(*(part(s,0.,-.25,.25,(.25,.25)) for s in ("z","a")))
    sampler=union.prepare(prim)
    for p in ((0.,0.,0.),(.25,0.,0.),(.5,0.,0.)):
        assert sampler(p)[1]=="z" and sampler.witness(p)[-1]==0
    # Short axis of an internal cap gives arbitrarily steep axial field.
    p=part("cap",0.,-.25,0.,(.25,.25))
    p["points"].append([0.,0.,1/512])
    p["radii"].append([.25,.25])
    cap=compile_parts(p)[0]
    assert field.distance(cap,(0.,0.,1/1024))==0.
    slope=-field.distance(cap,(0.,0.,0.))*1024
    assert slope==256.
    # Extreme ellipse: the conservative curvature criterion demands a
    # scale smaller than the fixed finest lattice. Check the decision only.
    shape=compile_parts(part("e",0.,-.5,.5,(.5,.0001)))
    cfg=fixed(shape)
    decide=refine.prepare(shape,cfg)
    assert decide((0.,0.,0.),cfg["step"],(-1.,)*8)=="split"
    print("contact and budgets checked, zero-margin tie, cap slope",slope,
          "curvature depth insufficient")


if __name__=="__main__":
    main()
