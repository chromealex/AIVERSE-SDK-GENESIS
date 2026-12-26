#pragma once
// GENESIS, what of a people's own story the choice of its rides (Ride.h) has to know: what a megajoule and a kilogram cost them in this year, what they burn or keep aboard, out of what they
// build, what they can make at all. The shape of the town, how thick, high and far it is, comes with `town`.
//
//   const auto p=ride::placeOf(years.at(1100),goods::frameOf(shape,g,wet,air),town);      const auto t=ride::town(p,seed);
//
// Goods.h and Carriage.h count in years of bare hands; whoever has engines does `hand` times as much, so an hour here is an hour of somebody who has them.
#include "Carriage.h"
#include "Dig.h"
#include "Ride.h"

namespace aiverse::genesis::ride {
// GIVEN(ride-made): a thing that moves costs a quarter of an hour a kilogram to put together besides what its stuff costs, an engine an hour; to come out of how things are made.
inline constexpr double kMade=.25, kEngine=1;
// GIVEN(ride-dig): for one who breaks the rock below there are three who line the tube, bring it air, pump and measure; a tube three metres wide in ground that does not stand by itself has five and a half tons of lining a metre. Set by tubes of the Earth.
inline constexpr double kBelow=4, kLiningKg=5500;
/// Hours a metre of tube three metres wide takes them once: the ground breaks at the edge they have, under the force they have, goes a kilometre to the mouth, and what does not stand is lined.
inline double tube(const goods::Then& t, const goods::Frame& f) {
    using goods::Make; using goods::detail::pow; const auto& g=t.state.ground; const double hand=std::max(t.hand,1.), G=std::max(g.gravityG,.05); constexpr double bore=3, square=bore*bore*dig::kPi/4;
    double edge=3e7, lining=1e30; for (int i=0;i<goods::kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; if (m.price<=0) continue; if (m.pa>=2e7) { const bool chips=Make(i)==Make::Flint || Make(i)==Make::Glass || Make(i)==Make::Earth || Make(i)==Make::Crystal; edge=std::max(edge,chips ? std::min(m.hard,5e8) : m.hard); } if (m.pa>1e7 || Make(i)==Make::Earth) lining=std::min(lining,m.price*std::clamp(3e7/std::max(m.pa,1.),.05,1.)*m.dense/2400); }
    const dig::Folk who{f.massKg,f.heightM,f.loadKg,f.walkMps}; dig::Means by; by.edgePa=edge; by.watts=by.haulW=dig::power(who)*hand; if (hand>1.5) { by.loadKg=f.loadKg*hand; by.mps=std::min(5.,f.walkMps*std::sqrt(hand)); by.drag=.03; }
    // Between towns of a dry land lies rock, under wet ones what the rain has made of it; where it never thaws, ice holds the grains.
    const double firm=std::clamp(g.rock+.5*(1-nation::Ground::ramp(200,1400,g.rainMm)),0.,1.); double all=0; const auto of=[&](dig::Kind k, double share) { if (share<=0) return; const auto s=dig::soil(k); all+=share*(square*dig::hours(s,who,by,{20,1000,0},G).all()*kBelow+kLiningKg*std::clamp(bore/dig::vault(dig::soaked(s),G)*.5,.1,1.)*lining*3000/hand*kBelow); };
    if (g.homeC<-5) of(g.ice>.5 ? dig::Kind::Ice : dig::Kind::Frozen,1); else { of(dig::Kind::Rock,firm); of(dig::Kind::Soft,(1-firm)*.5); of(dig::Kind::Clay,(1-firm)*.5); } return all;
}

inline Place placeOf(const goods::Then& t, const goods::Frame& f, Place town={}) {
    using goods::Make; using goods::detail::pow; auto p=town; const auto& g=t.state.ground; const double c=t.craft(), year=3000/std::max(t.hand,1.);
    p.gravity=g.gravityG*9.80665; p.wet=f.wet; p.airDense=f.wet ? 1000 : g.air; p.sound=f.wet ? 1480 : std::sqrt(1.4*8.314*(g.homeC+273.15)/std::max(g.molar,.002)); p.wind=std::min(12.,7/std::sqrt(std::max(g.air/1.225,.1)));
    p.kg=f.massKg; p.tallM=f.heightM; p.walkMps=f.rooted ? .1 : f.walkMps; p.flyMps=f.flies ? 9*pow(f.massKg*g.gravityG/std::max(g.air/1.225,.05)/10,1/6.) : 0; p.swimMps=f.wet ? f.walkMps : 0;
    p.wheels=!f.wet && c>=2; p.tubes=!f.wet && c>=7; p.blades=c>=9.5 && !f.wet; p.wings=c>=9 && !f.wet; p.gas=c>=8.5 && (t.knows(phenomena::Turn::Split) || t.knows(phenomena::Turn::Rot)); p.steers=c>=10; p.react=p.steers ? .5 : 1.5;
    // The hull out of whatever bears its load for the least work.
    double least=1e30, price=0; for (int i=0;i<goods::kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; if (m.price<=0 || m.pa<3e7) continue; const double w=(m.price*year+kMade)*m.dense/std::sqrt(m.pa); if (w<least) { least=w; price=m.price; p.pa=m.pa*.6; p.dense=m.dense; } } p.least=std::clamp(3.2/p.dense,.0006,.006); p.kgHours=price*year+kMade;
    // What it has aboard: for a middling way of ten megajoules and twenty kilowatts.
    p.storeJ=p.engineW=0; double best=1e30; for (const auto k:{carriage::Fuel::Burn,carriage::Fuel::Flesh,carriage::Fuel::HotStone,carriage::Fuel::Pressed,carriage::Fuel::Charge}) { const auto a=carriage::detail::aboard(t,f,k); if (a.no!=weigh::No::None || a.watt<=0 || a.joule<=0) continue; const double kg=1e7/a.joule*2+2e4/a.watt, cost=kg*(a.kgWork*year+kEngine)*.1/500+10*a.price*year/31.5+kg*.002; if (cost<best) { best=cost; p.storeJ=a.joule; p.engineW=a.watt; p.mjHours=a.price*year/31.5; p.yields=1; } }      // price: a watt that reaches the wheel, for a year
    if (p.tubes) p.tubeHours=tube(t,f)*(p.rate+.03); p.loudest=bearable(p.kg,p.tallM,p.airDense,p.sound,p.hears); return p;
}
/// Hours of one of them for a ton over a kilometre inside a town, by the best they have (Carriage.h).
inline double tonKm(const goods::Then& t, const goods::Frame& f, double km=3) { auto r=carriage::routes(t)[0]; r.km=km; const auto w=carriage::ways(t,f,r); return w.empty() || w[0].no!=weigh::No::None ? 1e9 : w[0].tonKm*3000/std::max(t.hand,1.); }
} // namespace aiverse::genesis::ride
