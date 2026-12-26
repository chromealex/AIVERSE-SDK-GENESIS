#pragma once
// GENESIS, what a people does about harm, and why: who answers for a killing, which other laws it needs, and how many villages have to stand together. No code of laws is written here. docs/civic.md
//
//   laws::People p; p.folk=33; p.km2=1.3e5; ...;   const auto b=laws::blood(p);   b.does: a life for a life, a payment, or a ruler punishes;  b.why
//   for (const auto& l:laws::laws(p)) ...      l.name, l.why, l.saves: hours a head a year        const auto a=laws::allies(got,camp);   how many villages it takes that one band does not dare
//
//   blood     Rule.h: who is stronger, the ruler or the kindred, and who can pay.
//   others    a law is there when what it saves is worth more than judging by it.
// No dice, no engine, no files. Marked GIVEN: docs/given.md.
#include "Civic.h"
#include "Rule.h"
#include <algorithm>

namespace aiverse::genesis::laws {
using civic::Said;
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
