#include "../src/Thrust.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace aiverse::genesis; using namespace aiverse::genesis::choice;
namespace {
namespace th=thrust;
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
int main(int argc, char**) {
    int bad=0; const auto need=[&](bool ok, const std::string& who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who.c_str(),what); } };
    for (const auto& p:peoples()) {
        const auto home=phenomena::with(p.home,p.seed); const auto s=live(home,-10000,9000); const double up=upYear(s); const auto tale=phenomena::unfold(home,s,p.seed); 
        for (const double year:{-9000.,up-500,up,up+100,up+1000}) { const auto all=th::engines(tale,p.home,s,year); int have=0; std::vector<int> ids;
            if (argc>1) std::printf("== %s %.0f\n",p.name,year); for (const auto& q:all) { have+=!q.no; ids.push_back(q.id); if (argc>1 && !q.no) std::printf("  %4d v %.3g W/kg %.3g N/kg %.3g eff %.2f J/kg %.2g work %.2g tank %.2f T %.0f [%s] %s\n",q.id,q.exhaust,q.wattsPerKg,q.thrustPerKg,q.efficiency,q.fuelJkg,q.fuelWork,q.tank,q.hotK,th::kProofSaid[std::size_t(q.proof)].ru,q.ru.c_str());
                // Energy and momentum are kept, whatever it is.
                need(std::isfinite(q.exhaust+q.wattsPerKg+q.thrustPerKg+q.fuelWork) && q.fuelWork>=0 && q.thrustPerKg>0 && q.efficiency>0 && q.efficiency<=1 && q.exhaust<th::kC,q.en,"numbers"); if (q.fuelJkg>0) need(q.exhaust*q.exhaust/2<=q.fuelJkg*q.efficiency*(1+1e-9),q.en,"more jet than force"); need(q.exhaust<=0 || q.thrustPerKg*q.exhaust/2<=q.wattsPerKg*(1+1e-9) || q.push==th::Push::Glow,q.en,"more pull than its power gives"); need(q.exhaust>0 || q.sheetKgM2>0 || q.from==th::From::Around,q.en,"pushes on nothing"); if (q.sheetKgM2>0) need(q.thrustPerKg<=2*q.wattsPerKg/th::kC*(1+1e-9),q.en,"more than light has"); }
            std::sort(ids.begin(),ids.end()); need(std::adjacent_find(ids.begin(),ids.end())==ids.end(),p.name,"one number for two engines"); if (year<-8000) need(have==0,p.name,"engines before all craft"); }
        // The Earth is the measure: about the time it first flies it has a rocket of united stuffs and soon a drive of charged gas, with the numbers of ours. SSME: 4440 m/s, 720 N/kg; NSTAR: 30 km/s, 0.6, 280 W of jet on a kilogram.
        if (p.name==std::string("Earth")) { bool rocket=false, ions=false, early=false; for (const auto& q:th::engines(tale,p.home,s,up+50)) if (!q.no) { rocket=rocket || (q.push==th::Push::Nozzle && q.store==th::Store::Bond && q.exhaust>4000 && q.exhaust<4700 && q.thrustPerKg>400 && q.thrustPerKg<1500); ions=ions || (q.push==th::Push::Field && q.store==th::Store::Star && q.exhaust>2.5e4 && q.exhaust<5e4 && q.efficiency>.55 && q.efficiency<.85 && q.wattsPerKg>150 && q.wattsPerKg<2500); need(q.store!=th::Store::Pair && q.store!=th::Store::Fuse,p.name,"nuclei fused too soon"); } for (const auto& q:th::engines(tale,p.home,s,up-900)) early=early || (!q.no && q.exhaust>3000); for (const auto& q:th::engines(tale,p.home,s,up-150)) early=early || (!q.no && q.push==th::Push::Field); need(rocket,p.name,"no chemical rocket like ours"); need(ions,p.name,"no drive of charged gas like ours"); need(!early,p.name,"engines far too soon"); }
        if (p.name==std::string("Lethe")) for (const auto& q:th::engines(tale,p.home,s,up-20)) need(q.no || (q.push!=th::Push::Cross && q.push!=th::Push::Coil),p.name,"magnets without metal");
    }
    if (argc<2) std::puts(bad ? "thrust: FAILED" : "thrust: ok"); return bad ? 1 : 0;
}
