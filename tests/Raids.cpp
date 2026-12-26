// Places of the Earth by which nothing in src/Among.h was set: do those who live there rob those who live here, by the reckoning, and did they? A place that comes out wrong is told, not mended.
//   raids        prints them all; what was so on the Earth stands beside each, written down before the reckoning was run for the first time (docs/society.md)
#include "../src/Among.h"
#include "../src/Larder.h"
#include "Peoples.h"
#include <cstdio>
#include <cstring>
using namespace aiverse::genesis;

namespace {
/// river: share of the land that water of rivers and springs from elsewhere can be led to; folk: on a square kilometre; living, fine, reckon: levels of Weigh.h; hand: against bare hands. Rough counts, good to a factor of two or three.
struct Place { double rain, warm, km2, folk, living, fine, reckon, hand; bool words; double river=0; };
struct Case { const char* name; Place robbers, robbed; double gapKm; bool robbedThem; const char* earth; int year; };
struct Out { double robbed=0, takers=0, years=0; bool gives=false, mutual=false; society::Eats a{}, b{}; double bought=0; };
/// Years of work for a kilogram of each stuff, as the Earth of the model has them in those years; 0: nobody makes it yet. The first run of this test had 1 for all, five hundred times too dear, so that all lived by dealing.
std::array<double,weigh::kStuffs> price(int year) { if (year<0) return {1.1e-4,0,0,0,0,0,0}; if (year<1200) return {5.2e-5,0,0,2.3e-3,0,0,0}; if (year<1700) return {2e-5,3e-3,0,2.2e-3,4.9e-3,0,0}; return {2e-5,1.2e-3,0,1.6e-3,3.5e-3,0,0}; }
/// One who rules both sides does not let them: that is a law of Among.h, so such a place says nothing for or against it and is not counted.
bool oneRules(const Case& c) { return std::strstr(c.earth,"rules both")!=nullptr; }
Out run(const Case& c) {
    auto home=larder::with(peoples::all()[3].home); among::Met met; among::Lands l(home,1,&met); barter::Border b; b.a=0; b.b=1; b.km=.5*(std::sqrt(c.robbers.km2)+std::sqrt(c.robbed.km2)); b.gap=c.gapKm; b.coast=c.gapKm>0; l.borders={b}; for (auto* v:{&l.foe,&l.tried,&l.robbed,&l.pact}) v->assign(1,-1e9); for (auto* v:{&l.watch,&l.raided}) v->assign(1,0); l.walk.assign(1,0); l.march.assign(1,0); l.open.assign(1,false); l.guess.assign(1,{0,0}); l.area.fill(1e6); l.area[0]=c.robbers.km2*1e6; l.area[1]=c.robbed.km2*1e6;
    Out o; for (int k=0;k<60;++k) { among::Asked in; in.year=k*5.; in.dt=5; in.kg=price(c.year); const Place* p[2]={&c.robbers,&c.robbed}; for (int i=0;i<2;++i) { auto& s=in.lands[std::size_t(i)]; const auto& q=*p[i]; s.people=s.eats=q.folk*q.km2; s.hand=q.hand; s.idle=std::max(1-.9/q.hand,.02); s.warmC=q.warm; s.rain=q.rain; s.wet=society::ramp(150,700,q.rain); s.words=q.words; s.river=q.river; s.level.fill(q.fine); s.level[std::size_t(weigh::Skill::Living)]=q.living; s.level[std::size_t(weigh::Skill::Reckon)]=q.reckon; }
        l.realm[0]=0; l.realm[1]=oneRules(c) ? 0 : 1; const auto got=l.step(in); if (k<20) continue; const double all=in.lands[0].people+in.lands[1].people, r=met.rows.back().robbed*all; o.robbed+=r/in.lands[1].people/40; o.takers+=got[0].food/in.lands[0].people/40; o.years+=r>1e-4*in.lands[0].people; o.bought+=met.rows.back().bought/40; }
    o.years/=40; o.a=l.lives_[0].eats; o.b=l.lives_[1].eats; for (const auto& e:met.events) o.gives=o.gives || (e.what==among::What::Gives && e.land==1); return o;
}
}
int main(int argc, char** argv) {      // `raids seen`: only those that have been looked at
    const bool seen=argc>1 && !std::strcmp(argv[1],"seen");
    constexpr int kSeen=27; const Case all[]={
        {"Sahara and Sahel, 1800",{110,27,1.5e6,.15,2.7,2,2,1.6,true},{550,28,8e5,8,2.4,2,1.5,1.4,false},0,true,"Tuareg rob those who sow and take dues from them, till the French came about 1900 to 1917",1800},
        {"Sahara and Sahel, 1950",{110,27,1.5e6,.3,4.5,5,5,3,true},{550,28,8e5,15,4.5,5,5,3,true},0,false,"none: one who rules both forbids it",1950},
        {"Arabia, camps among themselves, 1850",{100,25,1e6,.6,2.7,2,2,1.6,true},{110,24,8e5,.6,2.7,2,2,1.6,true},0,true,"camel raids on one another every year, few dead, till about 1930",1850},
        {"Arabia and Mesopotamia, 1850",{100,25,1e6,.6,2.7,2,2,1.6,true},{180,22,3e5,5,3,3,3,2,true,.1},0,true,"villages at the edge rob and pay dues, till about 1930",1850},
        {"Mongolia and north China, 100 BC",{230,1,1.5e6,.7,1.9,2,1.5,1.2,false},{520,11,1e6,30,2.2,2.5,2.5,1.5,true,.05},0,true,"raids for centuries, gifts paid to keep them off",-100},
        {"Mongolia and north China, 1550",{230,1,1.5e6,.7,2.7,2.5,2,1.8,true},{520,11,1e6,60,3.3,3.5,3.5,3,true,.08},0,true,"raids nearly every year, till trade was allowed in 1571",1550},
        {"Mongolia and north China, 1750",{230,1,1.5e6,.7,2.9,3,2.5,2,true},{520,11,1e6,120,3.6,4,4,3.5,true,.1},0,false,"none: one rules both",1750},
        {"Denmark and England, 850",{750,8,4e4,10,2.6,3,2,2,false},{750,9,1.3e5,10,2.6,2.5,2.5,2,true},500,true,"raids over the sea 793 to 1066, great sums paid to be left alone",850},
        {"Denmark and England, 1300",{750,8,4e4,25,3,3.5,3.5,4,true},{750,9,1.3e5,35,3,3.5,3.5,4.5,true},500,false,"none",1300},
        // The first nine were looked at when dealing and leagues were put into src/Among.h. These six were not: they were written down before that was run on them.
        {"Turkmens and Persia, 1850",{150,16,4e5,2,2.7,2,2,1.6,true},{300,13,4e5,8,3,3,3,2,true,.04},0,true,"raids for people and beasts till 1881",1850},
        {"Comanche and north Mexico, 1840",{500,17,6e5,.05,1.5,3,1.5,1.8,false},{400,18,6e5,1,3,3,3,3,true},0,true,"great raids for horses, till about 1875",1850},
        {"Maasai and Kikuyu, 1880",{600,19,1.2e5,.5,2,2,1.5,1.2,false},{1100,17,2e4,30,2.3,2,1.5,1.2,false},0,true,"raids for beasts, and markets of women between them, till about 1900",1850},
        {"Scotland and England, 1550",{900,8,2e4,8,2.8,3.5,3,3,true},{800,8.5,3e4,10,3,3.5,3.5,3.5,true},0,true,"the riding clans of the border, till 1603",1550},
        {"Holland and Westphalia, 1700",{800,9.5,3e4,60,3.6,4.5,4.5,6,true},{800,9,3e4,40,3.4,4,4,5,true},0,false,"none, they deal",1750},
        {"Villages of the Nile, 1800",{250,21,1.5e4,150,3,2.5,2.5,2,true,.9},{250,21,1.5e4,150,3,2.5,2.5,2,true,.9},0,false,"none to live by",1800},
        // Twelve more, written down before clans, led water, beasts that bear thirst and robbers from the sea were put into the model; the fifteen above were looked at meanwhile, these were not.
        {"Barbary and the coasts of Spain and Italy, 1600",{500,18,3e5,8,3,3,3,2.5,true,.005},{550,16,3e5,30,3.2,3.5,3.5,3.5,true,.02},300,true,"corsairs carry off people and goods from the coasts till 1816 to 1830",1600},
        {"Sulu and the Visayas, 1800",{2200,27,1e4,20,2.5,3,2.5,1.8,true},{2300,27,6e4,12,2.5,2.5,2,1.8,true},300,true,"fleets rob the coasts every year till about 1860",1800},
        {"Japan and Korea, 1370",{1700,14,4e4,25,2.9,3.2,2.5,2.5,true,.05},{1250,12,1.5e5,30,3,3,3,2.5,true,.05},180,true,"wokou rob the coasts nearly every year",1370},
        {"Japan and Korea, 1700",{1700,14,1e5,70,3.4,3.8,3.5,3.5,true,.1},{1250,12,1.5e5,60,3.3,3.5,3.5,3.2,true,.08},180,false,"none, they deal at Tsushima and Pusan",1700},
        {"Denmark and Sweden, 1750",{650,8,4e4,20,3.6,4,4,4.5,true},{600,6,1e5,10,3.5,4,4,4.5,true},10,false,"none",1750},
        {"Lakota and Crow, 1840",{450,8,2e5,.06,1.5,2.5,1.5,1.8,false},{380,7,1.5e5,.04,1.5,2.5,1.5,1.8,false},0,true,"raids for horses every summer, till about 1877",1850},
        {"Nuer and Dinka, 1860",{850,27,3e4,4,2,1.5,1.2,1.2,false},{900,27,1e5,5,2,1.5,1.2,1.2,false},0,true,"the Nuer rob the Dinka of cattle every few years, till about 1920",1850},
        {"Navajo and New Mexico, 1800",{280,11,6e4,.15,2,2,1.5,1.5,false,.002},{300,11,8e4,.5,2.7,2.7,2.5,2,true,.01},0,true,"raids for sheep and people both ways, till 1864",1800},
        {"Pueblos among themselves, 1700",{300,11,1e4,.8,2.3,2,1.5,1.3,false,.01},{300,11,1e4,.8,2.3,2,1.5,1.3,false,.01},0,false,"hardly any, they deal",1700},
        {"Saami and farmers of the north, 1700",{500,-1,1.5e5,.05,2.2,2.5,1.5,1.7,false},{550,3,1.5e5,1.5,3,3.5,3.5,3,true},0,false,"none, they deal at fairs",1700},
        {"Switzerland and Lombardy, 1700",{1400,6,4e4,30,3.5,4,4,4.5,true},{1000,13,2.4e4,80,3.6,4,4,4.5,true,.3},0,false,"none",1700},
        {"France and Spain, 1750",{800,11,5e5,45,3.6,4.2,4.2,5,true,.01},{600,14,5e5,18,3.4,4,4,4.5,true,.03},0,false,"none to live by",1750},
        // Fourteen more, written down before goods and people became booty; the twenty-seven above were looked at meanwhile, these were not.
        {"Oesel and Sweden, 1180",{600,6,3e3,8,2.6,2.8,2,2,false},{600,6,1.5e5,3,2.7,2.8,2.4,2.2,true},200,true,"Estonians rob the coasts, Sigtuna burnt 1187",1180},
        {"Wends and Denmark, 1140",{600,8,3e4,6,2.7,2.8,2,2.2,false},{650,8,4e4,18,2.9,2.9,2.7,2.5,true},60,true,"rob the isles and carry off people till 1168",1140},
        {"Haida and the Salish, 1800",{1500,8,1e4,1,1,2.5,1.2,1.3,false},{1200,10,3e4,1,1,2.3,1.2,1.3,false},100,true,"long boats go for people and goods",1800},
        {"Iban and the coast of Borneo, 1840",{3000,27,2e4,5,2,2.2,1.3,1.4,false},{2800,27,3e4,3,2.3,2.4,2,1.6,true},60,true,"fleets go for heads, people and goods till 1849",1840},
        {"Kalmyks and Kazakhs, 1730",{250,9,2.5e5,.6,2.6,2.3,1.8,1.7,true},{280,5,1e6,.6,2.5,2.2,1.6,1.6,false},0,true,"beasts driven off both ways nearly every year",1730},
        {"Adamawa and those south of it, 1850",{1100,26,1e5,8,2.4,2.4,2,1.5,true},{1400,24,1.5e5,5,2.1,2,1.3,1.3,false},0,true,"riders go for people every year",1850},
        {"Apache and Sonora, 1840",{350,16,2e5,.05,1.5,2,1.3,1.5,false},{400,20,1.5e5,.8,2.9,2.9,2.8,2.5,true,.01},0,true,"raids for beasts till 1886",1840},
        {"Highlands and Lowlands of Scotland, 1690",{1600,6,2.5e4,8,2.8,3,2.8,2.3,true},{900,8,2.5e4,25,3.2,3.6,3.6,3.3,true},0,true,"cattle lifted every autumn till 1746",1690},
        {"England and Holland, 1720",{800,9.5,1.3e5,42,3.7,4.3,4.4,6,true},{800,9.5,3e4,62,3.7,4.5,4.5,6,true},150,false,"none, they deal",1720},
        {"Norway and Scotland, 1750",{1200,3,3e5,2.2,3.2,3.8,3.8,3.5,true},{1200,7,7.8e4,16,3.4,4,4,4,true},400,false,"none, they deal in timber",1750},
        {"Portugal and Spain, 1780",{850,15,9e4,32,3.5,4,4,4,true,.02},{600,14,5e5,20,3.5,4,4,4.2,true,.03},0,false,"none to live by",1780},
        {"Satsuma and Ryukyu, 1750",{2200,17,9e3,90,3.4,3.8,3.6,3.3,true},{2100,22,2.3e3,75,3.2,3.3,3.2,2.6,true},300,false,"none, dues and dealing",1750},
        {"China and Korea, 1750",{650,9,1.5e5,25,3.6,4,4,3.5,true},{1200,11,2.2e5,60,3.4,3.7,3.7,3.3,true},0,false,"none, they deal at fairs of the border",1750},
        {"Fulani and Hausa, 1780",{600,27,1.5e5,3,2.3,2,1.5,1.3,false},{700,27,2e5,20,2.4,2.5,2.3,1.5,true},0,false,"hardly any: milk for grain, dung for stubble",1780}};
    const char* eats[]={"mixed","meat","leaves","herds","fields"}; int right=0, n=0, unseen=0, told=0; for (const auto& c:all) { if (seen && n>=kSeen) break; const auto o=run(c); const bool robs=o.years>.3; const bool counts=!oneRules(c); ++n; told+=counts; right+=counts && robs==c.robbedThem; if (n>kSeen) unseen+=robs==c.robbedThem; std::printf("%-40s %s: %s rob %s, %.2f %% of the food of the robbed, %.1f %% of that of the robbers, %.0f %% of the years%s; on the Earth %s\n",c.name,!counts ? "one rules both" : robs==c.robbedThem ? "as it was " : "NOT as it was",eats[int(o.a)],eats[int(o.b)],100*o.robbed,100*o.takers,100*o.years,o.gives ? ", dues are paid" : "",c.earth); }
    std::printf("%d of %d as they were; of the last %d, %d\n",right,told,std::max(n-kSeen,0),unseen); return 0;
}
