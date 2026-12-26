#pragma once
// GENESIS, what it costs a people to get to a place on uneven ground: to walk up with a load and down without, to fly there, to cut a winding path or steps into the slope first, or to be
// lifted once there are engines. Whoever lays out a town asks this before a house is put on a hill, for the ground under the house alone does not tell how one gets there. docs/climb.md
//
//   const auto way=climb::way(folk);                       folk: later::Folk
//   climb::Field f(way, n, cell, high, from);              high: n*n metres, NaN where there is water; from: the cells they come from, streets and squares
//   f.seconds[i]    there with a load and back without, infinite where nobody gets;  f.built[i]  hours of work for the path up to there;  f.before[i]  the cell before it, -1: they come from here, or by air
//   climb::hours(way, f.seconds[i], f.built[i], heads)     hours a year for each of so many who share it: held against a farther place on the flat
//
// Rough: no mud, ice, wind or fear; a path is as wide as two of them; what the house itself weighs is not carried up here. Numbers marked GIVEN stand in docs/given.md.
#include "DetMath.h"
#include "Later.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <span>
#include <utility>
#include <vector>

namespace aiverse::genesis::climb {
inline constexpr float kNever=std::numeric_limits<float>::infinity();
/// Joules a kilogram and metre of a walker of 70 kg on a slope, uphill above nought: people on a sloping belt, measured from -.45 to .45 (Minetti and others 2002, J. Appl. Physiol. 93). Beyond that as much for every metre of height as at the end.
inline double asks(double slope) { const double i=std::clamp(slope,-.45,.45), c=((((280.5*i-58.7)*i-76.8)*i+51.9)*i+19.6)*i+2.5; return c*std::max(1.,std::fabs(slope)/.45); }

/// How a people goes. Slopes are metres up for a metre ahead.
struct Way {
    double kg=66, loadKg=13, watts=100, g=9.81, walkMps=1.3, wideM=.9;      // watts: of a body at rest
    double steep=.45, stair=.7, sheer=3;                                      // what feet hold on to with a load; how steep they make steps; where nothing is cut into the wall any more
    double digH=2, stepH=2;                                                   // hours for a m3 out of the slope; hours for the steps of a metre of height
    double liftMps=0, liftH=0;                                                // engines raise them, 0: not yet; hours for a metre of its height
    double flyMps=0, riseMps=0, flights=1;                                    // riseMps: straight up with its share of the load; flights: for a load that one walks with
    double trips=600, years=20;                                               // a year there and back; for how long they reckon with what they build
    int heads=50;                                                             // who share a path, while it is not yet known
    /// Seconds for a metre ahead on that slope, with so many kilograms.
    double pace(double slope, double load) const { const double all=kg+load, path=std::sqrt(1+slope*slope), power=3*watts, needs=asks(slope)*dmath::pow(kg/70,-.32)*all*g/9.81; return path/std::max(std::min(power/std::max(needs,1e-6),walkMps/(1+2*std::max(0.,-slope))),.01); }
    /// There with the load and back without, a metre ahead.
    double both(double slope) const { return pace(slope,loadKg)+pace(-slope,0); }
    double flown(double metres, double up) const { return flyMps>0 ? flights*(std::max(metres/flyMps,std::max(up,0.)/riseMps)+std::max(metres,std::fabs(up))/flyMps) : 1e30; }
};
// GIVEN(climb-body): a fifth of the own weight is carried, four times the power at rest is kept up on a slope, feet hold to a slope of .45 with a load, those who climb to 1.1; by the bodies themselves (Gait.h) and what they carry (Cart.h).
// GIVEN(climb-dig): two and a half hours of bare hands for a m3 of soil, twelve of rock; a machine that lifts, twenty hours for a metre; by Dig.h and Devise.h.
inline Way way(const later::Folk& f) {
    Way w; const double hands=dmath::pow(std::max(f.hand,1.),-.7), rock=std::clamp(1-f.place.soilM/3,0.,1.); w.kg=f.kg; w.loadKg=.2*f.kg; w.watts=f.watts; w.g=f.place.gravity; w.walkMps=std::max(f.walkMps,.05); w.wideM=std::max(2*f.who.wideM,.5); w.years=std::clamp(f.patience,3.,60.);
    using hollows::Moves; w.steep=f.who.climbs ? 1.1 : f.who.moves==Moves::Crawls ? .6 : .45; w.stair=std::max(.7,w.steep); const double tread=.28*std::max(f.who.highM,.4)/1.7; w.digH=(2.5+(12*f.rockEase-2.5)*rock)*hands; w.stepH=w.digH*w.wideM*tread*.5; if (f.liftM>0) { w.liftMps=1; w.liftH=20*hands; }
    if (f.flyMps>0 && (f.who.moves==Moves::Floats || f.who.moves==Moves::Swims)) { w.flyMps=f.flyMps; w.riseMps=.3*f.flyMps; }
    // What a bird gains in height by its own strength falls with its weight: .05 kg 1.6 m/s, 2 kg .6, 10 kg .32 (Hedenstroem and Alerstam 1992, Phil. Trans. R. Soc. B 338, from memory). It tells what strength is left over from flying level, whose need grows with the weight to 1.5.
    else if (f.flyMps>0) { const double glide=9, sink=f.flyMps/glide, alone=std::min(.75*dmath::pow(f.kg,-.35)*9.81/w.g,2.), spare=1+alone/sink, most=dmath::pow(spare,2./3)-1, share=std::min(.5*most,.2); w.flyMps=f.flyMps; w.flights=std::ceil(.2/std::max(share,.002)-1e-9); w.riseMps=std::max((spare-dmath::pow(1+share,1.5))/(1+share)*sink,.02); }
    return w;
}
/// Hours a year for each of those who share a way of so many seconds that took so many hours to build.
inline double hours(const Way& w, double seconds, double built, double heads) { return seconds*w.trips/3600+built/(w.years*std::max(heads,1.)); }

/// The way to every cell of a piece of ground.
struct Field {
    int n=0; double cell=10; std::vector<float> seconds, built; std::vector<int> before; std::vector<std::uint8_t> air;      // air: by wing it is nearer than on foot
    Field(const Way& w, int side, double metres, std::span<const float> high, std::span<const int> from) : n(side), cell(metres), seconds(high.size(),kNever), built(high.size(),0), before(high.size(),-1), air(high.size(),0) {
        // A metre ahead on each slope, once for all: as the ground lies, or whatever is cheapest with the work it takes shared among those who go there.
        struct Step { float s=0, h=0, worth=0; }; constexpr int kSteps=800; std::vector<Step> by(2*kSteps+1); const double hour=3600/(w.trips*w.years*std::max(w.heads,1)), flat=w.both(0);
        for (int k=-kSteps;k<=kSteps;++k) { const double slope=.01*k, a=std::fabs(slope), sign=slope<0 ? -1 : 1; double least=1e30, s=0, h=0; const auto may=[&](double S, double H) { if (S+H*hour<least) { least=S+H*hour; s=S; h=H; } };
            if (a<=w.steep) may(w.both(slope),0);
            if (a<=w.sheer) { const auto bench=[&](double path) { return path*w.wideM*w.wideM*.5*a*(1+a*.5)*w.digH; };      // the shelf a path across the slope lies on, with what slides after it
                for (const double grade:{.1,.15,.2,.25,.3,.4}) if (a>grade) may(a/grade*w.both(sign*grade),bench(a/grade)); may(std::max(1.,a/w.stair)*w.both(sign*std::min(a,w.stair)),a*w.stepH+(a>w.stair ? bench(a/w.stair) : 0)); }
            if (w.liftMps>0) may(2*a/w.liftMps+w.both(0),a*w.liftH);
            by[std::size_t(k+kSteps)]=least<1e29 ? Step{float(s),float(h),float(least)} : Step{kNever,0,kNever}; }
        using Q=std::pair<float,int>; std::vector<Q> heap; std::vector<float> cost(high.size(),kNever); const auto push=[&](float v, int i) { heap.push_back({v,i}); std::push_heap(heap.begin(),heap.end(),std::greater<Q>()); };
        const auto spread=[&](auto&& edge) { heap.clear(); std::fill(cost.begin(),cost.end(),kNever); for (int i:from) if (i>=0 && std::size_t(i)<high.size()) { cost[std::size_t(i)]=0; push(0,i); }
            while (!heap.empty()) { std::pop_heap(heap.begin(),heap.end(),std::greater<Q>()); const auto [d,i]=heap.back(); heap.pop_back(); if (d>cost[std::size_t(i)]) continue; const int x=i%n, y=i/n; for (int b=-1;b<2;++b) for (int a=-1;a<2;++a) if ((a || b) && x+a>=0 && y+b>=0 && x+a<n && y+b<n) { const int j=(y+b)*n+x+a; const float v=edge(i,j,a && b ? 1.41421356f*float(cell) : float(cell)); if (d+v<cost[std::size_t(j)]) { cost[std::size_t(j)]=d+v; before[std::size_t(j)]=i; push(d+v,j); } } } };
        // On foot. A cell in the water, or beside a wall nobody gets over, is not entered.
        // How steep the ground itself is: who goes across a slope needs a shelf to walk on, and across a wall nobody goes.
        std::vector<float> lean(high.size(),0); for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const auto at=[&](int X, int Y) { const float v=high[std::size_t(std::clamp(Y,0,n-1)*n+std::clamp(X,0,n-1))]; return v==v ? v : high[std::size_t(y*n+x)]; }; const float o=at(x,y), a=std::max(std::fabs(at(x+1,y)-o),std::fabs(at(x-1,y)-o)), b=std::max(std::fabs(at(x,y+1)-o),std::fabs(at(x,y-1)-o)); lean[std::size_t(y*n+x)]=std::sqrt(a*a+b*b)/float(cell); }
        const float lifted=w.liftMps>0 ? float(2/w.liftMps) : kNever; const auto step=[&](int i, int j, float far) -> Step { const float a=high[std::size_t(i)], b=high[std::size_t(j)]; if (!(a==a) || !(b==b)) return {kNever,0,kNever}; const float up=(b-a)/far, side=std::min(lean[std::size_t(i)],lean[std::size_t(j)]); if (side>w.sheer) { if (lifted>=kNever) return {kNever,0,kNever}; const float s=std::fabs(up)*lifted+float(flat), h=std::fabs(up)*float(w.liftH); return {s,h,s+h*float(hour)}; }
            const long k=std::lround(up*100); auto q=by[std::size_t(std::clamp<long>(k,-kSteps,kSteps)+kSteps)]; if (side>w.steep && std::fabs(up)<=w.steep) { const float h=float(w.wideM*w.wideM*.5*side*(1+side*.5)*w.digH); q.h+=h; q.worth+=h*float(hour); } return q; };
        spread([&](int i, int j, float far) { return step(i,j,far).worth*far; });
        std::vector<int> order; for (int i=0;i<int(high.size());++i) if (cost[std::size_t(i)]<kNever) order.push_back(i); std::sort(order.begin(),order.end(),[&](int a, int b) { return cost[std::size_t(a)]!=cost[std::size_t(b)] ? cost[std::size_t(a)]<cost[std::size_t(b)] : a<b; });
        for (int i:order) if (const int p=before[std::size_t(i)];p<0) seconds[std::size_t(i)]=0; else { const float far=float(cell)*((i%n!=p%n && i/n!=p/n) ? 1.41421356f : 1); const auto q=step(p,i,far); seconds[std::size_t(i)]=seconds[std::size_t(p)]+q.s*far; built[std::size_t(i)]=built[std::size_t(p)]+q.h*far; }
        if (w.flyMps<=0) return;
        // Through the air, over whatever lies between: only how far and how much higher counts.
        const auto feet=cost; const auto path=before; std::fill(before.begin(),before.end(),-1); spread([&](int, int, float far) { return far; }); std::vector<int> own(high.size(),-1); std::vector<int> all; for (int i=0;i<int(high.size());++i) if (cost[std::size_t(i)]<kNever) all.push_back(i); std::sort(all.begin(),all.end(),[&](int a, int b) { return cost[std::size_t(a)]!=cost[std::size_t(b)] ? cost[std::size_t(a)]<cost[std::size_t(b)] : a<b; });
        for (int i:all) own[std::size_t(i)]=before[std::size_t(i)]<0 ? i : own[std::size_t(before[std::size_t(i)])]; before=path;
        for (int i:all) if (const float a=high[std::size_t(own[std::size_t(i)])], b=high[std::size_t(i)];a==a && b==b) { const double x=(i%n-own[std::size_t(i)]%n)*cell, y=(i/n-own[std::size_t(i)]/n)*cell; if (const float s=float(w.flown(std::sqrt(x*x+y*y),b-a));s<feet[std::size_t(i)]) { seconds[std::size_t(i)]=s; built[std::size_t(i)]=0; before[std::size_t(i)]=-1; air[std::size_t(i)]=1; } }
    }
};
} // namespace aiverse::genesis::climb
