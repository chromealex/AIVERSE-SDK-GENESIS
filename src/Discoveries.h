#pragma once
// GENESIS, the tree of discoveries of one people: what it came upon, when, and what each thing rests on. Nobody writes the tree down; it is read off the history that was reckoned.
//
//   const auto finds=discoveries::of(home,story,seed);      // home, story: lived with phenomena::with()
//
// What nature shows (Phenomena.h) comes when a people has lived beside it long enough and feels it. A stuff comes when there is heat, skill and ore for it. A force, a way to live, a road off the
// planet comes when it won over everything else that could have been built that year (Choice.h). What a thing rests on is asked of the model itself: one after another, the latest first, what they
// know is taken away, and what cannot be missed is what it needs. So where two things lead to a third, the one a people had first is the one it stands on, and two peoples have two trees.
// Tools and machines are asked for in the same way (Devise.h, Automat.h): a row of joints for a work, a clock, a gate, something that minds a number. Of all rows of a history the tree has the first for
// every work, the first that somebody or something else pushes, and those with a joint that nobody had used. A row rests on what first had its joints, on who pushes it, on the stuffs without which it
// would do no better than what was there, and on what first made things as truly as it asks.
// No engine, no files, no chance.
#include "Automat.h"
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
inline constexpr Said kUnfelt{"они этого не чувствуют, а приборов для этого не сделали","they do not feel it and made no instrument for it"}, kUnseen{"здесь этого не бывает","it does not happen there"}, kSoon{"с этим слишком мало жили рядом","too few have lived beside it for too short a time"}, kUntried{"слишком мало пробовали","too little has been tried"}, kLacking{"не из чего или нечем","nothing to make it of or with"};

/// A chain of force in short, where it comes from and as what it is led: "living fields → motion"; anything else as it is.
inline std::string brief(const std::string& s, bool ru) { const std::string led=ru ? " → ведут " : " → led as "; const auto a=s.find(": "), b=s.rfind(led); if (a==std::string::npos || b==std::string::npos) return s; const auto from=b+led.size(); return s.substr(0,a)+" → "+s.substr(from,s.rfind(" (")-from); }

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

/// What a find is looked at with: a year of theirs from which something can be taken away.
struct Look { goods::Then t; devise::Can c; double fine=0; automat::Cell gate; bool flow=false; };
struct Part { double year=0; std::string id; std::function<void(Look&)> off; };
template<class F> void lean(Found& f, Look look, std::vector<Part> parts, F is) {
    std::stable_sort(parts.begin(),parts.end(),[](const Part& a, const Part& b) { return a.year>b.year; }); std::vector<std::string> o;
    for (const auto& p:parts) { auto q=look; p.off(q); if (is(q)) look=std::move(q); else if (std::find(o.begin(),o.end(),p.id)==o.end()) o.push_back(p.id); } for (auto i=o.rbegin();i!=o.rend();++i) if (*i!=f.id && std::find(f.needs.begin(),f.needs.end(),*i)==f.needs.end()) f.needs.push_back(*i);
}
/// The tools and machines of a history, put after what is in `out` already. led: which net carried their force from what year on.
inline void made(std::vector<Found>& out, const choice::Home& home, const choice::Story& story, std::uint64_t seed, const goods::Frame& body, const Had& had, const std::vector<std::pair<double,std::pair<int,std::string>>>& led) {
    namespace dv=devise; namespace am=automat; using dv::Need; using dv::From; const goods::Years years(home,story,seed); const double from=story.years.front().year, to=story.years.back().year; const auto life=dv::unfold(years,body,from,to); const auto minds=am::unfold(years,life,body);
    const auto& J=dv::joints(); const auto word=[&](int j) { return std::size_t(J[std::size_t(j)].pair)*dv::kTies+std::size_t(J[std::size_t(j)].tie); }; std::map<int,std::string> joint; std::map<std::size_t,std::pair<double,std::string>> words; struct True { double year, fine; std::string id; }; std::vector<True> trues; std::array<std::array<bool,dv::kFroms>,dv::kNeeds> has{}; std::array<bool,dv::kNeeds> any{}; double truest=1; std::map<std::string,bool> seen; std::pair<double,std::string> driven{kNever,""}, lifted{kNever,""}, runs{kNever,""}; std::vector<std::pair<double,std::pair<int,std::string>>> gates;
    const auto look=[&](double year) { Look o; o.t=years.at(year); o.c=life.at(year); o.fine=o.c.fineM; return o; };
    // Stuffs, what they know, joints: everything that has a place in the tree by now. Last, how truly they work: the first of their ways that is true enough.
    const auto parts=[&](double year) { std::vector<Part> o; for (int i=0;i<ph::kBodies;++i) if (const double y=had.body[std::size_t(i)];y<=year) o.push_back({y,idOf(ph::Body(i)),[i](Look& l) { l.t.stuff[std::size_t(goods::kRaw+i)].price=0; }}); for (int i=0;i<ph::kTurns;++i) if (const double y=had.turn[std::size_t(i)];y<=year) o.push_back({y,idOf(ph::Turn(i)),[i](Look& l) { l.t.state.known[std::size_t(i)]=false; }}); for (const auto& [w,at]:words) if (at.first<=year) o.push_back({at.first,at.second,[w=w](Look& l) { l.c.uses[w]=false; }}); return o; };
    const auto truly=[&](Found& f, const Look& l, auto is) { auto q=l; q.fine=3e-3/(1+l.t.craft()*.5); if (is(q)) return; for (const auto& t:trues) if (t.year<=f.year && t.id!=f.id) { q.fine=std::max(t.fine,l.fine); if (is(q)) { f.needs.push_back(t.id); return; } } };
    const auto force=[&](double year, int id) { std::string o; for (const auto& [y,n]:led) if (y<=year && (o.empty() || n.first==id)) o=n.second; return o; };
    std::vector<Found> found; std::array<bool,dv::kFroms> pushes{true,true,false,false,false}; std::array<std::string,dv::kFroms> pusher{};
    for (std::size_t n=0;n<life.finds.size();++n) {
        const auto& d=life.finds[n].by; const auto& old=life.finds[n].old; const double year=life.finds[n].year; const auto k=std::size_t(d.need); const bool sharp=d.need==Need::True && d.makes<truest*.5; Found f; f.id="tool"+std::to_string(d.id()); if (seen[f.id] || !(life.finds[n].fresh || !any[k] || !has[k][std::size_t(d.from)] || sharp)) continue; seen[f.id]=true;
        f.kind=d.from<=From::Walk ? "tool" : "machine"; f.year=year; f.ru=dv::kWant[k].name.ru; f.en=dv::kWant[k].name.en; f.howRu=dv::told(d,true); f.howEn=dv::told(d,false); auto l=look(year); { double was=3e-3/(1+l.t.craft()*.5); for (const auto& c:life.years) { if (c.year>=year) break; was=std::min(was,c.fineM); } l.fine=was; } const double bare=l.c.bare[k]; if (d.need==Need::True) f.fineM=d.makes; else if (bare>0 && bare<1e8) f.times=bare/d.hours;
        const double beat=d.need==Need::True ? 0 : std::max(d.hours*1.02,.9*(old.row[0]>=0 ? old.hours : bare)); const auto is=[&](const Look& q) { const auto& u=q.c.uses; const bool fluid=u[std::size_t(dv::Pair::Shift)*dv::kTies+std::size_t(dv::Tie::Fluid)] || u[std::size_t(dv::Pair::Turn)*dv::kTies+std::size_t(dv::Tie::Fluid)]; const dv::detail::Scene s(q.t,body,q.fine,fluid && q.fine<=3e-4); auto e=d; return dv::detail::weigh(s,e) && (d.need==Need::True ? e.makes<=d.makes*1.1 : e.hours<=beat); };
        const auto need=[&](const std::string& id) { if (!id.empty() && id!=f.id && std::find(f.needs.begin(),f.needs.end(),id)==f.needs.end()) f.needs.push_back(id); };
        for (const int j:d.row) if (j>=0) if (const auto at=joint.find(j);at!=joint.end()) need(at->second); if (d.from==From::Town) need(force(year,l.t.net ? l.t.led.id() : 0)); else if (d.from>From::Walk) need(pusher[std::size_t(d.from)]); if (is(l)) { lean(f,l,parts(year),is); if (d.need!=Need::True) truly(f,l,is); }
        for (const int j:d.row) if (j>=0) { joint.emplace(j,f.id); words.emplace(word(j),std::pair{year,f.id}); } if (pusher[std::size_t(d.from)].empty()) pusher[std::size_t(d.from)]=f.id; any[k]=has[k][std::size_t(d.from)]=true; if (d.need==Need::True) { truest=d.makes; trues.push_back({year,d.makes,f.id}); } if (d.from>=From::Town && driven.first>=kNever && (d.need==Need::Crush || d.need==Need::Raise || d.need==Need::Water)) driven={year,f.id}; if (d.need==Need::Water && lifted.first>=kNever) lifted={year,f.id}; found.push_back(std::move(f));
    }
    static constexpr std::array<const char*,6> kinds{"clock","gate","sense","craft","craft","craft"}; std::map<int,bool> came; const auto idMind=[](int kind, int what) { return "mind"+std::to_string(kind*16+what); };
    for (const auto& m:minds.finds) {
        Found f; f.id=idMind(m.kind,m.what); f.kind=kinds[std::size_t(m.kind)]; f.year=m.year; f.ru=am::told(m,true); f.en=am::told(m,false); came[m.kind*16+m.what]=true; auto l=look(m.year); l.flow=runs.first<=m.year;
        const auto is=[&](const Look& q) { const am::detail::Scene s{q.t,q.c,body,q.fine,q.t.state.ground.gravityG,q.t.craft()}; return am::detail::can(s,m.kind,m.what,q.gate,q.flow); };
        if (!is(l)) for (const auto& [y,g]:gates) if (y<=m.year) { l.gate=am::detail::cell({l.t,l.c,body,l.fine,l.t.state.ground.gravityG,l.t.craft()},am::Gate(g.first)); if (is(l)) { f.needs.push_back(g.second); break; } }
        if (is(l)) { auto all=parts(m.year); if (driven.first<=m.year) all.push_back({driven.first,driven.second,[](Look& q) { for (const Need n:{Need::Crush,Need::Raise,Need::Water}) q.c.by[std::size_t(n)].from=From::Limb; }}); if (lifted.first<=m.year) all.push_back({lifted.first,lifted.second,[](Look& q) { q.c.hours[std::size_t(Need::Water)]=q.c.bare[std::size_t(Need::Water)]; }}); if (l.flow) all.push_back({runs.first,runs.second,[](Look& q) { q.flow=false; }}); lean(f,l,std::move(all),is); truly(f,l,is); }
        if (m.kind==1) gates.push_back({m.year,{m.what,f.id}}); if (m.kind==0 && am::Pull(m.what)==am::Pull::Flow) runs={m.year,f.id}; found.push_back(std::move(f));
    }
    std::array<bool,dv::kTies> laws{}; for (const auto& [year,tie]:life.laws) { laws[std::size_t(tie)]=true; Found f; f.id="law"+std::to_string(tie); f.kind="law"; f.year=year; f.ru=dv::kLawSaid[std::size_t(tie)].ru; f.en=dv::kLawSaid[std::size_t(tie)].en; double first=kNever; for (const auto& [w,at]:words) if (int(w)%dv::kTies==tie && at.first<first) { first=at.first; f.needs={at.second}; } for (const auto& t:trues) if (t.fine<=dv::kLawTrue[std::size_t(tie)] && t.year<=year) { if (f.needs.empty() || f.needs[0]!=t.id) f.needs.push_back(t.id); break; } found.push_back(std::move(f)); }
    // What never came.
    const auto l=look(to); for (int i=0;i<dv::kNeeds;++i) if (!any[std::size_t(i)] && dv::asked(Need(i),home.ground)) { Found f; f.id="never"+std::to_string(i); f.kind="tool"; f.year=kNever; f.ru=dv::kWant[std::size_t(i)].name.ru; f.en=dv::kWant[std::size_t(i)].name.en; const auto& why=dv::detail::Scene(l.t,body,l.fine,false).frame<0 ? kLacking : kUntried; f.whyRu=why.ru; f.whyEn=why.en; found.push_back(std::move(f)); }
    for (int kind=0;kind<6;++kind) for (int what=0;what<(kind==0 ? am::kPulls : kind==1 ? am::kGates : kind==2 ? am::kSenses : 1);++what) if (!came[kind*16+what]) { Found f; f.id=idMind(kind,what); f.kind=kinds[std::size_t(kind)]; f.year=kNever; f.ru=am::told({0,kind,what},true); f.en=am::told({0,kind,what},false); automat::Cell gate; const am::detail::Scene s{l.t,l.c,body,l.fine,l.t.state.ground.gravityG,l.t.craft()}; bool can=am::detail::can(s,kind,what,gate,runs.first<kNever); for (const auto& g:gates) can=can || am::detail::can(s,kind,what,am::detail::cell(s,am::Gate(g.second.first)),false); const auto& why=can ? kUntried : kLacking; f.whyRu=why.ru; f.whyEn=why.en; found.push_back(std::move(f)); }
    for (auto& f:found) out.push_back(std::move(f));
}
} // namespace detail

/// In the order in which they came; what never came stands last, with the reason. hands: whose; without them there are no tools and machines in it, and it takes a hundredth of a second instead of half a second.
inline std::vector<Found> of(const choice::Home& home, const choice::Story& story, std::uint64_t seed, const goods::Frame* hands=nullptr) {
    std::vector<Found> out; std::vector<std::pair<double,std::pair<int,std::string>>> led; if (story.years.empty()) return out; const double from=story.years.front().year; ph::Life life; life.s=ph::stateOf(home,seed); detail::Had had; had.turn.fill(kNever); had.body.fill(kNever); std::map<int,bool> built; std::size_t met=0, next=0; ph::Lore knew=life.s.known;
    const auto nature=[&](ph::Turn t, double year) { Found f; f.id=idOf(t); f.kind="nature"; f.year=year; const auto name=ph::lawSaid(t,home.ground.under); f.ru=name.ru; f.en=name.en; return f; };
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
            Found f; f.id=idOfThing(c.what.key()); f.kind=c.what.kind==Kind::Power ? "force" : c.what.kind==Kind::Food ? "food" : c.what.kind==Kind::Rise ? "way" : "home"; f.year=y.year; f.ru=brief(choice::told(story,c.what.key(),true),true); f.en=brief(choice::told(story,c.what.key(),false),false);
            const auto need=[&](const std::string& id, double since) { if (since<kNever && std::find(f.needs.begin(),f.needs.end(),id)==f.needs.end()) f.needs.push_back(id); }; const auto body=[&](int b) { if (b>=0) need(idOf(ph::Body(b)),had.body[std::size_t(b)]); };
            if (c.what.kind==Kind::Power) led.push_back({y.year,{int(c.what.own),f.id}}); if (c.what.own && c.what.kind==Kind::Power) { for (const auto& n:ph::nets(life.s)) if (n.id()==int(c.what.own)) { for (const auto& q:n.before) { if (q.turn>=0 && q.turn!=int(ph::Turn::Cool)) need(idOf(ph::Turn(q.turn)),had.turn[std::size_t(q.turn)]); body(q.body); } body(int(n.line)); f.howRu=ph::told(n,true); f.howEn=ph::told(n,false); f.ru=brief(f.howRu,true); f.en=brief(f.howEn,false); break; } }
            else if (c.what.kind!=Kind::Food) body(int(detail::bodyOf(c.what.stuff)));
            for (const auto& q:c.others) if (q.key!=c.what.key()) { f.overRu=brief(choice::told(story,q.key,true),true); f.overEn=brief(choice::told(story,q.key,false),false); if (f.overRu!=f.ru) break; f.overRu.clear(); f.overEn.clear(); }
            out.push_back(std::move(f));
        }
    }
    if (hands) detail::made(out,home,story,seed,*hands,had,led);
    const auto& end=life.s; const ph::detail::Shop shop(end); const auto never=[&](Found f, Said why) { f.whyRu=why.ru; f.whyEn=why.en; out.push_back(std::move(f)); };
    for (int i=0;i<ph::kTurns;++i) { const auto k=std::size_t(i); if (!end.known[k]) never(nature(ph::Turn(i),kNever),ph::shows(end,shop,ph::Turn(i))<=0 ? kUnseen : end.craft<life.asks[k] ? kUnfelt : kSoon); }
    for (int i=0;i<ph::kBodies;++i) if (had.body[std::size_t(i)]>=kNever) { const auto& b=ph::kBody[std::size_t(i)]; const auto k=ph::Body(i); const double ore=k==ph::Body::Iron ? end.ironWork : k==ph::Body::Light ? end.lightWork : k==ph::Body::Copper ? end.copperWork : -1, grows=k==ph::Body::Living ? end.ground.grow : k==ph::Body::Thread || k==ph::Body::Film || k==ph::Body::Carbon ? std::sqrt(end.ground.grow) : 1;
        never(stuff(k,kNever),weigh::kNoSaid[std::size_t(ore==0 || grows<.05 ? weigh::No::Absent : shop.hotK<b.heatK ? weigh::No::Heat : weigh::No::Learn)]); }
    std::stable_sort(out.begin(),out.end(),[](const Found& a, const Found& b) { return a.year<b.year; }); return out;
}
} // namespace aiverse::genesis::discoveries
