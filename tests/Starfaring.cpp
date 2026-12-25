// From star to star and over the galaxy (src/Starflight.h, src/Diaspora.h): nothing outruns light, sums agree with the physics, the wave keeps its order.
#include "../src/Diaspora.h"
#include <cstdio>
using namespace aiverse::genesis;
using namespace aiverse::genesis::starflight;
static int bad=0;
static void want(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"starfaring: %s\n",what); ++bad; } }
int main() {
    const Folk f{33.3,65.7,.0062,6.06e4,.00129,false}; Might m; m.watts=6.6e15; Might rich=m; rich.watts=1.9e25;
    const auto near=cross(f,m,{10*kLy,3e5}), far=cross(f,rich,{50e3*kPc,60}); want(near.can && far.can,"both ways can be gone");
    for (const auto* c:{&near,&far}) want(c->speed<kC*.4 && c->mass>=c->payload && c->payload>0,"slower than light, no lighter at the start than at the end");
    want(near.years>=10*kLy/near.speed/kYear,"no sooner than its speed allows");
    // Those who sleep do not mend themselves: 0.3 mSv a year for ever is too much for a long way, so nobody sleeps to another galaxy.
    want(named(far)!=Name::Sleepers && far.rivals[std::size_t(Name::Sleepers)]==0,"no sleepers between galaxies"); want(far.rivals[std::size_t(Name::Seeds)]==0,"no living cells left after half a million years");
    // The light of the Sun on one side of it pushes it by L/2cM: over a thousand light years there and to a stop.
    const auto herd=attempt(f,m,{1000*kLy,3e5},Kept::Bodies,1,1e9,Push::Herd,Stop::Field,1); const double a=.5*kSunL/(kC*kSunM); want(std::fabs(herd.years*kYear/(2*std::sqrt(1000*kLy/a))-1)<1e-9,"a star under its own light");
    // Tsiolkovsky: what it weighs at the start against the end, a ring for a brake adding two fifths.
    const auto hot=attempt(f,rich,{10*kLy,3e5},Kept::Bodies,.01,1e4,Push::Tank,Stop::Field,.045*kC); want(hot.can && std::fabs(hot.mass/hot.payload/(1.4*(1+(std::exp(1.)-1)/(1-.05*(std::exp(1.)-1))))-1)<1e-9,"the rocket equation");
    Folk lazy=f; lazy.urge=0; want(front(lazy,m,2*kPc).speed==0,"no urge, no wave"); Folk slow=f; slow.births/=3; const double v=front(f,m,2*kPc).speed; want(v>0 && v<.1*kC && front(slow,m,2*kPc).speed<v,"fewer children, slower wave");
    diaspora::Settings s; s.home={-7591,303,-376}; s.folk=f; s.might=m; s.later=rich; s.places=2500; const auto w=diaspora::spread(s), again=diaspora::spread(s); bool same=true, order=true, still=true, light=true;
    for (std::size_t i=0;i<w.places.size();++i) { const auto& p=w.places[i]; same=same && p.year==again.places[i].year && p.from==again.places[i].from; if (p.year<0 || p.from<0) continue; const auto& q=w.places[std::size_t(p.from)]; order=order && q.year<p.year; still=still && q.urge>0; const auto x=diaspora::where(p,p.year), y=diaspora::where(q,q.year); light=light && std::hypot(x.x-y.x,x.y-y.y,x.z-y.z)*kPc<.4*kC*(p.year-q.year)*kYear+600*kPc; }
    want(same,"the same again"); want(order,"nobody comes before those they come from"); want(still,"from where the urge died nobody goes on"); want(light,"the wave is slower than its ships"); want(w.settled>.9 && w.half<w.last,"most of the galaxy in the end");
    want(w.last>1e6 && w.last<1e8,"millions of years, not thousands"); want(w.outside.size()==4,"four other galaxies"); for (std::size_t i=1;i<w.outside.size();++i) want(w.outside[i].year>w.outside[i-1].year && w.outside[i].left>0,"the farther the later");
    if (!bad) std::puts("starfaring: all is well");
    return bad!=0;
}
