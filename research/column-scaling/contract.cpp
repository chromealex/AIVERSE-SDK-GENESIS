// Compile against C1 headers only in the optional contract test.
// No Column instance, radiative or convective solver, or inferred physical profile.
#include "atmospheric/Column.h"
#include <iostream>
#include <iomanip>

using namespace aiverse::genesis;

int main() {
    atm::Radiation r{};
    r.sw.up={9,0,40};
    r.sw.down={40,0,9};
    r.lw.up={10,0,11};
    r.lw.down={11,0,10};
    std::cout << std::setprecision(17);
    std::cout << atm::topPa << ' ' << r.net(0) << ' ' << r.net(2) << '\n';
    double area,dry,vapor,ppm;
    while (std::cin>>area>>dry>>vapor>>ppm) {
        atm::Settings input{};
        input.gravity=10;
        input.gas=atm::Gases{ppm,0,0,0,0};
        input.backgroundM=28;
        input.dryPa=atm::topPa+input.gravity*dry/area;
        atm::Layer layers[2]{};
        double dp=0;
        for(auto& layer:layers) {
            layer.massKgM2=dry/(2*area);
            layer.vaporKgM2=vapor/(2*area);
            dp+=input.gravity*(layer.massKgM2+layer.vaporKgM2);
        }
        std::cout << input.gas.co2ppm << ' ' << input.dryPa << ' ' << dp << ' '
                  << input.dryPa+input.gravity*vapor/area << '\n';
    }
}
