import math
import unittest
from morphospace.r4 import field, contacts
from proof import verify,interior,separated


def cylinder(key,x=0.,r=(.5,.5),z=(-1.,1.),tilt=0.,up=(1.,0.,0.)):
    return dict(id=key,parent=None,points=[[x+tilt*h,0.,h] for h in z],
                radii=[list(r),list(r)],up=list(up))


def sample(a,b):
    prim=field.prepare(dict(parts=[a,b]))
    owners=(a["id"],b["id"])
    row=contacts.prepare(prim,field.distance)(owners)
    verify(prim,owners,row,field.distance)
    return prim,owners,row


class Cases(unittest.TestCase):
    def test_tangent(self):
        for other in (cylinder("b",1.),cylinder("b",math.nextafter(1.,2.)),
                      cylinder("b",z=(1.,2.)),cylinder("b",z=(math.nextafter(1.,2.),2.))):
            p,o,r=sample(cylinder("a"),other)
            self.assertNotEqual(r["kind"],"overlap")
            self.assertRaises(ValueError,verify,p,o,dict(r,kind="gap"),field.distance)

    def test_gap(self):
        p,o,r=sample(cylinder("a"),cylinder("b",3.))
        self.assertEqual(r["kind"],"gap")
        self.assertTrue(separated([[p[0]],[p[1]]]))
        self.assertFalse(separated([[p[0]],[p[1],p[0]]]))

    def test_enclosed(self):
        for q in (cylinder("b",r=(.125,.0625),z=(-.25,.25)),cylinder("b")):
            p,o,r=sample(cylinder("a"),q)
            self.assertEqual(r["kind"],"overlap")
            for bad in (dict(r,indices=(0,0)),dict(r,values=(-1.,-1.)),
                        dict(r,point=(math.nan,0.,0.)),dict(r,point=(.5,0.,0.))):
                self.assertRaises(ValueError,verify,p,o,bad,field.distance)

    def test_skew(self):
        p,o,r=sample(cylinder("a",r=(.45,.03125),tilt=.375),
                     cylinder("b",r=(.03125,.45),tilt=-.25,up=(1.,1.,0.)))
        self.assertEqual(r["kind"],"overlap")
        self.assertTrue(all(interior(a,(0.,0.,0.)) for a in p))
        a=cylinder("a",r=(.5,.03125),tilt=.5)
        b=cylinder("b",r=(.5,.03125),tilt=-.5)
        for q in b["points"]:
            q[1]=.0625
        self.assertNotEqual(sample(a,b)[2]["kind"],"overlap")

    def test_marginal(self):
        p,o,r=sample(cylinder("a"),cylinder("b",1.-2**-38))
        self.assertEqual(r["kind"],"overlap")
        self.assertRaises(ValueError,verify,p,("a","a"),r,field.distance)
        # A negative callback alone cannot turn a true cap contact into volume.
        p,o,r=sample(cylinder("a"),cylinder("b",z=(1.,2.)))
        fake=dict(kind="overlap",indices=(0,1),point=(0.,0.,1.),values=(-1.,-1.))
        self.assertRaisesRegex(ValueError,"interior",verify,p,o,fake,lambda *args:-1.)

    def test_rotation_and_caps(self):
        a=cylinder("a",r=(.4,.1))
        a["points"].append([.3,.25,1.5])
        a["radii"].append([.28,.075])
        prim=field.prepare(dict(parts=[a]))
        self.assertTrue(all(interior(p,(0.,0.,1.)) for p in prim))
        for p in prim:
            for q in ((.1,.2,.3),(0.,0.,.75),(.15,.125,1.25)):
                self.assertEqual(interior(p,q),field.distance(p,q)<0)


if __name__=="__main__":
    unittest.main()
