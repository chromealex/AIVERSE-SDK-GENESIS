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
/// use: hours a year the house is worth to all who live in it, after what cracked was laid thicker; mended: how many cells that were, footed: how many of ground; looks: the stuffs of
/// this house have colours of their own, as what grew there has: stuff.
struct Home { ways::Built built; Face face; double use=0; int mended=0, footed=0; bool looks=false; Looks stuff{}; };
/// Of what was found, what stands. hands: how many work side by side; what comes of it does not depend on that. fine: cells along a plain one; 2 takes ten times as long.
inline std::vector<Home> standing(const ways::Site& site, std::vector<ways::Built> all, int hands=1, int fine=1) {
    std::vector<Home> each(all.size()), o; ways::detail::share(int(all.size()),hands,[&](int i) { const auto I=std::size_t(i); const auto w=ways::weigh(site,all[I],fine); if (!w.stands || w.worth<=0) return; auto& h=each[I]; h.face=face(all[I].mass); h.use=w.worth; h.mended=w.mended; h.footed=w.footed; h.built=std::move(all[I]); });
    for (auto& h:each) if (h.use>0 && h.face.any) o.push_back(std::move(h)); std::stable_sort(o.begin(),o.end(),[](const Home& a, const Home& b) { return a.use>b.use; }); return o;
}
/// home: which of them, -1: there is none that stands; crowned: with a crown; want: use times 1+k*liked.
struct Pick { int home=-1; bool crowned=false; Crown crown; Mass mass; Face face; Coat coat; double use=0, liked=0, want=-1e18; };
/// k: how much more a house is worth that they like altogether. tallM: how tall they are; with: light stuffs a crown may be made of; tries: how many houses are also tried with crowns, and how many crowns each: 0 none.
/// They judge a house painted as they would paint it (Taste::paints), and high, bent or many-topped by the houses that stand there (knows()).
inline Pick pick(const Taste& from, const ways::Site& site, const std::vector<Home>& homes, double k, double tallM, const std::vector<Kind>& with={}, std::size_t tries=2, std::size_t crownsEach=3, int fine=1) {
    Pick o; if (homes.empty()) return o; auto t=from; { std::vector<Face> all; for (const auto& h:homes) all.push_back(h.face); knows(t,all); } const double hand=std::max(site.time.hand,1e-6); struct Seen { Face face; Coat coat; double liked=0, use=0, want=0; int at=0; }; std::vector<Seen> by;
    const auto see=[&](const Face& f, const Home& h, double use) { Seen q; q.face=k>0 ? dressed(t,f,h.looks ? h.stuff : t.stuff,&q.coat) : tinted(f,h.looks ? h.stuff : t.stuff); q.liked=liked(t,q.face); q.use=use-q.coat.hours/std::max(t.coatYears,.1)/hand; q.want=q.use*(1+k*q.liked); return q; };
    for (std::size_t i=0;i<homes.size();++i) { by.push_back(see(homes[i].face,homes[i],homes[i].use)); by.back().at=int(i); } std::stable_sort(by.begin(),by.end(),[](const Seen& a, const Seen& b) { return a.want>b.want; });
    const auto take=[&](Seen q, int home) { o.home=home; o.face=q.face; o.coat=q.coat; o.use=q.use; o.liked=q.liked; o.want=q.want; }; take(by[0],by[0].at);
    if (k>0) for (std::size_t q=0;q<std::min(tries,by.size());++q) { const auto& h=homes[std::size_t(by[q].at)]; for (auto& c:crowns(t,h.built.mass,tallM,h.use,k,hand,40,crownsEach,with)) { const auto w=ways::weigh(site,ways::Built{h.built.way,c.mass,h.built.more},fine); if (!w.stands || w.worth<=0) continue; const auto v=see(face(c.mass),h,w.worth); if (v.want>o.want) { take(v,by[q].at); o.crowned=true; o.crown=c.crown; o.mass=std::move(c.mass); } } }
    if (!o.crowned) o.mass=homes[std::size_t(o.home)].built.mass; return o;
}
/// The same, and what they take is asked once more in finer cells before anybody moves in. What does not hold there is given up, first the crown and then the house, and they choose again.
inline Pick taken(const Taste& t, const ways::Site& site, std::vector<Home>& homes, double k, double tallM, const std::vector<Kind>& with={}, std::size_t tries=2) {
    while (!homes.empty()) { auto p=pick(t,site,homes,k,tallM,with,tries); auto& h=homes[std::size_t(p.home)]; for (;;) { const auto w=ways::weigh(site,ways::Built{h.built.way,p.mass,h.built.more}); if (w.stands && w.worth>0) return p; if (!p.crowned) break; p=pick(t,site,homes,k,tallM,with,0); if (&homes[std::size_t(p.home)]!=&h) return taken(t,site,homes,k,tallM,with,0); } homes.erase(homes.begin()+p.home); }
    return {};
}
} // namespace aiverse::genesis::liking
