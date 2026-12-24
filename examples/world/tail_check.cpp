// The tails of the herds: they rest most of the time, the wave runs from the base to the tip, swings to the sides and not about the tail's
// own length, starts and ends without a jerk, and no two animals keep step.
#include "Tail.h"
#include <cstdio>
#include <vector>

using genesis::world::Tail;

namespace {
int bad=0;
void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("  FAIL %s\n",what); } }
}

int main() {
    // Which way it swings: a hanging tail about the axis of the body, one held level about the way up; never about itself.
    for (const auto& way:{std::vector<double>{0,-1,-.1},{0,0,-1},{0,-.5,-.86},{0,.2,-3}}) {
        const double w[3]{way[0],way[1],way[2]}; const auto a=Tail::across(w); check(a.any,"a tail without an axis"); check(std::fabs(a.axis[0]*w[0]+a.axis[1]*w[1]+a.axis[2]*w[2])<1e-9,"it turns about its own length");
        check(std::fabs(a.axis[0])<1e-9 && std::fabs(std::hypot(a.axis[1],a.axis[2])-1)<1e-9,"it does not swing to the sides"); }
    { const double down[3]{0,-1,0}, level[3]{0,0,-1}, none[3]{0,0,0}; check(Tail::across(down).level==0 && Tail::across(level).level==1 && !Tail::across(none).any,"level or hanging"); }

    for (const auto& [length,heavy]:{std::pair{13.,1.},{5.,1.},{.3,0.},{.6,.4}}) {
        Tail tail; tail.length=length; tail.heavy=heavy; const double dt=1/60., hour=3600; const std::size_t n=4; double rest=0, most=0, jerk=0, longest=0, moving=0, both=0, any=0; int waves=0; bool was=false; double from=0; while (tail.turn(17,from,0,n)!=0 || tail.turn(17,from,n-1,n)!=0) from+=1;      // begins at rest
        std::vector<double> before(n,0.), first(n,-1.); bool order=true;
        for (double t=from;t<from+hour;t+=dt) { bool now=false; for (std::size_t i=0;i<n;++i) { const double a=tail.turn(17,t,i,n); most=std::max(most,std::fabs(a)); jerk=std::max(jerk,std::fabs(a-before[i])/dt); if (a!=0) { now=true; if (first[i]<0) first[i]=t; } before[i]=a; }
            if (now && !was) { ++waves; first.assign(n,-1.); first[0]=t; } if (!now && was) for (std::size_t i=1;i<n;++i) order&=first[i]>first[i-1];
            moving=now ? moving+dt : 0; longest=std::max(longest,moving); rest+=now ? 0 : dt; const bool other=tail.turn(18,t,0,n)!=0; both+=now && other ? dt : 0; any+=now || other ? dt : 0; was=now; }
        std::printf("%5.1f m heavy %.1f: %4d waves an hour of %.1f s, at rest %.2f, bone %.3f, %.3f a second, together %.2f\n",length,heavy,waves,tail.wave(),rest/hour,most,jerk,both/any);
        check(waves>20,"it never moves"); check(rest/hour>.55,"it hardly rests"); check(longest<tail.wave()*3.1,"it goes on and on"); check(most<.17 && most>.03,"how far it swings"); check(jerk<1.6/tail.wave(),"it jerks"); check(order,"the wave does not run from the base to the tip"); check(both/any<.5,"two animals in step"); }
    std::printf("%s\n",bad ? "FAILED" : "ok"); return bad ? 1 : 0;
}
