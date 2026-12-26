#pragma once
// How the spires of a town (src/SpireTown.h) are built on a planet of ours: src/Spire.h asked with its stuffs, storms and ground, and with what its people know in that year.
#include "DwellSite.h"
#include "Means.h"
#include "ShelterSite.h"
#include "Spire.h"
#include "SpireTown.h"
#include <memory>
namespace genesis::world {
/// at has to stay where it is. from: the year of their own story the town begins in. The spire bears a floor on every storey, 250 kg for a m2 of it with inner walls and those who live there (GIVEN(spire)). A wall that lives has to lift its sap: on Earth no tree gets over 130 m, and elsewhere as much more as things weigh less.
inline aiverse::genesis::city::Rule spireRule(const ShelterSite& at, const aiverse::genesis::city::Folk& f, double from) {
    using namespace aiverse::genesis; auto people=std::make_shared<means::People>(shelterHome(at),at.seed,at.folk,from+2000); auto body=at.body; body.heightM=f.heightM; body.kg=f.kg; body.loadKg=f.loadKg; const double crown=std::max(1.,f.heightM*1.25+.15*f.span), storey=f.storeyM(); const auto place=at.place;
    return [=](double high, double year) { city::Raise o; auto m=people->at(from+year); dwellPrices(m.time,m.hands,people->home.ground,choice::purse(people->story,from+year,people->home.folk)); if (high>130*9.81/place.gravity) m.time.price[std::size_t(shelter::Fabric::Grown)]=shelter::kNone; const spire::Site s{place,body,m.time}; double k=.02; spire::Spire q; for (int go=0;go<3;++go) { std::vector<spire::Load> l; for (double z=storey;z<=high;z+=storey) { const double r=crown*dmath::exp(k*(high-z)); l.push_back({z,shelter::kPi*r*r*250,0}); } q=spire::raise(s,l,high,{},2*crown-.4); if (!q.stands()) { o.can=false; return o; } k=std::max(1e-3,dmath::log(std::max(q.at[0].r/crown,1.001))/high); }
        double V=0; for (int i=0;i<24;++i) { const double r=crown*dmath::exp(k*high*(i+.5)/24); V+=shelter::kPi*r*r*high/24; } o.flare=k; o.hoursM3=q.hours/V; o.lasts=std::max(5.,q.lasts); if (q.stuff==shelter::Fabric::Grown) o.rise=.5;      /* GIVEN(spire): a wall that grows goes up like a tree */ return o; }; }
} // namespace genesis::world
