#pragma once
// GENESIS, what carries the loads of one settlement in one year: all that Carriage.h knows is tried on its streets with its loads, and what takes the least work of a year stays. docs/cart.md
//
//   const auto c=cart::cartOf(years.at(500),goods::frameOf(folk),{people, metres to its edge, metres of its wider streets, km of all of them, whether they are made});
#include "Cart.h"
#include "RideOf.h"

namespace aiverse::genesis::cart {
struct Streets { double people=100, radiusM=80, wideM=3, allKm=0; bool made=false; };      // allKm: at the least there is one every hundred metres
// GIVEN(cart-load): a m3 of goods as it is stacked weighs 400 kg; a bed is 2.2 times as long as wide and stacked nine tenths as high; to come out of what is carried.
inline constexpr double kStacked=400, kLong=2.2, kHigh=.9;
// GIVEN(cart-day): loads are moved in 3600 hours of a year, and a carrier comes back empty half of the time.
inline constexpr double kWorked=3600, kFull=.5;
// GIVEN(cart-stop): what goes among those who walk stops within twice the width of the street, braking with three tenths of its weight.
inline constexpr double kBrakes=.3;

// GIVEN(cart-form): what bears only a pull (thread, film, hide) bellies out, what grows is round, what is sawn lies flat, what is bent of a sheet lies between; a skin as strong as bone spans .45 m from rib to rib, a stronger one by the fourth root of its strength; to come out of the search of forms (src/Fabric.h).
inline double flatOf(goods::Make m) { using goods::Make; switch (m) { case Make::Thread: case Make::Film: return 0; case Make::Hide: return .1; case Make::Living: return .15; case Make::Reed: case Make::Glass: return .3; case Make::Bone: case Make::Carbon: return .4; case Make::Timber: return .9; case Make::Earth: return .8; default: return .6; } }

/// by: what Carriage.h says of it, for carriage::told().
inline Cart cartOf(const goods::Then& t, const goods::Frame& f, const Streets& s, carriage::Carrier* by=nullptr) {
    using namespace carriage; Cart o; o.known=true; const double g=std::max(t.state.ground.gravityG,.05)*9.80665;
    // Two of them pass each other in a street; a beast with its baskets goes wherever one of them does.
    const double wide=.42*s.wideM; Route r=routes(t)[0]; r.km=std::max(.05,s.radiusM*.9/1000); r.tons=std::max(1.,s.people*.8*goods::detail::pow(std::max(t.hand,1.),.7)); r.mostKg=std::max(110/(g/9.80665)*1.35,wide*wide*wide*kLong*kHigh*kStacked); r.road=s.made; r.net=std::max(1.,std::max(s.allKm,2*3.1416*s.radiusM*s.radiusM/100/1000)/r.km); { const double bore=std::hypot(wide,wide*kHigh)+.4; r.bore=ride::tube(t,f)*(.35+.65*bore*bore/9)*std::max(t.hand,1.)/3000*1000; }
    r.fast=std::sqrt(2*kBrakes*g*2*s.wideM);
    o.tonsYear=r.tons; o.kmEach=r.km; const auto all=ways(t,f,r); if (all.empty() || all[0].no!=No::None) return o; const auto& c=all[0]; if (by) *by=c; o.id=c.id; o.loadKg=c.loadKg; o.tareKg=c.tareKg; o.mps=c.mps; o.watts=c.watts;
    if (c.bear==Bear::Back && c.push==Push::Walk) return o;
    using nation::Carry; o.on=On::Ground; switch (c.bear) { case Bear::Back: o.carry=Carry::Striders; break; case Bear::Slide: o.carry=Carry::Skids; break; case Bear::Swim: o.carry=Carry::Floats; o.on=On::Water; break; case Bear::Hang: o.carry=Carry::Threadway; o.on=On::Thread; break; case Bear::Lift: case Bear::Wing: o.carry=Carry::Gliders; o.on=On::Air; break; default: o.carry=Carry::Wheels; }
    if (c.way==Way::Tube) { o.carry=Carry::Burrows; o.on=On::Below; } else if (c.way==Way::Rail || c.way==Way::Coils) o.on=On::Rail;
    o.wideM=std::max(c.bear==Bear::Back ? .5 : .3,std::cbrt(c.loadKg/(kStacked*kLong*kHigh))); o.longM=o.wideM*kLong; o.highM=o.wideM*kHigh; o.driven=c.push!=Push::Walk && c.push!=Push::Beasts; if (c.bear!=Bear::Back) { o.hull=int(c.hull); o.flat=flatOf(c.hull); o.span=std::clamp(.45*std::sqrt(std::sqrt(std::max(t.of(c.hull).pa,1e6)/1e8)),.15,.9); } if (c.way!=Way::Open && c.way!=Way::Air && c.way!=Way::Water && c.way!=Way::Sea) o.way=int(c.road);
    // What hangs from a thread is sought as a whole: its size, its form, its stuff and all that holds it.
    if (o.on==On::Thread) { const cabin::Ask a{c.loadKg,c.mps,wide,s.wideM,c.mps*3.6*kWorked*.6,c.tonKm,kStacked,c.road}; if (const auto q=cabin::seek(t,f,a);q.known) { o.cabin=q; o.longM=q.longM; o.wideM=q.wideM; o.highM=q.highM; o.hull=q.hull; o.tareKg=q.kg; if (by) { by->hull=goods::Make(q.hull); by->tareKg=q.kg; } } }
    if (c.push==Push::Beasts) { o.beasts=c.bear==Bear::Back ? 1 : int(std::clamp(std::ceil(c.watts/(500*std::min(1.3,1/std::sqrt(g/9.80665)))),1.,4.)); o.crew=1; } else if (c.push==Push::Walk) o.crew=int(std::max(1.,std::ceil(c.crew)));
    // A wheel is the larger the softer the ground: it has to climb out of its own rut. On a laid way a small one does.
    if (c.bear==Bear::Roll) { const double soft=std::clamp(.25+.5*nation::Ground::ramp(200,1400,t.state.ground.rainMm)+.3*t.state.ground.mats-.3*t.state.ground.rock,.1,1.); o.wheelM=o.wideM*(c.way==Way::Open ? .3+.35*soft : c.way==Way::Road ? .34 : .2); o.wheels=!o.driven && c.loadKg<=1000 ? 2 : 4; }
    const double trip=2*r.km*1000/std::max(o.mps,.1)+3600*(.05+goods::detail::pow(o.loadKg/1000,.55)*1.6/std::sqrt(std::max(t.hand,1.))); o.many=r.tons*1000/std::max(o.loadKg*2*kFull,1.)*trip/(kWorked*3600); if (s.allKm>0) o.many*=std::min(1.,s.allKm/(r.net*r.km)); return o;
}
} // namespace aiverse::genesis::cart
