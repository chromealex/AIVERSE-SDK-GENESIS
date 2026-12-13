#include "planetary/ocean/Seawater.h"
#include "planetary/ocean/WaterBudget.h"
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <string_view>

using namespace aiverse::genesis::planetary::ocean;

void require(bool ok) {
    if (!ok) throw std::runtime_error("Ocean diagnostic regression");
}

template<class F> void reject(F f) {
    try { f(); } catch (const std::domain_error&) { return; }
    throw std::runtime_error("Expected domain rejection");
}

void checkSeawater() {
    // UNESCO 44 §§4,5, tabulated IPTS-68 values and TEOS-10 §3.33.
    require(std::abs(referenceDepthM(10000, 30) - 9712.653) < 0.001);
    require(referenceDepthM(0, -90) == 0);
    require(std::abs((freezingK(35,0)-273.15)/0.99975 + 1.922) < 0.0005);
    require(std::abs((freezingK(30,100)-273.15)/0.99975 + 1.713) < 0.0005);
    require(std::abs(freezingK(35,0) - 271.231) < 0.005);
    require(273.169 > freezingK(35,0) && 270.196 < freezingK(35,500));
    for (int p = 1; p <= 500; ++p) {
        require(freezingK(35,p) < freezingK(35,p-1));
        require(referenceDepthM(p,45) > referenceDepthM(p-1,45));
    }
    for (int i = 4001; i <= 40000; ++i)
        require(freezingK(i/1000.,0) < freezingK((i-1)/1000.,0));
    reject([] { freezingK(3,0); });
    reject([] { freezingK(41,0); });
    reject([] { freezingK(36,1); });
    reject([] { freezingK(26,1); });
    reject([] { freezingK(35,501); });
    reject([] { freezingK(35,-1); });
    reject([] { freezingK(35,std::numeric_limits<double>::quiet_NaN()); });
    reject([] { referenceDepthM(12001,0); });
    reject([] { referenceDepthM(1,91); });
    reject([] { potentialDensityKgM3({35000,-1}); });
    reject([] { potentialDensityKgM3({0,0}); });
    require(std::abs(potentialDensityKgM3({35000,0}) - 1028.1063) < 0.0001);
    require(densityInversionKgM3({35000,0},{35000,10000}) > 0);
    require(densityInversionKgM3({33000,0},{35000,10000}) < 0);
}

void cycle() {
    using enum Pool;
    constexpr Mass salt = 35165040;
    const Stores initial{1000000000 - salt};
    WaterBudget w(initial,salt);
    reject([&] { w.transfer(ocean,seaIce,initial[0]); });
    reject([&] { w.transfer(ocean,seaIce,-1); });
    reject([&] { w.transfer(seaIce,ocean,1); });
    reject([&] { w.transfer(ocean,ocean,1); });
    reject([] { WaterBudget({WaterBudget::maxMg,1},0); });
    require(w.waterMg() == initial && std::abs(w.practicalSalinity()-35) < 1e-10);
    Mass cumulative = 0;
    auto move = [&](const char* name, Pool from, Pool to, Mass mg) {
        const auto q = w.transfer(from,to,mg);
        cumulative += q;
        const auto& m = w.waterMg();
        require(std::accumulate(m.begin(),m.end(),Mass{}) == initial[0]);
        require(w.saltMg() == salt && w.latentMicroJ() == cumulative);
        std::cout << name;
        for (auto v : m) std::cout << ',' << v;
        std::cout << ',' << salt << ',' << w.practicalSalinity() << ','
                  << q << ',' << cumulative << '\n';
    };
    std::cout << "process,oceanWaterMg,vapourMg,cloudMg,surfaceMg,groundwaterMg,snowMg,"
                 "glacierMg,seaIceMg,saltMg,SP,heatInMicroJ,latentMicroJ\n";
    move("evaporation",ocean,vapour,10000000);
    move("condensation",vapour,cloud,10000000);
    move("rain",cloud,surface,6000000);
    move("snowfall",cloud,snow,4000000);
    move("recharge",surface,groundwater,2000000);
    move("glacierAccumulation",snow,glacier,3000000);
    move("seaIceGrowth",ocean,seaIce,30000000);
    require(w.practicalSalinity() > 36);
    move("groundwaterDischarge",groundwater,ocean,2000000);
    move("snowmelt",snow,surface,1000000);
    move("glacierMelt",glacier,surface,3000000);
    move("runoff",surface,ocean,8000000);
    move("seaIceMelt",seaIce,ocean,30000000);
    require(w.waterMg() == initial && cumulative == 0);
}

int main(int argc, char** argv) {
    checkSeawater();
    std::cout << std::fixed << std::setprecision(9);
    if (argc != 2) return 2;
    const std::string_view mode = argv[1];
    if (mode == "water") cycle();
    else if (mode == "freeze") {
        std::cout << "SP,seaDbar,depthRefM_45deg,freezingK\n";
        for (int p : {0, 100, 500})
            for (int s : {4,10,20,27,30,35,40})
                if (!p || (s >= 27 && s <= 35))
                    std::cout << s << ',' << p << ',' << referenceDepthM(p,45)
                              << ',' << freezingK(s,p) << '\n';
    } else if (mode == "lab") {
        // UNESCO 38, Table V, Millero et al. subset, in published order.
        struct Sample { int t68; double observed; };
        const Sample samples[] = {
            {0,28.266},{0,28.263},{0,28.264},{0,28.264},{0,28.267},
            {0,28.267},{0,28.265},{0,28.267},{0,28.264},{5,27.707},
            {10,27.250},{15,26.866},{20,26.557},{20,26.557},{25,26.295},
            {25,26.299},{30,26.076},{35,25.894},{40,25.751}};
        std::cout << "t68C,SP,observedRelativeKgM3,sdkRelativeKgM3,errorKgM3\n";
        for (auto [t, observed] : samples) {
            const auto pure = aiverse::genesis::marine_detail::density(273150+t*1000,0,0);
            const double estimate = potentialDensityKgM3({35000,t*1000}) -
                                    static_cast<double>(pure)/1e5;
            std::cout << t << ",35," << observed << ',' << estimate << ','
                      << estimate-observed << '\n';
        }
    } else if (mode == "mixing") {
        std::cout << "upperSP,upperTheta68C,lowerSP,lowerTheta68C,upperKgM3,lowerKgM3,inversionKgM3\n";
        const Parcel bottom{35000,10000};
        for (int s : {33,34,35,36}) for (int t : {0,10,20}) {
            const Parcel top{s*1000,t*1000};
            std::cout << s << ',' << t << ",35,10," << potentialDensityKgM3(top) << ','
                      << potentialDensityKgM3(bottom) << ',' << densityInversionKgM3(top,bottom) << '\n';
        }
    } else return 2;
}
