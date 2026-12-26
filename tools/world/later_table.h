#pragma once
// The peoples of peoples_table.h through their own years (src/LaterTale.h): a row of the table as the place, the body and the home a story asks for.
#include "../../src/LaterTale.h"
#include "peoples_table.h"
#include <memory>

namespace peoples {
using Story=later::Tale;
inline std::unique_ptr<Story> story(const Row& r, std::uint64_t seed) {
    auto o=std::make_unique<Story>(); const auto m=made(r); o->at=m.site; o->fire=m.fire; o->who=who(r); o->kg=r.kg; o->light=(r.starK<3600 ? .35 : r.starK<5000 ? .7 : 1)*(r.atm>10 ? .1 : 1); o->band=r.band/std::max(1,r.minds); const auto& place=o->at.place;
    if (r.gait==Gait::Wing) { const double wing=1.9*std::pow(r.kg/12,.36); o->wingM=wing; o->flyMps=std::sqrt(2*r.kg*9.81*r.g/(1.22*r.atm*wing*wing*.35)); } else if (r.gait==Gait::Float) { o->wingM=r.wideM; o->flyMps=3; } else if (r.home==Home::Seabed) { o->wingM=r.wideM; o->flyMps=1.6; }
    nation::Ground g; g.gravityG=r.g; g.radius=6.371e6*std::sqrt(std::max(.2,r.g)); g.airPa=101325*r.atm; g.oxygenPermille=r.oxygen*1000; g.warmC=g.homeC=r.warmC; g.sea=r.sea; g.rainMm=r.rainMm>=0 ? r.rainMm : rains(r.sea,r.warmC); g.cloud=1-place.clear; g.flux=r.starK<3600 ? .8 : 1; g.trees=place.trees; g.grass=.7*std::min(1.,nation::Ground::spread(150,900,g.rainMm)/nation::Ground::spread(150,900,900)); g.bodyKg=r.kg; g.dayHours=r.dayHours; g.ember=m.fire; g.of();
    kindred::Traits t; t.present=true; t.gravity=r.g; t.warmC=r.warmC; t.heightM=r.heightM; t.massKg=r.kg; t.fire=m.fire; t.settled=true; t.band=int(r.band); t.walkMps=o->at.body.walkMps; t.loadKg=o->at.body.loadKg; t.foodKgDay=1.7*dmath::pow(r.kg/66,.75);
    auto& h=o->home; h.ground=nation::craftwork(g).ground; h.sun=starswarm::sunOf(r.starK,1,1); h.land=std::clamp(r.home==Home::Seabed ? r.sea : 1-r.sea,.05,1.); h.folk=choice::folkOf(t,g.rainMm); choice::ores(h,seed); h=phenomena::with(h,seed);
    o->frame=goods::frameOf(t); o->frame.wet=r.home==Home::Seabed; o->frame.flies=r.gait==Gait::Wing || r.gait==Gait::Float; later::tell(*o,seed); return o; }
inline later::Folk folk(const Row&, const Story& s, double year) { return later::folk(s,year); }
inline double when(const Row&, const Story& s, double hands, bool engines) { return later::when(s,hands,engines); }
} // namespace peoples
