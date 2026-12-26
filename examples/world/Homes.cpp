// The houses of a people, looked for on the computer of whoever flies there: the searches of src/Shells.h and, where no skin stands, of src/Frames.h in a worker of the page (homes-worker.js), a few trials at a time.
// A module of its own, so that the workers of the ground stay free. Nothing here knows the scene: a house goes out as the bytes of src/Mass.h, and behind them those of src/Raised.h where it was raised out of poles and sheets.
#include "DwellBody.h"
#include "ShelterSite.h"
#include "AbodeMass.h"
#include "Cells.h"
#include "Frames.h"
#include "Means.h"
#include "Own.h"
#include "Pieces.h"
#include "SkinsCast.h"
#include <emscripten.h>
#include <memory>

using namespace aiverse::genesis; namespace gw=genesis::world;
namespace {
struct People { std::string text, who; double to=0; std::uint64_t fate=0; gw::ShelterSite at; std::unique_ptr<means::People> all; }; std::unique_ptr<People> people; std::string name;
cells::Site site; cells::Hands hands; int asked=0; std::unique_ptr<frames::Life> raising; std::vector<std::uint8_t> bytes; std::uint64_t luck=0; bool over=false;
/// A house of one skin: looked for in rough cells, then what has no reason goes, then it is asked again in cells half as wide. Of all that look different one is taken by luck, so that a settlement is not five times the best of them.
struct Skin { std::unique_ptr<shells::Finder> find; bool spares=false; int most=0; std::vector<shells::Kept> all; std::size_t next=0; shells::Fine fine; bool stands=false; double torn=2, kept=0; std::vector<std::uint8_t> file; int others=0; } skin;
constexpr int kTrials=700;
constexpr std::size_t kTries=6; constexpr double kTorn=.01;      // so many of what was found are looked at again, until one has a whole skin
constexpr double kNet=8e5;      // points of the net its skin is caught in
constexpr double kWorth=.5, kLeast=.15;      // shares of the best: good enough to be somebody's house; taken where nothing better can be shown whole
// GIVEN(homes-others): the same house for half as many and for nearly twice as many; how large the families of a village are comes out of who trusts whom with a roof (Hollows.h).
constexpr double kOthers[]{.5,1.8}; constexpr int kFits=60;      // changes tried until it suits them
void drop() { skin={}; raising.reset(); }
/// A rim like that of a plate, wider than the net can show whole: such a house is taken only where there is no other.
bool keen(const shells::Plan& p) { for (const auto& q:p.shoots) { const double step=q.longM/(shells::kRings-1); for (std::size_t i=1;i+1<shells::kRings;++i) if (const double w=q.wide[i], a=w-std::max(q.wide[i-1],0.), b=w-std::max(q.wide[i+1],0.); a>0 && b>0 && a+b>4.5*step) return true; } return false; }
/// What the house looked for so far has its walls of, is what everybody there builds of. One try in two goes on without it: there is a house of what else the place gives, if that pays at all. true: it looks anew.
bool other() {
    if (!skin.spares) return false; skin.spares=false; if (skin.all.empty()) return false; const auto& s=skin.find->site; const int m=skin.all.front().plan.shoots.front().stuff; if (!m) return false; std::vector<int> without; for (int i=1;i<=cells::plain(s.have);++i) if (shells::alike(s,i,m)) without.push_back(i); if (shells::limits(s,without).solid.empty()) return false;
    skin.all.clear(); const shells::Site own_=s; skin.find=std::make_unique<shells::Finder>(own_,shells::block(own_),own::seed(luck,"else",own::Of::houses),skin.most,without); return true;
}
/// So many trials more, or one of the long steps after them; true at the end, with or without a house.
bool shaped(int n) {
    if (skin.stands) return true; if (skin.find && skin.all.empty()) { if (!skin.find->step(n)) return false; skin.all=skin.find->found(kLeast); if (other()) return false; if (skin.all.empty()) return true; auto& all=skin.all; const double best=all.front().worth; const auto good=std::stable_partition(all.begin(),all.end(),[&](const shells::Kept& k) { return !keen(k.plan) && k.worth>=kWorth*best; }); std::stable_partition(good,all.end(),[](const shells::Kept& k) { return !keen(k.plan); }); if (good!=all.begin()) std::rotate(all.begin(),all.begin()+std::ptrdiff_t((luck>>7)%std::uint64_t(good-all.begin())),good); return false; }
    if (skin.next>=std::min(skin.all.size(),kTries)) { skin.stands=skin.torn<=1; return true; } const auto k=shells::plain(*skin.find,std::move(skin.all[skin.next++])); if (k.verdict.over>0 || k.verdict.loose>0 || k.worth<=0 || !shells::closer(skin.find->site,k,skin.fine)) return false;
    const shells::Form f(skin.fine.site,skin.fine.kept.plan); const auto& b=f.box; const double room=(b[3]-b[0]+.4)*(b[4]-b[1]+.4)*(b[5]+.8); const double cell=std::max(std::clamp(.045*site.body.heightM,.045,.1),std::cbrt(room/kNet)); const skins::Sealed whole(f,cell); auto up=skins::raised(f,whole,cell); const double torn=skins::torn(whole,up,cell); if (torn<skin.torn) { skin.torn=torn; skin.kept=skin.fine.kept.worth; skin.file.clear(); up.skin=gw::abode::slim(up.skin,28000,.008); auto earth=skins::ground(b,std::uint32_t(luck)); skins::laid(earth,f); earth.write(skin.file); up.write(skin.file); }
    return skin.stands=torn<kTorn || skin.next>=std::min(skin.all.size(),kTries);
}
/// A house to look at while the search goes on: the best that stands by now, as it was weighed, in rough cells. That is all that is rough about it: a coarser net would show it torn, and to ask it again in fine cells takes ten times as long as its skin.
/// The search does not hear of it, so what it comes to stays the same to the last byte. false: nothing stands yet, or it cannot be shown whole.
constexpr double kRough=.2;      // so much of its skin may lie off: rims and folds are smoothed out later, and nobody looks at it for long
bool rough() {
    if (!skin.find || !skin.all.empty() || skin.stands) return false; const auto& f=*skin.find; std::vector<const shells::Finder::One*> best; for (const auto& q:f.good) if (q && !keen(q->kept.plan)) best.push_back(q.get()); std::stable_sort(best.begin(),best.end(),[](auto a, auto b) { return a->mark>b->mark; }); if (best.size()>3) best.resize(3);
    for (const auto* q:best) { const shells::Form form(f.site,q->kept.plan); const auto& b=form.box; const double room=(b[3]-b[0]+.4)*(b[4]-b[1]+.4)*(b[5]+.8), cell=std::max(std::clamp(.045*site.body.heightM,.045,.1),std::cbrt(room/kNet)); const skins::Sealed whole(form,cell); auto up=skins::raised(form,whole,cell); if (skins::torn(whole,up,cell)>=kRough) continue;
        up.skin=gw::abode::slim(up.skin,28000,.008); auto earth=skins::ground(b,std::uint32_t(luck)); skins::laid(earth,form); bytes.clear(); earth.write(bytes); up.write(bytes); return true; }
    return false;
}
/// Their neighbours have seen it and build it for a smaller or a larger family: as wide as these need at first, then changed while that pays, and asked in fine cells like the first. true: all are done.
bool others() {
    if (skin.others>=int(std::size(kOthers))) return true; const double more=kOthers[skin.others++]; shells::Site s=skin.find->site; const int was=s.people; s.people=std::max(1,int(std::lround(was*more))); if (s.people==was) return false; const double e=std::sqrt(double(s.people)/was);
    shells::Finder f(s,shells::block(s),luck+std::uint64_t(skin.others)*7919,kFits); shells::Kept best; best.plan=skin.fine.kept.plan; for (auto& q:best.plan.shoots) { if (q.on<0) { q.x*=e; q.y*=e; } for (auto& w:q.wide) if (w>0) w*=e; q.longM*=std::sqrt(e); } shells::obey(s,best.plan); best.block=shells::laid(s,f.bare,best.plan); { shells::Fields g; f.weigh(best,g,60,true); }
    const auto mark=[](const shells::Kept& k) { return k.worth-std::fabs(k.worth)*(k.verdict.over+.5*k.verdict.loose)-(k.verdict.over>0)*1e3; }; for (int i=0;i<kFits;++i) { shells::Kept t; t.plan=f.changed(best.plan); if (t.plan.shoots.empty()) continue; t.block=shells::laid(s,f.bare,t.plan); if (t.block.s==best.block.s) continue; shells::Fields g; f.weigh(t,g,60,true); if (mark(t)>mark(best)) best=std::move(t); }
    shells::Fine fine; if (best.verdict.over>0 || best.verdict.loose>0 || best.worth<=0 || keen(best.plan) || !shells::closer(s,best,fine)) return false; const shells::Form form(fine.site,fine.kept.plan); const auto& b=form.box; const double room=(b[3]-b[0]+.4)*(b[4]-b[1]+.4)*(b[5]+.8), cell=std::max(std::clamp(.045*site.body.heightM,.045,.1),std::cbrt(room/kNet)); const skins::Sealed whole(form,cell); auto up=skins::raised(form,whole,cell); if (skins::torn(whole,up,cell)>=kTorn) return false;
    up.skin=gw::abode::slim(up.skin,16000,.01); auto earth=skins::ground(b,std::uint32_t(luck)+std::uint32_t(skin.others)); skins::laid(earth,form); earth.write(skin.file); up.write(skin.file); return false;
}
}
extern "C" {
/// The same name as homes_people() gives, and nothing that is being looked for is disturbed.
EMSCRIPTEN_KEEPALIVE const char* homes_name(const char* numbers, const char* who) {
    static std::string o; const std::string text(numbers); const auto of=[&](const gw::ShelterSite& at) { o=at.present ? own::key(at.seed,who) : ""; }; if (people && people->text==text) of(people->at); else of(gw::shelterSite(text)); return o.c_str();
}
/// numbers: the JSON of the planet; who: a visitor (Own.h), whose people have bodies and a history of their own: the houses are for these. Under what name a page keeps the houses of their people; empty: nobody lives there.
EMSCRIPTEN_KEEPALIVE const char* homes_people(const char* numbers, const char* who) {
    const std::string text(numbers); drop(); if (!people || people->text!=text || people->who!=who) { people.reset(); auto p=std::make_unique<People>(); p->text=text; p->who=who; auto& at=p->at=gw::shelterSite(text); p->fate=p->who.empty() ? at.seed : own::seed(at.seed,p->who,own::Of::history); if (at.present && !p->who.empty() && at.life.who.empty()) if (const auto b=gw::dwellWho(at,p->who); b.present) gw::dwellBody(at,b.kg,b.heightM); people=std::move(p); } name=people->at.present ? own::key(people->at.seed,who) : ""; return name.c_str();
}
/// A try of their own at a house of that year, after homes_people(). Each has luck of its own, stirred: seek::Race steps its dozen beginnings evenly, and tries set apart by the same step would share eleven of them and come to one house. Skins and poles are both weighed by cells::judge() in hours a year. trials: 0 as many as it takes. Seconds for the first year of a people, then none. Returns for how many a house is.
EMSCRIPTEN_KEEPALIVE int homes_begin(const char* who, double year, int attempt, int trials) {
    if (!people || !people->at.present) return 0; const auto& at=people->at; if (!people->all || people->to<year) { people->to=std::max(year,300.); people->all=std::make_unique<means::People>(gw::shelterHome(at),people->fate,at.folk,people->to); }
    const auto m=people->all->at(year); site=cells::Site{}; site.place=at.place; site.body=at.body; site.time=m.time; site.light=at.work.ground.flux; site.eyes=at.folk.bigEyes*(at.folk.day ? 1 : 3); site.people=std::min(at.folk.band,30); site.have=cells::stuffs(m.hands,site.body.heightM/4.5,site.time.fuelHours,site.soil,site.place.rainMm); pieces::lay(site,m.hands,site.body.heightM/4.5);
    // Skins are also made of what comes about there by itself: grown, bound, frozen, laid down in the sea, spun.
    over=false; luck=own::seed(own::seed(at.seed,who,own::Of::houses),std::to_string(attempt),own::Of::houses); drop(); hands=m.hands; asked=trials; const auto s=shells::site(site,bred::Nature::of(site,at.work.ground,m.hands)); skin.most=trials>0 ? trials : kTrials; skin.spares=attempt%2==1; skin.find=std::make_unique<shells::Finder>(s,shells::block(s),luck,skin.most); return site.people;
}
/// So many trials more; 1 when nothing better will come.
EMSCRIPTEN_KEEPALIVE int homes_step(int n) {
    if (raising) return over=raising->step(n); if (!skin.find) return over=true; if (!shaped(n)) return 0; if (skin.stands) return over=others(); raising=std::make_unique<frames::Life>(site,hands,luck,asked>0 ? asked : 4000); return 0;
}
/// While they still look: the best that stands by now, in rough lines. Returns how many bytes lie at homes_bytes(), 0: none yet. A second or two; what is found in the end does not depend on whether anybody asked.
EMSCRIPTEN_KEEPALIVE int homes_rough() { return rough() ? int(bytes.size()) : 0; }
/// Hours of labour a year that the best so far saves all of them; 0: nothing that stands yet, or poles that are not cut to measure before the end.
EMSCRIPTEN_KEEPALIVE double homes_found() { return !over ? 0 : raising ? std::max(0.,raising->kept().verdict.net) : skin.stands ? skin.kept : 0; }
/// The best so far; without one the bare block, which tells how much ground it will take. Returns how many bytes lie at homes_bytes().
EMSCRIPTEN_KEEPALIVE int homes_take() {
    bytes.clear(); if (!skin.find && !skin.stands && !raising) return 0; if (!(homes_found()>0)) { const auto b=cells::ground(site,22); gw::mass::Mass m; m.seed=std::uint32_t(luck); const double w=b.nx*b.c; m.make(w,-w/2,-w/2,0,1,1,1); m.write(bytes); }
    else if (raising) { frames::dug(raising->kept(),std::uint32_t(luck)).write(bytes); frames::raised(raising->yard(),raising->kept()).write(bytes); }
    else bytes=skin.file;
    return int(bytes.size());
}
EMSCRIPTEN_KEEPALIVE const std::uint8_t* homes_bytes() { return bytes.data(); }
}
int main() { return 0; }
