// The tails of comets as a list of clouds (examples/world/Glow.h), without a device: long beside the Sun and none far from it, whole when another active comet is near, and never more than the shader takes.
#include "Glow.h"
#include <cstdio>
namespace gw=genesis::world;
using gw::Vec;

static int bad=0;
static void check(bool ok, const char* what) { if(!ok) { std::printf("failed: %s\n",what); ++bad; } }
static gw::Body comet(const char* id, double au, double turn) {      // a circle that far from the Sun
    gw::Body b; b.id=id; b.parent=0; b.look=gw::Body::Rock; b.radius=2000; b.a=au*gw::Glow::kAu; b.n=1e-6; b.p={std::cos(turn),std::sin(turn),0}; b.q={-std::sin(turn),std::cos(turn),0}; return b;
}
/// The farthest end of a cloud from the eye's comet, away from the Sun, m.
static double reach(const gw::Glow& g, const gw::Space& space, Vec eye, int body, double jd) {
    const Vec out=gw::course::unit(space.from(0,body,jd)); double far=0;
    for(const auto& i:g.items()) if(i.at[3]==0) {      // a cloud is kept as a direction, with its distance or its length as the measure
        const Vec at{i.at[0],i.at[1],i.at[2]}; const double way=length(eye); const double k=way/std::max(dot(at,gw::course::unit(eye*-1)),1e-9); far=std::max(far,dot(at*k+eye,out));
    }
    return far;
}

int main() {
    const double jd=2460000, tail=2e8; const Vec scene[3]={{0,1,0},{0,0,1},{1,0,0}};
    gw::Space space; gw::SpaceWorlds worlds(space); space.epoch=jd; worlds.date=jd;
    gw::Body sun; sun.id="sun"; sun.look=gw::Body::Star; sun.radius=6.957e8; space.bodies.push_back(sun);
    for(const auto& b:{comet("one",1.2,0),comet("other",1.2,.02),comet("third",1.25,.01),comet("cold",9.5,1)}) space.bodies.push_back(b);
    const auto seen=[&](int body, std::initializer_list<int> lit, double far) {
        gw::Glow g; for(int i:lit) g.comet(i,{1,1,tail}); gw::View v; v.body=body; v.eye=Vec{0,0,1}*far; g.look(space,worlds,v,scene,jd,1600,1000); return g;
    };
    const auto alone=seen(1,{1},4e8); check(alone.items().size()==gw::Glow::kFine,"a comet by itself is whole");
    const double long_=reach(alone,space,Vec{0,0,1}*4e8,1,jd); check(long_>.8*tail && long_<1.5*tail,"the tail is as long as told, away from the Sun");
    for(int body:{1,2,3}) {
        const auto all=seen(body,{1,2,3},4e8); check(all.items().size()<=std::size_t(gw::Glow::kMost),"no more clouds than the shader takes");
        const double own=reach(all,space,Vec{0,0,1}*4e8,body,jd); check(own>.8*tail,"the comet before the eye keeps its tail beside others");
        const auto single=seen(body,{body},4e8); bool same=all.items().size()>=single.items().size(); for(std::size_t i=0;same && i<single.items().size();++i) for(int k=0;k<4;++k) same=same && single.items()[i].at[k]==all.items()[i].at[k];
        check(same,"and it is the very same tail");
    }
    check(!seen(4,{4},4e8).on(),"no tail beyond Saturn");
    check(!seen(1,{1},1e14).on(),"nothing for a tail thinner than a few pixels");
    const auto small=seen(1,{1,2},2e10); check(small.items().size()==2*gw::Glow::kPlain,"small on the picture: a few clouds for each");
    check(!seen(1,{},4e8).on(),"no comets, no light");
    if(!bad) std::puts("glow: fine");
    return bad!=0;
}
