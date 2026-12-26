#pragma once
// GENESIS, a people takes a house: of all that anybody found for it (Ways.h) only those that stand, and among these the one that is worth most to them when they also have to like it (Liking.h).
//
//   auto homes=liking::standing(site,built,hands);             // each is weighed with the same measure; what falls, cracks or is worth nothing is not there any more; best use first
//   const auto p=liking::pick(t,site,homes,k,tallM,with);      // k: liking::gives(); the house they take, perhaps with something on it that bears nothing, if it stands with that too
//   const auto q=liking::taken(t,site,homes,k,tallM,with);     // the same, asked again in finer cells: what does not hold there is struck off the list
//   homes[p.home].built.mass, p.mass                           // the bare house, and what they build
//
// Taste never sees a house that does not stand, so it cannot choose one. Nor does it change what is built: a crown is weighed as part of the house, with its work, its weight and the wind in it.
// The same numbers give the same thing. About a second a house, some ten in finer cells. No engine, no files.
#include "Liking.h"
#include "Ways.h"

namespace aiverse::genesis::liking {
/// use: hours a year the house is worth to all who live in it, after what cracked was laid thicker; mended: how many cells that were, footed: how many of ground.
struct Home { ways::Built built; Face face; double use=0; int mended=0, footed=0; };
/// Of what was found, what stands. hands: how many work side by side; what comes of it does not depend on that. fine: cells along a plain one; 2 takes ten times as long.
inline std::vector<Home> standing(const ways::Site& site, std::vector<ways::Built> all, int hands=1, int fine=1) {
    std::vector<Home> each(all.size()), o; ways::detail::share(int(all.size()),hands,[&](int i) { const auto I=std::size_t(i); const auto w=ways::weigh(site,all[I],fine); if (!w.stands || w.worth<=0) return; auto& h=each[I]; h.face=face(all[I].mass); h.use=w.worth; h.mended=w.mended; h.footed=w.footed; h.built=std::move(all[I]); });
    for (auto& h:each) if (h.use>0 && h.face.any) o.push_back(std::move(h)); std::stable_sort(o.begin(),o.end(),[](const Home& a, const Home& b) { return a.use>b.use; }); return o;
}
/// home: which of them, -1: there is none that stands; crowned: with a crown; want: use times 1+k*liked.
struct Pick { int home=-1; bool crowned=false; Crown crown; Mass mass; Face face; double use=0, liked=0, want=-1e18; };
/// k: how much more a house is worth that they like altogether. tallM: how tall they are; with: light stuffs a crown may be made of; tries: how many houses are also tried with crowns, and how many crowns each: 0 none.
inline Pick pick(const Taste& t, const ways::Site& site, const std::vector<Home>& homes, double k, double tallM, const std::vector<Kind>& with={}, std::size_t tries=2, std::size_t crownsEach=3, int fine=1) {
    Pick o; std::vector<std::pair<double,int>> by; for (std::size_t i=0;i<homes.size();++i) by.push_back({-homes[i].use*(1+k*liked(t,homes[i].face)),int(i)}); std::sort(by.begin(),by.end()); if (by.empty()) return o;
    { const auto& h=homes[std::size_t(by[0].second)]; o.home=by[0].second; o.face=h.face; o.use=h.use; o.liked=liked(t,h.face); o.want=-by[0].first; } const double hand=std::max(site.time.hand,1e-6);
    if (k>0) for (std::size_t q=0;q<std::min(tries,by.size());++q) { const auto& h=homes[std::size_t(by[q].second)]; for (auto& c:crowns(t,h.built.mass,tallM,h.use,k,hand,40,crownsEach,with)) { const auto w=ways::weigh(site,ways::Built{h.built.way,c.mass,h.built.more},fine); if (!w.stands) continue; const auto f=face(c.mass); const double v=liked(t,f), want=w.worth*(1+k*v); if (w.worth>0 && want>o.want) { o.home=by[q].second; o.crowned=true; o.crown=c.crown; o.mass=std::move(c.mass); o.face=f; o.use=w.worth; o.liked=v; o.want=want; } } }
    if (!o.crowned) o.mass=homes[std::size_t(o.home)].built.mass; return o;
}
/// The same, and what they take is asked once more in finer cells before anybody moves in. What does not hold there is given up, first the crown and then the house, and they choose again.
inline Pick taken(const Taste& t, const ways::Site& site, std::vector<Home>& homes, double k, double tallM, const std::vector<Kind>& with={}, std::size_t tries=2) {
    while (!homes.empty()) { auto p=pick(t,site,homes,k,tallM,with,tries); auto& h=homes[std::size_t(p.home)]; for (;;) { const auto w=ways::weigh(site,ways::Built{h.built.way,p.mass,h.built.more}); if (w.stands && w.worth>0) return p; if (!p.crowned) break; p.crowned=false; p.crown={}; p.mass=h.built.mass; p.face=h.face; p.use=h.use; p.liked=liked(t,h.face); p.want=h.use*(1+k*p.liked); } homes.erase(homes.begin()+p.home); }
    return {};
}
} // namespace aiverse::genesis::liking
