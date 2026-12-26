#pragma once
// GENESIS, how a people weighs one thing against another: the common ground of whoever thinks up things to build (houses, ways of getting force, ships,
// collectors round the star). Each of them makes Options out of its own parts; here they are put on one scale, and the best is taken, or nothing.
//
// One unit for all: `work`, what one grown one does with bare hands in a year. Costs are work once, use is work a year. Ease (does it fit the body and the
// senses) and charm (do they like the look, the sound, the smell) come as plain marks from 0 to 1 and are turned into work here, by what a people has to spare
// and by how much it cares. So the poor build what is of use, the rich what is also pleasant, and those with charm 0 never pay for looks.
//
//   weigh::Purse purse;                      // Choice.h fills it for any year: purse(story,year,folk)
//   std::vector<weigh::Option> all;          // of one kind, for one unit (a house, a watt, one fed); also "nothing", with cost 0 and no use
//   const auto p=weigh::pick(all,purse);     // p.best, p.order, p.worth[i]: use, ease, charm and cost apart, all in work a year
//
// Who fills what: parts, cost, lasts, use, no and why: whoever thought the thing up. ease: src/Ease.h. charm: src/Taste.h. No engine, no files, no chance.
#include "Bonds.h"
#include "Craftwork.h"
#include "DetMath.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace aiverse::genesis::weigh {
using nation::Said;

/// What a people can do; a level takes 2.6 times the work of the one before (Choice.h, learning).
// Each is a scale of something that can be measured (Reach.h); what level a thing asks for is counted from the thing.
enum class Skill : std::uint8_t { Heat, Fine, Living, Spin, Reckon, Sky }; inline constexpr int kSkills=6;
inline constexpr std::array<Said,kSkills> kSkillSaid{{{"жар","heat"},{"точность","fineness"},{"живое","living things"},{"нить","thread"},{"счёт","reckoning"},{"небо","the sky"}}};

enum class Stuff : std::uint8_t { Earth, Living, Thread, Iron, Glass, Light, Carbon }; inline constexpr int kStuffs=7;
/// heatK: to make it; work: for a kilogram in the thing, by hand, when they first can; strong: Pa in pull, for Earth in pressure; hotK: it bears; shines: throws light back; leads: a current; level: of `skill`, from which they have it.
struct Matter { Said name; double heatK, work, joule, strong, dense, hotK; bool shines, leads; Skill skill; int level; double lasts; };
/// What they are held by gives strength, heat, force and level (Bonds.h). What is left here is the look of a thing, what a hand takes for it and how long it serves: estimates of hours and years. Living tissue that grows into a shape is asked of breeders: level 3, an estimate too.
inline const std::array<Matter,kStuffs> kMatter=[] {
    std::array<Matter,kStuffs> o{{
        {{"земли и камня","earth and stone"},0,.0004,0,0,0,0,false,false,Skill::Fine,0,60},
        {{"живой ткани","living tissue"},0,.002,0,0,0,0,false,true,Skill::Living,3,20},
        {{"нити и плёнки","thread and film"},0,.006,0,0,0,0,false,false,Skill::Spin,0,15},
        {{"железа","iron"},0,.006,0,0,0,0,true,true,Skill::Heat,0,40},
        {{"стекла","glass"},0,.005,0,0,0,0,true,false,Skill::Heat,0,40},
        {{"лёгкого металла","light metal"},0,.008,0,0,0,0,true,true,Skill::Heat,0,40},
        {{"угольной нити","carbon thread"},0,.03,0,0,0,0,false,true,Skill::Spin,0,50}}};
    for (std::size_t i=0;i<o.size();++i) { const auto& b=bonds::kBond[i]; auto& m=o[i]; m.heatK=b.current ? 1200 : b.winK; m.joule=bonds::force(b); m.strong=bonds::strong(b); m.dense=b.dense; m.hotK=bonds::bears(b); if (m.skill==Skill::Heat || m.skill==Skill::Spin) m.level=bonds::level(b); }
    return o; }();

/// Why a thing cannot be. Learn: not yet, they do not know enough; Way: they cannot get there yet. What learning can mend is Learn or Way, all others are for good.
enum class No : std::uint8_t { None, Learn, Way, Absent, Heat, Weak, Dull, Melts, Source, Senseless, Air, Full }; inline constexpr int kNos=12;
inline constexpr std::array<Said,kNos> kNoSaid{{{"можно","can be"},{"пока не умеют","not known yet"},{"туда ещё не добраться","no way there yet"},{"нет такого вещества","no such stuff there"},{"не хватает жара","no heat to make it"},{"вещество слишком слабое","the stuff is too weak"},{"не отражает и не проводит","neither mirrors nor leads"},{"не выдержит жара","does not bear the heat"},{"нет такой силы на планете","no such force there"},{"не имеет смысла","makes no sense"},{"не позволяет воздух","the air does not allow it"},{"место исчерпано","all of it is used"}}};

/// What a people has and wants in a year. Everything is for one head.
struct Purse {
    double year=0, people=0, watts=0;       // watts: that serve one
    double spare=.1;                        // work a year left when he has eaten; bare hands give .1, a rich people hundreds
    double hand=1;                          // how much one does in a year against bare hands
    double patience=23;                     // years in which a thing must give its work back
    double ease=.25, charm=.1;              // what of the spare one would give for a thing that fits altogether; that is altogether lovely. charm 0: they see no beauty
    double jouleWork=0;                     // work for a joule
    double asks=1;                          // how many times more is found by those who look for it on purpose than by the few who always did (Choice.h, schools)
    std::array<double,kStuffs> kg{};        // work for a kilogram now; 0: they cannot have it
    std::array<double,kSkills> skill{};
    bool has(Stuff s) const { return kg[std::size_t(s)]>0; }
};
struct Reason { Said name{"",""}; double value=0; const char* unit=""; };     // a number behind the choice, for a page: {"тень","shade"}, 9, "K"
/// One thing that could be. Everything for one unit.
struct Option {
    std::uint32_t id=0; std::string ru, en;           // id: the parts it is put together of, as its maker numbers them; the same parts, the same id
    No no=No::None; std::array<std::int8_t,kSkills> asks{};        // what it asks to know
    double heads=1;                         // how many one unit serves
    double cost=0, joule=0, keep=0, lasts=30;         // work once; force once, J; work a year to keep it; years
    std::array<double,kStuffs> kg{};        // of what: this is counted on top of cost, at the prices of the year
    double use=0;                           // what it saves or gives, work a year for all it serves together
    double ease=0, charm=0;                 // 0..1; "nothing" has marks too: how pleasant it is without
    std::vector<Reason> why;
};
/// Work a year for all heads it serves. net: what is left; pays: share of its cost that comes back in a year.
struct Worth { double use=0, ease=0, charm=0, cost=0, once=0, net=0, pays=0; };
inline Worth worth(const Option& o, const Purse& p) {
    Worth w; w.once=o.cost+o.joule*p.jouleWork; for (int i=0;i<kStuffs;++i) w.once+=o.kg[std::size_t(i)]*p.kg[std::size_t(i)];
    w.use=o.use; w.ease=p.ease*p.spare*std::clamp(o.ease,0.,1.)*o.heads; w.charm=p.charm*p.spare*std::clamp(o.charm,0.,1.)*o.heads;
    // The work is given back within their patience, and the thing is made anew when it has worn out.
    w.cost=w.once*(1/std::max(o.lasts,.1)+1/std::max(p.patience,.1))+o.keep; w.net=w.use+w.ease+w.charm-w.cost; w.pays=w.once>0 ? (w.use+w.ease+w.charm-o.keep)/w.once-1/std::max(o.lasts,.1) : 0; return w;
}
/// Can they make it this year? Skill and stuff only; the rest is the maker's.
inline No able(const Option& o, const Purse& p) {
    if (o.no!=No::None) return o.no; for (int i=0;i<kSkills;++i) if (o.asks[std::size_t(i)]>p.skill[std::size_t(i)]+1e-9) return No::Learn; for (int i=0;i<kStuffs;++i) if (o.kg[std::size_t(i)]>0 && p.kg[std::size_t(i)]<=0) return No::Learn; return No::None;
}
/// One of many is taken, the others are left: a family lives in one house. best -1: none can be. Near ties fall to the first, so give them in a fixed order.
struct Picked { int best=-1; std::vector<Worth> worth; std::vector<No> no; std::vector<int> order; };     // order: those that can be, best first
inline Picked pick(const std::vector<Option>& all, const Purse& p) {
    Picked r; for (std::size_t i=0;i<all.size();++i) { r.worth.push_back(weigh::worth(all[i],p)); r.no.push_back(able(all[i],p)); if (r.no.back()==No::None) r.order.push_back(int(i)); }
    std::stable_sort(r.order.begin(),r.order.end(),[&](int a, int b) { return r.worth[std::size_t(a)].net>r.worth[std::size_t(b)].net; }); if (!r.order.empty()) { const double top=r.worth[std::size_t(r.order[0])].net, near=std::max(top,-top)*1e-9; r.best=r.order[0]; for (const int i:r.order) if (r.worth[std::size_t(i)].net>=top-near) r.best=std::min(r.best,i); } return r;
}
/// What decided between the taken one and another: 0 use, 1 ease, 2 charm, 3 cost.
inline int decided(const Worth& taken, const Worth& other) { const double d[]{taken.use-other.use,taken.ease-other.ease,taken.charm-other.charm,other.cost-taken.cost}; int b=0; for (int i=1;i<4;++i) if (d[i]>d[b]) b=i; return b; }
inline constexpr std::array<Said,4> kDecidedSaid{{{"польза","use"},{"удобство","ease"},{"красота","charm"},{"цена","cost"}}};
} // namespace aiverse::genesis::weigh
