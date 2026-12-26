// What a history is told of a people (src/Kinfolk.h) and the bodies a visitor sees (src/Bestiary.h) are of the same ones, on many made-up planets and for many visitors.
//   kinfolk [table]
#include "../src/Kinfolk.h"
#include <cstdio>
#include <map>
#include <random>
#include <set>
using namespace aiverse::genesis;

int main(int c, char**) {
    std::mt19937_64 r(11); const auto from=[&](double a, double b) { return a+(b-a)*double(r()>>11)*0x1p-53; }; const auto wide=[&](double a, double b) { return std::exp(from(std::log(a),std::log(b))); };
    int bad=0, some=0, like=0, under=0, afloat=0; const auto need=[&](bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAILED: %s\n",what); } }; std::map<std::string,int> from_;
    for (int k=0;k<24;++k) {
        bestiary::Input in; auto& e=in.planet.env; const double air=wide(.5,5); e.gravity_mg=std::llround(wide(250,2600)); e.temperature_C=std::llround(from(-30,38)); e.pressure_Pa=std::llround(1e5*air); e.oxygen_permille=std::llround(from(150,330)/std::max(1.,air*.6)); e.light_permille=std::llround(wide(200,1500));
        const double sea=from(0,1); e.ocean_permille=std::llround(sea<.2 ? from(850,990) : from(100,850)); e.rain_mm=std::llround(from(60,2600)); e.carbon_ppm=400; in.seed=r(); in.starK=from(3000,7000); in.ageGyr=from(4.1,8); in.airKg=1.2*air;
        const auto beasts=bestiary::make(in); in.upright=in.strange=true; std::set<long> weights;
        for (int n=0;n<8;++n) { in.who=n ? "test"+std::to_string(n) : ""; const auto seen=bestiary::kindredFor(in,beasts); const auto told=kinfolk::of(in,kinfolk::wantsBeasts(in) ? beasts : std::vector<bestiary::Species>{}); const auto& t=told.traits;
            need(seen.empty()==!t.present,"a history of nobody, or none of somebody"); if (seen.empty() || !t.present) continue; ++some; like+=told.like; under+=told.under; afloat+=told.afloat; ++from_[t.forebear]; weights.insert(std::lround(t.massKg*1000));
            need(seen[0].genome.guise==creature::hominid::Man && std::fabs(seen[0].massKg/t.massKg-1)<1e-9,"others are told of than are seen"); need(std::fabs(seen[0].genome.trunk/t.heightM-1)<.02,"another height"); need(told.like==(seen[0].genome.face.kin!=creature::hominid::Strange),"another kind of body");
            need(std::isfinite(t.lifeYears+t.grownYears+t.foodKgDay+t.loadKg+t.walkMps+t.coldC+t.hotC) && t.massKg>1 && t.massKg<(told.under ? 5000 : 2000) && t.lifeYears>15 && t.lifeYears<250 && t.grownYears<t.lifeYears && t.foodKgDay>0 && t.loadKg>0 && t.band>=4 && t.band<=1000 && t.coldC<t.warmC && t.hotC>t.warmC,"numbers no body has");
            const auto again=kinfolk::of(in,beasts).traits; need(again.massKg==t.massKg && again.lifeYears==t.lifeYears && again.band==t.band,"another people at the next visit");
            if (c>1) std::printf("%2d %-6s %-9s %.2f g %5.1f C  %.2f m %5.0f kg  lives %3.0f grown %2.0f  eats %.1f kg  band %2d  %s%s%s\n",k,in.who.c_str(),t.forebear.c_str(),t.gravity,t.warmC,t.heightM,t.massKg,t.lifeYears,t.grownYears,t.foodKgDay,t.band,t.fire ? "fire" : "no fire",told.under ? ", under water" : "",told.afloat ? ", afloat" : ""); }
        need(weights.size()!=1,"all visitors meet the same people"); }
    { bestiary::Input in; in.seed=7; need(kinfolk::fate(in)==7,"what was reckoned for all has changed"); in.who="a"; const auto a=kinfolk::fate(in); in.who="b"; need(a!=kinfolk::fate(in) && a!=kinfolk::fate(in,own::Of::towns) && a!=7,"two visitors, one fate"); }
    for (std::uint64_t n=1;n<=8;++n) for (int giant:{0,1}) { bestiary::Input in; auto& e=in.planet.env; e.gravity_mg=giant ? 2500 : 130; e.temperature_C=giant ? -108 : -170; e.pressure_Pa=giant ? 100000 : 100; e.oxygen_permille=0; e.light_permille=1200; e.ocean_permille=giant ? 0 : 1000; e.carbon_ppm=400; in.seed=n*7919; in.who="test"; in.strange=true; in.upright=true; in.airKg=giant ? 1.2 : 0; in.starK=5700; in.ageGyr=6;
        in.world.kind=giant ? minds::World::giant : minds::World::shell; if (giant) { in.world.barK=165; in.world.mu=2.3; } else { in.world.heatWm2=.04; in.world.waterKm=100; }
        const auto seen=bestiary::kindredFor(in,{}); const auto told=kinfolk::of(in); need(!seen.empty() && told.traits.present,"nobody under the ice or in the clouds"); if (seen.empty() || !told.traits.present) continue;
        need(!told.ashore() && told.under==!giant && told.afloat==bool(giant),"towns on land for those who have none"); need(std::fabs(seen[0].massKg/told.traits.massKg-1)<1e-9,"others are told of under the ice or in the clouds than are seen"); }
    std::printf("kinfolk: %d peoples, %d stand as we do, %d under water, %d afloat; %d wrong\n",some,like,under,afloat,bad); for (const auto& [w,n]:from_) std::printf("  %3d %s\n",n,w.c_str()); return bad || some<60 || like==some || !like;
}
