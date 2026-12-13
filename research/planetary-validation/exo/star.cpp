// Diagnostic experiment only. Never invoke a solar evolution law for these stars.
#include "Radiation.h"
#include <iomanip>
#include <iostream>

int main() {
    namespace f = aiverse::genesis::forcing;
    for (double invalid : {1999., 8001.}) {
        try {
            (void)f::shortFraction(invalid);
            return 1;
        } catch (const std::invalid_argument&) {}
    }
    std::cout << std::setprecision(17);
    double luminosity, axis, teff;
    while (std::cin >> luminosity >> axis >> teff) {
        // e is a dummy here: fluxAtAxisWm2() must be invariant to it.
        double beam = f::Orbit{luminosity, axis, 0.}.fluxAtAxisWm2();
        if (beam != f::Orbit{luminosity, axis, .81}.fluxAtAxisWm2()) return 2;
        std::cout << beam << " " << f::shortFraction(teff) << "\n";
    }
    return std::cin.eof() ? 0 : 3;
}
