#include "../src/Skymetal.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace aiverse::genesis; using namespace aiverse::genesis::choice;
namespace {
namespace sky=skymetal;
Rock moon(const char* name, double km, double g, double farKm, double earths, bool icy=true) { Rock r; r.name=name; r.radiusM=km*1000; r.icy=icy; r.kg=g*9.80665*r.radiusM*r.radiusM/6.6743e-11; r.liftJkg=g*9.80665*r.radiusM+earths*3.986004e14/(farKm*1000)/2; return r; }
Rock world(const char* name, double earthR, double earths, bool giant) { Rock r; r.name=name; r.radiusM=earthR*6.371e6; r.kg=earths*5.972e24; r.liftJkg=6.6743e-11*r.kg/r.radiusM; r.giant=giant; return r; }
struct People { const char* name; Home home; std::uint64_t seed=1; };
std::vector<People> peoples() {
    std::vector<People> o(4); const auto ground=[](double G, double R, double age, double pa, double o2, double C, double rain, double cloud, double flux, double day, double red, double shore, double haze, bool ember, double kg) { nation::Ground g; g.gravityG=G; g.radius=R; g.ageGyr=age; g.airPa=pa; g.molar=.028968; g.oxygenPermille=o2; g.warmC=C; g.rainMm=rain; g.cloud=cloud; g.flux=flux; g.dayHours=day; g.red=red; g.mats=1; g.ice=0; g.shore=shore; g.sea=.5; g.haze=haze; g.moons=1; g.ember=ember; g.bodyKg=kg; g.of(); return g; };
    const auto folk=[](double kg, double lives, double food, double grown, int band, double G, double rain, double warm) { kindred::Traits t; t.massKg=kg; t.lifeYears=lives; t.foodKgDay=food; t.grownYears=grown; t.band=band; t.gravity=G; t.warmC=warm; t.loadKg=22*std::pow(kg/66,.67)/G; return folkOf(t,rain); };
    o[0]={"Vihor",{ground(.744,5.22422e6,5,80000,200,17,361,.31067,1.004,19,4.23529,.5037,1.27e-4,true,33.3),folk(33.3,65.7,1.018,15.44,41,.744,361,17),starswarm::sunOf(5600,.93,.96),.92,.918,{moon("d1",958,.0819,534800,210),moon("d2",1040,.0889,1075000,210),moon("d3",1180,.1009,1717000,210),moon("d4",1138,.0973,2743000,210),moon("d5",1162,.0994,6096000,210),moon("e1",585,.05,229400,19),moon("e2",703,.0601,332500,19),moon("e3",515,.044,524700,19),world("d",12.1,210,true)}}};
    o[1]={"Aera",{ground(.579,4.58712e6,6,220000,220,23,769,.453429,.857,31,2,.493,1.72e-4,false,117.1),folk(117.1,75.3,2.614,17.69,36,.579,769,23),starswarm::sunOf(4900,.81,.78),.63,.554,{moon("d1",669,.0572,461400,60),moon("d2",663,.0567,781500,60),moon("d3",642,.0549,1248000,60),moon("d4",1141,.0976,1994000,60),moon("e1",558,.0477,208400,14),moon("e2",686,.0587,291700,14),moon("e3",556,.0476,458200,14),moon("e4",272,.0233,2078000,14),world("d",8.6,60,true)}}};
    o[2]={"Lethe",{ground(.333,3.8226e6,4,90000,350,16,693,.43044,.859,40,1.32,.3013,9.9e-5,false,120.9),folk(120.9,74.4,2.677,17.48,43,.333,693,16),starswarm::sunOf(5200,.85,.88),.8,.51,{moon("d1",1277,.1092,466500,95),moon("d2",884,.0756,735800,95),moon("d3",995,.0851,1173000,95),moon("d4",1014,.0867,1875000,95),world("d",9.4,95,true)}}};
    o[3]={"Earth",{ground(1,6.371e6,4.57,101325,210,15,900,.6,1,24,2,.3,1.2e-4,true,65),folk(65,70,1.7,16,40,1,900,15),{},1,.29,{moon("Moon",1737,.1654,384400,1,false),world("Mercury",.383,.0553,false),world("Mars",.532,.107,false),moon("Callisto",2410,.126,1883000,318),moon("Ganymede",2634,.146,1070000,318),moon("Europa",1561,.134,671000,318),moon("Titania",788,.0385,436000,14.5),moon("Rhea",764,.027,527000,95),world("Jupiter",10.97,318,true)}}};
    { auto& g=o[3].home.ground; g.trees=.4; g.mats=0; g.grass=.5; g.sea=.71; g.of(); }
    const std::uint64_t seeds[]{4468190397735251018ull,3494234200859727643ull,13215072922352740745ull,1}; for (int i=0;i<4;++i) { o[std::size_t(i)].seed=seeds[i]; ores(o[std::size_t(i)].home,seeds[i]); } return o;
}
}
/// A line for each people: what it begins with, for the scene (tools/world/mines.py writes it into systems.json). after: years from the way up.
static void tell(const People& p) {
    const auto c=sky::caseOf(phenomena::with(p.home,p.seed),p.seed); const auto o=sky::decide(c,10,0); if (!o.goes) return; const auto& w=o.works; const auto made=[&](sky::Made m) { return w.made[std::size_t(m)]>=0 ? "true" : "false"; };
    std::printf("{\"name\":\"%s\",\"after\":%.0f,\"kind\":%d,\"wide\":%.0f,\"light\":%.4g,\"plant\":%.4g,\"skin\":%s,\"loop\":%s,\"drinks\":%s,\"leaf\":%s,\"far\":%s}\n",p.name,o.year-upYear(c.story),int(w.rock.kind),w.rock.wide,w.lightM2,w.plant,made(sky::Made::Skin),made(sky::Made::Loop),w.by[std::size_t(sky::Need::Part)]==sky::Act::Melt ? "false" : "true",w.made[int(sky::Made::Light)]==int(Stuff::Living) ? "true" : "false",w.there ? "true" : "false");
}
int main(int argc, char** argv) {
    const auto all=peoples(); if (argc>1 && std::string(argv[1])=="told") { for (const auto& p:all) tell(p); return 0; } int bad=0; const auto need=[&](bool ok, const char* who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who,what); } }; const double rubble=argc>1 ? std::atof(argv[1]) : 1; std::vector<sky::Case> cases;
    for (const auto& p:all) {
        const auto c=sky::caseOf(p.home,p.seed,rubble); const double up=upYear(c.story); const auto o=sky::decide(c,10,argc>1 ? 2000 : 0); const auto& w=o.goes ? o.works : o.nearest; std::printf("%-6s %s, %.0f years after leaving the planet; %s; cost %.3g, gives %.3g a year, %.3g kg a year\n",p.name,sky::kWhySaid[int(o.why)].en,o.year-up,sky::told(w,false).c_str(),w.once,w.use,w.kgYear);
        if (argc>1) for (const auto& q:o.later) std::printf("   %+.0f %s\n",q.year-up,sky::told(q.works,true).c_str());
        cases.push_back(c); if (argc>1) continue; need(o.goes && o.year>=up && o.aimed<=o.year,p.name,"when"); need(w.use>w.keep && o.worth.net>0 && std::isfinite(o.worth.net),p.name,"goes at a loss"); need(w.toll<=0,p.name,"does what it has not learnt"); need(w.lost>=0 && w.lost<=.8 && w.kgYear*w.years<=w.rock.mass,p.name,"brings more than there was");
        // Nothing useless aboard, and nothing they never met.
        for (int m=0;m<sky::kMades;++m) need((w.made[std::size_t(m)]>=0)==(w.kg[std::size_t(m)]>0),p.name,"a part that does nothing"); for (auto a:w.by) need(a!=sky::Act::None && c.met[std::size_t(a)]<=o.year,p.name,"a phenomenon they have not met");
        for (int i=0;i<kSkills;++i) need(w.asks[std::size_t(i)]<=14,p.name,"skill"); need(!sky::told(w,true).empty(),p.name,"no words");
        const auto k=sky::market(c,o.year,{}); const auto a=sky::best(c,k,true), b=sky::best(c,k,true); need(a.ok && a.w.id()==b.w.id() && a.net==b.net,p.name,"not the same twice");
        // The year they leave the planet nobody has the skill and the ships for it at once, but those who know most.
        const auto first=sky::best(c,sky::market(c,up,{}),false); if (o.year>up) need(!first.ok || first.net<=0,p.name,"waits for nothing");
    }
    if (argc>1) return 0;
    // Lethe never came to magnets: no field in what it does.
    need(cases[2].met[int(sky::Act::Throw)]>1e29,"Lethe","magnets"); const auto lethe=sky::decide(cases[2],10,0); for (auto a:lethe.works.by) need(a!=sky::Act::Throw && a!=sky::Act::Draw && a!=sky::Act::Brake && a!=sky::Act::Stir,"Lethe","a field without magnets"); need(lethe.works.made[int(sky::Made::Skin)]>=0,"Lethe","holds a melt without a field or a skin");
    // Those who stay. The rest is the same, one number is other.
    { auto c=cases[0]; c.rubble=0; need(sky::decide(c).why==sky::Why::NoRubble,"no small bodies","goes"); }
    { auto c=cases[0]; c.rubble=1e-9; need(!sky::decide(c,200,0).goes,"hardly any small bodies","goes"); }
    { auto h=all[0].home; h.ground.gravityG=2.5; h.ground.radius*=1.8; h.ground.of(); need(sky::decide(sky::caseOf(h,all[0].seed,1,-6000)).why==sky::Why::Bound,"early","gathers metal beyond a planet they have not left"); }
    // In the count of Choice.h: they leave the planet when they did, take the metal later and by themselves, and the rocks near by run out.
    { auto h=phenomena::with(all[0].home,all[0].seed); const auto in=sky::quarry(h,all[0].seed); double first=0, sum=0, last=0, most=0, dear=0, cheap=1e30; h.quarry=[&](const weigh::Purse& p, const Beyond& b) { const auto q=in(p,b); if (q.kgYear>0) { if (first<=0) first=p.year+1e6; sum+=q.kgYear*5; most=std::max(most,q.kgYear); cheap=std::min(cheap,q.work); dear=std::max(dear,q.work); } last=q.kgYear; return q; };
      const auto s=live(h,-10000,9000); const double up=upYear(s); need(up==upYear(cases[0].story),"quarry","moves the year they leave"); need(first-1e6>up,"quarry","metal before the way up"); need(sum>1e9 && sum<1e15 && last<most*.5 && dear>cheap*1.5,"quarry","never gets scarcer"); }
    { const auto near=sky::rock(metals::Rubble::Core,60), next=sky::rock(metals::Rubble::Core,60,1,1000); need(next.dv>near.dv*5,"rocks","the taken come back"); }
    { const auto far=sky::rock(metals::Rubble::Core,170), near=sky::rock(metals::Rubble::Core,20); need(far.dv>near.dv && far.mass>near.mass*500 && far.spinS>near.spinS,"rocks","the bigger the rarer"); }
    std::puts(bad ? "skymetal: FAILED" : "skymetal: ok"); return bad ? 1 : 0;
}
