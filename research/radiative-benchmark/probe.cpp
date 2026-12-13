// Independent scalar audit. No climate state is advanced.
#include "PlanetHistory.h"
#include "Radiation.h"
#include <iomanip>
#include <iostream>

int main() {
    namespace f = aiverse::genesis::forcing;
    // Keep the same global irradiance as CERES, including the factor of four.
    double incident;
    int a;
    std::cout << std::setprecision(16);
    while (std::cin >> incident >> a) {
        if (incident <= 0 || a < 0 || a > 1000) return 2;
        const auto b = f::budget({4*incident/f::referenceWm2, 1, 0}, a/1000.);
        const auto t = aiverse::genesis::history_detail::emission(1000-a);
        std::cout << a << ' ' << b.incomingWm2 << ' ' << b.reflectedWm2 << ' '
                  << b.absorbedWm2 << ' ' << b.effectiveK << ' ' << t << ' '
                  << f::budget({1,1,0},a/1000.).incomingWm2 << '\n';
    }
    return std::cin.eof() ? 0 : 1;
}
