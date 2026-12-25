#pragma once
// GENESIS, the dry land of a planet looked at in parts that are really there: cut out of its map (Globe.h), each with its own rain, warmth, slopes and woods, and with the neighbours it has.
//
//   masses    ground that hangs together; a mass gets as many lands as it can feed people, what is too small goes with the nearest
//   lands     grown from their middles, by the way on foot: mountains and deserts are slow to cross, so borders come to lie there
//   borders   where two lands touch, or look at one another over water; how far it is, how much of it is open sea, whether a shore runs along, how many live by the way
//
//   const auto map=chart::cut(globe::make(input),input.radiusKm); decline::with(home,seed,&tale,{},true,map ? &*map : nullptr)
//
// Physics: areas and ways on a sphere, slopes from heights. Estimates are marked. No engine, no files, no chance; the same on every machine.
#include "Barter.h"
#include "DetMath.h"
#include "Nation.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <optional>
#include <queue>
#include <utility>
#include <vector>

namespace aiverse::genesis::chart {
inline constexpr int kLands=24, kWide=512;       // how finely it is looked at: cells round the equator, eighty kilometres on the Earth, about as far as a coast can be guessed at
inline double ramp(double a, double b, double v) { return nation::Ground::ramp(a,b,v); }
/// How much of what grows on good ground grows here, 0..1: rain, warmth, and fields that are not too steep (Decline.h).
inline double worth(double rainMm, double warmC, double slope) { return ramp(150,700,rainMm)*ramp(-8,8,warmC)*(1-ramp(.12,.4,slope)*.7); }
// GIVEN(rough): ground is rough at every scale, and the shorter the step the steeper: heights go like a random walk, so slopes grow as the root of how many times the step is shorter, down to a field of a hundred metres; so the spectrum of the Earth's relief has it.
inline double slopeOf(double rise, double km) { return rise/(km*1000)*std::sqrt(std::max(km/.1,1.)); }

/// rain, warm, slope, wet, dry, flat, trees: as those who live there have it. km2: ground where something grows; gives: worth of all of it, km2 of good ground. lat, lon: its middle, degrees.
struct Place { double rain=0, warm=0, slope=0, wet=0, dry=0, flat=0, trees=0, km2=0, gives=0, lat=0, lon=0; };
/// of: whose every cell is, -1: water or nobody's; row 0 at the north pole.
struct Map { std::array<Place,kLands> lands{}; std::vector<barter::Border> borders; int w=0, h=0; std::vector<std::int8_t> of; };

/// `maps`: anything with w, h, height, rain, temperature, trees, as globe::Maps has them. Nothing, if there is not ground enough where something grows.
template<class Maps> std::optional<Map> cut(const Maps& maps, double radiusKm) {
    constexpr double pi=3.14159265358979323846; const int by=std::max(maps.w/kWide,1), W=maps.w/by, H=maps.h/by; if (W<32 || H<16) return {}; const auto N=std::size_t(W)*std::size_t(H); const auto at=[&](int x, int y) { return std::size_t(y)*std::size_t(W)+std::size_t(x); };
    // What the cells are like. A cell is ground if a third of it is.
    std::vector<double> wide(static_cast<std::size_t>(H)), rain(N), warm(N), slope(N), trees(N), good(N); std::vector<char> dry(N); const double step=2*pi*radiusKm/W; for (int y=0;y<H;++y) wide[std::size_t(y)]=dmath::cos((.5-(y+.5)/H)*pi)*step;
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) { double n=0, r=0, t=0, g=0, s=0; for (int v=y*by;v<(y+1)*by;++v) for (int u=x*by;u<(x+1)*by;++u) { const auto c=std::size_t(v)*std::size_t(maps.w)+std::size_t(u); const double up=double(maps.height[c]); if (up<=0) continue; ++n; r+=double(maps.rain[c]); t+=double(maps.temperature[c]); g+=double(maps.trees[c]);
                const auto e=std::size_t(v)*std::size_t(maps.w)+std::size_t((u+1)%maps.w), f=std::size_t(std::min(v+1,maps.h-1))*std::size_t(maps.w)+std::size_t(u); const double fine=step/by, dx=(std::max(double(maps.height[e]),0.)-up)/std::max(wide[std::size_t(y)]/step,.05), dy=std::max(double(maps.height[f]),0.)-up; s+=slopeOf(std::sqrt(dx*dx+dy*dy),fine); }
        const auto c=at(x,y); dry[c]=n*3>=by*by; if (n>0) { rain[c]=r/n; warm[c]=t/n; trees[c]=g/n; slope[c]=s/n; } good[c]=dry[c] ? worth(rain[c],warm[c],slope[c]) : 0; }
    const auto size=[&](std::size_t c) { return wide[c/std::size_t(W)]*step; };
    const auto around=[&](std::size_t c, auto&& f) { const int x=int(c%std::size_t(W)), y=int(c/std::size_t(W)); const double a=wide[std::size_t(y)]; for (int dy=-1;dy<=1;++dy) { const int v=y+dy; if (v<0 || v>=H) continue; for (int dx=-1;dx<=1;++dx) if (dx || dy) f(at((x+dx+W)%W,v),std::sqrt(dx*dx*a*a+dy*dy*step*step)); } };
    // GIVEN(barren): where nothing grows one carries his own food and water, and it goes four times as slowly; up and down a mountain twice.
    const auto slow=[&](std::size_t c) { return 1+3*(1-ramp(0,.15,good[c]))+ramp(.05,.4,slope[c]); };
    using Next=std::pair<double,std::size_t>; using Queue=std::priority_queue<Next,std::vector<Next>,std::greater<>>;

    // Masses, and how many lands each gets: the next one always goes where the most would live on one.
    std::vector<int> mass(N,-1); std::vector<double> feeds; for (std::size_t s=0;s<N;++s) if (dry[s] && mass[s]<0) { const int id=int(feeds.size()); double v=0; std::vector<std::size_t> go{s}; mass[s]=id; while (!go.empty()) { const auto c=go.back(); go.pop_back(); v+=good[c]*size(c); around(c,[&](std::size_t n, double) { if (dry[n] && mass[n]<0) { mass[n]=id; go.push_back(n); } }); } feeds.push_back(v); }
    std::vector<int> many(feeds.size()); for (int k=0;k<kLands;++k) { std::size_t best=0; double most=0; for (std::size_t m=0;m<feeds.size();++m) if (const double v=feeds[m]/(many[m]+1);v>most) { most=v; best=m; } if (most<=0) return {}; ++many[best]; }

    // Their middles: the best ground first, then always the good ground farthest from all of them.
    std::vector<double> way(N,1e18); std::vector<int> of(N,-1); std::vector<std::size_t> middle; std::array<double,kLands> late{}; bool plain=true;
    const auto walk=[&](Queue& q) { while (!q.empty()) { const auto [d,c]=q.top(); q.pop(); if (d>way[c]) continue; around(c,[&](std::size_t n, double km) { if (!dry[n]) return; const double t=d+(plain ? km : km*.5*(slow(c)+slow(n))); if (t<way[n]) { way[n]=t; of[n]=of[c]; q.push({t,n}); } }); } };
    for (std::size_t m=0;m<feeds.size();++m) for (int k=0;k<many[m];++k) { std::size_t best=N; double most=-1; for (std::size_t c=0;c<N;++c) if (mass[c]==int(m)) { const double v=k ? std::min(way[c],1e9)*good[c] : good[c]; if (v>most) { most=v; best=c; } } const int id=int(middle.size()); middle.push_back(best); way[best]=0; of[best]=id; Queue q; q.push({0,best}); walk(q); }
    // Moved to the middle of what they hold, and who holds too much sets out later, until all can feed about as many.
    plain=false; for (int turn=0;turn<10;++turn) {
        std::array<std::array<double,4>,kLands> sum{}; const auto dir=[&](std::size_t c) { const double a=(.5-(double(c/std::size_t(W))+.5)/H)*pi, o=(double(c%std::size_t(W))+.5)/W*2*pi; return std::array<double,3>{dmath::cos(a)*dmath::cos(o),dmath::cos(a)*dmath::sin(o),dmath::sin(a)}; };
        for (std::size_t c=0;c<N;++c) if (of[c]>=0 && good[c]>0) { const double v=good[c]*size(c); const auto d=dir(c); auto& s=sum[std::size_t(of[c])]; for (std::size_t k=0;k<3;++k) s[k]+=d[k]*v; s[3]+=v; }
        std::array<double,kLands> near_; near_.fill(-1e18); for (std::size_t c=0;c<N;++c) if (of[c]>=0 && good[c]>.05) { const auto n=std::size_t(of[c]); const auto d=dir(c); const double v=d[0]*sum[n][0]+d[1]*sum[n][1]+d[2]*sum[n][2]; if (v>near_[n]) { near_[n]=v; middle[n]=c; } }
        for (std::size_t n=0;n<std::size_t(kLands);++n) { const auto m=std::size_t(mass[middle[n]]); const double fair=feeds[m]/many[m], round=std::sqrt(fair/pi); late[n]=std::clamp(late[n]+.3*round*std::clamp(sum[n][3]/fair-1,-1.,1.),-round,round); }
        std::fill(way.begin(),way.end(),1e18); std::fill(of.begin(),of.end(),-1); Queue q; for (int n=0;n<kLands;++n) { const auto c=middle[std::size_t(n)]; way[c]=late[std::size_t(n)]; of[c]=n; q.push({way[c],c}); } walk(q);
    }
    // Who was overrun before setting out gets a place all the same: then all set out at once.
    { bool lost=false; for (int n=0;n<kLands;++n) lost=lost || of[middle[std::size_t(n)]]!=n; if (lost) { std::fill(way.begin(),way.end(),1e18); Queue q; for (int n=0;n<kLands;++n) { const auto c=middle[std::size_t(n)]; way[c]=0; of[c]=n; q.push({0,c}); } walk(q); } }
    // The ways as they are, now that it is settled whose is what. fed: of the way, what leads through ground where somebody lives.
    std::fill(way.begin(),way.end(),1e18); std::vector<double> fed(N); { Queue q; for (const auto c:middle) { way[c]=0; q.push({0,c}); } while (!q.empty()) { const auto [d,c]=q.top(); q.pop(); if (d>way[c]) continue; around(c,[&](std::size_t n, double km) { if (of[n]!=of[c]) return; const double t=d+km*.5*(slow(c)+slow(n)); if (t<way[n]) { way[n]=t; fed[n]=fed[c]+(good[n]>.05 ? km : 0); q.push({t,n}); } }); } }

    // Over the water, from every shore; what is too small for a land of its own goes with the first who comes there.
    std::vector<double> sea(N,1e18); std::vector<std::size_t> from(N,N); { Queue q; for (std::size_t c=0;c<N;++c) if (of[c]>=0) { bool shore=false; around(c,[&](std::size_t n, double) { shore=shore || !dry[n]; }); if (shore) { sea[c]=0; from[c]=c; q.push({0,c}); } }
        while (!q.empty()) { const auto [d,c]=q.top(); q.pop(); if (d>sea[c]) continue; around(c,[&](std::size_t n, double km) { if (of[n]>=0) return; const double t=d+(dry[c] && dry[n] ? 0 : km); if (t<sea[n]) { sea[n]=t; from[n]=from[c]; q.push({t,n}); } }); } }
    struct Meet { double land=1e18, water=1e18, gap=0, km=0, lives=0, wetKm=0, wetLives=0; }; std::vector<Meet> meets(static_cast<std::size_t>(kLands*kLands));
    for (std::size_t c=0;c<N;++c) around(c,[&](std::size_t n, double km) {
        if (n<c) return;
        if (of[c]>=0 && of[n]>=0) { if (of[c]==of[n]) return; auto& m=meets[std::size_t(std::min(of[c],of[n])*kLands+std::max(of[c],of[n]))]; const double t=way[c]+way[n]+km*.5*(slow(c)+slow(n)); if (t<m.land) { m.land=m.km=t; m.lives=(fed[c]+fed[n])/std::max(t,1.); } return; }
        const auto a=from[c], b=from[n]; if (a==N || b==N || of[a]==of[b]) return; auto& m=meets[std::size_t(std::min(of[a],of[b])*kLands+std::max(of[a],of[b]))];
        // Of every crossing the ends are ground, as wide as half a cell each.
        const double gap=std::max(sea[c]+sea[n]+km-step,10.), t=way[a]+way[b]+gap, all=t+4*gap; if (all<m.water) { m.water=all; m.gap=gap; m.wetKm=t; m.wetLives=(fed[a]+fed[b])/std::max(way[a]+way[b],1.); } });

    Map o; o.w=W; o.h=H; o.of.resize(N); for (std::size_t c=0;c<N;++c) { const int n=of[c]>=0 ? of[c] : dry[c] && from[c]<N ? of[from[c]] : -1; o.of[c]=std::int8_t(n); if (n<0) continue; auto& p=o.lands[std::size_t(n)]; const double v=good[c]*size(c); p.gives+=v; if (good[c]>.05) p.km2+=size(c); p.rain+=v*rain[c]; p.warm+=v*warm[c]; p.slope+=v*slope[c]; p.wet+=v*ramp(150,700,rain[c]); p.dry+=v*ramp(800,300,rain[c]); p.flat+=v*dmath::exp(-slope[c]/.06); p.trees+=v*trees[c]; }
    for (int n=0;n<kLands;++n) { auto& p=o.lands[std::size_t(n)]; if (!(p.gives>0) || !(p.km2>0)) return {}; for (double* v:{&p.rain,&p.warm,&p.slope,&p.wet,&p.dry,&p.flat,&p.trees}) *v/=p.gives; const auto c=middle[std::size_t(n)]; p.lat=(.5-(double(c/std::size_t(W))+.5)/H)*180; p.lon=(double(c%std::size_t(W))+.5)/W*360-180; }
    for (int a=0;a<kLands;++a) for (int b=a+1;b<kLands;++b) { const auto& m=meets[std::size_t(a*kLands+b)]; barter::Border e; e.a=a; e.b=b; if (m.land<1e17) { e.km=m.km; e.coast=m.water<1e17 && m.gap<2.5*step; e.folk=m.lives; } else if (m.water<1e17) { e.km=m.wetKm; e.gap=m.gap; e.folk=m.wetLives; } else continue; o.borders.push_back(e); }
    return o;
}
} // namespace aiverse::genesis::chart
