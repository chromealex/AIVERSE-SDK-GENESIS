#pragma once
// GENESIS, what of a people's own story the choice of its rides (Ride.h) has to know: what a megajoule and a kilogram cost them in this year, what they burn or keep aboard, out of what they
// build, what they can make at all. The shape of the town, how thick, high and far it is, comes with `town`.
//
//   const auto p=ride::placeOf(years.at(1100),goods::frameOf(shape,g,wet,air),town);      const auto t=ride::town(p,seed);
//
// Goods.h and Carriage.h count in years of bare hands; whoever has engines does `hand` times as much, so an hour here is an hour of somebody who has them.
#include "Carriage.h"
#include "Ride.h"

namespace aiverse::genesis::ride {
// GIVEN(ride-made): a thing that moves costs a quarter of an hour a kilogram to put together besides what its stuff costs, an engine an hour; to come out of how things are made.
inline constexpr double kMade=.25, kEngine=1;
// GIVEN(ride-dig): a cubic metre of rock takes bare hands a hundred hours; a tube three metres wide has five and a half tons of lining a metre.
inline constexpr double kDigHours=100, kLiningKg=5500;

inline Place placeOf(const goods::Then& t, const goods::Frame& f, Place town={}) {
    using goods::Make; using goods::detail::pow; auto p=town; const auto& g=t.state.ground; const double c=t.craft(), year=3000/std::max(t.hand,1.);
    p.gravity=g.gravityG*9.80665; p.wet=f.wet; p.airDense=f.wet ? 1000 : g.air; p.sound=f.wet ? 1480 : std::sqrt(1.4*8.314*(g.homeC+273.15)/std::max(g.molar,.002)); p.wind=std::min(12.,7/std::sqrt(std::max(g.air/1.225,.1)));
    p.kg=f.massKg; p.tallM=f.heightM; p.walkMps=f.rooted ? .1 : f.walkMps; p.flyMps=f.flies ? 9*pow(f.massKg*g.gravityG/std::max(g.air/1.225,.05)/10,1/6.) : 0; p.swimMps=f.wet ? f.walkMps : 0;
    p.wheels=!f.wet && c>=2; p.tubes=!f.wet && c>=7; p.blades=c>=9.5 && !f.wet; p.wings=c>=9 && !f.wet; p.gas=c>=8.5 && (t.knows(phenomena::Turn::Split) || t.knows(phenomena::Turn::Rot)); p.steers=c>=10; p.react=p.steers ? .5 : 1.5;
    // The hull out of whatever bears its load for the least work.
    double least=1e30, price=0; for (int i=0;i<goods::kMakes;++i) { const auto& m=t.stuff[std::size_t(i)]; if (m.price<=0 || m.pa<3e7) continue; const double w=(m.price*year+kMade)*m.dense/std::sqrt(m.pa); if (w<least) { least=w; price=m.price; p.pa=m.pa*.6; p.dense=m.dense; } } p.least=std::clamp(3.2/p.dense,.0006,.006); p.kgHours=price*year+kMade;
    // What it has aboard: for a middling way of ten megajoules and twenty kilowatts.
    p.storeJ=p.engineW=0; double best=1e30; for (const auto k:{carriage::Fuel::Burn,carriage::Fuel::Flesh,carriage::Fuel::HotStone,carriage::Fuel::Pressed,carriage::Fuel::Charge}) { const auto a=carriage::detail::aboard(t,f,k); if (a.no!=weigh::No::None || a.watt<=0 || a.joule<=0) continue; const double kg=1e7/a.joule*2+2e4/a.watt, cost=kg*(a.kgWork*year+kEngine)*.1/500+10*a.price*year/31.5+kg*.002; if (cost<best) { best=cost; p.storeJ=a.joule; p.engineW=a.watt; p.mjHours=a.price*year/31.5; p.yields=1; } }      // price: a watt that reaches the wheel, for a year
    if (const auto& m=t.of(Make::Earth); m.price>0) p.tubeHours=(7.1*kDigHours+kLiningKg*m.price*3000)/pow(std::max(t.hand,1.),.5)*(p.rate+.03); return p;
}
} // namespace aiverse::genesis::ride
