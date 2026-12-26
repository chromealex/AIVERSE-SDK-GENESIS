// The ring of land round the eye (Around.h): a level world, a mountain in one way, the slope that faces the star and the one that does not.
#include "Around.h"
#include <cstdio>

using namespace genesis;
using world::around::Basis; using world::around::Ring; using planet::Vec;

static int bad=0;
static void need(bool ok, const char* what) { if (!ok) { std::printf("around: %s\n",what); ++bad; } }

int main() {
    const double R=6.371e6; const Vec up{0,1,0}, sun=planet::normalize(Vec{1,.5,0}); const auto b=Basis::of(up,sun);
    need(std::fabs(planet::dot(b.x,up))<1e-12 && planet::dot(b.x,sun)>0,"the first way does not look to the star");
    need(std::fabs(planet::length(Basis::of(up,up).x)-1)<1e-9,"no way with the star overhead");
    const auto grey=[](Vec, world::under::Tone& t) { t={.2f,.2f,.2f}; };
    Ring flat; need(flat.look(0,b,sun,R,1.7,[](Vec, double& h) { h=0; return true; },grey,8) && !flat.full(),"half a ring is full");
    flat.look(0,b,sun,R,1.7,[](Vec, double& h) { h=0; return true; },grey,8); need(flat.full(),"a ring is not full");
    for (const auto& s:flat.side) need(s.rise<=0 && s.rise>-.01f && std::fabs(s.lit-sun.y)<.01,"a level world has an edge");
    need(!flat.look(0,b,sun,R,1.7,[](Vec, double& h) { h=0; return true; },grey,16),"nothing moved, yet it changed");
    // A ridge a thousand metres high across the way to the star, another across the way from it.
    const auto ridges=[&](Vec d, double& h) { const double x=std::fabs(planet::dot(d,b.x))*R; h=1000*std::clamp((x-1000)/4000,0.,1.); return true; };
    Ring hills; hills.look(0,b,sun,R,1.7,ridges,grey,16);
    need(hills.side[0].rise>.1f && hills.side[8].rise>.1f,"no mountain"); need(hills.side[4].rise<.01f,"a mountain where none is");
    need(hills.side[8].lit>hills.side[0].lit,"the slope that faces the star is the darker one");
    Ring none; none.look(0,b,sun,R,1.7,[](Vec, double&) { return false; },grey,16); need(none.full(),"no ring where nothing is loaded");
    need(none.look(1,b,sun,R,1.7,[](Vec, double& h) { h=0; return true; },grey,1) && !none.full(),"another body keeps the ring of the last");
    if (!bad) std::puts("around: ok");
    return bad!=0;
}
