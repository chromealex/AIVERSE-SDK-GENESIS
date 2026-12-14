"""Synthetic tests only. No reference inputs or rendering."""
from copy import deepcopy
from fractions import Fraction
from itertools import combinations, permutations
from math import inf, nextafter
from morphospace.r4 import contacts, field, union


def reject(fn,*args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError("invalid input accepted")


def box(name, lo, hi):
    return dict(owner=name, lo=(lo,-1,-1), hi=(hi,1,1), radius=1.)


def value(b,p):
    return max(max(l-x,x-h) for l,x,h in zip(b["lo"],p,b["hi"]))


def check(rows, owners, expected, fn=value):
    original = deepcopy(rows)
    classify = contacts.prepare(rows,fn)
    for ids in permutations(owners):
        result = classify(ids)
        assert result==classify(ids)
        assert result["kind"]==expected, result
        if expected=="overlap":
            for k,i,v in zip(ids,result["indices"],result["values"],strict=True):
                assert rows[i]["owner"]==k and fn(rows[i],result["point"])==v<0
        else:
            assert all(result[k] is None for k in ("point","indices","values"))
    assert rows==original


a = box("a",0.,1.)
for x,k in [(1.,"unknown"), (nextafter(1.,inf),"gap"),
            (nextafter(1.,0.),"unknown"), (.75,"overlap")]:
    check([a,box("b",x,2.)],"ab",k)
# Three owner unions have pairwise overlaps in three disjoint locations.
multi = [box(k,x,x+1) for n,pair in enumerate(("ab","bc","ac"),1)
         for k in pair for x in [n*3]]
for pair in combinations("abc",2):
    check(multi,pair,"overlap")
check(multi,"abc","gap")
reject(contacts.prepare,[],value)
for bad in (dict(a,radius=0),dict(a,radius=True),dict(a,lo=(inf,1,1)),
            dict(a,hi=(-2,0,0)),dict(a,owner="")):
    reject(contacts.prepare,[bad],value)
for ids in (["a"],["a","a"],["a","missing"]):
    reject(contacts.prepare([a],value),ids)
reject(contacts.prepare([a,box("b",0,1)],lambda b,p:float("nan")),["a","b"])
print("boxes, repeated owners, adjacent floats and refusals OK")


def cylinder(name,x,y,r=1.,height=2.):
    return dict(id=name,parent=None,points=[[x,y,-height],[x,y,height]],radii=[[r,r],[r,r]])


def trial(label,parts,expected):
    plan = dict(parts=parts)
    old = deepcopy(plan)
    rows = field.prepare(plan)
    assert plan==old
    ids = [p["id"] for p in parts]
    check(rows,ids,expected,field.distance)
    result = contacts.prepare(rows)(ids)
    assert result["kind"]==expected
    sample = union.prepare(rows)
    if result["point"] is not None:
        p = result["point"]
        d,k = sample(p)
        assert d==min(result["values"])<0 and k in ids
        assert sample.witness(p)[:2]==(d,k)
    print(label,expected)
    return rows


c = cylinder("a",0.,0.)
trial("separation",[c,cylinder("b",3.,0.)],"gap")
trial("tangent",[c,cylinder("b",2.,0.)],"unknown")
trial("nested",[c,cylinder("b",0.,0.,.125,.25)],"overlap")
trial("triple",[c,cylinder("b",.25,0.),cylinder("c",0.,.25)],"overlap")
# The three rational centres have circumradius > 1 in an acute triangle.
h = Fraction(13,8)
s = Fraction(15,8)
assert (h*h+s*s/4)/(2*h)>1 and h>s/2
false = trial("pairwise only",[c,cylinder("b",float(s),0.),
               cylinder("c",float(s/2),float(h))],"unknown")
for pair in combinations("abc",2):
    check(false,pair,"overlap",field.distance)
# Grid of exact binary half-unit translations. One-sided soundness.
counts = dict(gap=0,overlap=0,unknown=0)
for i in range(-6,7):
    for j in range(-6,7):
        x,y = i/2,j/2
        rows = field.prepare(dict(parts=[c,cylinder("b",x,y)]))
        result = contacts.prepare(rows)(["a","b"])
        kind = result["kind"]
        counts[kind]+=1
        if kind=="gap":
            assert i*i+j*j>16
        if kind=="overlap":
            assert i*i+j*j<16
            u,v,w = map(Fraction,result["point"])
            assert abs(w)<2 and u*u+v*v<1 and (u-Fraction(x))**2+(v-Fraction(y))**2<1
print("cylinders",counts)

# The hard union must not be changed by membership checks.
for x,expected in [(1.,"overlap"),(2.,"unknown"),(3.,"gap")]:
    child = dict(cylinder("b",x,0.),parent="a")
    plan = dict(parts=[c,child])
    rows = field.prepare(plan)
    sample = union.prepare(rows)
    before = sample((.5,0.,0.))
    if expected=="overlap":
        assert sample.require_contact(("a","b"))["kind"]==expected
        assert union.checked(plan,rows)((.5,0.,0.))==before
    else:
        for fn,args in ((sample.require_contact,[("a","b")]),(union.checked,[plan,rows])):
            try:
                fn(*args)
            except ValueError as exc:
                assert str(exc)=="contact "+expected
            else:
                raise AssertionError("incorrect admission")
    assert sample((.5,0.,0.))==before
chain = dict(parts=[c,cylinder("b",1.5,0.),cylinder("c",3.,0.)])
rows = field.prepare(chain)
sample = union.checked(chain,rows)
reject(sample.require_contact,("a","c"))
reject(sample.require_contact,("a","b","c"))
chain["parts"][2]["parent"]="a"
reject(union.checked,chain,rows)
print("C7 required pairs and indirect chain OK")

from morphospace.r4 import config, lattice
cfg = config(rows)
stats = {}
value_at = lattice(cfg,sample,stats)
n = 1 << (cfg["depth"]-1)
assert value_at(n,n,n)<0 and value_at(0,0,0)>0
assert value_at(n,n,n)<0 and stats["samples"]==2
print("C23 lattice and C7 checked sampler OK")
