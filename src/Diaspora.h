#pragma once
// How a people spreads over its galaxy, colony by colony, and the first of them that reaches another one. No engine, no renderer; the same on every run.
// docs/starfaring.md.
//
//   diaspora::Settings s;  s.home={x,y,z};  s.folk=...;  s.might=...;
//   const auto w=diaspora::spread(s);        // w.places: where, when, from whom; w.outside: other galaxies with the year and the way
//
// The galaxy is told by some tens of thousands of places; between two of them lie dozens of colonies that are not told one by one. The disc turns while the wave
// goes: places farther in run ahead. Every colony grows into a people of its own: its births and its urge drift from those it came from, and where the urge has
// died the wave has to go round. Parsecs from the centre of the galaxy, the Sun at x=-8178; years from the first ship.
#include "Starflight.h"
#include <cstdint>
#include <queue>
#include <vector>

namespace aiverse::genesis::diaspora {
using starflight::Folk; using starflight::Might;
struct At { double x=0, y=0, z=0; };
struct Settings { At home{-8178,0,20}; Folk folk; Might might; double later=5e25, worth=.25, drift=.35, reach=16500; int places=24000; std::uint32_t seed=1; };      // might.watts: what they have when the first ship goes; later: what a grown people has round its star when it looks at other galaxies; worth: share of stars with enough round them to build homes of; drift: how far the nature of colonies strays from the first over a thousand parsecs of way, in logarithms
struct Place { float r=0, turn=0, z=0; float year=-1, urge=0, births=0; int from=-1; int clan=0; };      // r, turn: where it is in the year 0; pc, radians the way the disc turns; year: < 0 nobody came; clan: which of the first colonies it goes back to
struct Outside { const char* name; const char* ru; At at; double gas; double year=0, left=0; int from=-1; starflight::Best way{}; };      // left: year the ship went
struct Wave { std::vector<Place> places; std::vector<Outside> outside; starflight::Front first; double half=0, last=0, settled=0; int quiet=0; };      // half: year at which half of the places that are ever reached are; settled: their share; quiet: places whose urge died

/// It turns from x to -y, clockwise from its north. Radians a year at so many parsecs from the centre: 230 km/s all over, less within a thousand parsecs.
inline double spin(double r) { return 230e3*starflight::kYear/(std::max(r,1.)*starflight::kPc)*std::min(1.,.25+.75*r/1200); }
/// Stars in a cubic parsec: a tenth here, more towards the middle (a disc 2600 pc long).
inline double stars(double r) { return .1*std::exp(-(std::max(r,1500.)-8178)/2600); }
inline double dice(std::uint32_t seed, std::uint32_t i, std::uint32_t k) { std::uint32_t h=seed*0x9e3779b1u^i*0x85ebca6bu^k*0xc2b2ae35u; h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; h*=0x297a2d39u; h^=h>>15; return (h+.5)/4294967296.; }
inline double bell(std::uint32_t seed, std::uint32_t i, std::uint32_t k) { return std::sqrt(-2*std::log(dice(seed,i,k)))*std::cos(2*starflight::kPi*dice(seed,i,k+1)); }
inline At where(const Place& p, double year) { const double a=p.turn-spin(p.r)*year; return {p.r*std::cos(a),p.r*std::sin(a),p.z}; }

inline Wave spread(const Settings& s) {
    using namespace starflight; Wave w; auto& all=w.places; const auto apart=[&](double r) { return .554/std::cbrt(stars(r)*s.worth)*kPc; };
    all.push_back({}); auto& h=all[0]; h.r=float(std::hypot(s.home.x,s.home.y)); h.turn=float(std::atan2(s.home.y,s.home.x)); h.z=float(s.home.z); h.year=0; h.urge=float(s.folk.urge); h.births=float(s.folk.births);
    // Places: thicker towards the middle as the stars are, but not so much that the outskirts are bare.
    for (std::uint32_t i=1;int(all.size())<s.places;++i) { const double r=s.reach*std::sqrt(dice(s.seed,i,1)); if (dice(s.seed,i,2)>std::exp(-r/9000)) continue; Place p; p.r=float(std::max(r,60.)); p.turn=float(2*kPi*dice(s.seed,i,3)); p.z=float(bell(s.seed,i,4)*140); all.push_back(p); }
    std::vector<int> ring(all.size()); for (std::size_t i=0;i<ring.size();++i) ring[i]=int(i);
    std::sort(ring.begin(),ring.end(),[&](int a, int b) { return all[std::size_t(a)].r<all[std::size_t(b)].r || (all[std::size_t(a)].r==all[std::size_t(b)].r && a<b); }); std::vector<int> rank(all.size()); for (std::size_t i=0;i<ring.size();++i) rank[std::size_t(ring[i])]=int(i);
    // The speed of the front for a nature, looked up once for each step of births and urge and star density.
    const auto known=[&](double births, double urge, double r) { static constexpr int B=13, U=11, R=12; static thread_local std::vector<double> t; static thread_local const Settings* of=nullptr; if (of!=&s) { t.assign(B*U*R,-1); of=&s; }
        const int b=std::clamp(int(std::lround(std::log(births/s.folk.births)*4))+B/2,0,B-1), u=std::clamp(int(std::lround(std::log(std::max(urge,1e-9)/s.folk.urge)*2))+U/2,0,U-1), k=std::clamp(int(r/1500),0,R-1); double& v=t[std::size_t((b*U+u)*R+k)]; if (v<0) { Folk f=s.folk; f.births*=std::exp((b-B/2)/4.); f.urge*=std::exp((u-U/2)/2.); v=starflight::front(f,s.might,apart(k*1500+750)).speed*kYear/kPc; } return v; };      // pc a year
    w.first=starflight::front(s.folk,s.might,apart(all[0].r)); struct Next { double year; int to, from; bool operator<(const Next& o) const { return year>o.year || (year==o.year && to>o.to); } }; std::priority_queue<Next> queue; queue.push({0,0,-1}); std::vector<char> done(all.size(),0); int clans=0;
    const double near=std::sqrt(starflight::kPi*s.reach*s.reach/s.places)*3.2; std::vector<float> best(all.size(),1e30f);
    while (!queue.empty()) { const auto q=queue.top(); queue.pop(); if (done[std::size_t(q.to)]) continue;
        done[std::size_t(q.to)]=1; auto& p=all[std::size_t(q.to)]; p.year=float(q.year); p.from=q.from; w.last=q.year; const auto me=std::uint32_t(q.to);
        if (q.from>=0) { const auto& m=all[std::size_t(q.from)]; const At a=where(m,q.year), b=where(p,q.year); const double far=std::sqrt(std::hypot(a.x-b.x,a.y-b.y,a.z-b.z)/1000)*s.drift; p.births=float(std::clamp(m.births*std::exp(bell(s.seed,me,10)*far*.6),s.folk.births*.3,s.folk.births*3)); p.urge=float(m.urge*std::exp(bell(s.seed,me,12)*far*2)); p.clan=q.from ? m.clan : ++clans; if (p.urge<s.folk.urge*.08 || dice(s.seed,me,14)<.035) { p.urge=0; ++w.quiet; } }      // some peoples have enough, and stay
        if (p.urge<=0) continue;
        const double v=known(p.births,p.urge,p.r); if (v<=0) continue;
        const auto reach=[&](int j) { if (done[std::size_t(j)]) return; const auto& o=all[std::size_t(j)]; const At a=where(p,q.year); At b=where(o,q.year); double d=std::hypot(a.x-b.x,a.y-b.y,a.z-b.z); if (d>near) return; b=where(o,q.year+d/v); const At a2=where(p,q.year+d/v); d=std::min(d*1.5,std::hypot(a2.x-b.x,a2.y-b.y,a2.z-b.z)); const double t=q.year+std::max(d,5.)/v; if (t<best[std::size_t(j)]) { best[std::size_t(j)]=float(t); queue.push({t,j,q.to}); } };
        const int k=rank[std::size_t(q.to)]; for (int i=k-1;i>=0 && p.r-all[std::size_t(ring[std::size_t(i)])].r<near;--i) reach(ring[std::size_t(i)]);
        for (int i=k+1;i<int(ring.size()) && all[std::size_t(ring[std::size_t(i)])].r-p.r<near;++i) reach(ring[std::size_t(i)]); }
    std::vector<float> years; for (const auto& p:all) if (p.year>=0) years.push_back(p.year); std::sort(years.begin(),years.end()); w.half=years[years.size()/2]; w.settled=double(years.size())/double(all.size());
    // Other galaxies, places from the centre of ours (van der Marel 2012, Kallivayalil 2013, McConnachie 2012); their own way through space is left out. gas: atoms a cubic metre between.
    w.outside={{"Sagittarius dwarf","Карликовая галактика в Стрельце",{17100,2500,-6400},300},{"Large Magellanic Cloud","Большое Магелланово Облако",{-1100,-41000,-27800},60},{"Small Magellanic Cloud","Малое Магелланово Облако",{14900,-38000,-44200},50},{"Andromeda","Андромеда",{-378900,612700,-283100},3}};
    // They go out of the galaxy when no star round them is empty any more; before that something nearer is always worth more.
    std::vector<float> full(all.size(),0); for (std::size_t k=0;k<ring.size();++k) { const auto& p=all[std::size_t(ring[k])]; if (p.year<0 || p.urge<=0) continue; const At a=where(p,p.year); auto& f=full[std::size_t(ring[k])]; f=p.year; constexpr double round=500; const auto see=[&](int j) { const auto& o=all[std::size_t(j)]; const At b=where(o,p.year); if (std::hypot(a.x-b.x,a.y-b.y,a.z-b.z)<round && o.year>f) f=o.year; };
        for (std::size_t i=k;i-->0 && p.r-all[std::size_t(ring[i])].r<round;) see(ring[i]);
        for (std::size_t i=k+1;i<ring.size() && all[std::size_t(ring[i])].r-p.r<round;++i) see(ring[i]); }
    for (auto& o:w.outside) { double first=1e300; const auto line=[&](double urge, double d) { Folk f=s.folk; f.urge=urge; Might m=s.might; m.watts=s.later; return cross(f,m,{d*kPc,o.gas}); }; const double base=std::hypot(o.at.x-s.home.x,o.at.y-s.home.y,o.at.z-s.home.z); const auto b0=line(s.folk.urge,base); if (!b0.can) continue;
        for (std::size_t i=0;i<all.size();++i) { const auto& p=all[i]; if (p.year<0 || p.urge<=0) continue; const double born=std::max<double>(full[i],p.year+std::log(1e6)/std::max<double>(p.births,1e-5)); const At a=where(p,born); const double d=std::hypot(a.x-o.at.x,a.y-o.at.y,a.z-o.at.z), t=born+d*kPc/(b0.speed*kYear); if (t<first) { first=t; o.from=int(i); o.left=born; } }
        if (o.from<0) continue;
        const auto& p=all[std::size_t(o.from)]; const At a=where(p,o.left); o.way=line(p.urge,std::hypot(a.x-o.at.x,a.y-o.at.y,a.z-o.at.z)); o.year=o.left+o.way.all(); }
    return w;
}
} // namespace aiverse::genesis::diaspora
