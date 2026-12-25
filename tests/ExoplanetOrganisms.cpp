// Limits of Earth's organisms on real planets (src/ExoplanetOrganisms.h, ExoplanetOcean.h):
// places on Earth where life was looked for, the four suitabilities of Apai et
// al. (2025), the Solar System, and the `organisms` keys of the reply. Writes
// the tables of docs/organisms.md for mode parity.
#include "ExoplanetOrganismsCheck.h"
#include "ExoplanetReply.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>

namespace {
namespace x=aiverse::genesis::exoplanet;
namespace o=x::organisms;
int failed=0;
void check(bool ok,const std::string& what) { if (!ok) { ++failed; std::cerr<<"FAIL "<<what<<"\n"; } }
const o::Outcome& of(const std::vector<o::Outcome>& all,const std::string& id) {
    for (const auto& a : all) if (id==a.group->id) return a;
    throw std::runtime_error("no group "+id);
}
}

int main(int argc,char** argv) {
    // Ice-brine equilibrium: 0.823 at -20 C, 0.679 at -40 C (Murphy & Koop 2005).
    check(std::fabs(o::iceActivity(253.15)-0.8227)<1e-3 && std::fabs(o::iceActivity(233.15)-0.6792)<1e-3,"water activity over ice");
    check(o::iceActivity(273.15)==1 && o::iceActivity(273.14)>0.999,"water activity at 0 C");

    for (const auto& s : o::check::sites()) check(o::check::viable(s)==s.alive,std::string("site ")+s.name+", "+s.group);

    // Ocean pH: waters of known pH, then the shape of the answer.
    namespace sea=x::ocean;
    for (const auto& w : o::check::waters()) check(w.pH>=w.low && w.pH<=w.high,std::string("pH of ")+w.what+": "+std::to_string(w.pH));
    for (double co2 : {10.0,1e3,1e5,1e6}) for (double T : {275.0,300.0,350.0}) {
        const double low=sea::solve(T,co2,sea::calciumRich).pH, mid=sea::solve(T,co2,sea::seaWater).pH, high=sea::solve(T,co2,sea::balanced).pH;
        check(sea::solve(T,co2,sea::plain).pH<low && low<mid && mid<high,"order of the pH range");
        check(sea::solve(T,2*co2,sea::seaWater).pH<mid,"more CO2, more acid");
    }
    check(std::fabs(sea::floorIcePa(273.31)-632.4e6)<1e5 && sea::floorIcePa(300)>0.9e9 && sea::floorIcePa(300)<1.1e9,"ice VI melting curve");
    for (const auto& r : o::check::oceans()) {
        check(r.acid.low<r.acid.high && r.acid.rock==x::known(r.acid.estimate),std::string("ocean of ")+r.name);
        if (r.acid.rock) check(r.acid.low<r.acid.estimate && r.acid.estimate<r.acid.high,std::string("estimate inside the range: ")+r.name);
    }
    check(!sea::acidity(x::derive(x::catalog::mars())).judged,"no pH without surface water");

    const auto all=o::check::compare();
    for (const auto& c : all) {
        const std::string id=std::string(c.what->planet)+" "+c.what->organism;
        // Their program, run here, is their table to a point (they give whole percent).
        check(std::fabs(c.program.percent-c.what->published)<=1,id+": published number not reproduced");
        // The greenhouse in their text does not give their table.
        check(c.what->published-c.text.percent>5,id+": the article's text now gives its table");
        for (const auto& [air,s] : c.ours) {
            // At their pressures no air of N2 and CO2 warms the planet as much as
            // they assume, not even at two sigma below their mean.
            if (air==o::check::Air::nitrogen || air==o::check::Air::carbon)
                check(s.warmingK<c.what->warmingK-2*c.what->warmingSigmaK,id+": the column reaches their greenhouse");
            check(s.anywhere>=s.mean,id+": anywhere includes the mean");
        }
    }

    const auto earth=o::assess(x::derive(x::catalog::earth()));
    for (const auto& a : earth) check(a.surface.mean && a.surface.limit.empty(),std::string("Earth: ")+a.group->id);
    const auto venus=o::assess(x::derive(x::catalog::venus()));
    for (const auto& a : venus) check(!a.surface.anywhere && !a.underIce,std::string("Venus: ")+a.group->id);
    const auto mars=o::assess(x::derive(x::catalog::mars()));
    for (const auto& a : mars) check(!a.surface.mean,std::string("Mars surface: ")+a.group->id);
    check(of(mars,"methanogens").underIce && of(mars,"bacteria").underIce,"Mars: water under the ice suits chemistry-fed microbes");
    check(!of(mars,"cyanobacteria").underIce && !of(mars,"animals").underIce,"Mars: no light and no oxygen under the ice");

    // Enough oxygen does not help animals in an air with too much CO2 (old planets
    // of red dwarfs), and every reason is named.
    o::Conditions air;
    air.meanK=air.coldestK=air.warmestK=293; air.pressurePa=2e5; air.oxygenPa=2.1e4; air.carbonDioxidePa=1e5;
    const auto& animals=o::check::group("animals");
    check(o::judge(animals,air).limit=="too much CO2","animals under 1 bar of CO2");
    air.oxygenPa=10;
    check(o::judge(animals,air).limit=="too little O2, too much CO2","both reasons named");
    air.oxygenPa=2.1e4; air.carbonDioxidePa=40;
    check(o::judge(animals,air).mean,"animals in Earth's air");

    // pH: ruled out only when the whole possible range is outside the limits.
    air.lowPH=3.5; air.highPH=6;
    auto acid=o::judge(o::check::group("cyanobacteria"),air);
    check(acid.mean && acid.acidityOpen,"part of the pH range too acid");
    air.highPH=3.8;
    check(o::judge(o::check::group("cyanobacteria"),air).limit=="too acid","all of the pH range too acid");
    air.lowPH=11; air.highPH=12;
    check(o::judge(animals,air).limit=="too alkaline","too alkaline for animals");

    // The reply: off by default, a block with limits and sources on request.
    using aiverse::plugins::json::parseOr;
    const auto plain=parseOr(x::reply::reply(R"({"planet":"trappist-1e","evolve":false,"biomes":false})"));
    check(!plain.find("organisms"),"organisms only on request");
    const auto asked=parseOr(x::reply::reply(R"({"planet":"earth","evolve":false,"biomes":false,"organisms":true})"));
    check(asked["organisms"]["groups"].arr.size()==o::groups().size(),"organisms in the reply");
    const double pH=asked["organisms"]["ocean"]["pH"].num();
    check(pH>7.9 && pH<8.3,"Earth's ocean pH in the reply");
    const auto deep=parseOr(x::reply::reply(R"({"planet":"lhs-1140b","evolve":false,"biomes":false,"organisms":true})"));
    check(!deep["organisms"]["ocean"].find("pH") && !deep["organisms"]["ocean"]["rockContact"].b && deep["organisms"]["ocean"].find("lowPH"),"no estimate over high-pressure ice");
    const auto spread=parseOr(x::reply::reply(R"({"planet":"trappist-1f","evolve":false,"biomes":false,"uncertainty":16})"));
    check(spread["uncertainty"]["organismsPermille"].find("methanogens")!=nullptr,"organisms in the uncertainty block");
    bool threw=false;
    try { x::reply::reply(R"({"planet":"earth","organisms":1})"); } catch (const std::invalid_argument&) { threw=true; }
    check(threw,"organisms must be a boolean");

    const auto table=o::check::markdown(all);
    if (argc>1) std::ofstream(argv[1])<<table;
    std::cout<<table;
    return failed ? 1 : 0;
}
