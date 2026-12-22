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
    // Floating ice: a berg as a ball of forty metres, half under the water, and a floe with its keel at 1.5 m. Neither lets the camera in.
    for (const double dt:{1/60.,.1,.25}) {
        const Vec north=genesis::planet::cross(from,genesis::planet::normalize(genesis::planet::cross(Vec{0,1,0},from))), middle=from*R+north*70.; double least=1e9;
        const auto berg=[&](Vec p) { const Vec d=p-middle; const double n=genesis::planet::length(d); return n<40.5 ? middle+d*(40.5/n) : p; };
        Dive d; d.start(3,from,-12,0,0,false); d.stroke(1,0,true);
        for (double t=0;t<20;t+=dt) { d.step(dt,R,[](Vec) { return -900.; },berg); least=std::min(least,genesis::planet::length(d.eye(R)-middle)); }
        check(least>=40.5-1e-3,"no way through a berg");
        const auto floe=[&](Vec p) { const double r=genesis::planet::length(p); return r<R && r-R>-1.85 ? p*((R-1.85)/r) : p; };
        d.start(3,from,-6,0,.9,false); d.stroke(1,0,true); double top=-1e9; for (double t=0;t<10 && d.on();t+=dt) { d.wheel(.05); d.step(dt,R,[&](Vec) { return d.air() ? .4 : -900.; },floe); top=std::max(top,d.height()); }
        check(d.on() && top<=-1.849,"nor up through a floe");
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
