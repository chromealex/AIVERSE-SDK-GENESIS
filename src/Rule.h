#pragma once
// GENESIS, who answers for a killing: the kin with a life, the kin with a payment, or a ruler. Nothing but numbers of the people go in, so that both a history (Among.h) and a town (Laws.h) can ask. docs/civic.md
//
//   ruler     whoever is stronger decides: the men a deputy of his has against the grown men of a kindred. What he keeps them on is what he can see in barns, unless he has letters.
//   payment   a feud costs the kin of the killer a life of theirs. They pay rather, if they have it; and the others take it if it is worth what the dead would have given them.
// No dice, no engine, no files. Marked GIVEN: docs/given.md.
#include "Barter.h"
#include <algorithm>

namespace aiverse::genesis::laws {
struct Told { const char *ru, *en; };
enum class Does : std::uint8_t { Life, Pays, Rules }; inline constexpr std::array<Told,3> kDoesSaid{{{"жизнь за жизнь","a life for a life"},{"выкуп роду убитого","a payment to the kin of the dead"},{"судит и карает правитель","a ruler judges and punishes"}}};
/// folk: heads on a square kilometre; km2: of the land that one ruler rules; stored: share of the year lived out of barns; herds: share of the food that comes from beasts of their own; watered: share of the land that water is led to; deals: share of their stuffs that strangers bring; lives: years left to a grown one.
struct People { double folk=1, km2=1e4, hand=1.4, stored=0, herds=0, watered=0, deals=0, knows=149, left=25; bool words=false, fields=false, home=true; };

// GIVEN(laws): of what kin own a quarter can be asked of them for one of theirs; things last five years, a quarter of the free work and half of that goes into such as can be handed over (Among.h: kFinds, kLasts); a tenth of a herd is eaten in a year, so it is worth ten years of its food; of four thousand one is killed in a quarrel in a year (Among.h), and a deputy sits ten days over each.
inline constexpr double kShare=.25, kLasts=5, kFinds=.25, kEaten=.1, kOrder=.003, kStore=120./365, kKilled=2.5e-4, kSits=10;
inline double idle(const People& p) { return std::max(1-.9/p.hand,.02); }
inline double dayKm(const People& p) { return .5*barter::kOwnKmDay*barter::pow(std::max(p.hand,1.),.4); }
/// Heads within a day's march, of one ruler.
inline double near(const People& p) { const double d=dayKm(p); return p.folk*std::min(p.km2,3.1416*d*d); }
/// How far a ruler's word holds against a kindred: 1, he is as strong as they are. He need not be so everywhere at once: a deputy goes where somebody was killed, and may have as wide a country as he can still ride to every killing in it.
inline double ruled(const People& p) {
    if (!p.home || p.folk<=0) return 0; const double men=p.folk*idle(p)*kOrder*(p.words ? 1 : std::min(1.,p.stored/kStore)/3), kin=std::min(p.knows,near(p))*.25; double wide=std::min(p.km2,100.);
    while (wide<p.km2 && p.folk*wide*1.2*kKilled*(2*std::sqrt(wide*1.2)/dayKm(p)+kSits)<365) wide*=1.2; 
    return men*std::min(wide,p.km2)/std::max(kin,1e-9);
}
/// Years of work a head owns that can be handed over.
inline double owns(const People& p) { return kFinds*barter::kWants*kLasts*idle(p)+p.stored/p.hand+p.herds/kEaten/p.hand; }
struct Blood { Does does=Does::Life; double ruled=0, asks=0, has=0; Told why{"",""}; };
inline Blood blood(const People& p) {
    Blood b; b.ruled=ruled(p); b.asks=p.left*idle(p); b.has=std::min(p.knows,near(p))*owns(p)*kShare; b.does=b.ruled>=1 ? Does::Rules : b.has>=b.asks ? Does::Pays : Does::Life;
    b.why=b.does==Does::Rules ? Told{"у правителя под рукой больше людей, чем у любого рода","a ruler has more men at hand than any kindred"} : b.does==Does::Pays ? Told{"правитель до родов не дотягивается, а роду есть чем откупиться","no ruler reaches the kindreds, and they have enough to pay with"} : Told{"карать некому, а откупиться нечем","nobody is there to punish, and there is nothing to pay with"}; return b;
}
} // namespace aiverse::genesis::laws
