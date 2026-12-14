import math
import random
import unittest
from functools import cache
from morphospace.r4 import config, lattice, tree, field, union, refine

cfg = dict(samples_per_radius=4)
positive = (1.,)*8


def box(x, r, a):
    return dict(lo=(x-a,-a,-a),hi=(x+a,a,a),radius=r)


def grid(depth):
    return dict(cfg,origin=(-.5,)*3,step=2.**-depth,depth=depth,
                max_nodes=1000000,max_leaves=250000)


class Test(unittest.TestCase):
    def test_radius(self):
        for major in (.125,.25,.5):
            f=refine.prepare([box(0,.125,major)],cfg)
            h=.125**2/major/4
            for sign in (-1,0,1):
                self.assertEqual(f((0,)*3,h,(sign,)*8),"leaf")
                self.assertEqual(f((0,)*3,math.nextafter(h,1),(sign,)*8),"split")
            self.assertEqual(f((0,)*3,math.nextafter(h,0),positive),"leaf")
        for key in ("curvature_radius","length"):
            f=refine.prepare([dict(box(0,.125,.125),**{key:.01})],cfg)
            self.assertEqual(f((0,)*3,.01,positive),"split")

    def test_closed(self):
        f=refine.prepare([box(0,.125,.125)],cfg)
        self.assertEqual(f((.25,)*3,.25,positive),"split")
        self.assertEqual(f((.26,)*3,.25,positive),"skip")
        with self.assertRaises(ValueError):
            f((.26,)*3,.25,(-1,)*8)

    def test_oracle(self):
        rng=random.Random(27)
        rows=[box(i/8,2.**-rng.randrange(4,9),.0625) for i in range(-10,11)]
        a,b=[refine.prepare(p,cfg) for p in (rows,rows[::-1])]
        for _ in range(4096):
            c=[rng.randint(-1280,1280)/1024,rng.randint(-96,96)/1024,0]
            h=2.**-rng.randint(2,16)
            scales=[p["radius"]**2/.0625 for p in rows
                    if all(l<=v+h/2 and v-h/2<=u for l,v,u in zip(p["lo"],c,p["hi"]))]
            expected=("split" if h*4>min(scales) else "leaf") if scales else "skip"
            self.assertEqual(a(c,h,positive),expected)
            self.assertEqual(b(c,h,positive),expected)

    def test_hidden(self):
        # Highly scaled proxy, corners AND centre positive. No unit slope.
        c=(.1875,.125,.25)
        r=.03125
        row=dict(lo=tuple(x-r for x in c),hi=tuple(x+r for x in c),radius=r)
        g=grid(7)
        f=refine.prepare([row],g)
        def value(*p):
            return 1e8*(math.dist(c,[x/128-.5 for x in p])-r)
        self.assertGreater(value(64,64,64),0)
        self.assertTrue(all(value(x,y,z)>0 for x in (0,128) for y in (0,128) for z in (0,128)))
        leaves=tree.build(g,value,f)
        self.assertEqual(leaves,tree.build(g,value,f))
        self.assertTrue(any(value(*q[:3])<0 for q in leaves))
        self.assertTrue(all(q[-1]==1 for q in leaves))
        print("hidden sphere leaves",len(leaves))
        with self.assertRaisesRegex(ValueError,"depth"):
            tree.build(grid(6),lambda *p:value(*(2*x for x in p)),f)
        with self.assertRaisesRegex(ValueError,"max_leaves"):
            tree.build(dict(g,max_leaves=len(leaves)-1),value,f)

    def test_invalid(self):
        p=box(0,.1,.1)
        for bad in ([],[{}],[dict(p,radius=0)],[dict(p,length=math.inf)],
                    [dict(p,hi=p["lo"])],[dict(p,radius=True)]):
            with self.assertRaises(ValueError):
                refine.prepare(bad,cfg)
        f=refine.prepare([p],cfg)
        for v in ((math.nan,)*8,(),(1e300,)*9):
            with self.assertRaises(ValueError):
                f((0,)*3,.1,v)

    def test_c6_c7_c1(self):
        def plan(b):
            return dict(parts=[dict(id="p", parent=None,points=[[0,0,-.0625],[0,0,.0625]],
                                    radii=[[.0625,b]]*2)])
        for b in (1e-5,math.nextafter(1e-5,1)):
            field.prepare(plan(b))
        with self.assertRaises(ValueError):
            field.prepare(plan(math.nextafter(1e-5,0)))
        tight=field.prepare(plan(.03125))
        with self.assertRaisesRegex(ValueError,"depth"):
            tree.build(grid(8),lambda *p:1.,refine.prepare(tight,grid(8)))
        for b in (.0625,.046875):
            prim=field.prepare(plan(b))
            sample=union.prepare(prim)
            fixed=config(prim)
            stats={}
            measured=lattice(fixed,sample,stats)
            cells=tree.build(fixed,measured,refine.prepare(prim,fixed))
            assert cells and min(measured(*q[:3]) for q in cells)<0
            print("C23",b,len(cells),stats["samples"])
            g=grid(8)
            @cache
            def value(*p):
                return sample(tuple(x/256-.5 for x in p))[0]
            leaves=tree.build(g,value,refine.prepare(prim,g))
            self.assertTrue(leaves)
            self.assertLessEqual(max(q[-1] for q in leaves)/256,b*b/.0625/4)
            self.assertLess(min(value(*q[:3]) for q in leaves),0)
            print("sweep",b,"leaves",len(leaves),"samples",value.cache_info().currsize)


if __name__=="__main__":
    unittest.main()
