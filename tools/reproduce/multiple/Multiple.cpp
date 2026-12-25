// GPU-TWIN: exempt — optional offline reference calculation.
#include "Thermal.h"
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
        if (mode=="--verify") multiple::verify();
        else if (mode=="--custom") multiple::custom(std::cin,data);
        else if (mode=="--series") multiple::run(data,true);
        else if (mode=="--scan") multiple::run(data,false);
        else {
            std::cerr << "usage: genesis_multiple[01] --verify | --series | --scan | --custom\n";
            return 2;
        }
        std::cout << data.str();
        return !std::cout;
    } catch (const std::exception& e) {
        std::cerr << "Multiple star calculation failed: " << e.what() << '\n';
        return 1;
    }
}
