"""Synthetic C1 + C19, no references or candidate plans."""
from itertools import product
from tree import build
from extract import extract
from seam24 import check

config = dict(depth=4, origin=(-8.,)*3, step=1., max_nodes=1000000,
              max_leaves=250000, max_triangles=900000, max_samples=1500000,
              samples_per_radius=4)


def value(i,j,k):
    return ((i-8)**2+(j-8)**2+(k-8)**2)**.5-5.3


def decide(center,size,values):
    return "split" if size > (2 if center[0]<0 else 1) else "leaf"


def mixed(cell):
    x,y,z,h = cell
    samples = [value(x+i,y+j,z+k) for i,j,k in product((0,h),repeat=3)]
    return min(samples)<0<=max(samples)


assert __debug__
leaves = build(config,value,decide)
active = sorted(filter(mixed,leaves))
levels = [4-(c[3].bit_length()-1) for c in active]
assert len(leaves)==2304 and set(levels)=={3,4}
mesh = extract(leaves,config,value)
for p,cell in zip(mesh["positions"],active,strict=True):
    assert all(lo <= x+8 <= lo+cell[3] for x,lo in zip(p,cell))
assert mesh == extract(build(config,value,decide),config,value)
result = check(mesh,levels=levels)
assert result["mixed"]>0 and result["euler"]==2
print("adaptive sphere",result)
missing = next(c for c in active if c[0]==8)
try:
    extract([c for c in leaves if c!=missing],config,value)
except ValueError as exc:
    print("missing cell refused",str(exc))
else:
    raise AssertionError("missing incident cell")
