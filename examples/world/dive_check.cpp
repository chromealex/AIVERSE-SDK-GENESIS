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
        bed=b; d.step(.016,R,ground); need(d.height()>=b+Dive::kLies-1e-9 && d.height()<b+3,"the swimmer at the bed stays at the bed");
    }
    // The last, finest tiles differ by a metre: over them it goes without a knock.
    bed=-90; d.start(0,{0,0,1},-87,0,0,true,bed); d.step(.016,R,ground); { double last=d.height(), most=0; for (double b:{-90.8,-90.1,-90.6}) { bed=b; for (int i=0;i<150;++i) { d.step(.016,R,ground); most=std::max(most,std::fabs(d.height()-last)); last=d.height(); } } need(most<.06,"a finer tile under a swimmer is no knock"); need(std::fabs(d.height()-(bed+3))<.05,"and he keeps his way over the bed"); }
    d.start(0,{0,0,1},-100,0,0); bed=-4300; d.step(.016,R,ground); bed=-4600; d.step(.016,R,ground);
    need(std::fabs(d.height()+100)<1e-6,"who swims far over the bed keeps the depth");
    d.start(0,{0,0,1},-3,0,0); bed=-5; d.step(.016,R,ground); bed=2; for (int i=0;i<400;++i) d.step(.016,R,ground);
    need(d.height()>=bed+Dive::kClear,"nobody ends under the ground");
    // A tile that takes the sea for land for some frames, on its way or for good: nobody is thrown out of the water by it, at rest or swimming.
    for (const bool moves:{false,true}) for (const int lasts:{1,8,60,100000}) {
        bed=-3; d.start(0,{0,0,1},-2.2,0,-.1,true,bed); if (moves) d.stroke(1,0,0,false); double most=0, last=0; bool out=false;
        for (int i=0;i<600;++i) { bed=i>=60 && i<60+lasts ? .3 : -3.; d.step(.016,R,ground); if (i>60) most=std::max(most,std::fabs(d.height()-last)/.016); last=d.height(); out|=d.height()>=0; }
        need(out==(lasts>1000),"a tile that comes and goes throws nobody out of the water"); need(most<5,"nor does it knock him"); if (lasts>1000) need(d.height()>=bed+Dive::kClear,"land that stays is land");
    }
    // Down to the bed itself: a hand over the sand, by the keys and by the slider.
    for (const double deep:{-.8,-2.6,-40.}) {
        bed=deep; d.start(0,{0,0,1},deep*.5,0,-.3,true,bed); d.stroke(0,0,-1,false); for (int i=0;i<3000;++i) d.step(.016,R,ground); need(d.height()-bed<.16 && d.height()-bed>.1,"the keys lead down to the bed");
        d.start(0,{0,0,1},deep*.5,0,-.3,true,bed); for (int i=0;i<900;++i) { d.sink(1); d.step(.016,R,ground); } need(d.height()-bed<.16 && d.height()-bed>.1,"the slider leads down to the bed");
    }
    // To a named depth before its bed is here: the first guess of it, metres under the surface, does not lift the eye; the true one counts.
    {
        double most=0; bed=-3; d.start(0,{0,0,1},-122.8,0,0,true,-124.3); d.lead(-122.8); d.await();
        for (int i=0;i<300;++i) { if (i==200) { bed=-124; d.settled(); } d.step(.016,R,ground); most=std::max(most,std::fabs(d.height()+122.8)); } need(most<1e-9 && !d.awaiting(),"a named depth is kept while the bed loads"); need(d.bed()==-124,"and then the bed is the true one");
        bed=-3; d.start(0,{0,0,1},-30,0,0,true,-31.5); d.lead(-30); d.await(); d.step(.016,R,ground); d.stroke(1,0,0,false); for (int i=0;i<60;++i) d.step(.016,R,ground); d.stroke(0,0,0,false); bed=-4000; d.settled(); for (int i=0;i<60;++i) d.step(.016,R,ground);
        need(std::fabs(d.height()+30)<.5,"who swims off meanwhile is not taken along to a deep bed");
        // A key held down from the first moment, over guesses that come and go, as at the Great Barrier Reef: 9.9 m down and up again.
        d.start(0,{0,0,1},-19,0,0,true,-119.3); d.lead(-19); d.await(); d.stroke(1,0,0,false); most=0; for (double b:{-223.5,-20.5,-30.4,-21.4,-3.,-20.5}) { bed=b; for (int i=0;i<20;++i) { d.step(.016,R,ground); most=std::max(most,std::fabs(d.height()+19)); } } need(most<.05,"nor does a guess take along who swims");
        bed=-3; d.start(0,{0,0,1},-30,0,0,true,-31.5); d.lead(-30); d.await(); for (int i=0;i<1300;++i) d.step(.016,R,ground); need(d.height()>=bed+Dive::kLies-1e-9,"a bed that never gets better counts after a while");
        d.start(0,{0,0,1},-30,0,0,true,-31.5); bed=-20; d.lead(-30); d.await(); d.settled(); d.step(.016,R,ground); need(d.height()>=bed+Dive::kLies-1e-9,"nobody stays under the true bed");
    }
    // A sea that is knee-deep all over (thin()): one gets under its water and to its bed, and stays between the two. Elsewhere such a shoal lifts the eye out.
    {
        bed=-.5; const auto shoal=[&](planet::Vec) { return Dive::shore(bed,Dive::kThin); }; d.start(0,{0,0,1},-.25,0,0,true,bed); d.thin(true);
        for (int i=0;i<120;++i) d.step(.016,R,shoal); need(std::fabs(d.height()+.25)<1e-6,"in water to the knee the eye stays where it is");
        d.stroke(0,0,-1,false); for (int i=0;i<120;++i) d.step(.016,R,shoal); d.stroke(0,0,0,false); for (int i=0;i<120;++i) d.step(.016,R,shoal); need(!d.air() && d.height()>bed+.05 && d.height()<bed+.3,"and comes down to the bed, not into it");
        need(Dive::shore(-.28)>-.01 && Dive::shore(-.5,Dive::kThin)==-.5,"a shoal of other seas still lifts it");
    }
    // The wheel goes along the look through the pointer: what is there stays there, in the water and on the way down to the ground.
    for (double x:{-.7,0.,.6}) for (double y:{-.6,-.2,.1}) for (double from:{-60.,3000.}) {
        bed=-4300; d.start(0,{0,0,1},from,.7,-.4,true,bed); d.step(.016,R,ground);
        const Vec by=planet::normalize(Vec{x,y,1}); const auto to=[&] { const auto a=d.axes(); return a.right*by.x+a.up*by.y-a.back*by.z; };
        const Vec eye=d.eye(R), look=to(); if (from>0 && planet::dot(look,d.direction())>-.2) continue;
        d.wheel(-.3,by); for (int k=0;k<200;++k) d.step(.016,R,ground);
        const Vec way=d.eye(R)-eye; const double l=planet::length(way); need(l>1 && planet::dot(way,look)>l*.9995,"the wheel goes to the pointer");
    }
    // Along slopes of hills on hills the eye rises before they are there and is not knocked about.
    for (bool fast:{false,true}) for (double from:{.4,2.,8.,40.}) for (double look:{0.,-.15,-.4}) {
        const auto hills=[&](Vec v) { const Vec p=v*R; double h=0, a=120, l=1800; for (int o=0;o<11;++o) { h+=a*std::sin(p.x/l*6.28+o*1.7)*std::cos(p.y/l*6.28+o*.9)*std::sin(p.z/l*6.28+1.1*o+.6); a*=.52; l*=.5; } return h; };
        const Vec at=planet::direction(14.5,-130.5); d.start(0,at,hills(at)+from,.3,look,false,hills(at)); d.stroke(1,0,0,fast); Vec one, two; double knock=0, low=1e9;
        for (int k=0;k<900;++k) { d.step(1/60.,R,hills); const Vec e=d.eye(R); const double r=planet::length(e), high=r-R-hills(e*(1/r)); low=std::min(low,high); if (k>40) knock=std::max(knock,planet::length(e-one*2+two)/std::max(high,.4)*2.5); two=one; one=e; }
        need(knock<.7,"a slope does not knock the flight about"); need(low>.3,"nor lets it in");
    }
    if (!bad) std::puts("dive: the bed stays in sight while it loads"); return bad ? 1 : 0;
}
