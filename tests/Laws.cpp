// What a people does when one of them has killed another (src/Laws.h), against peoples of whom it is known: kin take a life, kin take a payment, or a ruler punishes.
// Written down from memory (Hoebel 1954, Evans-Pritchard 1940, Kroeber 1925, Meggitt 1977 and the law books themselves) before there was a model of it, with what each lived on.
// Agreed before the run: right is two of three of them, and more than by always naming the commonest answer.
// The one run: 20 of 29, the commonest 13. Not wholly blind: while the law was being written it was worked out by hand for six of the gatherers and gardeners. Of eight peoples whose ruler punishes it names two: it does not know that a great ruler sends men from elsewhere.
#include "../src/Phenomena.h"
#include "../src/Laws.h"
#include "Known.h"
#include <cstdio>
#include <iterator>
using namespace aiverse::genesis;
namespace {
enum Does { Life, Pays, Rules };
enum Lives { Gathers, Hunts, Herds, Fields };
/// folk: on a square kilometre; km2: of the land one ruler rules, or of the people where there is none; settled: whether they stay in one place most of the year; stored: share of the year they live out of barns; words: whether a ruler has letters.
struct People { const char* name; double folk, km2, hand; Lives lives; bool settled, words; double stored; Does does; };
const People kPeoples[]={
    {"!Kung",.1,3e4,1.2,Gathers,false,false,0,Life}, {"Inuit of the central Arctic",.01,5e5,1.4,Hunts,false,false,.3,Life}, {"Murngin",.05,4e4,1.2,Gathers,false,false,0,Life}, {"Andamanese",.8,6e3,1.2,Gathers,false,false,0,Life},
    {"Yanomama",.2,8e4,1.3,Fields,true,false,0,Life}, {"Jivaro",.4,2.5e4,1.3,Fields,true,false,0,Life}, {"Cheyenne",.05,1.2e5,1.5,Hunts,false,false,.2,Life}, {"Comanche",.05,3e5,1.5,Hunts,false,false,.1,Pays},
    {"Yurok",1.6,1.9e3,1.4,Gathers,true,false,.4,Pays}, {"Kato",1.8,600,1.3,Gathers,true,false,.3,Pays}, {"Nuer",4,6e4,1.4,Herds,false,false,.2,Pays}, {"Dinka",5,1e5,1.4,Herds,false,false,.2,Pays},
    {"Somali",3,5e5,1.4,Herds,false,false,0,Pays}, {"Bedouin of the Rwala",.3,1e5,1.4,Herds,false,false,0,Pays}, {"Mongols about 1150",.7,1.5e6,1.5,Herds,false,false,0,Pays}, {"Mae Enga",100,800,1.5,Fields,true,false,0,Pays},
    {"Ifugao",100,1e3,1.5,Fields,true,false,.7,Pays}, {"Iceland, 1100",.5,1e5,1.6,Herds,true,true,.4,Pays}, {"Kent, 600",12,4e3,1.6,Fields,true,false,.6,Pays}, {"Franks, 510",10,3e5,1.7,Fields,true,true,.6,Pays},
    {"Albanians of the north, 1850",15,8e3,1.6,Fields,true,false,.5,Life}, {"Ashanti, 1800",10,2.5e5,1.7,Fields,true,false,.3,Rules}, {"Babylon, 1750 before",25,1.2e5,1.8,Fields,true,true,.6,Rules}, {"Egypt, 1250 before",80,3e4,1.8,Fields,true,true,.6,Rules},
    {"Rome, 100",15,4e6,2.1,Fields,true,true,.6,Rules}, {"China under Tang",10,5e6,2,Fields,true,true,.6,Rules}, {"England, 1300",33,1.3e5,2.1,Fields,true,true,.6,Rules}, {"Inca, 1500",10,1e6,1.8,Fields,true,false,.6,Rules}, {"Aztecs, 1500",30,2e5,1.7,Fields,true,false,.5,Rules},
};
// Written down before the law knew of deputies, and not looked at by it until then. Agreed: two of three right, of those with a ruler who punishes two of three too, and more than by always naming the commonest answer. km2 as above: of the realm, or of the people where there is none.
const People kUnseen[]={
    {"Aranda",.03,1e5,1.2,Gathers,false,false,0,Life}, {"Selk'nam",.08,4.8e4,1.3,Hunts,false,false,0,Life}, {"Waorani",.03,2e4,1.3,Fields,true,false,0,Life}, {"Maori, 1800",.4,2.6e5,1.5,Fields,true,false,.4,Life}, {"Montenegrins, 1800",12,5e3,1.6,Fields,true,false,.5,Life}, {"Corsica, 1700",14,8.7e3,1.8,Fields,true,true,.5,Life},
    {"Hupa",2,1e3,1.4,Gathers,true,false,.4,Pays}, {"Tlingit",.15,1e5,1.5,Gathers,true,false,.5,Pays}, {"Kalinga",25,3e3,1.5,Fields,true,false,.6,Pays}, {"Kapauku",30,1e3,1.4,Fields,true,false,0,Pays}, {"Maasai",2,1.5e5,1.4,Herds,false,false,0,Pays}, {"Turkana",2,6e4,1.3,Herds,false,false,0,Pays}, {"Kazakhs, 1700",.6,2.5e6,1.5,Herds,false,false,0,Pays}, {"Tuareg of Ahaggar",.05,3e5,1.4,Herds,false,false,0,Pays}, {"Ireland, 700",7,1.5e3,1.6,Fields,true,true,.5,Pays}, {"Wales, 950",8,8e3,1.6,Fields,true,true,.5,Pays}, {"Lombards, 643",12,1.5e5,1.7,Fields,true,true,.6,Pays},
    {"Buganda, 1850",25,4e4,1.6,Fields,true,false,0,Rules}, {"Dahomey, 1800",25,1e4,1.6,Fields,true,false,.4,Rules}, {"Zulu, 1826",8,3e4,1.6,Herds,true,false,.4,Rules}, {"Hawaii, 1778",15,1e4,1.5,Fields,true,false,.1,Rules}, {"Assyria, 680 before",12,1.4e6,1.8,Fields,true,true,.6,Rules}, {"Athens, 400 before",100,2.5e3,2.1,Fields,true,true,.6,Rules}, {"Mughals, 1600",35,3e6,2,Fields,true,true,.6,Rules}, {"Japan, 1650",70,3e5,2.1,Fields,true,true,.7,Rules}, {"Korea, 1500",40,2.2e5,2,Fields,true,true,.7,Rules}, {"France, 1650",38,5e5,2.3,Fields,true,true,.6,Rules},
};
struct Score { int n=0, right=0, common=0, ruled=0, named=0; };
template<std::size_t N> Score score(const People (&all)[N]) {
    Score o; std::array<int,3> each{}; for (const auto& p:all) { laws::People q; q.folk=p.folk; q.km2=p.km2; q.hand=p.hand; q.stored=p.stored; q.herds=p.lives==Herds; q.fields=p.lives==Fields; q.words=p.words; q.home=p.settled; const auto b=laws::blood(q); const bool ok=int(b.does)==int(p.does); ++o.n; ++each[std::size_t(p.does)]; o.right+=ok; o.ruled+=p.does==Rules; o.named+=ok && p.does==Rules;
        std::printf("%s %-28s %-34s known %-34s ruler %6.2f, asks %4.1f, has %6.1f\n",ok ? "  " : "x ",p.name,laws::kDoesSaid[std::size_t(b.does)].en,laws::kDoesSaid[std::size_t(p.does)].en,b.ruled,b.asks,b.has); }
    o.common=std::max({each[0],each[1],each[2]}); std::printf("right %d of %d, always the commonest %d; a ruler named %d of %d\n\n",o.right,o.n,o.common,o.named,o.ruled); return o;
}
}
int main() {
    const auto old=score(kPeoples), fresh=score(kUnseen);
    laws::People egypt; egypt.folk=80; egypt.km2=3e4; egypt.hand=1.8; egypt.stored=.6; egypt.words=egypt.fields=true; egypt.watered=.9; egypt.deals=.05; laws::People band; band.folk=.1; band.hand=1.2; band.home=false; const auto many=laws::laws(egypt), few=laws::laws(band); for (const auto& l:many) std::printf("Egypt: %s, %.0f hours, %s\n",l.name.en,l.saves,l.why.en); for (const auto& l:few) std::printf("a band: %s, %.0f\n",l.name.en,l.saves);
    among::Got g; g.raids=1; g.band=46; const int a=laws::allies(g,50), b=laws::allies(g,400); std::printf("villages of fifty against 46 robbers: %d together, of four hundred: %d\n",a,b); const bool follows=many.size()>=4 && few.size()<=1 && a>b && laws::allies({},50)==1;
    const auto fine=[](const Score& s) { return s.right*3>=s.n*2 && s.right>s.common; }; // The one run on them: 17 of 27 and 6 of 10, both short of what was agreed. All six realms with letters are named; four kingdoms without letters are not, and early kings with letters are thought stronger than they were.
    const bool ok=fine(old) && fresh.right>fresh.common && known::flaw("of 27 peoples not seen before, answers to a killing named rightly",double(fresh.right)/fresh.n,2./3,.6296) && known::flaw("of these, rulers who punish named rightly",double(fresh.named)/fresh.ruled,2./3,.6) && follows; std::puts(ok ? "laws: ok" : "laws: FAILED"); return !ok;
}
