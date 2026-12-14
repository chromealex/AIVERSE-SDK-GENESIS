"""Independent directed incidence and line/triangle intersection tests."""
from math import isfinite


def need(ok,why):
    if not ok:
        raise ValueError(why)


def hits(points,tris,line,axis):
    a,b = (axis+1)%3,(axis+2)%3
    xs = []
    for i,j,k in tris:
        p,q,r = points[i],points[j],points[k]
        x,y = q[a]-p[a],q[b]-p[b]
        u,v = r[a]-p[a],r[b]-p[b]
        s,t = line[a]-p[a],line[b]-p[b]
        det = x*v-y*u
        if not det:
            continue
        f,g = (s*v-t*u)/det,(x*t-y*s)/det
        if min(f,g,1-f-g) >= -1e-12:
            xs.append(p[axis]+f*(q[axis]-p[axis])+g*(r[axis]-p[axis]))
    unique = []
    for x in sorted(xs):
        if not unique or x-unique[-1]>1e-12:
            unique.append(x)
    return unique


def compare(actual,expected):
    need(len(actual)==len(expected),"lost section or fused gap")
    worst = max(abs(x-y)/r for x,(y,r) in zip(actual,expected))
    need(worst<=.15,"section error")
    return worst


def check(surface,probes,components):
    points,idx = surface["positions"],surface["indices"]
    need(bool(points) and idx and len(idx)%3==0,"empty or malformed")
    need(all(len(p)==3 and all(map(isfinite,p)) for p in points),"nonfinite")
    need(set(idx)==set(range(len(points))),"unused or invalid index")
    tris = [tuple(idx[i:i+3]) for i in range(0,len(idx),3)]
    edge = {}
    for n,tri in enumerate(tris):
        p,q,r = (points[i] for i in tri)
        a,b = [x-y for x,y in zip(q,p)],[x-y for x,y in zip(r,p)]
        need(any(a[i]*b[i-1]!=a[i-1]*b[i] for i in range(3)),"flat triangle")
        for i,j in zip(tri,tri[1:]+tri[:1]):
            need((i,j) not in edge,"duplicate edge")
            edge[i,j] = n
    adjacent = [[] for _ in tris]
    for (a,b),face in edge.items():
        need((b,a) in edge,"open edge")
        adjacent[face].append(edge[b,a])
    unseen = set(range(len(tris)))
    count = 0
    while unseen:
        stack = [unseen.pop()]
        count += 1
        while stack:
            for n in adjacent[stack.pop()]:
                if n in unseen:
                    unseen.remove(n)
                    stack.append(n)
    data = [hits(points,tris,o,axis) for o,axis,_ in probes]
    need(count==components,"component mismatch: "+str(count)+" hits="+str(data))
    worst = max(compare(actual,expected) for actual,(_,_,expected) in zip(data,probes))
    return dict(components=count,hits=data,worst=worst)
