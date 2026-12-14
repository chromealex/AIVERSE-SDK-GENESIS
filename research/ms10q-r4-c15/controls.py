"""SDF probes in metres. Only synthetic inputs."""
from itertools import product
from math import hypot, sin, cos, pi
from morphospace import mesh


def part(index,x,y,z,length,radius):
    return dict(id=f"a{index}", parent="a0" if index else None,
                points=[[x,y,z],[x,y+length,z]],radii=[[radius,radius]]*2,
                color=[.45,.55,.65,1.],role="body" if not index else "neck",
                sharpEdges=[],cover="smooth")


def thin():
    return dict(parts=[part(0,.375,.25,.625,.5,.03125)])


def gap():
    # The ligament implied by a parent pointer cannot fill free space.
    return dict(parts=[part(0,-.25,-.125,0.,.25,.125),
                       part(1,.25,-.125,0.,.25,.125)])


def sphere():
    config = dict(origin=(-1.,)*3,step=1/16,depth=5,max_leaves=250000,
                  max_triangles=900000,max_nodes=1000000,max_samples=1500000,
                  samples_per_radius=4)
    leaves = [(i,j,k,h) for lo,hi,h in ((0,16,2),(16,32,1))
              for i,j,k in product(range(lo,hi,h),range(0,32,h),range(0,32,h))]
    def value(i,j,k):
        return hypot(i-16,j-16,k-16)/16-.64
    return leaves,config,value


def stairs(turned):
    # Negative coupon only. A half-facet rotation keeps dihedral angles.
    pts,idx = [],[]
    n = 24
    for y,r in ((-1.,1.),(-.5,1.),(-.5,.875),(0.,.875),(0.,.75),(1.,.75)):
        start=len(pts)
        for i in range(n):
            t=(i+(0 if turned else .5))*2*pi/n
            pts.append((r*cos(t),y,r*sin(t)))
            if start:
                a,b=start+(i-1)%n,start+i
                idx.extend((a-n,a,b,b,b-n,a-n))
    for base in (0,start):
        tip=len(pts)
        pts.append((0.,pts[base][1],0.))
        for i in range(n):
            a,b=base+(i-1)%n,base+i
            idx.extend((tip,b,a) if base else (tip,a,b))
    return pts,mesh.angle_normals(pts,idx),list(zip(*[iter(idx)]*3))
