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

void flight() {
    constexpr double R=6371000; const Vec from=genesis::planet::direction(-16.6,145.9);
    const auto flat=[](Vec) { return -20.; };
    for (const double dt:{1/120.,1/30.,.25}) {
        Dive d; d.start(3,from,-3,0,.6,false); d.stroke(1,0,false);
        double last=d.height(), jump=0; bool up=false;
        for (double t=0;t<8 && d.on();t+=dt) { d.step(dt,R,flat); jump=std::max(jump,std::fabs(d.height()-last)/dt); last=d.height(); up|=d.height()>.5; }
        check(up && d.on(),"swims up and out of the water");
        check(jump<12,"without a jump at the surface");
        d.look(0,-1.4/.0032); bool down=false; for (double t=0;t<12;t+=dt) { d.step(dt,R,flat); down|=d.height()<-2; }
        check(down,"and back into it by the same key");
    }
    // A wall of rock across the way: a ridge ninety metres high and four metres thick, met at full speed.
    for (const double dt:{1/60.,.1,.5}) {
        const Vec north=genesis::planet::cross(from,genesis::planet::normalize(genesis::planet::cross(Vec{0,1,0},from)));
        const auto ridge=[&](Vec p) { const double y=genesis::planet::dot(p,north)*R; return y>30 && y<34 ? -10. : -100.; };
        Dive d; d.start(3,from,-60,0,0,false); d.stroke(1,0,true); double least=1e9;
        for (double t=0;t<12;t+=dt) { d.step(dt,R,ridge); least=std::min(least,d.height()-ridge(d.direction())); }
        check(least>=Dive::kClear-1e-6,"no speed goes through rock");
        d.start(3,from,-60,0,-1.4,false); d.stroke(1,0,true); least=1e9;
        for (double t=0;t<20;t+=dt) { d.step(dt,R,ridge); least=std::min(least,d.height()-ridge(d.direction())); }
        check(least>=Dive::kClear-1e-6 && least<Dive::kClear+.2,"straight down it stops over the bed");
    }
    // From one end of a wreck to the other: over the hull between them, to the very place, and a key takes the camera back.
    for (const double dt:{1/60.,.1}) {
        const Vec north=genesis::planet::cross(from,genesis::planet::normalize(genesis::planet::cross(Vec{0,1,0},from))), there=genesis::planet::normalize(from+north*(120/R));
        const auto hull=[&](Vec p) { const double y=genesis::planet::dot(p,north)*R; return y>30 && y<90 ? -80. : -100.; };
        Dive d; d.start(3,from,-95,3,0,false); d.glide(R,there,-96,-3,-.3); double least=1e9, t=0;
        for (;t<30 && d.gliding();t+=dt) { d.step(dt,R,hull); least=std::min(least,d.height()-hull(d.direction())); }
        check(t<8 && least>=Dive::kClear-1e-6,"glides over what stands in the way");
        check(genesis::planet::length(d.direction()-there)*R<.01 && std::fabs(d.height()+96)<.01 && std::fabs(std::remainder(d.heading()+3,2*genesis::planet::kPi))<1e-6 && d.led(),"and comes to the place, the short way round");
        d.glide(R,from,-95,0,0); d.step(dt,R,hull); d.stroke(1,0,false); check(!d.gliding() && !d.led(),"a key ends the glide");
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
