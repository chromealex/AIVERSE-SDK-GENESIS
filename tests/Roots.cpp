// How a tree stands on a slope (examples/world/Roots.h) and what planet::Tree tells about it (examples/planet/Wood.h).
#include "../examples/world/Roots.h"
#include <cstdio>
#include <limits>

using namespace genesis::planet; namespace roots=genesis::world::roots;
static int bad=0;
static void check(bool ok, const char* what, double value=0) { if (!ok) { std::printf("FAIL %s (%g)\n",what,value); ++bad; } }

/// A planet that is one even slope as far as a tile reaches: `rise` metres to a metre towards the east.
struct Hill : Surface {
    Wood own; double rise=0; const Wood* wood() const override { return &own; }
    Climate climate(Vec) const override { return {20,.9}; }
    double radius() const override { return 6.371e6; }
    double height(Vec d, double) const override { return 5000+rise*std::atan2(d.x,d.z)*radius(); }
    double sea() const override { return -std::numeric_limits<double>::infinity(); }
    void fill(const Tile& t, int n, double* h, Cover* c) const override { for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) { *h++=height(t.at(double(i)/n,double(j)/n),1); if (c) { *c={}; c->trees=230; ++c; } } }
};

int main() {
    // The number that carries kind and slope is exact in a float.
    for (int k:{0,1,63}) for (double e:{-1.5,-.7,0.,.01,1.5}) for (double f:{-1.5,0.,.33,1.5}) {
        Tree t; t.kind=kindWith(k,fallCode(e,f)); double x, z; fallFrom(fallOf(t),x,z); check(kindOf(t)==k,"the kind comes back",k); check(std::hypot(x-e,z-f)<.0045,"the slope comes back",std::hypot(x-e,z-f)); }
    { Tree t; t.kind=5; double x=1, z=1; fallFrom(fallOf(t),x,z); check(kindOf(t)==5 && x==0 && z==0,"a tree nobody measured the ground for stands as on level ground"); }

    // Trees and the plants of the floor know the slope they stand on.
    for (const double rise:{0.,.6}) {
        Hill hill; hill.rise=rise; hill.own.crownM=10; hill.own.kinds={{.model="oak"},{.model="b",.metres=3,.storey=1},{.model="c",.metres=.4,.storey=2}};
        for (const int level:{woodLevel(hill.radius(),hill.own),floorLevel(hill.radius(),hill.own)}) {
            double a, b; const Vec at=normalize(Vec{.01,.01,1}); const int face=faceOf(at,a,b); const double s=std::ldexp(1.,level); const Tile tile{face,level,int((a+1)/2*s),int((b+1)/2*s)};
            const auto g=plant(hill,tile,hill.own,true); double off=0; check(g.trees.size()>50,"something grows on the slope",double(g.trees.size()));
            for (const auto& t:g.trees) { const Vec up=normalize(g.middle+Vec{t.x,t.y,t.z}), x=flat(up), z=cross(up,x); double e, f; fallFrom(fallOf(t),e,f); const auto real=[&](Vec v) { return (hill.height(normalize(up+v*1e-6),1)-hill.height(normalize(up-v*1e-6),1))/(2e-6*hill.radius()); }; off=std::max(off,std::hypot(e-real(x),f-real(z))); }
            check(off<.02,"a plant knows its slope",off);
        }
    }

    for (const double H:{3.,12.,40.}) for (const double s:{0.,.3,.8,1.4}) {
        // The rim of a trunk reaches the ground on every side; higher up the tree is as it was.
        const double r=H*.03; double gap=0, high=0;
        for (int i=0;i<24;++i) { const double a=i*kPi/12; const Vec p=roots::laid({r*std::cos(a),0,r*std::sin(a)},s,0,H), q{r*std::cos(a),H*.3,r*std::sin(a)}; gap=std::max(gap,std::fabs(p.y-s*p.x)); high=std::max(high,length(roots::laid(q,s,0,H)-q)); }
        check(gap<=.075*s*r*1.7+1e-9,"the foot follows the ground, metres off",gap); check(high<1e-9,"the trunk above stays upright",high);
        // A crown does not lean, not even a low bough that reaches far down the slope.
        const Vec bough{-H*.4,H*.05,0}; check(length(roots::laid(bough,s,0,H)-bough)<1e-9,"a low bough stays",length(roots::laid(bough,s,0,H)-bough));
        // Nothing turns over: what was higher at one place of the trunk is higher still.
        for (const double x:{-r,r}) { double last=-1e9; for (int i=-10;i<200;++i) { const double y=roots::laid({x,H*.002*i,0},s,0,H).y; check(y>=last-1e-9,"the bark does not fold",last-y); last=y; } }
        // Roots: longer down the slope than up, and those that go down lie on it.
        const auto down=roots::laid({-H*.12,0,0},s,0,H), up=roots::laid({H*.12,0,0},s,0,H); check(s==0 || -down.x>up.x*1.05,"roots reach farther downhill",-down.x/up.x); check(std::fabs(down.y-s*down.x)<=.03*H*s,"a root lies on the slope below",down.y-s*down.x); check(up.y<=s*up.x+1e-9,"a root goes into the hill above",up.y-s*up.x);
    }

    for (const char* n:{"oak","spruce","cocos","baobab","birch","woven","redwood","umbrella-acacia","skyroof"}) {
        const double H=20, foot=.5; const auto s=roots::style(n); const auto all=roots::grown(s,foot,H,1); check(int(all.size())>=s.count && s.count>4,"every tree has roots",double(all.size()));
        for (const auto& l:all) { double far=0; for (const auto& q:l) far=std::max(far,std::hypot(q.at.x,q.at.z)); check(far<.27*H,"no root is longer than a slope takes down",far/H); check(l.back().at.y+l.back().r<=0,"a root ends in the earth",l.back().at.y+l.back().r); }
        for (int i=0;i<s.count;++i) { std::size_t k=0; for (std::size_t j=0, seen=0;j<all.size();++j) if (std::hypot(all[j][0].at.x,all[j][0].at.z)<foot*.6 && seen++==std::size_t(i)) k=j; check(all[k][3].at.y+all[k][3].r>0,"it shows over the ground before that",all[k][3].at.y+all[k][3].r); }
    }
    check(roots::style("shrub").count==0,"a bush has none");
    std::printf("%s\n",bad ? "roots: failed" : "roots: ok"); return bad ? 1 : 0;
}
