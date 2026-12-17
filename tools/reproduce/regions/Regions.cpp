// GPU-TWIN: exempt — optional offline reference calculation.
#include "Ocean.h"
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <string_view>

int main(int argc, char** argv) {
    const std::string_view mode = argc==2 ? argv[1] : "";
    try {
        std::ostringstream data;
        data.imbue(std::locale::classic());
        data << std::setprecision(17);
        if (mode=="--verify") regions::verify();
        else if (mode=="--history") regions::history(data);
        else if (mode=="--scan" || mode=="--refine")
            regions::scan(std::cin,data,mode=="--refine");
        else {
            std::cerr << "usage: genesis_regions[01] --verify | --history | --scan | --refine\n";
            return 2;
        }
        std::cout << data.str();
        return !std::cout;
    } catch (const std::exception& e) {
        std::cerr << "Regional calculation failed: " << e.what() << '\n';
        return 1;
    }
}
