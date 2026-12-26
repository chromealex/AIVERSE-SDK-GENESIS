// Places of the Earth by which nothing in src/Among.h was set: do those who live there rob those who live here, by the reckoning, and did they? A place that comes out wrong is told, not mended.
//   raids        prints them all; what was so on the Earth stands beside each, written down before the reckoning was run for the first time (docs/society.md)
#include "../src/Among.h"
#include "../src/Larder.h"
#include "Peoples.h"
#include <cstdio>
#include <cstring>
using namespace aiverse::genesis;

namespace {
/// eats: what they lived on, for hunters, herders and those sowers whom their land would sooner let herd: the test is of raids, not of who sows where; -1: what the reckoning makes of the land.
/// river: share of the land that water of rivers and springs from elsewhere can be led to; folk: on a square kilometre; living, fine, reckon: levels of Weigh.h; hand: against bare hands. Rough counts, good to a factor of two or three.
constexpr int W=int(society::Eats::mixed), H=int(society::Eats::herds), F=int(society::Eats::fields);
struct Place { double rain, warm, km2, folk, living, fine, reckon, hand; bool words; double river=0; int eats=-1; };
struct Case { const char* name; Place robbers, robbed; double gapKm; bool robbedThem; const char* earth; int year; };
struct Out { double robbed=0, takers=0, years=0; bool gives=false, mutual=false; society::Eats a{}, b{}; double bought=0; };
/// Years of work for a kilogram of each stuff, as the Earth of the model has them in those years; 0: nobody makes it yet. The first run of this test had 1 for all, five hundred times too dear, so that all lived by dealing.
std::array<double,weigh::kStuffs> price(int year) { if (year<0) return {1.1e-4,0,0,0,0,0,0}; if (year<1200) return {5.2e-5,0,0,2.3e-3,0,0,0}; if (year<1700) return {2e-5,3e-3,0,2.2e-3,4.9e-3,0,0}; return {2e-5,1.2e-3,0,1.6e-3,3.5e-3,0,0}; }
/// One who rules both sides does not let them: that is a law of Among.h, so such a place says nothing for or against it and is not counted.
bool oneRules(const Case& c) { return std::strstr(c.earth,"rules both")!=nullptr; }
Out run(const Case& c) {
    auto home=larder::with(peoples::all()[3].home); among::Met met; among::Lands l(home,1,&met); barter::Border b; b.a=0; b.b=1; b.km=.5*(std::sqrt(c.robbers.km2)+std::sqrt(c.robbed.km2)); b.gap=c.gapKm; b.coast=c.gapKm>0; l.borders={b}; for (auto* v:{&l.foe,&l.tried,&l.robbed,&l.pact}) v->assign(1,-1e9); for (auto* v:{&l.watch,&l.raided}) v->assign(1,0); l.walk.assign(1,0); l.march.assign(1,0); l.open.assign(1,false); l.guess.assign(1,{0,0}); l.area.fill(1e6); l.area[0]=c.robbers.km2*1e6; l.area[1]=c.robbed.km2*1e6;
    Out o; for (int k=0;k<60;++k) { among::Asked in; in.year=k*5.; in.dt=5; in.kg=price(c.year); const Place* p[2]={&c.robbers,&c.robbed}; for (int i=0;i<2;++i) { auto& s=in.lands[std::size_t(i)]; const auto& q=*p[i]; s.people=s.eats=q.folk*q.km2; s.hand=q.hand; s.idle=std::max(1-.9/q.hand,.02); s.warmC=q.warm; s.rain=q.rain; s.wet=society::ramp(150,700,q.rain); s.words=q.words; s.river=q.river; s.living=q.eats; s.level.fill(q.fine); s.level[std::size_t(weigh::Skill::Living)]=q.living; s.level[std::size_t(weigh::Skill::Reckon)]=q.reckon; }
        l.realm[0]=0; l.realm[1]=oneRules(c) ? 0 : 1; const auto got=l.step(in); if (k<20) continue; const double all=in.lands[0].people+in.lands[1].people, r=(met.rows.back().robbed+met.rows.back().booty)*all; o.robbed+=(met.rows.back().robbed+met.rows.back().booty)/40; o.takers+=got[0].food/in.lands[0].people/40; o.years+=r>1e-4*in.lands[0].people; o.bought+=met.rows.back().bought/40; }
    o.years/=40; o.a=l.lives_[0].eats; o.b=l.lives_[1].eats; for (const auto& e:met.events) o.gives=o.gives || (e.what==among::What::Gives && e.land==1); return o;
}
}
int main(int argc, char** argv) {      // `raids seen`: only those that have been looked at
    const bool seen=argc>1 && !std::strcmp(argv[1],"seen");
    constexpr int kSeen=162; const Case all[]={
        {"Sahara and Sahel, 1800",{110,27,1.5e6,.15,2.7,2,2,1.6,true,0,H},{550,28,8e5,8,2.4,2,1.5,1.4,false,0,F},0,true,"Tuareg rob those who sow and take dues from them, till the French came about 1900 to 1917",1800},
        {"Sahara and Sahel, 1950",{110,27,1.5e6,.3,4.5,5,5,3,true,0,H},{550,28,8e5,15,4.5,5,5,3,true,0,F},0,false,"none: one who rules both forbids it",1950},
        {"Arabia, camps among themselves, 1850",{100,25,1e6,.6,2.7,2,2,1.6,true,0,H},{110,24,8e5,.6,2.7,2,2,1.6,true,0,H},0,true,"camel raids on one another every year, few dead, till about 1930",1850},
        {"Arabia and Mesopotamia, 1850",{100,25,1e6,.6,2.7,2,2,1.6,true,0,H},{180,22,3e5,5,3,3,3,2,true,.1,F},0,true,"villages at the edge rob and pay dues, till about 1930",1850},
        {"Mongolia and north China, 100 BC",{230,1,1.5e6,.7,1.9,2,1.5,1.2,false,0,H},{520,11,1e6,30,2.2,2.5,2.5,1.5,true,.05,F},0,true,"raids for centuries, gifts paid to keep them off",-100},
        {"Mongolia and north China, 1550",{230,1,1.5e6,.7,2.7,2.5,2,1.8,true,0,H},{520,11,1e6,60,3.3,3.5,3.5,3,true,.08,F},0,true,"raids nearly every year, till trade was allowed in 1571",1550},
        {"Mongolia and north China, 1750",{230,1,1.5e6,.7,2.9,3,2.5,2,true,0,H},{520,11,1e6,120,3.6,4,4,3.5,true,.1,F},0,false,"none: one rules both",1750},
        {"Denmark and England, 850",{750,8,4e4,10,2.6,3,2,2,false},{750,9,1.3e5,10,2.6,2.5,2.5,2,true},500,true,"raids over the sea 793 to 1066, great sums paid to be left alone",850},
        {"Denmark and England, 1300",{750,8,4e4,25,3,3.5,3.5,4,true},{750,9,1.3e5,35,3,3.5,3.5,4.5,true},500,false,"none",1300},
        // The first nine were looked at when dealing and leagues were put into src/Among.h. These six were not: they were written down before that was run on them.
        {"Turkmens and Persia, 1850",{150,16,4e5,2,2.7,2,2,1.6,true,0,H},{300,13,4e5,8,3,3,3,2,true,.04,F},0,true,"raids for people and beasts till 1881",1850},
        {"Comanche and north Mexico, 1840",{500,17,6e5,.05,1.5,3,1.5,1.8,false,0,W},{400,18,6e5,1,3,3,3,3,true,0,F},0,true,"great raids for horses, till about 1875",1850},
        {"Maasai and Kikuyu, 1880",{600,19,1.2e5,.5,2,2,1.5,1.2,false,0,H},{1100,17,2e4,30,2.3,2,1.5,1.2,false,0,F},0,true,"raids for beasts, and markets of women between them, till about 1900",1850},
        {"Scotland and England, 1550",{900,8,2e4,8,2.8,3.5,3,3,true},{800,8.5,3e4,10,3,3.5,3.5,3.5,true},0,true,"the riding clans of the border, till 1603",1550},
        {"Holland and Westphalia, 1700",{800,9.5,3e4,60,3.6,4.5,4.5,6,true},{800,9,3e4,40,3.4,4,4,5,true},0,false,"none, they deal",1750},
        {"Villages of the Nile, 1800",{250,21,1.5e4,150,3,2.5,2.5,2,true,.9},{250,21,1.5e4,150,3,2.5,2.5,2,true,.9},0,false,"none to live by",1800},
        // Twelve more, written down before clans, led water, beasts that bear thirst and robbers from the sea were put into the model; the fifteen above were looked at meanwhile, these were not.
        {"Barbary and the coasts of Spain and Italy, 1600",{500,18,3e5,8,3,3,3,2.5,true,.005},{550,16,3e5,30,3.2,3.5,3.5,3.5,true,.02},300,true,"corsairs carry off people and goods from the coasts till 1816 to 1830",1600},
        {"Sulu and the Visayas, 1800",{2200,27,1e4,20,2.5,3,2.5,1.8,true},{2300,27,6e4,12,2.5,2.5,2,1.8,true},300,true,"fleets rob the coasts every year till about 1860",1800},
        {"Japan and Korea, 1370",{1700,14,4e4,25,2.9,3.2,2.5,2.5,true,.05},{1250,12,1.5e5,30,3,3,3,2.5,true,.05},180,true,"wokou rob the coasts nearly every year",1370},
        {"Japan and Korea, 1700",{1700,14,1e5,70,3.4,3.8,3.5,3.5,true,.1},{1250,12,1.5e5,60,3.3,3.5,3.5,3.2,true,.08},180,false,"none, they deal at Tsushima and Pusan",1700},
        {"Denmark and Sweden, 1750",{650,8,4e4,20,3.6,4,4,4.5,true},{600,6,1e5,10,3.5,4,4,4.5,true},10,false,"none",1750},
        {"Lakota and Crow, 1840",{450,8,2e5,.06,1.5,2.5,1.5,1.8,false,0,W},{380,7,1.5e5,.04,1.5,2.5,1.5,1.8,false,0,W},0,true,"raids for horses every summer, till about 1877",1850},
        {"Nuer and Dinka, 1860",{850,27,3e4,4,2,1.5,1.2,1.2,false,0,H},{900,27,1e5,5,2,1.5,1.2,1.2,false,0,H},0,true,"the Nuer rob the Dinka of cattle every few years, till about 1920",1850},
        {"Navajo and New Mexico, 1800",{280,11,6e4,.15,2,2,1.5,1.5,false,.002,H},{300,11,8e4,.5,2.7,2.7,2.5,2,true,.01,F},0,true,"raids for sheep and people both ways, till 1864",1800},
        {"Pueblos among themselves, 1700",{300,11,1e4,.8,2.3,2,1.5,1.3,false,.01,F},{300,11,1e4,.8,2.3,2,1.5,1.3,false,.01,F},0,false,"hardly any, they deal",1700},
        {"Saami and farmers of the north, 1700",{500,-1,1.5e5,.05,2.2,2.5,1.5,1.7,false,0,H},{550,3,1.5e5,1.5,3,3.5,3.5,3,true,0,F},0,false,"none, they deal at fairs",1700},
        {"Switzerland and Lombardy, 1700",{1400,6,4e4,30,3.5,4,4,4.5,true},{1000,13,2.4e4,80,3.6,4,4,4.5,true,.3},0,false,"none",1700},
        {"France and Spain, 1750",{800,11,5e5,45,3.6,4.2,4.2,5,true,.01},{600,14,5e5,18,3.4,4,4,4.5,true,.03},0,false,"none to live by",1750},
        // Fourteen more, written down before goods and people became booty; the twenty-seven above were looked at meanwhile, these were not.
        {"Oesel and Sweden, 1180",{600,6,3e3,8,2.6,2.8,2,2,false},{600,6,1.5e5,3,2.7,2.8,2.4,2.2,true},200,true,"Estonians rob the coasts, Sigtuna burnt 1187",1180},
        {"Wends and Denmark, 1140",{600,8,3e4,6,2.7,2.8,2,2.2,false},{650,8,4e4,18,2.9,2.9,2.7,2.5,true},60,true,"rob the isles and carry off people till 1168",1140},
        {"Haida and the Salish, 1800",{1500,8,1e4,1,1,2.5,1.2,1.3,false,0,W},{1200,10,3e4,1,1,2.3,1.2,1.3,false,0,W},100,true,"long boats go for people and goods",1800},
        {"Iban and the coast of Borneo, 1840",{3000,27,2e4,5,2,2.2,1.3,1.4,false},{2800,27,3e4,3,2.3,2.4,2,1.6,true},60,true,"fleets go for heads, people and goods till 1849",1840},
        {"Kalmyks and Kazakhs, 1730",{250,9,2.5e5,.6,2.6,2.3,1.8,1.7,true,0,H},{280,5,1e6,.6,2.5,2.2,1.6,1.6,false,0,H},0,true,"beasts driven off both ways nearly every year",1730},
        {"Adamawa and those south of it, 1850",{1100,26,1e5,8,2.4,2.4,2,1.5,true},{1400,24,1.5e5,5,2.1,2,1.3,1.3,false},0,true,"riders go for people every year",1850},
        {"Apache and Sonora, 1840",{350,16,2e5,.05,1.5,2,1.3,1.5,false,0,W},{400,20,1.5e5,.8,2.9,2.9,2.8,2.5,true,.01,F},0,true,"raids for beasts till 1886",1840},
        {"Highlands and Lowlands of Scotland, 1690",{1600,6,2.5e4,8,2.8,3,2.8,2.3,true},{900,8,2.5e4,25,3.2,3.6,3.6,3.3,true},0,true,"cattle lifted every autumn till 1746",1690},
        {"England and Holland, 1720",{800,9.5,1.3e5,42,3.7,4.3,4.4,6,true},{800,9.5,3e4,62,3.7,4.5,4.5,6,true},150,false,"none, they deal",1720},
        {"Norway and Scotland, 1750",{1200,3,3e5,2.2,3.2,3.8,3.8,3.5,true},{1200,7,7.8e4,16,3.4,4,4,4,true},400,false,"none, they deal in timber",1750},
        {"Portugal and Spain, 1780",{850,15,9e4,32,3.5,4,4,4,true,.02},{600,14,5e5,20,3.5,4,4,4.2,true,.03},0,false,"none to live by",1780},
        {"Satsuma and Ryukyu, 1750",{2200,17,9e3,90,3.4,3.8,3.6,3.3,true},{2100,22,2.3e3,75,3.2,3.3,3.2,2.6,true},300,false,"none, dues and dealing",1750},
        {"China and Korea, 1750",{650,9,1.5e5,25,3.6,4,4,3.5,true},{1200,11,2.2e5,60,3.4,3.7,3.7,3.3,true},0,false,"none, they deal at fairs of the border",1750},
        {"Fulani and Hausa, 1780",{600,27,1.5e5,3,2.3,2,1.5,1.3,false,0,H},{700,27,2e5,20,2.4,2.5,2.3,1.5,true,0,F},0,false,"hardly any: milk for grain, dung for stubble",1780},
        // Twenty-six more, written down before a ruler's word was counted along the shore; the forty-one above were looked at meanwhile, these were not.
        {"Norway and Ireland, 840",{1200,4,1.5e5,.8,2.5,2.7,2,2,false},{1100,9.5,7e4,6,2.7,2.7,2.7,2,true},600,true,"raids every summer from 795, winter camps from 841",840},
        {"Goths of the Black Sea and Asia Minor, 260",{450,10,2e5,3,2.6,2.6,2,2,false},{600,13,3e5,15,3,3,3.2,2.6,true},500,true,"fleets rob the coasts 255 to 276",260},
        {"Saxons and Britain, 370",{750,9,4e4,6,2.7,2.7,2,2,false},{750,9.5,1.5e5,14,3,3,3,2.4,true},400,true,"rob the coasts, forts built against them",370},
        {"Cilicia and Cyprus, 80 BC",{700,16,3e4,12,2.9,3,2.8,2.2,true},{450,19,9e3,25,3,3,3,2.4,true},80,true,"pirates take towns and people till 67 BC",-80},
        {"Illyrians and Italy, 230 BC",{1200,13,5e4,8,2.8,2.8,2,2,false},{700,15,1e5,30,3,3,3,2.4,true},120,true,"rob ships and coasts till Rome comes in 229 BC",-230},
        {"Vandals and Sicily, 460",{450,18,1.5e5,15,3,3,3,2.4,true},{600,17,2.5e4,25,3,3,3,2.4,true},150,true,"a fleet robs the coasts every spring",460},
        {"Caribs and Puerto Rico, 1490",{2000,26,3e3,10,2.2,2.2,1.2,1.3,false},{1700,25,9e3,25,2.4,2.3,1.5,1.4,false},120,true,"canoes go for people",1490},
        {"Madagascar and the Comoros, 1800",{2500,24,5e4,6,2.5,2.6,2,1.6,false},{2000,25,2e3,50,2.6,2.7,2.7,1.8,true},400,true,"great fleets of canoes go for people every few years, 1785 to 1820",1800},
        {"Denmark and Holland, 1750",{650,8,4e4,20,3.6,4,4,4.5,true},{800,9.5,3e4,62,3.8,4.6,4.6,6.5,true},400,false,"none, they deal",1750},
        {"Japan and China, 1720",{1700,14,2.9e5,100,3.4,3.8,3.6,3.4,true,.1},{1200,16,4e5,150,3.4,3.7,3.7,3.2,true,.2},700,false,"none, they deal at Nagasaki",1720},
        {"Byblos and Egypt, 1400 BC",{900,18,5e3,25,2.7,2.7,2.7,1.9,true},{50,22,3e4,90,2.7,2.7,2.8,1.9,true,.8},450,false,"none, cedar for linen and gold",-1400},
        {"Iceland and Norway, 1200",{1000,3,4e4,1.3,2.6,2.8,2.5,2,true},{1200,4,2e5,1.8,2.8,2.9,2.6,2.2,true},950,false,"none, cloth for grain",1200},
        {"Dobu and the Trobriands, 1900",{2500,27,1e3,15,2.2,2.2,1.4,1.4,false},{2500,27,5e2,25,2.3,2.3,1.5,1.4,false},80,false,"none, the kula ring keeps peace among those who deal",1900},
        {"Genoa and Catalonia, 1750",{1200,14,5e3,90,3.5,4.1,4.1,4.5,true},{650,15,3.2e4,28,3.5,4,4,4.4,true,.05},500,false,"none, they deal",1750},
        {"Nogai and Muscovy, 1570",{350,8,3e5,.6,2.6,2.3,2,1.8,true,0,H},{580,4,4e5,8,3,3,3,2.4,true,0,F},0,true,"raids for people and beasts nearly every year",1570},
        {"Bedouin and the villages of Syria, 1700",{120,19,2e5,.4,2.7,2.3,2,1.8,false,0,H},{350,17,5e4,12,3,3,3,2.3,true,.05,F},0,true,"villages at the edge robbed and left, others pay the brotherhood",1700},
        {"Oromo and Ethiopia, 1600",{700,20,2e5,5,2.4,2.2,1.6,1.5,false,0,H},{1100,16,3e5,15,2.8,2.6,2.6,1.9,true,0,F},0,true,"raids every year, a new land every eight",1600},
        {"Hills and plain of Peshawar, 1880",{450,14,2.5e4,12,2.8,2.9,2.6,2,false},{400,22,1e4,60,3.2,3.6,3.6,2.8,true,.3},0,true,"raids for beasts and people held for ransom, pay to keep them off",1880},
        {"Montenegro and Herzegovina, 1700",{1800,8,3e3,15,2.8,2.8,2.4,2,false},{1200,11,1.2e4,12,2.9,3,3,2.3,true},0,true,"bands go for sheep every summer",1700},
        {"Iroquois and Hurons, 1645",{950,8,3e4,.5,2.2,2.2,1.4,1.4,false,0,F},{850,7,1e4,2,2.2,2.2,1.4,1.4,false,0,F},0,true,"raids for furs and people till the Hurons are gone in 1649",1645},
        {"Pampas and Buenos Aires, 1830",{500,14,4e5,.1,2.4,2.3,1.6,1.7,false,0,W},{950,16,1e5,1.5,3.2,3.7,3.7,3.3,true,0,F},0,true,"great raids for cattle till 1879",1830},
        {"Bavaria and Austria, 1780",{900,8,4e4,42,3.6,4.1,4.1,4.6,true},{1000,8,8e4,50,3.6,4.1,4.1,4.7,true},0,false,"none to live by",1780},
        {"Flanders and Holland, 1750",{800,10,1.2e4,110,3.8,4.2,4.2,5.2,true},{800,9.5,3e4,62,3.8,4.6,4.6,6.5,true},0,false,"none, they deal",1750},
        {"Mbuti and the villages of the Ituri, 1950",{1800,24,4e4,.3,1,2.2,1,1.2,false,0,W},{1800,24,4e4,3,2.4,2.8,2.4,1.8,false,0,F},0,false,"none, meat for plantains",1950},
        {"Poland and Russia, 1780",{600,7,5e5,20,3.3,3.8,3.8,3.5,true},{600,4,2e6,12,3.2,3.9,3.9,3.3,true},0,false,"none to live by",1780},
        {"Khoikhoi and Xhosa, 1700",{350,17,8e4,.7,2.3,2,1.4,1.4,false,0,H},{750,17,4e4,3,2.4,2.4,1.6,1.5,false,0,F},0,false,"hardly any, they deal and marry",1700},
        // Twenty-four more, written down before the robbed could answer with war; the sixty-seven above were looked at meanwhile, these were not.
        {"Liguria and Etruria, 200 BC",{1100,13,1e4,12,2.8,2.8,2,2,false},{800,14,3e4,30,3,3,3,2.4,true},60,true,"rob ships and coasts till Rome puts an end to it about 180 BC",-200},
        {"Danes and Frisia, 850",{650,8,4e4,8,2.7,2.8,2.2,2,false},{780,9,3e4,10,2.8,2.8,2.7,2.1,true},300,true,"Dorestad robbed again and again from 834",850},
        {"Crete and the Aegean, 900",{600,18,8e3,20,2.9,3,3,2.3,true},{500,17,4e4,18,3,3,3.2,2.5,true},100,true,"corsairs of Crete rob the isles till 961",900},
        {"Riau and the coast of Siam, 1820",{2500,27,8e3,6,2.4,2.6,2.2,1.7,true},{2200,27,8e4,8,2.6,2.7,2.5,1.8,true},300,true,"sea peoples go for ships and people every year till about 1850",1820},
        {"Tlingit and the coast of the south, 1800",{2200,6,9e4,.15,1,2.4,1.2,1.3,false,0,W},{1500,9,6e4,.4,1,2.4,1.2,1.3,false,0,W},100,true,"canoes go for people",1800},
        {"Kuna and Miskito coasts, 1750",{2600,26,3e4,.7,2,2.3,1.4,1.4,false},{2500,26,5e4,1,2,2.2,1.3,1.4,false},300,true,"Miskito boats go for people every year",1750},
        {"Sweden and Prussia, 1770",{600,5,3e5,5,3.3,3.9,3.9,3.8,true},{600,8,8e4,35,3.5,4,4,4.2,true},200,false,"none, they deal",1770},
        {"Rhodes and Egypt, 200 BC",{650,19,1.5e3,60,3,3.1,3.2,2.6,true},{60,22,3e4,130,3,3,3.2,2.4,true,.8},600,false,"none, they deal, Rhodes hunts pirates",-200},
        {"Gujarat and Oman, 1650",{800,27,1.5e5,40,3.1,3.4,3.4,2.7,true,.05},{120,27,1e5,3,2.8,3,3,2.3,true,.02},1400,false,"none, they deal",1650},
        {"Naples and Dalmatia, 1780",{700,16,7e4,60,3.4,3.9,3.9,3.8,true},{1000,14,1.2e4,20,3.1,3.6,3.6,3.2,true},200,false,"none, they deal",1780},
        {"Ireland and France, 1770",{1100,9.5,7e4,55,3.4,3.9,3.9,3.7,true},{750,11,5e5,47,3.6,4.2,4.2,5,true,.01},450,false,"none, they deal in butter and wine",1770},
        {"Lau and Tonga, 1750",{2000,25,5e2,25,2.4,2.4,1.4,1.4,false},{1800,24,7e2,35,2.4,2.4,1.5,1.4,false},350,false,"hardly any, canoes for cloth and brides",1750},
        {"Tuareg and Songhai, 1650",{150,28,4e5,.2,2.6,2,2,1.7,true,0,H},{350,29,2e5,6,2.5,2.5,2.3,1.6,true,.02,F},0,true,"raids every year, Timbuktu pays dues",1650},
        {"Kurds and Armenia, 1880",{600,6,5e4,8,2.8,2.7,2.4,2,true,0,H},{550,6,8e4,15,3,3.2,3.2,2.5,true,0,F},0,true,"raids for beasts and food, winter quarters taken",1880},
        {"Masaba Nandi and Luo, 1890",{1500,18,5e3,15,2.4,2.2,1.5,1.4,false},{1400,22,1e4,25,2.4,2.2,1.6,1.4,false},0,true,"raids for beasts",1890},
        {"Blackfoot and Shoshone, 1800",{400,4,3e5,.05,1.4,2.3,1.5,1.7,false,0,W},{300,6,3e5,.03,1.4,2.2,1.4,1.6,false,0,W},0,true,"raids for horses every summer",1800},
        {"Baluch and Sindh, 1830",{150,24,2e5,1.2,2.7,2.5,2.2,1.9,true,0,H},{180,27,8e4,20,3,3,3,2.3,true,.25,F},0,true,"raids on villages and caravans till about 1845",1830},
        {"Albanian hills and Macedonia, 1800",{1400,9,1.5e4,18,2.9,3,2.7,2.2,false},{600,13,2.5e4,22,3,3.1,3.1,2.4,true},0,true,"bands go down for beasts and ransom",1800},
        {"Saxony and Bohemia, 1780",{700,8,3.5e4,55,3.6,4.1,4.1,4.8,true},{700,8,5e4,55,3.6,4.1,4.1,4.6,true},0,false,"none to live by",1780},
        {"Siam and Malaya, 1890",{1500,27,3e5,18,2.9,3.2,3.2,2.4,true,.05},{2500,27,5e4,8,2.7,3,3,2.2,true},0,false,"none to live by",1890},
        {"Swabia and the Swiss, 1700",{900,8,1e4,45,3.5,4,4,4.4,true},{1300,7,3e4,32,3.5,4,4,4.4,true},0,false,"none, grain for cheese",1700},
        {"Kikuyu and Kamba, 1850",{1200,17,8e3,30,2.5,2.4,1.6,1.4,false},{800,20,2e4,10,2.4,2.4,1.7,1.4,false},0,false,"hardly any, they deal at markets of the border",1850},
        {"Agta and the lowlands of Luzon, 1900",{2500,25,1e4,.8,1.2,2.2,1.2,1.3,false,0,W},{2200,26,1e4,30,2.8,3,2.9,2.1,true,0,F},0,false,"none, meat for rice",1900},
        {"Bengal and Orissa, 1780",{1800,26,1.5e5,130,3.1,3.4,3.4,2.6,true,.1},{1500,27,8e4,50,3,3.3,3.3,2.5,true,.05},0,false,"none to live by",1780},
        // Twenty more, written down after the things and the people of a village were shared among all who come for them; the ninety-one above were looked at meanwhile, these were not.
        {"Danes and the Seine, 850",{650,8,4e4,8,2.7,2.8,2.2,2,false},{700,10,8e4,20,2.9,2.9,2.8,2.2,true},900,true,"rob the river towns nearly every summer 841 to 911",850},
        {"Uskoks and the coast of Dalmatia, 1590",{1200,13,2e3,5,2.8,3.2,3,2.4,true},{900,15,1e4,15,3,3.4,3.4,2.8,true},60,true,"boats rob ships and coasts till 1617",1590},
        {"Western Isles and Ulster, 1400",{1500,8,1e4,5,2.7,2.8,2.4,2,false},{1050,9,2e4,8,2.8,2.8,2.6,2.1,true},60,true,"galleys go for cattle and people",1400},
        {"Tobelo and Seram, 1650",{2200,27,1.5e4,3,2.2,2.5,1.8,1.5,false},{2400,27,1.8e4,5,2.3,2.5,1.8,1.5,false},300,true,"fleets go for people every year",1650},
        {"New Georgia and Santa Isabel, 1870",{3500,27,5e3,3,2,2.3,1.3,1.4,false},{3000,27,4e3,3,2,2.2,1.3,1.3,false},120,true,"canoes go for heads and people",1870},
        {"England and Portugal, 1770",{800,9.5,1.3e5,50,3.8,4.4,4.5,7,true},{900,15,9e4,30,3.4,4,4,4,true,.02},1300,false,"none, cloth for wine",1770},
        {"Finland and Estonia, 1800",{600,4,3e5,2.8,3.2,3.9,3.9,3.5,true},{600,5.5,4.5e4,11,3.3,3.9,3.9,3.6,true},80,false,"none, fish for grain",1800},
        {"Carthage and Etruria, 500 BC",{500,18,5e4,15,2.9,2.9,3,2.2,true},{800,14,3e4,25,2.9,2.9,2.9,2.2,true},500,false,"none, a treaty and dealing",-500},
        {"Yap and Palau, 1800",{3000,27,1e2,200,2.4,2.4,1.5,1.4,false},{3700,27,4.5e2,60,2.4,2.4,1.5,1.4,false},450,false,"none, stone money for goods",1800},
        {"Fujian and Ryukyu, 1700",{1500,19,1.2e5,100,3.3,3.7,3.7,3.2,true,.1},{2100,22,2.3e3,65,3.1,3.2,3.1,2.5,true},750,false,"none, dues and dealing",1700},
        {"Bosnia and Croatia, 1500",{1000,10,5e4,7,2.9,3,3,2.3,true},{950,11,5e4,14,3,3,3.1,2.4,true},0,true,"riders rob the land every year",1500},
        {"Sioux and Pawnee, 1840",{450,8,3e5,.08,1.5,2.5,1.5,1.8,false,0,W},{600,10,8e4,.15,2.2,2.4,1.5,1.7,false,0,F},0,true,"raids for horses and food every summer",1840},
        {"Rif and the plain of Taza, 1900",{500,16,1.5e4,30,2.9,2.9,2.7,2.1,true},{550,18,2e4,20,3,3,3,2.3,true},0,true,"raids for beasts",1900},
        {"Bakhtiari and the villages of Isfahan, 1720",{600,11,7e4,3,2.8,2.5,2.2,1.9,true,0,H},{130,16,5e4,12,3.1,3.3,3.3,2.5,true,.1,F},0,true,"villages robbed on the way of the herds",1720},
        {"Kyrgyz and Kashgar, 1830",{350,1,2e5,1,2.7,2.4,2,1.8,false,0,H},{60,12,1e5,6,3,3,3,2.3,true,.05,F},0,true,"raids for beasts and people",1830},
        {"Herders and farmers of Tibet, 1900",{250,-3,5e5,.4,2.7,2.5,2.4,1.8,true,0,H},{450,6,1e5,5,2.8,2.8,2.8,2,true,.05,F},0,false,"few, salt and wool for barley",1900},
        {"France and Savoy, 1750",{800,11,5e5,47,3.6,4.2,4.2,5,true,.01},{1100,8,2.5e4,40,3.4,3.9,3.9,3.8,true},0,false,"none to live by",1750},
        {"Hadza and Isanzu, 1930",{500,23,4e3,.25,.6,2,1,1.2,false,0,W},{600,22,1e4,8,2.4,2.8,2.4,1.7,false,0,F},0,false,"none, honey and meat for grain",1930},
        {"Toda and Badaga, 1830",{1800,15,8e2,1,2.4,2,1.4,1.3,false,0,H},{1700,16,1.2e3,8,2.6,2.6,2,1.6,false,0,F},0,false,"none, butter for grain and pots",1830},
        {"Prussia and Russia, 1820",{600,7,4e4,28,3.6,4.2,4.2,5,true},{600,6,1e5,20,3.3,4,4,3.8,true},0,false,"none to live by",1820},
        // Twenty-eight more, eighteen of them peaceful, written down before it was reckoned what a neighbour is worth alive; the hundred and eleven above were looked at meanwhile, these were not.
        {"Vedda and the villages of Ceylon, 1800",{1700,27,8e3,.3,.8,2,1.1,1.2,false,0,W},{1800,27,1.5e4,15,2.8,2.8,2.7,2,true,.05,F},0,false,"none, honey and meat for iron and cloth",1800},
        {"Penan and Kenyah of Borneo, 1900",{3500,25,1.5e4,.3,1,2.2,1.1,1.2,false,0,W},{3500,25,2e4,1.5,2.2,2.5,1.5,1.5,false,0,F},0,false,"none, forest goods for iron and salt, each camp has its village",1900},
        {"Baka and the villages of Cameroon, 1950",{1600,24,3e4,.4,1,2.2,1,1.2,false,0,W},{1600,24,3e4,3,2.4,2.8,2.4,1.8,false,0,F},0,false,"none, meat for plantains",1950},
        {"Kadar and the plain of Cochin, 1850",{3000,23,1e3,.8,.9,2,1.1,1.2,false,0,W},{2800,27,3e3,120,3,3.3,3.3,2.4,true,.1,F},0,false,"none, honey and spices for rice",1850},
        {"Havasupai and Hopi, 1850",{250,14,8e3,.05,1.8,2,1.3,1.3,false,.001,W},{250,11,5e3,.5,2.4,2.1,1.5,1.3,false,.003,F},0,false,"none, hides for cotton and pots",1850},
        {"Evenks and Yakuts, 1800",{350,-8,1e6,.01,1.8,2.2,1.4,1.4,false,0,W},{250,-10,6e5,.15,2.5,2.4,1.6,1.6,false,0,H},0,false,"hardly any by then, furs for butter and iron",1800},
        {"Sherpa and Rai of Nepal, 1850",{900,3,2e3,3,2.8,2.6,2.4,1.8,false,0,H},{1900,15,5e3,30,2.8,2.7,2.3,1.8,false,0,F},0,false,"none, salt and butter for grain",1850},
        {"Brokpa and Monpa of the east Himalaya, 1850",{800,1,2e3,1,2.6,2.4,1.8,1.6,false,0,H},{1500,12,4e3,8,2.6,2.6,2,1.7,true,0,F},0,false,"none, butter and cheese for grain, each has his host",1850},
        {"Motu and the Gulf of Papua, 1880",{1100,27,1.5e3,5,2.2,2.3,1.4,1.4,false},{3500,27,1e4,4,1.8,2.1,1.2,1.3,false},300,false,"none, pots for sago, a fleet each year",1880},
        {"Siassi and the coast of Huon, 1900",{3500,27,1e2,25,2.1,2.3,1.5,1.4,false},{3800,26,5e3,6,2.2,2.2,1.3,1.4,false},60,false,"hardly any, they live by dealing",1900},
        {"Ulithi and Yap, 1800",{2700,27,5,140,2.2,2.3,1.4,1.3,false},{3000,27,1e2,200,2.4,2.4,1.5,1.4,false},170,false,"none, cloth and gifts for food and timber",1800},
        {"Crete and Egypt, 1500 BC",{700,18,8e3,30,2.7,2.7,2.6,1.9,true},{50,22,3e4,80,2.7,2.7,2.8,1.9,true,.8},550,false,"none, they deal",-1500},
        {"Phoenicia and Cyprus, 750 BC",{800,18,5e3,35,2.8,2.9,2.9,2,true},{450,19,9e3,15,2.8,2.8,2.7,2,true},160,false,"none, they deal",-750},
        {"Holland and Norway, 1700",{800,9.5,3e4,62,3.7,4.5,4.5,6,true},{1200,3,3e5,1.6,3.1,3.6,3.6,3.2,true},600,false,"none, timber for grain",1700},
        {"Venice and the Papal States, 1720",{900,13,3e4,60,3.5,4,4,4.2,true},{850,14,4e4,45,3.4,3.8,3.8,3.8,true},120,false,"none, they deal",1720},
        {"Vietnam and China, 1750",{1800,23,1.2e5,45,3.2,3.4,3.4,2.8,true,.1},{1500,21,2.4e5,40,3.4,3.7,3.7,3.2,true,.08},0,false,"none to live by",1750},
        {"Baden and Wuerttemberg, 1800",{900,9,1.5e4,65,3.6,4.1,4.1,4.7,true},{900,8,1.9e4,65,3.6,4.1,4.1,4.7,true},0,false,"none to live by",1800},
        {"Zaghawa and the Fur, 1850",{250,26,4e4,1.5,2.5,2.2,1.6,1.5,false,0,H},{500,24,1e5,7,2.5,2.5,2.1,1.6,true,0,F},0,false,"few, the sultan sees to it, salt and beasts for millet",1850},
        {"Chukchi and Koryak, 1750",{300,-9,4e5,.02,2.2,2.2,1.3,1.4,false,0,H},{400,-5,2.5e5,.04,2.1,2.1,1.2,1.4,false,0,H},0,true,"raids for reindeer nearly every year till about 1780",1750},
        {"Ngoni and Chewa, 1860",{900,21,3e4,5,2.4,2.4,1.5,1.4,false},{950,22,6e4,8,2.3,2.4,1.4,1.4,false},0,true,"raids for grain, beasts and people every dry season",1860},
        {"Crimea and Ukraine, 1640",{400,11,1.5e5,2,2.7,2.7,2.5,2,true,0,H},{550,8,3e5,8,3,3.2,3.2,2.6,true,0,F},0,true,"riders carry off people nearly every year",1640},
        {"High Atlas and the plain of Marrakesh, 1880",{600,10,2e4,15,2.8,2.7,2.3,1.9,false},{250,19,3e4,20,3,3,3,2.2,true,.1},0,true,"come down on the plain whenever the sultan is far",1880},
        {"Turkana and Karamojong, 1900",{250,28,6e4,.8,2.2,2,1.3,1.4,false,0,H},{650,22,2.5e4,2,2.3,2,1.3,1.4,false,0,H},0,true,"raids for cattle every year",1900},
        {"Somali and Borana, 1890",{250,27,2e5,1,2.4,2.2,1.7,1.6,false,0,H},{500,21,1e5,1.2,2.3,2.1,1.4,1.4,false,0,H},0,true,"raids for beasts and wells",1890},
        {"Picts and the north of Britain, 365",{1100,7,6e4,3,2.5,2.5,1.6,1.7,false},{850,8.5,6e4,8,2.9,3,3,2.4,true},0,true,"rob the land behind the wall in most years",365},
        {"Narentines and the coast of Italy, 880",{1100,14,4e3,8,2.7,2.8,2,2,false},{750,14,6e4,18,2.9,3,3,2.2,true},180,true,"rob ships and coasts, Venice pays",880},
        {"Maori of the north and of the east coast, 1822",{1500,15,1e4,2,2.3,2.8,1.5,1.6,false},{1200,14,1.5e4,1.2,2.2,2.2,1.4,1.4,false},300,true,"fleets of canoes go for heads and people every summer",1822},
        {"Balanini and Celebes, 1840",{2300,27,2e3,15,2.3,3,2.3,1.8,true},{2300,27,9e4,8,2.5,2.6,2,1.7,true},400,true,"fleets go for people every year till 1848",1840},
        // Twenty-three more, where a ruler sent his own to rob, or forbade it, written down before his choice was reckoned; the hundred and thirty-nine above were looked at meanwhile, these were not.
        {"Sale and the coasts of Portugal, 1630",{500,18,1e5,12,3,3.4,3.1,2.5,true,.02},{850,15,9e4,20,3.1,3.6,3.6,3,true,.02},400,true,"rovers carry off people from the coasts, the ruler takes his tenth",1630},
        {"Tripoli and Sicily, 1680",{200,20,1e5,3,2.9,3.3,3,2.3,true,.01},{600,17,2.5e4,45,3.2,3.6,3.6,3.2,true},450,true,"corsairs of the pasha",1680},
        {"Knights of Rhodes and the Levant, 1480",{650,19,1.5e3,40,3,3.3,3.3,2.8,true},{500,19,5e4,20,3,3.1,3.1,2.3,true},400,true,"galleys go out every year under leave of the order",1480},
        {"Aydin and the Aegean isles, 1335",{650,17,1e4,20,2.9,3,2.9,2.2,true},{500,17,1e4,15,3,3.1,3.2,2.4,true},80,true,"the emir leads fleets for people and goods",1335},
        {"Maguindanao and the Visayas, 1600",{2300,27,1.5e4,8,2.4,2.7,2.2,1.7,true},{2300,27,6e4,8,2.4,2.5,2.2,1.7,true},350,true,"the sultan's fleets go for people",1600},
        {"Arakan and Bengal, 1630",{3500,26,3e4,12,2.8,3,2.7,2.1,true,.05},{2000,26,1e5,90,3,3.2,3.2,2.4,true,.1},200,true,"fleets carry off people from the delta every year, half to the king",1630},
        {"Aceh and the coast of Malaya, 1620",{2500,27,3e4,12,2.8,3,2.9,2.1,true,.05},{2500,27,5e4,5,2.6,2.8,2.6,1.9,true},300,true,"the sultan's fleets lead off thousands",1620},
        {"Bornu and those south of it, 1820",{500,28,1.5e5,10,2.5,2.5,2.3,1.6,true},{900,27,1.5e5,7,2.3,2.2,1.3,1.4,false},0,true,"the ruler's riders go for people every dry season",1820},
        {"Dahomey and the Mahi, 1780",{1100,27,1.5e4,20,2.6,2.7,1.8,1.6,false},{1100,27,2e4,12,2.5,2.4,1.5,1.4,false},0,true,"the king's host goes for people every year",1780},
        {"Sennar and the Nuba hills, 1750",{400,28,1.5e5,6,2.6,2.5,2.2,1.7,true,.02},{650,27,5e4,8,2.4,2.3,1.3,1.4,false},0,true,"riders sent for people every year",1750},
        {"Dagestan and Georgia, 1760",{600,8,3e4,12,2.8,2.9,2.5,2,false},{900,11,5e4,12,3,3,3,2.2,true},0,true,"bands carry off people and beasts every year",1760},
        {"Morocco and Portugal, 1790",{500,18,4e5,11,3.1,3.5,3.2,2.7,true,.02},{850,15,9e4,32,3.4,4,4,4,true,.02},300,false,"none after the treaty of 1774",1790},
        {"England and Norway, 1250",{800,9.5,1.3e5,30,3,3.3,3.4,2.8,true},{1200,4,2e5,2,2.8,3,2.8,2.4,true},600,false,"none, the kings have a treaty, wool and grain for fish",1250},
        {"Venice and Egypt, 1450",{900,13,3e4,50,3.2,3.6,3.7,3.4,true},{50,22,3e4,110,3,3.2,3.2,2.4,true,.8},2300,false,"none, they deal",1450},
        {"Japan and Korea, 1460",{1700,14,1e5,30,3,3.4,2.8,2.7,true,.06},{1250,12,1.5e5,35,3.1,3.2,3.2,2.6,true,.06},180,false,"few after the pact of 1443, ships with leave deal",1460},
        {"Burma and Siam, 1860",{1800,27,2e5,15,2.9,3.2,3.1,2.4,true,.05},{1500,27,3e5,14,2.9,3.2,3.2,2.4,true,.05},0,false,"none to live by",1860},
        {"Nepal and Tibet, 1830",{1800,15,1.4e5,25,3,3,2.9,2.1,true,.05},{450,3,2e5,2,2.8,2.7,2.8,1.9,true,.03},0,false,"none, a treaty and dealing",1830},
        {"Mongolia and north China, 1600",{230,1,1.5e6,.7,2.7,2.5,2.2,1.8,true,0,H},{520,11,1e6,80,3.4,3.6,3.6,3.1,true,.08,F},0,false,"few after 1571: titles, gifts and fairs for horses",1600},
        {"Sicily and Tunis, 1180",{600,17,2.5e4,30,3.1,3.2,3.3,2.6,true},{450,18,1.5e5,10,3,3.1,3.1,2.4,true},150,false,"none, a treaty, grain for gold",1180},
        {"Holland and Denmark, 1650",{800,9.5,3e4,60,3.6,4.3,4.3,5.5,true},{650,8,4e4,17,3.3,3.7,3.7,3.6,true},350,false,"none, they deal",1650},
        {"Prussia and Poland, 1690",{600,7,4e4,15,3.2,3.8,3.8,3.5,true},{600,7.5,4e5,16,3.2,3.6,3.6,3,true},0,false,"none to live by",1690},
        {"Bulgaria and Byzantium, 940",{600,11,1.5e5,10,2.8,2.8,2.7,2.1,true},{550,13,2e5,14,3,3.1,3.2,2.4,true},0,false,"none between 927 and 965, a marriage and yearly gifts",940},
        {"Liao and Song, 1050",{350,5,1.2e6,4,2.8,2.9,2.8,2.2,true,0,H},{650,13,1e6,55,3.3,3.5,3.5,3,true,.06,F},0,false,"none after the treaty of 1005, silk and silver each year",1050}};
    const char* eats[]={"mixed","meat","leaves","herds","fields"}; int right=0, n=0, unseen=0, told=0; for (const auto& c:all) { if (seen && n>=kSeen) break; const auto o=run(c); const bool robs=o.years>.3; const bool counts=!oneRules(c); ++n; told+=counts; right+=counts && robs==c.robbedThem; if (n>kSeen) unseen+=robs==c.robbedThem; std::printf("%-40s %s: %s rob %s, %.2f %% of what both live on, %.1f %% of that of the robbers, %.0f %% of the years%s; on the Earth %s\n",c.name,!counts ? "one rules both" : robs==c.robbedThem ? "as it was " : "NOT as it was",eats[int(o.a)],eats[int(o.b)],100*o.robbed,100*o.takers,100*o.years,o.gives ? ", dues are paid" : "",c.earth); }
    std::printf("%d of %d as they were; of the last %d, %d\n",right,told,std::max(n-kSeen,0),unseen); return 0;
}
