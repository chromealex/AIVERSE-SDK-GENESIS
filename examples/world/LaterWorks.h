#pragma once
// What stands between the late houses of a town: the hall where it meets (src/Hall.h), the vats that feed it and the towers that hold its water (src/Burden.h), each as matter for the scene (src/Mass.h).
// Nothing pays everywhere: `any` is false where a town does better without. A yard may be split up over the town; `count` says how many of these stand there, each for its share.
//
//   later::Tale t; later::tell(t,seed);  const auto s=later::amid(later::site(later::folk(t,year)),seed);
//   auto hall=late::hall(s,seed);  auto vats=late::yard(late::ground(t,s,year),late::Use::Vats,heads,farM,seed);  vats.mass(seed)      // farM: the mean way of a house to the middle
#include "../../src/Burden.h"
#include "../../src/LaterTale.h"
#include "LaterShape.h"
#include <functional>

namespace genesis::world::late {
enum class Use : std::uint8_t { House, Hall, Vats, Water }; inline constexpr const char* kUses[]{"house","hall","vats","water"};
struct Stands { Use use=Use::House; bool any=false; int count=0; double wideM=0, highM=0, heads=0, growsY=0, net=0; Kind skin=Kind::Timber; std::function<mass::Mass(std::uint32_t)> mass; };      // net: hours a year that all of them are worth to the town; growsY: till it is of use, 0: at once

/// What their hands can put into a building that works in that year: all stuffs side by side, by what an hour buys; no choice between the grown and the forged.
/// many: one mind is several bodies, and nobody steals from oneself.
inline burden::Craft craft(const later::Tale& t, double year, bool many=false) { const auto f=later::folk(t,year); const auto n=devise::numbers(t.life.at(year),t.years->at(year),t.frame); burden::Craft c; c.hand=std::max(1.,f.hand); c.hotK=std::max(300.,f.hotK); c.heatHoursMJ=f.hotK>0 ? f.heatHoursMJ : 1e3; c.living=f.living; c.liftKg=n.liftM>0 ? n.liftKg : 0; c.bred=f.bred;
    const auto price=[&](goods::Make m) { const double h=f.hoursKg[std::size_t(m)]; return h>0 ? h : -1.; }; c.ironHours=price(goods::Make::Iron); c.lightHours=price(goods::Make::Light); if (many) c.rival=0; return c; }
inline burden::Site ground(const later::Tale& t, const later::Site& s, double year, bool many=false) { auto at=t.at; at.landHours=s.landHours; return burden::site(at,craft(t,year,many)); }

/// The hall that was found. The elastic body is not asked here (tools/world/hall_check.h does).
inline Stands hall(const later::Site& cloth, const hall::Need& need, const hall::Kept& best) {
    Stands o; o.use=Use::Hall; if (!best.any) return o; const auto q=std::make_shared<Late>(best.plan,best.sum,cloth.have[std::size_t(best.plan.stuff)].kind,cloth.have[std::size_t(best.plan.bear)].kind);
    o.any=true; o.count=1; o.wideM=2*q->box[3]; o.highM=best.sum.high; o.heads=need.heads; o.growsY=best.sum.growsY; o.net=-best.sum.hours; o.skin=q->skin; o.mass=[q](std::uint32_t e) { return q->mass(e); }; return o; }
inline Stands hall(const later::Site& s, std::uint64_t seed, int trials=3000, int searches=4) { const auto cloth=hall::cloth(s); const auto need=hall::need(cloth); hall::Kept best; for (int i=0;i<searches;++i) { const auto k=hall::live(cloth,need,seed+std::uint64_t(i)*101,trials); if (k.any && (!best.any || k.sum.hours<best.sum.hours)) best=k; } return hall(cloth,need,best); }

/// Few big yards have less wall for what is in them, many small ones a shorter way to each door.
inline constexpr int kParts=5, kSplit[kParts]{1,2,3,4,6}; struct Best { burden::Kept kept; int count=0; double net=0; };
/// One of these numbers: how many there are to be.
inline void look(const burden::Site& w, Use use, double heads, double farM, std::uint64_t seed, int trials, int n, Best& best) {
    auto ask=use==Use::Vats ? burden::brew(w,heads/n) : burden::well(w,heads,farM*farM*8); if (use==Use::Water) { for (double* v:{&ask.cubic,&ask.trips,&ask.flow,&ask.worth}) *v/=n; if (ask.cubic<=0 || ask.worth<=0) return; }
    auto k=burden::live(w,ask,seed+std::uint64_t(n),trials); if (!k.any) return; const double kg=heads*w.body.kg/65*365*.6, net=n*k.sum.net-kg/w.body.loadKg*2*farM*.67/std::sqrt(double(n))/(std::max(.2,w.body.walkMps)*3600)*w.hands; if (net>best.net) best={std::move(k),n,net}; }
inline Stands yard(const burden::Site& w, Use use, double heads, const Best& best) {
    Stands o; o.use=use; if (!best.count) return o; const auto& k=best.kept; const auto q=std::make_shared<burden::Solid>(w,k.form,k.sum); o.any=true; o.count=best.count; o.net=best.net; o.wideM=2*q->reachM; o.highM=k.form.lift+k.form.tall; o.heads=heads/o.count; o.growsY=k.sum.growsY; o.skin=w.stuffs[std::size_t(k.form.skin)].kind; o.mass=[q](std::uint32_t e) { return burden::mass(*q,e,250000); }; return o; }
inline Stands yard(const burden::Site& w, Use use, double heads, double farM, std::uint64_t seed, int trials=60000) { Best best; for (int n:kSplit) look(w,use,heads,farM,seed,trials,n,best); return yard(w,use,heads,best); }
} // namespace genesis::world::late
