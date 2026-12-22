// Is there water (src/ExoplanetWater.h, key `water` of `exoplanet`): the
// composition curves against their table and Earth, the day-side heat against
// JWST's measured eclipses, the starspots against Rackham et al. (2018), and
// TOI-715 b as the worked example. Writes the replies for mode parity.
#include "ExoplanetCatalog.h"
#include "ExoplanetWater.h"
#include "engine/platform/PluginJson.h"
#include "engine/platform/Plugins.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace aiverse;
namespace ex=aiverse::genesis::exoplanet;
namespace w=ex::water;
using V=plugins::json::Value;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

namespace {
std::string dumped;
V ask(const std::string& args,bool expected=true) {
    plugins::Result result;
    plugins::call("genesis","exoplanet",args,[&](const plugins::Result& r) { result=r; });
    plugins::pump();
    if (result.ok!=expected) std::cerr<<args<<" -> "<<result.error<<"\n";
    CHECK(result.ok==expected);
    dumped+=args+"\n"+result.data+"\n";
    return plugins::json::parseOr(result.data);
}
bool near(double a,double b,double tolerance) { return std::fabs(a-b)<=tolerance; }

void curves() {
    // The table's own points, and Earth (core 32.5 %) within 1 %.
    CHECK(near(w::radius(4,0.3,0),1.47,1e-9) && near(w::radius(4,0,0.5),1.85,1e-9) && near(w::radius(1,1,0),0.823,1e-9));
    CHECK(near(w::radius(1,w::earthIron,0),1,0.01));
    for (double iron : {0.0,0.325,0.5}) for (double m=0.1;m<30;m*=1.3) {
        CHECK(w::radius(m*1.01,iron,0)>w::radius(m,iron,0));
        double last=0;
        for (double x=0;x<=1;x+=0.05) { const double r=w::radius(m,iron,x); CHECK(r>last); last=r; }
        CHECK(near(w::massAt(w::radius(m,iron,0.2),iron,0.2)/m,1,1e-6));
        CHECK(near(w::shareAt(m,w::radius(m,iron,0.2),iron),0.2,1e-6));
    }
}
// Eclipses measured at 15 um (uniform reanalysis, doi 10.3847/1538-3881/ae5ba5:
// depth, error, the planet's size and distance in star radii, T_max).
void eclipses() {
    struct Row { const char* name; double teff,size,distance,depth,error,maxK; bool bare; };
    const Row rows[]={
        {"TRAPPIST-1 b",2566,0.0859,20.84,840,58,508,true},{"TRAPPIST-1 c",2566,0.0844,28.55,397,69,434,false},
        {"LHS 1140 c",3096,0.0528,26.88,273,43,539,true},{"TOI-1468 b",3376,0.0346,12.20,311,31,873,false},
        {"GJ 3929 b",3384,0.0318,17.05,160,26,743,true},{"LTT 3780 b",3358,0.0321,6.79,312,38,1167,true},
        {"LHS 1478 b",3415,0.0439,16.35,138,53,763,false}};
    int agree=0;
    for (const auto& r : rows) {
        const double light=ex::detail::sigma*r.teff*r.teff*r.teff*r.teff/(r.distance*r.distance);
        const auto black=w::bareSide(light,0,r.teff,r.size), rock=w::bareSide(light,0.1,r.teff,r.size);
        CHECK(near(black.emittedK,r.maxK,5));
        const bool in=std::fabs(rock.depthPpm-r.depth)<2*r.error;
        CHECK(!r.bare || std::fabs(rock.depthPpm-r.depth)<1.5*r.error);
        agree+=in;
        ex::column::Air air;
        air.g=10; air.backgroundPa=0; air.wet=0;
        double last=rock.depthPpm;
        for (double pa : {1e4,1e5,1e6}) {
            air.co2Pa=pa;
            const auto s=w::airSide(air,light,0.1,0,r.teff,r.size);
            CHECK(s.depthPpm<last && s.f>=0.25 && s.f<=2.0/3);
            last=s.depthPpm;
        }
        // 10 bar of CO2 is excluded on b, and on c as Zieba et al. (2023) found.
        if (std::string(r.name)=="TRAPPIST-1 b") CHECK((r.depth-last)/r.error>5);
        if (std::string(r.name)=="TRAPPIST-1 c") CHECK((r.depth-last)/r.error>3);
    }
    // Known misses: TOI-1468 b is hotter than any bare rock; TRAPPIST-1 c and
    // LHS 1478 b are cooler than a dark one (bright rock or thin air).
    CHECK(agree==4);
}
void planets() {
    const std::string toi=R"({"name":"TOI-715 b","distancePc":42.46,"starTemperatureK":3075,"starLuminositySun":0.00461,"starMassSun":0.225,)"
        R"("starRadiusSun":0.24,"ageGyr":6.6,"semiMajorAU":0.083,"periodDays":19.288004,"radiusEarth":1.55,"errors":{"radiusEarth":0.064},"evolve":false,"biomes":false,"water":true)";
    const auto v=ask(toi+"}")["water"];
    const auto& d=v["density"];
    CHECK(d["verdict"].str()=="mass-unknown");
    // Dransfield et al. (2024): ~4.5 m/s for a rock of ~7 Earth masses, ~1.3 for a water world of ~2.
    CHECK(near(d["massFor"]["halfWater"]["massEarth"].num(),2.2,0.3) && near(d["massFor"]["halfWater"]["starWobbleMS"].num(),1.4,0.2));
    CHECK(near(w::wobble(7,0.225,19.288,0),4.5,0.1));
    CHECK(d["massFor"]["earthLikeRock"]["massEarth"].num()>d["massFor"]["rockWithoutIron"]["massEarth"].num());
    CHECK(d["hiddenOceans"].num()>100);
    const auto& day=v["dayside"];
    CHECK(day["bareRock"]["eclipse15umPpm"].num()>2*day["carbonDioxide1Bar"]["eclipse15umPpm"].num());
    CHECK(day["eclipsesRockOrCarbonDioxide"].num()>30);
    const auto& s=v["starspots"];
    CHECK(s["falseWaterSmallSpotsPpm"].num()>5*s["clearAirPpm"].num() && s["hydrogenAirPpm"].num()>8*s["clearAirPpm"].num());
    // The vapour stays below the cold trap: a few ppm, less than small spots fake, out of reach.
    const auto& vapour=v["vapour"]["clear"];
    CHECK(vapour["water"]["ppm"].num()>0.1 && vapour["water"]["ppm"].num()<10 && vapour["water"]["transits3"].isNull());
    CHECK(vapour["carbonDioxide"]["ppm"].num()>3*vapour["water"]["ppm"].num());
    // A mass decides: 5 Earth masses are rock, 2 need water or gas.
    CHECK(ask(toi+R"(,"massEarth":6.5})")["water"]["density"]["verdict"].str()=="rock-suffices");
    CHECK(ask(toi+R"(,"massEarth":2.2})")["water"]["density"]["verdict"].str()=="water-or-gas");
    // Every catalogue planet answers.
    for (const auto& e : ex::entries) {
        const auto x=ask(std::string(R"({"planet":")")+e.id+R"(","evolve":false,"biomes":false,"water":true})")["water"];
        const std::string verdict=x["density"]["verdict"].str(), id=e.id;
        if (id=="earth" || id=="venus" || id=="mars") CHECK(verdict=="rock-suffices");
        if (id=="k2-18b") CHECK(verdict=="gas-envelope");
        if (id=="proxima-b" || id=="teegarden-b") CHECK(verdict=="radius-unknown" && x["dayside"]["skipped"].str()=="no-transit" && x["vapour"]["skipped"].str()=="no-transit");
        // Cadieux et al. (2024): 9-19 % water by mass.
        if (id=="lhs-1140b") CHECK(x["density"]["waterPermille"].num()>90 && x["density"]["waterPermille"].num()<190);
    }
    CHECK(!ask(R"({"planet":"earth"})").find("water"));
    ask(R"({"planet":"earth","water":1})",false);
}
}
int main(int argc,char** argv) {
    try {
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        curves(); eclipses(); planets();
        if (argc>1) std::ofstream(argv[1],std::ios::binary)<<dumped;
        std::cout<<"exoplanet water: ok\n";
        return 0;
    } catch (const std::exception& e) { std::cerr<<"FAILED "<<e.what()<<"\n"; return 1; }
}
