#include "AirSeaCarbon.h"
#include "MarineAlkalinity.h"
#include <iomanip>
#include <iostream>

int main() {
    using namespace aiverse::genesis;
    constexpr int litres = 100000;
    const auto kg = litres * marine_detail::density(288150,35000,marine_detail::root(35000))/1.e8;
    const auto a = marineAlkalinity(2300,2100,35,15,true,{true});
    const double residual = a.co2UmolKg + a.bicarbonateUmolKg + a.carbonateUmolKg - 2100;
    if (!a.valid || std::abs(residual) >= 1e-8 || std::abs(a.residualUmolKg) >= 1e-8) return 1;
    const int freeMmol = int(std::lround(kg * a.co2UmolKg / 1000));
    std::cout << "solutionKg,openingAirMmol,openingDicMmol,freeMmol,fluxToWaterMmol,"
                 "closingAirMmol,closingDicMmol,dicResidualUmolKg,chargeResidualUmolKg\n";
    for (int air : {100, 1000}) {
        const auto step = airSeaCarbon(288150,101325,35000,litres,air,freeMmol,250);
        if (!step.valid || step.fluxMmol > air || step.fluxMmol < -freeMmol ||
            (air==100 ? step.fluxMmol >= 0 : step.fluxMmol <= 0)) return 2;
        const double dic = kg * 2.1;
        std::cout << std::setprecision(15) << kg << ',' << air << ',' << dic << ',' << freeMmol
                  << ',' << step.fluxMmol << ',' << air - step.fluxMmol << ',' << dic+step.fluxMmol
                  << ',' << residual << ',' << a.residualUmolKg << '\n';
    }
}
