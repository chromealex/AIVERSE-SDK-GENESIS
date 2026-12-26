#pragma once
// What carried the loads of a people at every step of its history, for the page (docs/cart.md): reckoned by src/Carriage.h and src/CartOf.h with what they can make then, not told by their craft. No renderer.
//   allTold(people, carriedTold(people))
#include "../../src/Carried.h"
#include "NationLand.h"
#include "Tooling.h"

namespace genesis::world {
/// For each step "carry":[["town","packbeast","hide",148,1.4], ...]: where (town, far: between towns, folk: themselves between towns, sea, over: themselves over the sea, ride: one of them over the town, build: heavy pieces to where they build, save: rescue), kNames of Carried.h, of what in Russian ("" for backs), kg, m/s. In the last years of the step, as all of nationTold().
inline Extras carriedTold(const Peopled& p) {
    namespace ca=aiverse::genesis::carriage; namespace cd=aiverse::genesis::carried; Extras o; const auto& h=p.history; if (!h.any) return o; auto frame=goods::frameOf(h.folk); frame.wet=(h.abode!=nation::Abode::Land && h.abode!=nation::Abode::Clouds);
    for (std::size_t e=1;e<std::size_t(nation::kEras);++e) { if (h.since[e]>=nation::kNever) continue; double end=h.to; for (std::size_t i=e+1;i<std::size_t(nation::kEras);++i) if (h.since[i]<nation::kNever) { end=h.since[i]; break; }
        const double year=std::max(h.since[e],end-1); const auto then=thenOf(h,year); const auto put=[&](const char* where, const ca::Carrier& c) { const bool back=c.bear==ca::Bear::Back; const int m=int(c.hull); const char* of=back ? "" : m<goods::kRaw ? goods::kLies[std::size_t(m)].name.ru : aiverse::genesis::phenomena::kBody[std::size_t(m-goods::kRaw)].name.ru; char b[240]; std::snprintf(b,sizeof b,"%s[\"%s\",\"%s\",\"%s\",%.0f,%.3g]",o[e].empty() ? "" : ",",where,cd::kNames[std::size_t(cd::kindOf(c,frame.wet))],of,c.loadKg,c.mps); o[e]+=b; };
        std::uint32_t big=0; for (const auto& t:nation::at(h,year).towns) if (t.capital) big=t.id; nation::Town town; for (std::size_t i=0;i<h.lives.size();++i) if (h.lives[i].id==big && nation::plan(h,p.land,int(i),year,town)) { ca::Carrier by; const auto cart=cartOf(h,year,town,&by); if (cart.known && cart.id) put("town",by); if (h.abode==nation::Abode::Land) { const auto errands=aiverse::genesis::errand::of(then,frame,streetsOf(town,year)); const struct { int at; const char* where; } more[]{{1,"ride"},{3,"build"},{4,"save"}}; for (const auto& a:more) { const auto all=ca::ways(then,frame,errands[std::size_t(a.at)]); if (!all.empty() && all[0].no==ca::No::None) put(a.where,all[0]); } } break; }
        const auto routes=ca::routes(then); const struct { int route; const char* where; } asked[]{{1,"far"},{3,"folk"},{4,"sea"},{5,"over"}}; for (const auto& a:asked) { if (h.abode!=nation::Abode::Land && a.route>3) continue; const auto all=ca::ways(then,frame,aiverse::genesis::errand::hung(routes[std::size_t(a.route)],then,frame)); if (!all.empty() && all[0].no==ca::No::None) put(a.where,all[0]); }
        if (!o[e].empty()) o[e]=",\"carry\":["+o[e]+"]"; }
    return o;
}
} // namespace genesis::world
