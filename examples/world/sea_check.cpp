// The diver and the schools without a renderer: the camera goes through the surface both ways and never through the bed, whatever the
// length of a frame; the fish of a school turn one after another, keep apart and flee.
#include "Dive.h"
#include "Shoal.h"
#include <cstdio>
#include <random>

using namespace genesis::world;
using genesis::planet::Vec;

namespace {
int failed=0;
void check(bool ok, const char* what) { std::printf("%s %s\n",ok ? "ok  " : "FAIL",what); failed+=!ok; }

bool planet_same(Vec a, Vec b) { return genesis::planet::length(a-b)<1e-9; }
void flight() {
    constexpr double R=6371000; const Vec from=genesis::planet::direction(-16.6,145.9);
    const auto flat=[](Vec) { return -20.; };
    for (const double dt:{1/120.,1/30.,.25}) {
        Dive d; d.start(3,from,-3,0,.6); d.stroke(1,0,0,false);
        double last=d.height(), jump=0; bool up=false;
        for (double t=0;t<8;t+=dt) { d.step(dt,R,flat); jump=std::max(jump,std::fabs(d.height()-last)/dt); last=d.height(); up|=d.height()>.5; }
        check(up && d.on(),"swims up and out of the water");
        check(jump<12,"without a jump at the surface");
        d.look(0,-1.4/.0032); bool down=false; for (double t=0;t<12;t+=dt) { d.step(dt,R,flat); down|=d.height()<-2; }
        check(down,"and back into it by the same key");
        // The wheel goes through the surface downwards, never out of the water, and never turns the head.
        for (const double look:{-1.5,-.7,-.2}) {
            d.start(3,from,1.4,.8,look); for (int k=0;k<12;++k) { d.wheel(-.16); for (double t=0;t<.2;t+=dt) d.step(dt,R,flat); }
            check(d.height()<-1 && d.pitch()==look && std::fabs(d.heading()-.8)<1e-6,"the wheel dives where the eyes look and does not turn them");
            for (int k=0;k<60;++k) { d.wheel(.4); for (double t=0;t<.1;t+=dt) d.step(dt,R,flat); }
            check(d.height()<=Dive::kLid+1e-9 && d.pitch()==look,"backwards it stops under the surface");
        }
        // The button: out of any depth within seconds, straight up.
        for (const double depth:{-1.,-19.,-4000.}) {
            const auto deep=[&](Vec) { return depth-1; };
            d.start(3,from,depth,1,.9); d.lift(3,true); double t=0; for (;!d.arrived() && t<20;t+=dt) d.step(dt,R,deep);
            check(t<9 && std::fabs(d.height()-3)<.01 && d.pitch()<.2 && std::fabs(d.heading()-1)<1e-6 && planet_same(d.direction(),from),"the way to the surface ends over it");
        }
        d.start(3,from,2,1,-.9); d.lift(-500,false); for (double t=0;t<20;t+=dt) d.step(dt,R,flat);
        check(std::fabs(d.height()+20-Dive::kClear)<1e-6 && d.pitch()==-.9,"down to a depth it stops over the bed");
        // Over land below the level of a sea that is not there nothing swims.
        d.start(3,from,-3990,0,-.3,false,-4000); d.stroke(1,0,0,false); for (double t=0;t<20;t+=dt) d.step(dt,R,[](Vec) { return -4000.; });
        check(d.air() && std::fabs(d.height()+4000-Dive::kClear)<.01,"in a hollow of a dry planet it flies");
    }
    { Dive d; d.start(3,genesis::planet::direction(89.99999,10),50,.3,0); const auto a=d.axes(); d.stroke(1,0,0,true); double turn=0; auto was=a; for (int k=0;k<600;++k) { d.step(1/60.,R,flat); const auto t=d.axes(); turn=std::max(turn,genesis::planet::length(t.back-was.back)); was=t; } check(turn<1e-3,"over the pole the view does not turn"); }
    // A wall of rock across the way: a ridge ninety metres high and four metres thick, met at full speed.
    for (const double dt:{1/60.,.1,.5}) {
        const Vec north=genesis::planet::cross(from,genesis::planet::normalize(genesis::planet::cross(Vec{0,1,0},from)));
        const auto ridge=[&](Vec p) { const double y=genesis::planet::dot(p,north)*R; return y>30 && y<34 ? -10. : -100.; };
        Dive d; d.start(3,from,-60,0,0); d.stroke(1,0,0,true); double least=1e9;
        for (double t=0;t<12;t+=dt) { d.step(dt,R,ridge); least=std::min(least,d.height()-ridge(d.direction())); }
        check(least>=Dive::kClear-1e-6,"no speed goes through rock");
        d.start(3,from,-60,0,-1.4); d.stroke(1,0,0,true); least=1e9;
        for (double t=0;t<20;t+=dt) { d.step(dt,R,ridge); least=std::min(least,d.height()-ridge(d.direction())); }
        check(least>=Dive::kClear-1e-6 && least<Dive::kClear+.2,"straight down it stops over the bed");
    }
}

void school() {
    std::mt19937 g(1); const auto dice=[&] { return g()/4294967296.; };
    Shoal s; s.fill(420,.18,1,dice,{0,-20,0},{1,0,0},.9);
    Shoal::Around a; a.speed=.9; a.feared={1e6,0,0}; a.floor=[](double,double) { return -40.; };
    double x=0, z=0, first=0, last=0, least=1e9, worst=0;
    const auto turned=[&] { double n=0; for (const auto& f:s.fish()) n+=f.way[2]>f.way[0]; return n/double(s.fish().size()); };
    const auto far=[&] { double m=1e9; for (const auto& f:s.fish()) { double d=0; for (std::size_t c=0;c<3;++c) d+=(f.at[c]-a.feared[c])*(f.at[c]-a.feared[c]); m=std::min(m,std::sqrt(d)); } return m; };
    for (int i=0;i<60*20;++i) {
        const double t=i/60.; (t<6 ? x : z)+=.9/60;
        a.guide={x,-20,z}; a.ahead={t<6 ? 1. : 0.,0,t<6 ? 0. : 1.};
        s.step(1/60.,a);
        if (t>6) { const double k=turned(); if (!first && k>.1) first=t; if (!last && k>.9) last=t; }
        if (i%60==0) for (std::size_t p=0;p<s.fish().size();++p) for (std::size_t q=0;q<p;++q) {
            double d=0; for (std::size_t c=0;c<3;++c) d+=(s.fish()[p].at[c]-s.fish()[q].at[c])*(s.fish()[p].at[c]-s.fish()[q].at[c]); least=std::min(least,std::sqrt(d)); }
        for (const auto& f:s.fish()) worst=std::max(worst,std::hypot(f.at[0]-x,f.at[2]-z));
    }
    std::printf("a turn goes through the school in %.2f s; nearest two %.3f m; farthest from the guide %.1f m\n",last-first,least,worst);
    check(first>0 && last-first>.6,"the fish turn one after another, not as one body");
    check(last>0 && last-first<6,"and the whole school does turn");
    check(least>.03,"none swims through another");
    check(worst<9,"none is lost");
    // A diver in the middle of them.
    a.feared={x,-20,z+1}; const double near=far(); for (int i=0;i<150;++i) { z+=.9/60; a.guide={x,-20,z}; s.step(1/60.,a); }
    std::printf("from the diver: %.2f m, then %.2f m\n",near,far()); check(far()>near+.3,"they part before a diver");
}
}

int main() { flight(); school(); return failed ? 1 : 0; }
