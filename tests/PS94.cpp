// Batch adapter for the unmodified marine solver. No observed pH enters stdin.
#include "MarineCarbonate.h"
#include <iostream>

int main() {
    using namespace aiverse::genesis;
    constexpr int volume=1000000, temp=298150;
    int salt;
    std::int64_t ta,dic; // 1e-4 micromol/kg
    while (std::cin>>salt>>ta>>dic) {
        if (salt<1000 || salt>40000 || ta<=0 || ta>90000000 || dic<=0 || dic>28000000) return 1;
        const auto rho=marine_detail::density(temp,salt,marine_detail::root(salt));
        const int alk=int((ta*rho+500000000000LL)/1000000000000LL);
        const int carbon=int((dic*rho+500000000LL)/1000000000LL);
        const auto x=marineCarbonateState(carbon,volume,alk,temp,salt);
        if (!x.valid || x.co2Mmol+x.bicarbonateMmol+x.carbonateMmol!=carbon) return 2;
        std::cout<<x.phMilli<<'\n';
    }
    return std::cin.eof() ? 0 : 3;
}
