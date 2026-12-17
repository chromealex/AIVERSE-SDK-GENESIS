// GPU-TWIN: exempt — optional scalar reference study.
#include "Biosphere.h"
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <string_view>

int main(int argc,char** argv) {
    const std::string_view mode=argc==2 ? argv[1] : "";
    try {
        if(mode=="--verify") diversity::biosphere::verify();
        else if(mode=="--scan") {
            std::array<double,256> par{};
            double capacity=0,slope=0;
            if(!(std::cin>>capacity>>slope) || !(capacity>0 && slope>0 && std::isfinite(capacity+slope)))
                throw std::invalid_argument("invalid production parameters");
            for (double& value:par)
                if(!(std::cin>>value) || !(value>=0 && std::isfinite(value)))
                    throw std::invalid_argument("invalid PAR map");
            if (!(std::cin>>std::ws).eof()) throw std::invalid_argument("trailing PAR input");
            std::ostringstream data;
            data.imbue(std::locale::classic());
            data<<std::setprecision(17);
            diversity::biosphere::run(data,capacity,par,slope);
            std::cout<<data.str();
        } else {
            std::cerr<<"usage: genesis_diversity[01] --verify | --scan\n";
            return 2;
        }
        return !std::cout;
    } catch (const std::exception& e) {
        std::cerr<<"Diversity integration failed: "<<e.what()<<'\n';
        return 1;
    }
}
