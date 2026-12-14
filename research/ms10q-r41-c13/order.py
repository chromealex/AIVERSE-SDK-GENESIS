"""Reconstruct the registered two-owner sequence from primitive supports."""
from fractions import Fraction
from itertools import product, islice
from collections import deque


def analytic(pair):
    for f in [.5,.25,.75]+[v for k in range(3,17) for v in (2**-k,1-2**-k)]:
        for i in range(2):
            a,b=pair[i]["_data"][:2]
            c,d=pair[1-i]["_data"][:2]
            p=tuple((1-f)*x+f*y for x,y in zip(a,b))
            yield p
            v=tuple(y-x for x,y in zip(c,d))
            scale=max(map(abs,v))
            if scale:
                unit=[x/scale for x in v]
                t=sum((x-y)*z for x,y,z in zip(p,c,unit))/scale/sum(x*x for x in unit)
                t=max(0.,min(1.,t))
                q=[(1-t)*x+t*y for x,y in zip(c,d)]
                yield tuple(.5*x+.5*y for x,y in zip(p,q))


def dyadic(bounds):
    # Generate each breadth-first layer with depth-first enumeration to
    # avoid materializing unused cells. Round only the final coordinate.
    def layer(box,depth):
        mid=[(a+b)/2 for a,b in box]
        if depth==0:
            yield tuple(map(float,mid))
        else:
            for child in range(8):
                sub=[(mid[i],b) if child & (1<<i) else (a,mid[i]) for i,(a,b) in enumerate(box)]
                yield from layer(sub,depth-1)
    box=[(Fraction(a),Fraction(b)) for a,b in bounds]
    for depth in range(9):
        yield from layer(box,depth)


def probes(records,owners):
    pairs=[]
    for pair in product(*[[x for x in records if x["owner"]==k] for k in owners]):
        box=[(max(x["lo"][i] for x in pair),min(x["hi"][i] for x in pair)) for i in range(3)]
        if all(a<b for a,b in box):
            pairs.append((pair,box))
    for phase in range(2):
        queue=deque((iter(analytic(pair) if not phase else dyadic(box)),box) for pair,box in pairs)
        while queue:
            seq,box=queue.popleft()
            for point in seq:
                if all(a<x<b for x,(a,b) in zip(point,box)):
                    queue.append((seq,box))
                    yield point
                    break


def verify(records,owners,extra):
    if not extra:
        return
    points=islice(probes(records,owners),len(extra)//2)
    for (a,b),point in zip(zip(extra[::2],extra[1::2]),points,strict=True):
        if (a,b)!=((owners[0],point),(owners[1],point)):
            raise ValueError("unregistered probe")
