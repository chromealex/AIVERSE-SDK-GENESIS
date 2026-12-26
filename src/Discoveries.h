#pragma once
// GENESIS, the tree of discoveries of one people: what it came upon, when, and what each thing rests on. Nobody writes the tree down; it is read off the history that was reckoned.
//
//   const auto finds=discoveries::of(home,story,seed);      // home, story: lived with phenomena::with()
//
// What nature shows (Phenomena.h) comes when a people has lived beside it long enough and feels it. A stuff comes when there is heat, skill and ore for it. A force, a way to live, a road off the
// planet comes when it won over everything else that could have been built that year (Choice.h). What a thing rests on is asked of the model itself: one after another, the latest first, what they
// know is taken away, and what cannot be missed is what it needs. So where two things lead to a third, the one a people had first is the one it stands on, and two peoples have two trees.
// No engine, no files, no chance.
#include "Choice.h"
#include "Phenomena.h"
#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace aiverse::genesis::discoveries {
namespace ph=phenomena; using nation::Found; using ph::Said;
constexpr double kNever=1e9;
inline std::string idOf(ph::Turn t) { return "nature"+std::to_string(int(t)); }
inline std::string idOf(ph::Body b) { return "stuff"+std::to_string(int(b)); }
inline std::string idOfThing(int key) { return "thing"+std::to_string(key); }

// GIVEN(never-words): how it is said that something never came.
inline constexpr Said kUnfelt{"они этого не чувствуют, а приборов для этого не сделали","they do not feel it and made no instrument for it"}, kUnseen{"здесь этого не бывает","it does not happen there"}, kSoon{"с этим слишком мало жили рядом","too few have lived beside it for too short a time"};

namespace detail {
struct Had { std::array<double,ph::kTurns> turn{}; std::array<double,ph::kBodies> body{}; };       // years
/// Of what they know and have, the least that still leaves `is` true: the latest is given up first.
template<class F> std::vector<std::string> rests(const ph::State& s, const Had& had, bool stuffs, F is) {
    struct Item { double year; int n; }; std::vector<Item> all; for (int i=0;i<ph::kTurns;++i) if (s.known[std::size_t(i)]) all.push_back({had.turn[std::size_t(i)],i}); ph::detail::Shop shop(s); if (stuffs) for (int i=0;i<ph::kBodies;++i) if (shop.of(ph::Body(i))>0) all.push_back({had.body[std::size_t(i)],ph::kTurns+i});
    std::stable_sort(all.begin(),all.end(),[](const Item& a, const Item& b) { return a.year>b.year; }); auto q=s; std::vector<std::string> o;
    for (const auto& a:all) { if (a.n<ph::kTurns) { bool& k=q.known[std::size_t(a.n)]; k=false; if (!is(q,shop)) { k=true; o.push_back(idOf(ph::Turn(a.n))); } } else { double& p=shop.price[std::size_t(a.n-ph::kTurns)]; const double was=p; p=0; if (!is(q,shop)) { p=was; o.push_back(idOf(ph::Body(a.n-ph::kTurns))); } } }
    std::reverse(o.begin(),o.end()); return o;
}
inline ph::Body bodyOf(weigh::Stuff s) { using B=ph::Body; constexpr std::array<B,weigh::kStuffs> k{B::Earth,B::Living,B::Thread,B::Iron,B::Glass,B::Light,B::Carbon}; return k[std::size_t(s)]; }
} // namespace detail

/// In the order in which they came; what never came stands last, with the reason.
inline std::vector<Found> of(const choice::Home& home, const choice::Story& story, std::uint64_t seed) {
    std::vector<Found> out; if (story.years.empty()) return out; const double from=story.years.front().year; ph::Life life; life.s=ph::stateOf(home,seed); detail::Had had; had.turn.fill(kNever); had.body.fill(kNever); std::map<int,bool> built; std::size_t met=0, next=0; ph::Lore knew=life.s.known;
    const auto nature=[&](ph::Turn t, double year) { Found f; f.id=idOf(t); f.kind="nature"; f.year=year; f.ru=ph::kLaw[std::size_t(t)].name.ru; f.en=ph::kLaw[std::size_t(t)].name.en; return f; };
    const auto stuff=[&](ph::Body b, double year) { Found f; f.id=idOf(b); f.kind="stuff"; f.year=year; f.ru=ph::kBody[std::size_t(b)].name.ru; f.en=ph::kBody[std::size_t(b)].name.en; return f; };
    for (int i=0;i<ph::kTurns;++i) if (knew[std::size_t(i)]) { had.turn[std::size_t(i)]=from; out.push_back(nature(ph::Turn(i),from)); }       // what their forebears knew
    for (const auto& y:story.years) {
        const double at=std::max(y.people-y.away,1.); double craft=0; for (float v:y.skill) craft=std::max(craft,double(v)); choice::detail::Now use{home}; for (std::size_t k=0;k<std::size_t(weigh::kSkills);++k) use.skill[k]=y.skill[k];
        life.step(y.year,at,y.homeW/at,craft,choice::detail::handMore(home.folk,y.homeW/at,choice::detail::uses(use))); auto s=life.s; s.known=knew;
        for (;met<life.met.size();++met) { const auto t=life.met[met].turn; auto f=nature(t,y.year); f.needs=detail::rests(s,had,true,[&](const ph::State& q, const ph::detail::Shop& w) { return ph::shows(q,w,t)>0; }); had.turn[std::size_t(t)]=y.year; s.known[std::size_t(t)]=true; out.push_back(std::move(f)); }
        knew=life.s.known; const ph::detail::Shop shop(life.s);
        for (int i=0;i<ph::kBodies;++i) if (had.body[std::size_t(i)]>=kNever && shop.of(ph::Body(i))>0) { auto f=stuff(ph::Body(i),y.year); f.needs=detail::rests(life.s,had,false,[&](const ph::State& q, const ph::detail::Shop&) { return ph::detail::Shop(q).of(ph::Body(i))>0; }); had.body[std::size_t(i)]=y.year; out.push_back(std::move(f)); }
        for (;next<story.choices.size() && story.choices[next].year<=y.year;++next) {
            const auto& c=story.choices[next]; using choice::Kind; if (c.learnt || c.what.kind==Kind::Tools || built[c.what.key()]) continue; built[c.what.key()]=true;
            Found f; f.id=idOfThing(c.what.key()); f.kind=c.what.kind==Kind::Power ? "force" : c.what.kind==Kind::Food ? "food" : c.what.kind==Kind::Rise ? "way" : "home"; f.year=y.year; f.ru=choice::told(story,c.what.key(),true); f.en=choice::told(story,c.what.key(),false);
            const auto need=[&](const std::string& id, double since) { if (since<kNever && std::find(f.needs.begin(),f.needs.end(),id)==f.needs.end()) f.needs.push_back(id); }; const auto body=[&](int b) { if (b>=0) need(idOf(ph::Body(b)),had.body[std::size_t(b)]); };
            if (c.what.own && c.what.kind==Kind::Power) { for (const auto& n:ph::nets(life.s)) if (n.id()==int(c.what.own)) { for (const auto& q:n.before) { if (q.turn>=0 && q.turn!=int(ph::Turn::Cool)) need(idOf(ph::Turn(q.turn)),had.turn[std::size_t(q.turn)]); body(q.body); } body(int(n.line)); f.ru=ph::told(n,true); f.en=ph::told(n,false); break; } }
            else if (c.what.kind!=Kind::Food) body(int(detail::bodyOf(c.what.stuff)));
            for (const auto& q:c.others) if (q.key!=c.what.key()) { f.overRu=choice::told(story,q.key,true); f.overEn=choice::told(story,q.key,false); break; }
            out.push_back(std::move(f));
        }
    }
    const auto& end=life.s; const ph::detail::Shop shop(end); const auto never=[&](Found f, Said why) { f.whyRu=why.ru; f.whyEn=why.en; out.push_back(std::move(f)); };
    for (int i=0;i<ph::kTurns;++i) { const auto k=std::size_t(i); if (!end.known[k]) never(nature(ph::Turn(i),kNever),ph::shows(end,shop,ph::Turn(i))<=0 ? kUnseen : end.craft<life.asks[k] ? kUnfelt : kSoon); }
    for (int i=0;i<ph::kBodies;++i) if (had.body[std::size_t(i)]>=kNever) { const auto& b=ph::kBody[std::size_t(i)]; const auto k=ph::Body(i); const double ore=k==ph::Body::Iron ? end.ironWork : k==ph::Body::Light ? end.lightWork : k==ph::Body::Copper ? end.copperWork : -1, grows=k==ph::Body::Living ? end.ground.grow : k==ph::Body::Thread || k==ph::Body::Film || k==ph::Body::Carbon ? std::sqrt(end.ground.grow) : 1;
        never(stuff(k,kNever),weigh::kNoSaid[std::size_t(ore==0 || grows<.05 ? weigh::No::Absent : shop.hotK<b.heatK ? weigh::No::Heat : weigh::No::Learn)]); }
    std::stable_sort(out.begin(),out.end(),[](const Found& a, const Found& b) { return a.year<b.year; }); return out;
}
} // namespace aiverse::genesis::discoveries
