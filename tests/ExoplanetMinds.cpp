// Minds from a planet's data (src/ExoplanetMinds.h): odds under both readings,
// habitat, the technology ladder and its physical gates, the reply key.
// Writes the table for numeric-mode parity.
#include "ExoplanetCatalog.h"
#include "ExoplanetMinds.h"
#include "ExoplanetReply.h"
#include "Fire.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace ex=aiverse::genesis::exoplanet;
namespace mi=aiverse::genesis::exoplanet::minds;

namespace {
// A planet with one derived quantity changed (the ladder reads only quantities).
ex::Planet with(ex::Planet p,const char* key,double v) {
    for (auto& q : p.quantities) if (std::string(q.key)==key) q.value=v;
    return p;
}
}

int main(int argc,char** argv) {
    std::ostringstream out;
    int failed=0;
    auto check=[&](bool ok,const std::string& what) { if (!ok) { ++failed; std::cerr<<"FAIL "<<what<<"\n"; } };
    char b[640];
    for (const auto& e : ex::entries) {
        const auto r=mi::assess(e.make());
        std::snprintf(b,sizeof b,"%-12s hard ever %.3g vsEarth %.3g median %.3g | gated ever %.3g vsEarth %.3g median %.3g | %-9s at %.3g Gyr ceiling %-11s fuel x%.3g\n",
                      e.id,r.hard.ever,r.hard.vsEarth,r.hard.medianGyr,r.gated.ever,r.gated.vsEarth,r.gated.medianGyr,r.habitat,r.atGyr,mi::name(r.ceiling),r.fuelVsEarth);
        out<<b;
        out<<"  stopped by: "<<(r.stoppedBy.empty() ? "-" : r.stoppedBy)<<"\n";
        if (std::string(r.habitat)!="none") out<<"  body: size x"<<ex::number(r.body.sizeVsEarth)<<", "<<r.body.supportLegs<<" legs, vision "
           <<ex::number(r.body.visionLowNm)<<"-"<<ex::number(r.body.visionHighNm)<<" nm, "<<r.body.sense<<", "<<r.body.days<<"\n";
        const std::string id=e.id;
        if (id=="earth") {
            // Earth against itself, a land people that reaches space.
            check(r.hard.vsEarth>0.99 && r.hard.vsEarth<1.01 && r.gated.vsEarth>0.99 && r.gated.vsEarth<1.01,"earth vsEarth = 1");
            check(std::string(r.habitat)=="land","earth on land");
            check(r.ceiling==mi::Rung::spaceflight,"earth reaches spaceflight");
            check(r.body.visionLowNm>350 && r.body.visionLowNm<450 && r.body.visionHighNm>650 && r.body.visionHighNm<750,"earth vision 400-700 nm");
            check(r.hard.ever<r.gated.ever,"hard reading rarer than gated on earth");
        }
        if (id=="venus" || id=="mars") check(r.ceiling==mi::Rung::none,id+": no minds");
    }
    // The ladder's gates on Earth at its age.
    const auto earth=ex::derive(ex::catalog::earth());
    auto climb=[&](const ex::Planet& p,const char* habitat,double buried) {
        mi::Report r;
        r.habitat=habitat;
        r.atGyr=4.57;
        mi::ladder(r,p,buried);
        return r;
    };
    {
        const auto r=climb(earth,"land",0.4);
        check(r.ceiling==mi::Rung::spaceflight,"earth ladder");
        check(r.fuelVsEarth>0.99 && r.fuelVsEarth<1.01,"earth fuel x1");
        check(climb(earth,"sea",0.4).ceiling==mi::Rung::tools,"sea minds stop at tools (no fire, no metal)");
        check(climb(earth,"land",0.1).ceiling==mi::Rung::metal,"no fossil fuel, no industry");
        check(climb(with(earth,"oxygenPermille",140),"land",0.4).ceiling==mi::Rung::tools,"14 % O2: no fire");
        check(climb(with(earth,"oxygenPermille",170),"land",0.4).ceiling==mi::Rung::fire,"17 % O2: fire, no metal");
        check(climb(with(earth,"pressurePa",2e6),"land",0.4).ceiling==mi::Rung::industry,"20 bar: no stars");
        // Fire follows the O2 share, not its partial pressure (Fire.h): 15 % of 3 bar
        // holds twice Earth's O2 per square metre and still does not burn.
        check(climb(with(with(earth,"oxygenPermille",150),"pressurePa",3e5),"land",0.4).ceiling==mi::Rung::tools,"15 % O2 at 3 bar: no fire");
        check(climb(with(earth,"pressurePa",2000),"land",0.4).ceiling==mi::Rung::tools,"2 kPa: below the lowest tested pressure");
        // Kepler-20 b (9.7 Earth masses, 1.87 radii): 25.5 km/s, still possible (Hippke 2019).
        const auto k20=climb(with(earth,"escapeKmS",11.186*std::sqrt(9.7/1.87)),"land",0.4);
        check(k20.ceiling==mi::Rung::spaceflight && k20.fuelVsEarth>10,"kepler-20b: spaceflight, much fuel");
        std::snprintf(b,sizeof b,"kepler-20b-like: escape %.1f km/s fuel x%.3g\n",k20.escapeKmS,k20.fuelVsEarth); out<<b;
        check(climb(with(earth,"escapeKmS",30),"land",0.4).ceiling==mi::Rung::astronomy,"30 km/s: no chemical spaceflight");
    }
    // One rule for the SDK.
    namespace fi=aiverse::genesis::fire;
    check(fi::burns(209,101325)==fi::Level::sure && fi::burns(170,101325)==fi::Level::hard && fi::burns(150,300000)==fi::Level::none,"fire levels");
    check(!fi::smelts(170,101325) && fi::smelts(200,50000) && !fi::lights(300,2000),"smelting and the pressure floor");
    // Reply key.
    const auto reply=ex::reply::reply("{\"planet\":\"earth\",\"minds\":true,\"biomes\":false,\"evolve\":false}");
    check(reply.find("\"minds\":{")!=std::string::npos && reply.find("\"ceiling\":\"spaceflight\"")!=std::string::npos,"reply carries minds");
    out<<"failed "<<failed<<"\n";
    std::cout<<out.str();
    if (argc>1) std::ofstream(argv[1])<<out.str();
    return failed ? 1 : 0;
}
