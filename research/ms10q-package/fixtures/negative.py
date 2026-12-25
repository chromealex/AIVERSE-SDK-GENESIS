"""In-memory fault injection. No reference data or generator dispatch."""
from hashlib import sha256
import json
from math import atan2, cos, hypot, pi, sin
from struct import pack, unpack

from fixture_encoder import export

N = 24


def unit(v):
    return tuple(x/hypot(*v) for x in v)


def fans(points, faces):
    sums = [[0., 0., 0.] for p in points]
    for tri in faces:
        for i in range(3):
            a, b, c = (points[tri[(i+j)%3]] for j in range(3))
            u, v = ([x-y for x, y in zip(q, a)] for q in (b, c))
            cross = [u[j-2]*v[j-1]-u[j-1]*v[j-2] for j in range(3)]
            angle = atan2(hypot(*cross), sum(x*y for x, y in zip(u, v)))
            for j, x in enumerate(unit(cross)):
                sums[tri[i]][j] += x*angle
    return list(map(unit, sums))


def plan():
    return dict(parts=[
        dict(id="a0",parent=None,points=[[0,-1,0],[0,0,0]],
             radii=[[.25,.25]]*2,color=[1]*4),
        dict(id="a1",parent="a0",points=[[.1,0,.1],[.1,.3,.1]],
             radii=[[.05,.05]]*2,color=[1]*4)])


def fixture(name):
    # Revolved test coupon. Rounded end bevels leave flat measurable ends.
    bevel = [(1-.02*(1-cos(i*pi/8)), .23+.02*sin(i*pi/8)) for i in range(5)]
    rings = [(-y,r) for y,r in bevel]
    rings += [(-.75,.25), (-.55,.25), (-.51,.25), (-.35,.25), (-.31,.25)]
    if name in ("stairs", "turned"):
        rings[-3:] = [(-.55,.27), (-.35,.27), (-.35,.25)]
    rings += [(y-1,r) for y,r in reversed(bevel)]
    start = len(rings)
    if name != "lost":
        # Off-axis attachment leaves both parent endpoint probes unobstructed.
        rings += [(.005*(1-cos(i*pi/8)), .055-.005*sin(i*pi/8)) for i in range(5)]
        rings += [(.3-.005*(1-cos(i*pi/8)), .045+.005*sin(i*pi/8))
                  for i in reversed(range(5))]
    xyz, faces, owners, joins = [], [], [], []
    for k,(y,r) in enumerate(rings):
        shift = .1 if k>=start else 0
        base = k*N
        for j in range(N):
            t = (j + (0 if name == "turned" else .5))*2*pi/N
            xyz.append((shift+r*cos(t), y, shift+r*sin(t)))
        if k:
            for j in range(N):
                a, b = base+j, base+(j+1)%N
                faces.extend([(a-N,a,b), (a-N,b,b-N)])
                owners.extend(["a1" if y>0 else "a0"]*2)
        if k == start:
            joins.append(dict(child="a1", parent="a0", loop=list(range(base,base+N))))
    for offset in (0,base):
        center = len(xyz)
        d = shift if offset else 0
        xyz.append((d,xyz[offset][1],d))
        for j in range(N):
            a,b = offset+j,offset+(j+1)%N
            faces.append((center,b,a) if offset else (center,a,b))
            owners.append("a1" if offset and joins else "a0")
    xyz = [unpack("<3f",pack("<3f",*p)) for p in xyz]
    normals = fans(xyz,faces)
    if name == "normal":
        normals[-1] = (sin(pi/15),cos(pi/15),0)
    if name == "swapped":
        owners = ["a1" if part=="a0" else "a0" for part in owners]
    if name in ("split","seam"):
        # Duplicate a cap pole at identical position, sharing its skin.
        xyz.append(xyz[-1])
        faces[-1] = (len(xyz)-1,*faces[-1][1:])
        angle = pi/180 if name=="seam" else 0
        normals.append((sin(angle),cos(angle),0))
    size = len(xyz)
    skin = dict(bones=[dict(parent=-1,translation=[0]*3,
                            inverseBind=[int(i%5==0) for i in range(16)])],
                joints=[[0]*4]*size,weights=[[1,0,0,0]]*size)
    data = export(dict(positions=xyz,normals=normals,colors=[[1]*4]*size,
                       indices=[i for f in faces for i in f]), skin)
    source = plan()
    packed = json.dumps(source, sort_keys=True, separators=(",",":")).encode()
    return name, data, source, dict(schema="ms10q/1",sha256=sha256(data).hexdigest(),
                                   planSha256=sha256(packed).hexdigest(),faceParts=owners,
                                   joins=joins,sharpEdges=[],faceMaterials=[0]*len(faces))


def cases():
    for name in ("clean","lost","swapped","normal","stairs","turned"):
        yield fixture(name)
