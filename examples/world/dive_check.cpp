// The way under water (Dive.h): the bed under a swimmer is measured finer and finer while its tiles load.
#include "Dive.h"
#include <cstdio>
using genesis::world::Dive;
namespace planet=genesis::planet;
using planet::Vec;
int main() {
    int bad=0; const auto need=[&](bool ok, const char* what) { if (!ok) { std::printf("FAILED: %s\n",what); ++bad; } };
    constexpr double R=6371000; double bed=-4300; const auto ground=[&](genesis::planet::Vec) { return bed; };
    Dive d; d.start(0,{0,0,1},-4298,0,0); d.step(.016,R,ground);
    for (double b:{-4650.,-4693.,-4688.}) {        // coarse, finer, finest
        bed=b; d.step(.016,R,ground); need(d.height()>=b+Dive::kClear && d.height()<b+3,"the swimmer at the bed stays at the bed");
    }
    d.start(0,{0,0,1},-100,0,0); bed=-4300; d.step(.016,R,ground); bed=-4600; d.step(.016,R,ground);
    need(std::fabs(d.height()+100)<1e-6,"who swims far over the bed keeps the depth");
    d.start(0,{0,0,1},-3,0,0); bed=-5; d.step(.016,R,ground); bed=2; d.step(.016,R,ground);
    need(d.height()>=bed+Dive::kClear,"nobody ends under the ground");
    // The wheel goes along the look through the pointer: what is there stays there, in the water and on the way down to the ground.
    for (double x:{-.7,0.,.6}) for (double y:{-.6,-.2,.1}) for (double from:{-60.,3000.}) {
        bed=-4300; d.start(0,{0,0,1},from,.7,-.4,true,bed); d.step(.016,R,ground);
        const Vec by=planet::normalize(Vec{x,y,1}); const auto to=[&] { const auto a=d.axes(); return a.right*by.x+a.up*by.y-a.back*by.z; };
        const Vec eye=d.eye(R), look=to(); if (from>0 && planet::dot(look,d.direction())>-.2) continue;
        d.wheel(-.3,by); for (int k=0;k<200;++k) d.step(.016,R,ground);
        const Vec way=d.eye(R)-eye; const double l=planet::length(way); need(l>1 && planet::dot(way,look)>l*.9995,"the wheel goes to the pointer");
    }
    if (!bad) std::puts("dive: the bed stays in sight while it loads"); return bad ? 1 : 0;
}
