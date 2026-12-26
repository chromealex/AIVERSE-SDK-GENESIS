#pragma once
// GENESIS, for what a people needs something that carries: the errands of one town in one year. Each asks for another load, way and haste, and each is sought by itself, so one people can come to
// several carriers or to one for all. docs/cart.md
//
//   for (const auto& e:errand::of(then,frame,{people,radiusM,wideM,allKm,made})) { const auto all=carriage::ways(then,frame,e); ... }      // the best first
#include "Afloat.h"
#include "RideOf.h"

namespace aiverse::genesis::errand {
using carriage::Route; using nation::Said;
enum class Errand : std::uint8_t { Goods, Rider, Far, Build, Save }; inline constexpr int kErrands=5;
struct Town { double people=100, radiusM=80, wideM=3, allKm=0; bool made=false; };      // allKm: of all its streets; at the least there is one every hundred metres
/// A way with what magnets can hold over it in that year (Afloat.h).
inline Route hung(Route r, const goods::Then& t, const goods::Frame& f) { static_assert(afloat::kWays==carriage::kHangs); const auto can=afloat::can(t,f); r.asked=true; for (std::size_t i=0;i<can.ways.size();++i) { const auto& h=can.ways[i]; r.hang[i]={h.no==weigh::No::None,h.pa,h.gapM,h.wattKg,h.dragged,h.fromMps}; } return r; }
// GIVEN(errand-room): two of them pass each other in a street, a m3 of goods weighs 400 kg, a bed is 2.2 times as long as wide and stacked nine tenths as high; the same as cart-load of CartOf.h.
inline double roomKg(double wideM) { const double w=.42*wideM; return w*w*w*2.2*.9*400; }
// GIVEN(errands): one goes over the town twice a day and farther than five minutes on foot; a tenth of a ton is built with for everybody in a year, in pieces as heavy as six of them bear, later of three tons;
// one in forty is fetched every year from ten kilometres off, lying, with one who holds him, and every hour costs him one chance in twenty of thirty years.
inline std::array<Route,kErrands> of(const goods::Then& t, const goods::Frame& f, const Town& s) {
    const double hand=std::max(t.hand,1.), g=std::max(f.gravityG,.05), streets=std::max(s.allKm,2*3.1416*s.radiusM*s.radiusM/100/1000), fast=std::sqrt(2*.3*g*9.80665*2*s.wideM), room=std::max(110/g*1.35,roomKg(s.wideM)); const auto far=carriage::routes(t);
    Route goods=hung(far[0],t,f); goods.name={"грузы по городу","goods over the town"}; goods.km=std::max(.05,s.radiusM*.9/1000); goods.tons=std::max(1.,s.people*.8*goods::detail::pow(hand,.7)); goods.mostKg=room; goods.fast=fast; goods.road=s.made; goods.net=std::max(1.,streets/goods.km); { const double w=.42*s.wideM, bore=std::hypot(w,w*.9)+.4; goods.bore=ride::tube(t,f)*(.35+.65*bore*bore/9)*hand/3000*1000; }      // houses and streets lie over it
    Route rider=goods; rider.name={"один житель по городу","one of them over the town"}; rider.folk=true; rider.km=std::max(.05,s.radiusM*.9/1000); rider.tons=std::max(.1,s.people*2*365*std::exp(-f.walkMps*300/s.radiusM)*f.massKg/1000);
    rider.kgM3=90;      // GIVEN(errand-seat): one who sits needs three quarters of a m3 for 65 kg
    Route away=hung(far[3],t,f); away.kgM3=90; away.name={"дальний путь","a long way"};
    Route build=goods; build.name={"тяжёлое на стройку","heavy pieces to where they build"}; build.leastKg=t.craft()<2 ? 6*f.loadKg : t.craft()<5 ? 1000 : 3000; build.mostKg=std::max(room,build.leastKg*3.4); build.tons=std::max(1.,s.people*.1*goods::detail::pow(hand,.5)); build.wild=true; build.kgM3=2000;
    Route save=goods; save.name={"спасение","rescue"}; save.folk=true; save.km=10; save.fast=1e30; save.net=1; save.wild=true; save.road=false; save.leastKg=2*f.massKg; save.mostKg=std::max(400.,save.leastKg*3.4); save.tons=std::max(.05,s.people*.025*f.massKg/1000); save.kgM3=90; save.hurry=.05*30*hand;
    return {goods,rider,away,build,save};
}
} // namespace aiverse::genesis::errand
