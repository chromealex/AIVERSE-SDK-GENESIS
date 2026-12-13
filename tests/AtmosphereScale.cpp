// Synthetic inventory check only. No assignment of areas to biological stocks.
#include "atmospheric/Column.h"
#include <iomanip>
#include <iostream>

using namespace aiverse::genesis;

int main() {
    double area,co2,other;
    std::cout << std::setprecision(17);
    while (std::cin >> area >> co2 >> other) {
        const auto dry=atmosphericColumn({area,10,co2,other,28,0,0,0,false});
        atm::Settings cfg;
        cfg.gravity=10;
        cfg.backgroundM=28;
        cfg.gas={dry.co2Ppm,0,0,0,0};
        // C3 inventory is the entire simulated slab BELOW the 100 Pa lid.
        cfg.dryPa=dry.pressurePa+atm::topPa;
        cfg.water=cfg.cloud=cfg.humidity=0;
        cfg.waterExchange=false;
        atm::Column column(cfg);
        const double mass=std::accumulate(column.air.begin(),column.air.end(),0.,
            [](double sum,const auto& layer){return sum+layer.massKgM2;});
        for(int i=0;i<4;++i) column.step(atm::day/4,340,2./3);
        const auto f=column.radiation(340,2./3);
        std::cout << dry.pressurePa << ' ' << dry.co2Ppm << ' ' << mass*area << ' '
                  << column.ts << ' ' << f.sw.up.back() << ' ' << f.lw.up.back() << '\n';
    }
}
