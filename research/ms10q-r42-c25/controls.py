"""Synthetic-only tests. No decoded assets or candidate plans."""
from fractions import Fraction
from itertools import product
from math import nextafter,inf
import unittest
from morphospace.r4 import field
from proof import verify,interior,cover,outside,tangent


def cylinder(key,x=0.,r=(.5,.5),z=(-1.,1.),tilt=0.,up=(1.,0.,0.)):
    return dict(id=key,parent=None,points=[[x+tilt*h,0.,h] for h in z],
                radii=[list(r),list(r)],up=list(up))


def make(a,b):
    b["parent"]=a["id"]
    return field.prepare(dict(parts=[a,b]))


def report(kind):
    return dict(kind=kind,indices=None,values=None,point=None)


class Test(unittest.TestCase):
    def test_tangent(self):
        for b in (cylinder("b",1.),cylinder("b",z=(1.,2.))):
            p=make(cylinder("a"),b)
            self.assertTrue(tangent(*p))
            self.assertTrue(verify(p,("a","b"),report("tangent"),field.distance))
            self.assertRaises(ValueError,verify,p,("a","b"),report("gap"),field.distance)
        for x in (nextafter(1.,inf),nextafter(1.,0.)):
            self.assertFalse(tangent(*make(cylinder("a"),cylinder("b",x))))

    def test_hidden(self):
        p=make(cylinder("a"),cylinder("b",3.))
        self.assertTrue(verify(p,("a","b"),report("gap"),field.distance))
        p.append(dict(p[0],owner="b"))
        self.assertRaises(ValueError,verify,p,("a","b"),report("gap"),field.distance)
        p[1]=make(cylinder("a"),cylinder("b",1.))[1]
        self.assertRaises(ValueError,verify,p,("a","b"),report("tangent"),field.distance)
        self.assertEqual(cover(p,("a","b"))[1]["total"],2)

    def test_curved_gap(self):
        b=cylinder("b",.875)
        for point in b["points"]:
            point[1]=.875
        p=make(cylinder("a"),b)
        kind,stats=cover(p,("a","b"))
        self.assertEqual((kind,stats["roots"]),("gap",1))
        self.assertFalse(outside(p[0],(-1.,)*3,(1.,)*3))
        self.assertRaises(ValueError,outside,p[0],(1.,)*3,(0.,)*3)

    def test_skew(self):
        p=make(cylinder("a",r=(.4,.03),tilt=.25),cylinder("b",r=(.1,.2),tilt=-.5))
        point=(0.,0.,0.)
        values=tuple(field.distance(s,point) for s in p)
        row=dict(kind="overlap",indices=(0,1),point=point,values=values)
        self.assertTrue(verify(p,("a","b"),row,field.distance))
        for bad in (dict(row,indices=(1,1)),dict(row,point=(.5,0.,0.)),dict(row,values=(-1.,-1.))):
            self.assertRaises(ValueError,verify,p,("a","b"),bad,field.distance)
        self.assertFalse(outside(p[0],(-.5,)*3,(.5,)*3))

    def test_rounding(self):
        self.assertEqual(self.rounding(.3),0)
        self.assertGreater(self.rounding(1.1),0)

    def rounding(self,end):
        a=cylinder("a",z=(0.,1.))
        a["radii"]=[[.1,.1],[end,end]]
        p=make(a,cylinder("b"))[0]
        # An exact rational combination converted to binary64 must not
        # be considered inside just because interpolation rounded up.
        found=0
        for i in range(1,256):
            f=Fraction(i,256)
            r=(1-f)*Fraction(.1)+f*Fraction(end)
            x=float(r)
            if Fraction(x)<r:
                x=nextafter(x,inf)
            point=x,0.,float(f)
            self.assertFalse(interior(p,point))
            if field.distance(p,point)<0:
                found+=1
                if hasattr(field,"interior"):
                    self.assertFalse(field.interior(p,point))
        print("negative rounded values outside strict interior",found)
        return found

    def test_twist(self):
        a=cylinder("a",r=(.4,.1))
        a["points"].extend([[.3,.25,1.5],[.4,.65,1.7]])
        a["radii"].extend([[.28,.075],[.18,.06]])
        p=field.prepare(dict(parts=[a]))
        for s in p:
            for c in product((0.,.1,.5),repeat=3):
                if interior(s,c):
                    self.assertFalse(outside(s,c,c))
                if outside(s,c,c):
                    self.assertGreater(field.distance(s,c),0)


if __name__=="__main__":
    unittest.main()
