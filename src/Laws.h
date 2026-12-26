#pragma once
// GENESIS, what a people does about harm, and why: who answers for a killing, which other laws it needs, and how many villages have to stand together. No code of laws is written here. docs/civic.md
//
//   laws::People p; p.folk=33; p.km2=1.3e5; ...;   const auto b=laws::blood(p);   b.does: a life for a life, a payment, or a ruler punishes;  b.why
//   for (const auto& l:laws::laws(p)) ...      l.name, l.why, l.saves: hours a head a year        const auto a=laws::allies(got,camp);   how many villages it takes that one band does not dare
//
//   ruler     whoever is stronger decides: the men he can keep within a day's march against the grown men of a kindred. What he keeps them on is what he can see in barns (Among.h).
//   payment   a feud costs the kin of the killer a life of theirs. They pay rather, if they have it; and the others take it if it is worth what the dead would have given them.
//   others    a law is there when what it saves is worth more than judging by it.
// No dice, no engine, no files. Marked GIVEN: docs/given.md.
#include "Civic.h"
#include <algorithm>

namespace aiverse::genesis::laws {
using civic::Said;
enum class Does : std::uint8_t { Life, Pays, Rules }; inline constexpr std::array<Said,3> kDoesSaid{{{"жизнь за жизнь","a life for a life"},{"выкуп роду убитого","a payment to the kin of the dead"},{"судит и карает правитель","a ruler judges and punishes"}}};
/// folk: heads on a square kilometre; km2: of the land that one ruler rules; stored: share of the year lived out of barns; herds: share of the food that comes from beasts of their own; watered: share of the land that water is led to; deals: share of their stuffs that strangers bring; lives: years left to a grown one.
struct People { double folk=1, km2=1e4, hand=1.4, stored=0, herds=0, watered=0, deals=0, knows=149, left=25; bool words=false, fields=false, home=true; };

// GIVEN(laws): of what kin own a quarter can be asked of them for one of theirs; things last five years, a quarter of the free work and half of that goes into such as can be handed over (Among.h: kFinds, kLasts); a tenth of a herd is eaten in a year, so it is worth ten years of its food.
inline constexpr double kShare=.25, kLasts=5, kFinds=.25, kEaten=.1, kOrder=.003, kStore=120./365;
inline double idle(const People& p) { return std::max(1-.9/p.hand,.02); }
inline double dayKm(const People& p) { return .5*barter::kOwnKmDay*barter::pow(std::max(p.hand,1.),.4); }
/// Heads within a day's march, of one ruler.
inline double near(const People& p) { const double d=dayKm(p); return p.folk*std::min(p.km2,3.1416*d*d); }
/// How far a ruler's word holds against a kindred: 1, he is as strong as they are.
inline double ruled(const People& p) { return p.home ? near(p)*idle(p)*kOrder*(p.words ? 1 : std::min(1.,p.stored/kStore)/3)/(std::min(p.knows,near(p))*.25) : 0; }
/// Years of work a head owns that can be handed over.
inline double owns(const People& p) { return kFinds*barter::kWants*kLasts*idle(p)+p.stored/p.hand+p.herds/kEaten/p.hand; }
struct Blood { Does does=Does::Life; double ruled=0, asks=0, has=0; Said why{"",""}; };
inline Blood blood(const People& p) {
    Blood b; b.ruled=ruled(p); b.asks=p.left*idle(p); b.has=std::min(p.knows,near(p))*owns(p)*kShare; b.does=b.ruled>=1 ? Does::Rules : b.has>=b.asks ? Does::Pays : Does::Life;
    b.why=b.does==Does::Rules ? Said{"у правителя под рукой больше людей, чем у любого рода","a ruler has more men at hand than any kindred"} : b.does==Does::Pays ? Said{"правитель до родов не дотягивается, а роду есть чем откупиться","no ruler reaches the kindreds, and they have enough to pay with"} : Said{"карать некому, а откупиться нечем","nobody is there to punish, and there is nothing to pay with"}; return b;
}
struct Law { Said name{"",""}, why{"",""}; double saves=0; };      // saves: hours a head a year
// GIVEN(laws-harm): where nobody sees to it a sixteenth is lost of what is shared or promised, as in Civic.h, and a fiftieth of what one owns is stolen in a year; a law that saves less than an hour a head is not worth keeping in mind.
inline std::vector<Law> laws(const People& p) {
    constexpr double kLost=1./16, kStolen=1./50, kWorth=1; std::vector<Law> o; const double strange=std::max(0.,1-p.knows/std::max(near(p),1.)), food=civic::kHours*(1-idle(p)), free=civic::kHours*idle(p), crowd=std::min(1.,near(p)/(p.knows*20)); const auto add=[&](Said name, double saves, Said why) { if (saves>=kWorth) o.push_back({name,why,saves}); };
    add({"чья очередь на воду","whose turn it is at the water"},p.watered>0 ? food*std::min(p.watered*20,1.)*kLost : 0,{"воду из одного русла делят все, кто на нём сидит","all who live on one channel share its water"});
    add({"межи","the bounds of fields"},p.fields ? food*crowd*kLost : 0,{"земли на всех уже не хватает, чтобы уйти на другую","there is no longer land enough to go elsewhere"});
    add({"чей скот","whose beast it is"},food*p.herds*kLost,{"стадо уводят за одну ночь, а кормит оно годами","a herd is driven off in a night and feeds for years"});
    add({"кража","theft"},owns(p)*civic::kHours*kStolen*strange,{"есть что украсть и есть чужие, на кого не подумают","there is something to steal, and strangers nobody thinks of"});
    add({"долг и слово","debts and promises"},free*p.deals*strange*kLost*4,{"меняются с теми, кого больше не увидят","they deal with those whom they may not see again"});
    add({"гость неприкосновенен","a guest is safe"},ruled(p)<1 && p.deals>0 ? free*p.deals*kLost*2 : 0,{"за чужого некому вступиться, а без него нет обмена","nobody stands up for a stranger, and without him there is no dealing"});
    add({"подать","dues to the ruler"},ruled(p)*civic::kHours*idle(p)*civic::kCommon>=1 && ruled(p)>=.1 ? free*civic::kCommon*std::min(ruled(p),1.) : 0,{"порядок держат люди, которых надо кормить","those who keep order have to be fed"});
    std::sort(o.begin(),o.end(),[](const Law& a, const Law& b) { return a.saves>b.saves; }); return o;
}

/// How many villages have to answer a call before one band of robbers no longer thinks it wins: half of them come too late.
inline int allies(const among::Got& g, double camp, double fightM=.25) { if (g.raids<=0 || g.band<=0) return 1; int n=1; while (n<64 && strife::wins(g.band,camp*fightM*(1+.5*(n-1)))>.5) ++n; return n; }
} // namespace aiverse::genesis::laws
