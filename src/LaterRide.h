#pragma once
// GENESIS, what sets down at a later building: the rides that a town of such buildings chooses for itself (Ride.h), told as LaterFit.h asks for them.
//
//   auto p=later::rides(tale,year);                          // what their story knows of engines and stuffs: plain numbers
//   const auto c=later::craft(p,site,plan,sum,seed);         // {}: nothing flies there
#include "LaterFit.h"
#include "LaterTale.h"
#include "RideOf.h"

namespace aiverse::genesis::later {
inline ride::Place rides(const Tale& t, double year) { return ride::placeOf(t.years->at(year),t.frame); }
/// They come down on houses, so a craft may be as large as the room from house to house allows.
inline fit::Craft craft(ride::Place p, const Site& s, const Plan& plan, const Sum& o, std::uint64_t seed, int tries=700) {
    fit::Craft c; if (s.f.comes.aDay>0) return c; /* what comes through the air has its place already, chosen with the house (Later.h, berths) */ if (s.sea || p.storeJ<=0 || p.engineW<=0) return c; const double town=3*s.townHeads*s.eachM2; p.kg=s.f.kg; p.tallM=s.f.who.highM; p.walkMps=s.f.walkMps; p.flyMps=s.f.flyMps; p.airDense=s.f.place.airDense; p.wind=s.f.place.windMps; p.hears=1;
    p.perM2=1/(3*s.eachM2); p.trips=3; p.highM=.5*o.high; p.liftMps=std::max(s.liftMps,.4); p.deckM=.25*o.high; p.gapM=std::sqrt(o.landM2); p.towersM=o.high; p.openShare=std::clamp(plan.gapM/std::sqrt(o.landM2),.05,1.); p.farKm=std::max(1.,std::sqrt(town/kPi)/1000); p.rate=s.rate; p.landHours=s.landHours; p.deckHours=.35*s.rent; p.floorHours=s.rent; p.roomM2=s.roomM2;
    const auto all=ride::town(p,seed,tries); double most=0, stands=0; for (const auto& b:all.bands) for (std::size_t i=0;i<b.best.size();++i) { const auto& r=b.best[i]; const double go=b.share*b.takes[i]*p.trips*365/std::max(r.full,.1); if (r.way!=ride::Way::Open || r.hold==ride::Hold::Body || go<=0) continue; c.landings+=.5*go; stands+=.5*go*r.standS; if (go*r.full>most) { most=go*r.full; c.berthM=r.berthM; c.kg=r.kg; c.riders=r.full; c.hangs=r.hold==ride::Hold::Float; } }
    if (c.landings>0) c.standS=stands/c.landings; return c; }
} // namespace aiverse::genesis::later
