"""Numerical R4 fixtures in metres, with independent analytic section hits."""


def part(name, start, end, a, b, parent=None):
    return dict(id=name, parent=parent, points=[list(start),list(end)],
                radii=[[a,b],[a,b]], up=[0.,1.,0.] if parent else [1.,0.,0.],
                role="branch" if parent else "stem", cover="smooth",
                color=[.25,.5,.75,1.], sharpEdges=[])


def axis(name,x,a,b):
    return part(name,(x,0.,0.),(x,.08,0.),a,b)


def across(a):
    return [(-a,a),(a,a)]


def branch(r):
    root = axis("p0",0.,.012,.012)
    child = part("p1",(0.,.037,0.),(.05,.037,0.),r,r,"p0")
    return dict(parts=[root,child])


def fixtures():
    o = (0.,.0337,0.)
    yield "blade",dict(parts=[axis("p0",0.,.012,.003)]),[
        (o,0,across(.012)),(o,2,across(.003))],1
    for name,r in (("fork",.004),("floor",.00001)):
        yield name,branch(r),[((.035,.037,0.),2,across(r)),(o,2,across(.012))],1
    for name,g in (("apart",.004),("narrow",.0001),("overlap",-.003)):
        x = .018+g
        plan = dict(parts=[axis("p0",0.,.01,.01),axis("p1",x,.008,.008)])
        hits = [(-.01,.01),(x+.008,.008)]
        if g>0:
            hits[1:1] = [(.01,.01),(x-.008,.008)]
        yield name,plan,[(o,0,hits)],1+int(g>0)
