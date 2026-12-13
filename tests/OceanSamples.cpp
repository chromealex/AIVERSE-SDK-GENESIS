// Batch reader for the same scalar solver exposed by the plugin.
#include "MarineAlkalinity.h"
#include <iostream>
#include <iomanip>

int main() {
    using namespace aiverse::genesis;
    std::cout << std::setprecision(17);
    double ta,dic,sp,t,p,si;
    while (std::cin>>ta>>dic>>sp>>t>>p>>si) {
        for (auto sample:{SurfaceChemistry{},SurfaceChemistry{true},SurfaceChemistry{true,p,si}}) {
            const auto r=marineAlkalinity(ta,dic,sp,t,true,sample);
            if (!r.valid) { std::cout << "NA\n"; continue; }
            if (std::abs(r.residualUmolKg)>=1.e-8 ||
                std::abs(r.co2UmolKg+r.bicarbonateUmolKg+r.carbonateUmolKg-dic)>=1.e-8) return 1;
            std::cout << r.phTotal << ' ' << r.phSws << ' ' << r.co2UmolKg << ' '
                      << r.phosphateAlk << ' ' << r.silicateAlk << '\n';
        }
    }
    return std::cin.eof()?0:2;
}
